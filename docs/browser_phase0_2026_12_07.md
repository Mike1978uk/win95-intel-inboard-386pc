# Browser proxy, phase 0 desk study (2026-12-07)

Design: [browser_design_2026_12_06.md](browser_design_2026_12_06.md). Source: `C:\bs\src` (tls464), SDK
`pico-sdk-internal` (SDK paths below are relative to it), map `C:\bs\P2D\BlueSCSI_Pico_2_DaynaPORT.map`.
Desk only; nothing built, flashed or run.

## Answer

1. One ingress callback, `cyw43_cb_process_ethernet`, called from two places in the driver; it feeds the 64-frame queue.
2. Out: `network.c:504` calls `platform_network_send` (the radio). Both diverters fit at those two spots.
3. Yes. lwIP can run with `CYW43_LWIP=0` on our own netifs; `lwip_stubs.c` must go, and the app must supply `lwipopts.h`.
4. No ARP needed: IP-only netifs, gateway MAC learned from the 5160's first frame to an off-subnet proxy address.
5. Windows 1024-5000 is a general Windows default, not confirmed for 95. lwIP's own default range (49152-65535) already clears it.
6. Static RAM 311,636 B (measured); the TLS device is 30,985 B static plus a 12 KB stack and roots on the heap.
7. mbedTLS 3.6.2, TLS 1.3 client in the library, but the SDK build route needs our own `mbedtls_config.h`.

## 1. Ingress today

- `cyw43_ll_process_packets` calls `cyw43_cb_process_ethernet` for data frames
  (`lib/cyw43-driver/src/cyw43_ll.c:1140`). `do_ioctl` calls it too when a data frame arrives while waiting for an
  ioctl reply (`cyw43_ll.c:1177`). Same function, so one path; the second site means it can run inside any
  `cyw43_ioctl` caller (RSSI, join, scan), not only the poll.
- Firmware overrides it: `BlueSCSI_platform_network.cpp:534-538` stamps `wifi_last_rx`, then
  `scsiNetworkEnqueue(buf, len)` (`network.c:616`). That pads to 60 bytes, appends a CRC, and drops when the ring
  is full (`network.c:627-635`).
- Polled from `platform_network_poll` -> `cyw43_arch_poll()` (`platform_network.cpp:331`), called from the main loop
  (`BlueSCSI.cpp:1751`). `CYW43_LWIP=0`, `PICO_CYW43_ARCH_POLL=1` (`CMakeLists.txt:226-228`).
- With `CYW43_LWIP=0` the driver's lwIP glue (`cyw43_lwip.c`, all inside `#if CYW43_LWIP`, line 38/51) and the
  `struct netif` members of `cyw43_t` (`cyw43.h:134`) are compiled out. The SDK's `cyw43_cb_tcpip_init/deinit` are weak
  no-ops (`src/rp2_common/pico_cyw43_driver/cyw43_driver.c:277-283`); the firmware overrides set_link_up/down
  (`platform_network.cpp:540,545`) and supplies `cyw43_tcpip_link_status` (`:527`), so `CYW43_LINK_NOIP` never occurs.
- `lwip_stubs.c` defines one function, `pbuf_copy_partial` (`src/lwip_stubs.c:38`), because `cyw43_ll_send_ethernet`
  references it when `is_pbuf` is true (`cyw43_ll.c:56,813`). Nothing else is stubbed.

## 2. Egress and where a diverter sits

- DaynaPORT WRITE(6): `network.c:437-510` reads each frame into `scsiDev.data`, then `platform_network_send(...)`
  (`network.c:504`). That calls `cyw43_send_ethernet(&cyw43_state, 0, len, buf, 0)` (`platform_network.cpp:336`).
  `AmigaWIFI.c:249,265` also calls it (Amiga path; not ours).
- (a) Frames to the proxy IP: test inside `platform_network_send` (or just before `network.c:504`). If the IPv4
  destination is the proxy address, hand the IP payload to lwIP and do not call the radio.
- (b) Frames for the reserved port range: test in `cyw43_cb_process_ethernet` before `scsiNetworkEnqueue`. If IPv4/TCP,
  destination = the 5160's IP, destination port in range: give to lwIP, do not enqueue.
- Both diverters must only queue (small ring) and let the main-loop poll feed lwIP: the ingress can run inside an
  ioctl (section 1), and lwIP with `NO_SYS=1` is not reentrant. Fragmented IP (no port in later fragments) and ICMP
  errors for lwIP's own connections are open (below).
- lwIP replies to the 5160 go in through `scsiNetworkEnqueue` (the existing injection point).

## 3. lwIP on our own netif

- Yes by construction: lwIP in `NO_SYS=1` needs only `netif_add` with our `output`/`linkoutput` and a call into
  `ip4_input`/`ethernet_input` from our diverter. The driver is not involved (`cyw43_lwip.c` is not compiled).
- CMake: link `pico_lwip` plus `pico_lwip_arch` (`src/rp2_common/pico_lwip/CMakeLists.txt:268-293`). `pico_lwip_nosys`
  adds `lwip_nosys.c`, which provides `sys_now`, `sys_arch_protect` and timers on an `async_context`
  (`lwip_nosys.c:44-71`). We already link `pico_async_context_poll`; alternatively write `sys_now` ourselves and call
  `sys_check_timeouts()` from the poll. Either is unbuilt here.
- The SDK ships no `lwipopts.h` (searched the tree; only examples). The app must provide one: `NO_SYS=1`, TCP on,
  `LWIP_ARP=0`/`LWIP_ETHERNET=0` if IP-only netifs (`opt.h:639-708` defaults are both 1), DHCP/DNS-client choices,
  `LWIP_HOOK_IP4_ROUTE_SRC` (see 4), `TCP_LOCAL_PORT_RANGE_START/END` (see 5).
- Conflicts: (i) `src/lwip_stubs.c` must be removed from `CMakeLists.txt:130`, or the link has two `pbuf_copy_partial`
  (stub plus `lwip/core/pbuf.c`). (ii) The stub's `struct pbuf` layout is not lwIP's; delete, do not keep. (iii) The
  linker scripts already place `*lwip*` code in flash (`rp23xx_btldr.ld:65`), so nothing to add. (iv) Our send to the
  radio may use `is_pbuf=0` with a flat buffer, so the driver never needs lwIP's `pbuf_copy_partial` at all.
- lwIP version 2.2.1 (`lib/lwip/src/include/lwip/init.h:53-57`). Also wanted: `LWIP_RAND` is already
  `get_rand_32()` (`arch/cc.h:92`).

## 4. ARP and the shared MAC/IP

- The proxy address is never ARPed if it is off the 5160's subnet (e.g. a private net not used on the LAN): Windows
  sends the frame to the gateway's MAC with the proxy IP as destination, and the diverter matches on IP. The same
  frame teaches the Pico the gateway MAC (its destination MAC), the 5160's IP (source) and MAC (source).
  Inference, to prove at phase 1: needs the 5160 to have a default gateway; the owner's LAN has one.
- If a same-subnet proxy address is wanted instead, the Pico must answer ARP for it itself (build the ARP reply in the
  diverter, sender MAC = the fabricated proxy MAC); no lwIP ARP is needed for that either.
- Two IP-only netifs (no ETHARP flag): A = proxy IP, `output` wraps the IP packet in Ethernet (dst = 5160 MAC, src =
  gateway MAC) and calls `scsiNetworkEnqueue`; B = the 5160's IP, `output` wraps with dst = gateway MAC, src = shared
  MAC and calls `cyw43_send_ethernet`. lwIP then never ARPs and never needs the gateway MAC except for B's wrap.
- Routing trap: the 5160's IP is in B's subnet, so replies to it from the proxy IP would take B (radio) unless the
  hook `LWIP_HOOK_IP4_ROUTE_SRC` (`lib/lwip/src/core/ipv4/ip4.c:123-138`) picks A when the source is the proxy IP.
- lwIP's own ARP on B would also work (it would ARP for the gateway with the 5160's IP/MAC; the router sees the same
  pair), but the reply lands on both stacks and gives the router two writers of the same entry. Not recommended.
- Gateway IP for lwIP's route, DNS server and mask: not visible from the proxy frames. Options: snoop the 5160's DHCP
  ACK (needs a parser; the firmware has no DHCP code today, searched `network.c`, `platform_network.cpp`), or two
  settings in the ini. Open question.

## 5. Port range

- Source: [Wikipedia, Ephemeral port](https://en.wikipedia.org/wiki/Ephemeral_port) (via search result) gives
  1025-5000 as the default for Windows through XP; [MaxUserPort](https://robertsmit.wordpress.com/2010/07/23/maxuserport-what-it-is-what-it-does-when-its-important/)
  gives 1024-5000. Neither names Windows 95: I found no Windows 95 source. Treat 1024-5000 as unconfirmed for 95.
  Measure on the 5160 (open a few connections, read `netstat -an`) before relying on it.
- lwIP's own default is 49152-65535 (`lib/lwip/src/core/tcp.c:121-126`), already clear of 1024-5000.
- Proposal: 60000-60999 via `TCP_LOCAL_PORT_RANGE_START/END`; 1,000 ports is more than a few proxy connections need.
  Check the DOS stacks (mTCP) on the card do not use it (not checked).

## 6. RAM (measured from the map unless marked)

RAM region 0x20000000, length 0x7f800 = 522,240 B. `.data`+`.bss` end 0x2004c154 = 311,636 B static. Heap region
206,508 B (`map:35295`). Flash used 772,356 B of 1,273,856 B (`FLASH` length 0x137000).

| Rank | Object | RAM B |
|---|---|---|
| 1 | `network.c.obj` (frame queue 64 x 1,520 = 97,280, plus sizes/stats) | 101,737 |
| 2 | `scsi.c.obj` (`scsiDev`, 66,116 alone) | 70,825 |
| 3 | `tls.c.obj` (context region 24,336 alone) | 30,985 |
| 4 | `BlueSCSI_log.cpp.obj` | 18,447 |
| 5 | `BlueSCSI_disk.cpp.obj` | 17,656 |
| 6 | `BlueSCSI_platform.cpp.obj` (12,288 block, inferred to be the TLS core-1 stack per the review) | 12,477 |
| 7 | `sdio.cpp.obj` | 6,561 |
| 8 | `minIni_cache.cpp.obj` | 4,648 |
| 9 | `FatFile.cpp.obj` | 4,592 |
| 10 | `mode.c.obj` / `inquiry.c.obj` | 3,673 / 3,624 |
| 11 | `ExFatFile.cpp.obj` | 3,320 |
| 12 | `SdSpiCard.cpp.obj` | 2,800 |
| 13 | `ExFatFileWrite.cpp.obj` | 2,620 |
| 14 | libg (newlib) | 2,538 |
| 15 | `cyw43_ctrl.c.obj` | 2,276 |

- The TLS device frees about 31 KB static (measured) plus about 12 KB stack (inferred) = about 43 KB. Roots, about
  58 KB on the heap, are the author's figure (not measured). BearSSL library static RAM: none in the map; its code is
  61,545 B of flash (measured).
- Design doc says 311 KB static, 211 KB heap: static matches; the heap region is 206,508 B in this map.
- mbedTLS and lwIP are not in the current map, so their sizes are estimates (section 7 and the design doc's 20-40 KB).

## 7. mbedTLS and TLS 1.3

- Version 3.6.2 (`lib/mbedtls/include/mbedtls/build_info.h:27-29`).
- The library's own `mbedtls/mbedtls_config.h` has `MBEDTLS_SSL_PROTO_TLS1_3` (line 1812), `MBEDTLS_SSL_CLI_C` (3578),
  `MBEDTLS_PSA_CRYPTO_C` (3225), `MBEDTLS_X509_CRT_PARSE_C` (3701) on. But the SDK does not use that file.
- SDK route: `src/rp2_common/pico_mbedtls/CMakeLists.txt:186-193` sets `MBEDTLS_CONFIG_FILE="pico_mbedtls_config.h"`
  unless `PICO_MBEDTLS_CONFIG_FILE` is set. `pico_mbedtls_config.h` only does `#include "mbedtls_config.h"`; no such
  file is on the SDK include path (`lib/mbedtls/include` holds only `mbedtls/` and `psa/`). The app must supply
  `mbedtls_config.h` (a copy of the library default is a start) and put it on its include path.
- TLS 1.3 needs PSA client crypto, HKDF, SHA-256/384, ECDH and `KEEP_PEER_CERTIFICATE`
  (`include/mbedtls/check_config.h:808-833`): more code than a TLS 1.2 build, and the peer-certificate saving below is
  unavailable.
- RAM per session, estimate: record buffers default to 16,384 in and 16,384 out (`include/mbedtls/ssl.h:396-400`;
  tunable, `mbedtls_config.h:4100,4150`), so about 33 KB for buffers, plus handshake state and the kept server
  certificate chain. Estimate 45-65 KB total. Source for the tuning only:
  [Mbed TLS KB, reducing memory footprint](https://mbed-tls.readthedocs.io/en/latest/kb/how-to/reduce-polarssl-memory-and-storage-footprint/)
  (found by search, not opened; the search summary gave no per-session figure) and the ESP-IDF note that 42 KB fell to
  about 22 KB with dynamic buffers on that board. No per-session TLS 1.3 figure on RP2350 was found.

## Open questions / risks

- Win95 ephemeral range: unconfirmed for 95; measure.
- Gateway IP, mask, DNS for lwIP: how learned (DHCP snoop or settings).
- Fragmented IP and ICMP errors for diverted flows; non-diverted frames to the 5160 IP must still reach Windows.
- Reentrancy: ingress can run inside an ioctl; diverters must only queue.
- CPU: handshake crypto on core 0 stalls SCSI polling (review); not measured.
- mbedTLS handshake needs wall-clock time for certificate dates; the Pico has the 5160's time only if told.
- Design doc line 150 cites the MAC `memcpy` at line 150; it is at `platform_network.cpp:168` (150 copies the default).
- Design doc says the cyw43 driver may not feed lwIP and the raw path at once: it never feeds lwIP here
  (`CYW43_LWIP=0`), so that worry does not apply; the question is only our diverter.

## Proposed phase 1 change

- `CMakeLists.txt`: drop `src/lwip_stubs.c`; link `pico_lwip` and `pico_lwip_arch`; add an include dir for a new
  `lwipopts.h`. No mbedTLS yet. Same target only (`Pico_2_DaynaPORT`).
- New `src/proxy_lwip.c` and `lwipopts.h`: lwIP init, netif A (proxy IP, IP-only, output to `scsiNetworkEnqueue`),
  main-loop poll with `sys_check_timeouts`, ICMP echo only; proxy IP and enable flag from the ini.
- `network.c` (before line 504) and `platform_network.cpp` (inside `platform_network_send`, no radio call for proxy
  frames): feed lwIP frames whose destination IP is the proxy IP. Test: `ping` from the 5160. Read the map after.
