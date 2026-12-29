# PiSCSI DaynaPORT networking versus ours (2026-12-11)

Research only. Sources read 2026-12-11; line numbers are approximate (web fetch of raw files).
Branch: `develop` unless a tag is named.

## Answers

### 1. Wired

TAP `piscsi0` (`IFF_TAP | IFF_NO_PI`) joined to a Linux bridge `piscsi_bridge`; eth0 is a port of the
bridge, carries no IP, and the bridge holds the DHCP lease.

- Old (v22.12.01, wiki): PiSCSI itself creates the bridge at attach, by ioctl (`SIOCBRADDBR`,
  `SIOCBRADDIF`), picks the first interface in `interface=eth0,wlan0` whose
  `/sys/class/net/<if>/carrier` reads 1. If eth0, adds it to the bridge, no IP. Host side:
  `os_integration/piscsi_bridge` copied to `/etc/network/interfaces.d/`, plus `denyinterfaces eth0`
  in `/etc/dhcpcd.conf`. `easyinstall.sh` options 5 (wired) and 6 (wireless) did this.
- Now (develop, PR #1754 merged 2026-08-23): NetworkManager owns the bridge, port and address
  (templates in `os_integration/NetworkManager/`, applied by `piscsi-network-profile`). PiSCSI owns
  only the `piscsi0` membership. STP off. Bridge MAC cloned from the physical NIC. `piscsi_bridge`
  ifupdown file is marked retired. Attach syntax: `mode=bridge:interface=piscsi_bridge`.

### 2. Wi-Fi

Three generations, none a bridge:

1. NAT (wiki, 2020-2023): bridge gets static `10.10.20.1/24`, `net.ipv4.ip_forward=1`, iptables
   `-t nat -A POSTROUTING -o wlan0 -s 10.10.20.0/24 -j MASQUERADE`. Mac set by hand to
   10.10.20.2, router 10.10.20.1. Reason given: "most Wi-Fi routers block multiple MAC addresses on
   one radio". No DHCP to the Mac, no AppleTalk, TCP only.
2. Proxy ARP with parprouted (issue #1387, 2023-24, fdanapfel): manual recipe. Delete the auto
   bridge, copy the Pi's wlan0 DHCP address onto `piscsi0`, `ip link set wlan0 promisc on`,
   `parprouted piscsi0 wlan0`, `dhcp-helper -b wlan0` for DHCP relay, ip_forward on. Worked on Pi
   Zero W, Pi 3B+, Mac SE, SE/30.
3. Productised (PR #1754, `proxyarp` mode): `os_integration/proxyarp/`.
   - udev rule: `piscsi0` add -> `SYSTEMD_WANTS=piscsi-proxyarp.service`.
   - `piscsi-proxyarp-prepare` (ExecStartPre): reads the uplink's first global IPv4, brings the TAP up,
     `ip -4 addr add <uplink-ip>/32 dev piscsi0`, optional `ip link set <uplink> promisc on`
     (`PISCSI_PROXYARP_PROMISC=true`, restored only if PiSCSI changed it). State in
     `/run/piscsi/proxyarp.state`.
   - `piscsi-proxyarp.service`: `parprouted -d piscsi0 wlan0`, `BindsTo` the piscsi0 device,
     `Restart=on-failure`, 3 s, 10 starts per 60 s.
   - `piscsi-dhcp-relay.service`: `dhcp-helper -d -i piscsi0 -b wlan0`, conflicts with the
     generic `dhcp-helper.service` (UDP/67).
   - Config: `/etc/piscsi/network.conf` with `PISCSI_PROXYARP_UPLINK=wlan0`,
     `PISCSI_PROXYARP_PROMISC=true|false`.
   - Declared scope: IPv4 unicast and DHCP only. "Not an Ethernet bridge": no IPv6, AppleTalk,
     multicast, mDNS reflection.
   - Wired also works with parprouted (issue #1387, rdmark on Pi 3B+), but the shipped wired
     profile is the bridge.

### 3. Pi IP versus emulated host IP; MAC

- Separate IPs. Wired bridge: the Pi (bridge) and the emulated host each get their own DHCP lease.
  NAT: Pi on LAN, Mac on 10.10.20.2 behind it. Proxy ARP: the Mac gets its own LAN address (via
  relayed DHCP); the Pi keeps its own; `piscsi0` carries a /32 copy of the Pi's address only so
  parprouted has an address on each side (issue #1387, marciot: /24 also worked).
- Separate MACs. The Pi's NIC MAC is the bridge/uplink MAC. The emulated host's MAC is the
  DaynaPORT's own and "must remain distinct" from the bridge MAC
  (`os_integration/proxyarp/README.md`).
- Host MAC choice: old code hard-coded a Dayna-style MAC, so one instance per network (wiki). In
  develop `scsi_daynaport.cpp` (~L78-86) `DeriveMac` keeps the Dayna OUI and takes the last three
  bytes from the uplink NIC MAC, so it is stable per Pi. The guest's SET MAC ADDRESS command
  overrides it; disable resets it to built-in (header comment). The TAP's own MAC is only logged.
- On Wi-Fi proxy ARP, frames to the AP carry the Pi's wlan0 MAC (parprouted routes, it does not
  forward L2); the Dayna MAC never reaches the air. That is the mechanism that makes it 802.11-safe.

### 4. Link change

- Code: none. `ctapdriver.cpp` has no netlink monitoring; only `POLLERR` in the poll mask. Old
  `Init` selected eth0 versus wlan0 once, at attach, by carrier file. `IpLink()` only sets
  IFF_UP on `piscsi0`. No switch between wired and Wi-Fi at run time.
- Develop proxyarp: a NetworkManager dispatcher restarts both services when the selected uplink
  reconnects or its DHCP lease changes (README). The `/32` is re-copied on restart. Bridge mode:
  nothing needed, the kernel bridge keeps working across a cable pull.
- Wired-to-Wi-Fi failover: not provided; a profile is one fixed mode and interface. Both
  `inet` and a comma list of interfaces are now rejected.
- README warns Wi-Fi proxy ARP "cannot recover a failed Wi-Fi association" - keep a console.

### 5. DaynaPORT emulation (`cpp/devices/scsi_daynaport.cpp`, `ctapdriver.cpp`)

- One frame per READ(6). Response: 2-byte big-endian length, 4-byte flags, frame. Flag 0x10 when
  `HasPendingPackets()` (zero-timeout `poll`) says more are queued; 0x00 otherwise. No multi-frame
  batching.
- Loop of up to `MAX_READ_RETRIES` skips unwanted frames. Nothing queued: length 0, no-more-data.
- Padding: short frames padded (64 bytes in v22.12.01, issue #619; 128 in develop L225); source
  says this "breaks the checksum".
- FCS: Linux strips it, `Receive` recomputes CRC-32 and appends 4 bytes. The caller buffer needs
  4 spare bytes (old code could overrun in `Flush`).
- `SetSendDelay(DAYNAPORT_READ_HEADER_SZ)`: a delay after the header, mimicking the real device.
- Filtering: MAC filter commented out; every frame goes to the host. Multicast list (SCSI 0x0D)
  accepted but not stored; TODO in source. Broadcast check commented out.
- Enable (CDB byte 5 bit 0x80): `IpLink(true)` then `Flush()` (drop stale frames). Initiator should
  wait about 0.5 s after Enable.
- Send = plain `write()` to the TAP fd.
- Throughput: no PiSCSI figure found. Real ScuzNet on SE/30: about 34 KB/s average, 132 KB/s
  Mac-to-Mac peak, 57 KB/s one other report (68kmla links below). Not our hardware or ours.

### 6. Copy / avoid for one shared MAC on a Pico

Copy
- Proxy-ARP shape, not a bridge: the air or wire sees the host's own MAC; the guest's address is
  routed in. Our shared-MAC design is the same trade made by PiSCSI Wi-Fi mode, minus parprouted:
  the Pico must answer ARP for the 5160's IP itself and rewrite the Ethernet source MAC.
- Give the 5160 its own IP, separate from the Pico's lwIP address (as `piscsi0` /32 versus the
  uplink address); relay DHCP to it (dhcp-helper `-i tap -b uplink`) rather than assuming static.
- State IPv4 unicast plus DHCP as the contract. PiSCSI dropped AppleTalk, multicast and IPv6 on
  proxy ARP and said so.
- Re-run the address copy on lease change or reconnect (their NM dispatcher restart). For us that
  is: on link up/down or DHCP renew, re-learn the Pico address and flush the ARP table.
- Flush stale frames on Enable; report "more data" via the READ flag only when truly queued.
- Keep a `PROMISC` style option off by default; they treat it as a driver-dependent last resort.
- Derive the host MAC from the uplink NIC (Dayna OUI + last 3 bytes) if a stable per-board MAC is
  wanted; honour SET MAC ADDRESS.

Avoid
- NAT with a fixed private subnet: breaks DHCP and inbound, which is why #1387 replaced it.
- One fixed mode chosen at attach with no re-evaluation; we have wired/Wi-Fi switching they lack.
- Hard-coded MAC (one device per network).
- Padding that breaks the checksum; one frame per READ if our SCSI bus is the bottleneck.
- Relying on two interfaces holding the same MAC: they never did that; the Linux bridge keeps
  bridge MAC and guest MAC distinct. Same-MAC across Wi-Fi and wire is ours alone, so the switchover
  needs a gratuitous ARP and a switch-table refresh (not covered by any source below).

## Not in the sources (dead ends)

- No PiSCSI throughput benchmark for the DaynaPORT, from code, wiki, issues or 68kmla search.
- `easyinstall.sh` on develop contains no network setup (only a check for `piscsi_bridge` for
  Netatalk); the old option 5/6 code is not in develop.
- PR #1754 conversation does not list MAC derivation or udev behaviour; the details above come from
  the files in `os_integration/`. The cleanup script and the NetworkManager dispatcher script were
  not read.
- `piscsi-network-profile.8` does not state MAC handling for proxy ARP or link change.
- No source shows a wired-to-Wi-Fi hand-over or a shared-MAC dual link.
- Issue #917 (systemd-networkd + proxy ARP with subnetting) was closed wontfix: avahi conflict,
  router DHCP range limits.
- Not read: the parprouted source (ARP table handling and timeouts), the full PR diff (truncated at
  100000 characters), `network_util.cpp`.

## Sources

- PiSCSI `ctapdriver.cpp`, develop: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/cpp/devices/ctapdriver.cpp
  TAP `piscsi0`, `BRIDGE_NAME`, `proxyarp` mode validation, zero-timeout poll, CRC append.
- PiSCSI `ctapdriver.cpp`, v22.12.01: https://raw.githubusercontent.com/PiSCSI/piscsi/v22.12.01/cpp/devices/ctapdriver.cpp
  Bridge creation by ioctl, carrier-based interface choice, no NAT or iptables in code.
- PiSCSI `scsi_daynaport.cpp`, develop: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/cpp/devices/scsi_daynaport.cpp
  READ format, 0x10 flag, 128 pad, `DeriveMac`, send delay, no filtering.
- PiSCSI `scsi_daynaport.cpp`, v22.12.01: https://raw.githubusercontent.com/PiSCSI/piscsi/v22.12.01/cpp/devices/scsi_daynaport.cpp
  64-byte pad (issue #619), SET MAC ADDRESS, enable/flush, multicast TODO.
- Dayna Port SCSI Link wiki (applefritter mirror of PiSCSI wiki): https://git.applefritter.com/Macintosh-HW/RASCSI/wiki/Dayna-Port-SCSI-Link
  Wired bridge steps, NAT recipe, one-MAC limit, Pi versus Mac IPs. Upstream page cited as
  github.com/PiSCSI/piscsi/wiki/Dayna-Port-SCSI-Link.
- Issue #1387, Wi-Fi bridge without NAT using parprouted: https://github.com/PiSCSI/piscsi/issues/1387
  Manual parprouted + dhcp-helper recipe, test reports, /32 versus /24, closed by #1754.
- PR #1754: https://github.com/PiSCSI/piscsi/pull/1754
  Merged 2026-08-23; proxy-ARP profile; description only, diff not read.
- `os_integration/proxyarp/README.md`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/proxyarp/README.md
  Topologies, scope limits, NM dispatcher restart on uplink change, /32 handling.
- `piscsi-proxyarp-prepare`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/proxyarp/piscsi-proxyarp-prepare
  Address copy as /32, optional promisc, state file.
- `piscsi-proxyarp.service`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/proxyarp/piscsi-proxyarp.service
  `parprouted -d piscsi0 <uplink>`, restart policy.
- `piscsi-dhcp-relay.service`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/proxyarp/piscsi-dhcp-relay.service
  `dhcp-helper -d -i piscsi0 -b <uplink>`.
- `90-piscsi-proxyarp.rules`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/proxyarp/90-piscsi-proxyarp.rules
  udev start on `piscsi0` add.
- `os_integration/network.conf`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/network.conf
  Two keys: uplink, promisc.
- `os_integration/piscsi_bridge`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/os_integration/piscsi_bridge
  Header only: retired ifupdown template.
- `doc/piscsi-network-profile.8`: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/doc/piscsi-network-profile.8
  Bridge MAC pinned to NIC, proxy ARP scope, legacy NAT rules not removed.
- Issue #917, NAT-less Wi-Fi with systemd-networkd: https://github.com/PiSCSI/piscsi/issues/917
  Closed wontfix; avahi and DHCP range objections.
- `easyinstall.sh`, develop: https://raw.githubusercontent.com/PiSCSI/piscsi/develop/easyinstall.sh
  No network setup left; only reads `piscsi_bridge`.
- RaSCSI with NAT-less wifi (grkidwell): https://grkidwell.github.io/rascsiwifi
  Index page only; steps (systemd-networkd, proxy ARP subnetting) not on the fetched page.
- 68kmla ScuzNet throughput posts: https://68kmla.org/bb/goto/post?id=416372
  Real-hardware ScuzNet figures, not PiSCSI.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 Receive filter: the 5160 gets only traffic it asked for (12-04, 12-20; merged 12-20 with the multicast item)** *local* - 0071 (dock chips pass multicast only when Windows registers one) and 0072 (broadcasts only about the 5160) on the card: wired idle 11,794 -> 12,206 SPIN, jitter 4% -> 1.7%. Wi-Fi idle 12-23: ~12,230 SPIN, the same as the wire. Left: IPX: only Doom net play uses it here (IPXSETUP, PDIPX, DOOMIPX.DLL) and needs a second machine, so if wanted pass a broadcast type once the 5160 has sent that type; from PiSCSI: re-learn IP and gateway on lease change and on a wired/Wi-Fi switch, drop stale frames on enable, "more data" only with a frame queued; Wi-Fi chip multicast without ENABLE MULTICAST (0x0D) parked unless a symptom appears. -> docs/captures/2026-12-20_idle_cost/README.md, docs/piscsi_networking_comparison_2026_12_11.md
