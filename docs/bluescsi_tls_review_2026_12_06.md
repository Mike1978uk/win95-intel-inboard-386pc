# BlueSCSI TLS offload (PR #464): review and Windows 95 plan, 2026-12-06

Lead: @andrew-hoffman ([#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50)).
Work reviewed: Joshua Stein (jcs), [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464) and Detritus.
Supersedes the stale parts of [bluescsi_tls_idea_2026_11_30.md](bluescsi_tls_idea_2026_11_30.md). Desk study; nothing built or run on hardware.

## Summary

- #464 is open, not merged: TLS device `TLS<id>.hda`, opcode 0x1D, BearSSL 0.6, Pico 2 W DaynaPORT build only, one session at a time, roots from `/tls/*.pem` on the SD card.
- It does not touch `network.c`/`network.h`: the DaynaPORT queue is not shrunk (the earlier `tls-new` branch cut it; #464 does not).
- No patch conflict is caused by #464 itself. The one real break is older: upstream #463 (merged 2026-12-04) already stops our 0002 applying to `main`; 0001 and 0009 each need one hunk rebased onto #464.
- Costs to watch: about 87 KB of extra RAM on top of our 64-frame queue (+67 KB over stock), and core 0 spins while core 1 runs BearSSL, so Wi-Fi and SCSI polling stall during handshake crypto (inference from code).
- Win95 client is feasible on paper through DAYNAIOS (it already sends arbitrary CDBs), but the bus carries each byte about 3 times; a proxy on a modern PC costs the 5160 nothing extra and works today.
- Recommended order: rebase our patches onto `main`, then decide whether a 5160-side client is worth building (see Next steps).

## The TLS device

Source: [tls.h](https://github.com/jcs/BlueSCSI-v2/blob/tls-new-sd-roots/lib/SCSI2SD/src/firmware/tls.h), [tls.c](https://github.com/jcs/BlueSCSI-v2/blob/tls-new-sd-roots/lib/SCSI2SD/src/firmware/tls.c) at PR head `9f1b27a`. Line numbers are tls.c unless noted.

Device: INQUIRY vendor `BlueSCSI`, product `TLS`, version `1.0`, device type 0x09 (communications), removable bit set (`BlueSCSI_config.h` DRIVEINFO_TLS; `inquiry.c` S2S_CFG_TLS cases). Image file `TLS<id>[<lun>].hda` (`BlueSCSI.cpp` findHDDImages, `is_tls`). Size ignored; reports one block.

CDB, 6 bytes: `1D sub tls_id len_hi len_lo 00` (tls.c:75-84, 88). `len` is the data length for INIT, READ, WRITE and the allocation length for STATUS. Id 0 is treated as free-slot (tls.c:97).

| Sub | Name | Dir | Data | Result / status |
|---|---|---|---|---|
| 01 | INIT | out | `struct tls_init_request`, 262 bytes: flags[2] big-endian (bit 0 = NO_VERIFY), unix_time[4] big-endian, hostname[256] NUL-terminated (tls.h; tls.c:87-150) | GOOD. Creates or resets the context for `tls_id`, seeds BearSSL, sets the clock for cert dates. No failure code: errors show up in STATUS later |
| 02 | STATUS | in | 8 bytes, then an error text if CDB length > 8 (max 128 text bytes) (tls.c:154-241) | [0..1] BearSSL state bits; [2..3] cipher bytes the engine will accept; [4..5] plain bytes it will accept; [6..7] BearSSL error when CLOSED; unknown id: CHECK CONDITION |
| 03 | READ_PLAIN | in | 2-byte big-endian length, then that many bytes; 80 us pause between the two (tls.c:244-363) | Data only if state has RECVAPP. Clamped to CDB length and to `sizeof(scsiDev.data)-2`. Closed or empty: length 0, GOOD |
| 04 | WRITE_PLAIN | out | CDB-length bytes (tls.c:366-484) | BUSY if engine has no room; CHECK CONDITION if closed or unknown id; flushes after write |
| 05 | READ_CIPHER | in | as READ_PLAIN, from the engine's send-record buffer | |
| 06 | WRITE_CIPHER | out | as WRITE_PLAIN, into the engine's receive-record buffer | BUSY if no room |
| 07 | CLOSE | none | none (tls.c:487-509) | GOOD even if the id is unknown |

State bits in STATUS [0..1] are BearSSL's `BR_SSL_*` (bearssl_ssl.h): CLOSED 0x1, SENDREC 0x2, RECVREC 0x4, SENDAPP 0x8, RECVAPP 0x10. Detritus tests exactly these (request.c:487-527). I did not open bearssl_ssl.h to confirm the numeric values; they are from BearSSL's published header and the Detritus tests agree.

Limits and behaviour:

| Item | Value | Evidence |
|---|---|---|
| Sessions | 1 (`TLS_CONTEXT_COUNT 1`). A second INIT with a new id when the slot is taken wipes slot 0 ("taking first") | tls.h; tls.c:97-115 |
| Record buffer | `BR_SSL_BUFSIZE_MONO` = 16,709 bytes, in the context | tls.h; bearssl_ssl.h:61-68 |
| Per-command data | at most `SCSI2SD_BUFFER_SIZE` - 2 = 8 * 8192 - 2; Detritus uses 2048 | scsi.h:76,84,126; tls.c:300-310 |
| Roots | `/tls/*.pem` read at boot, only if a TLS device is configured; cap 128 anchors | `BlueSCSI_tls_anchors.cpp:35,112,250`; `BlueSCSI.cpp` reinitSCSI hunk |
| Root list size | author: whole OpenBSD `cert.pem` is about 58 KB of heap | PR body; jcs comment 2026-11-30 |
| Date check | needs the host's unix time in INIT; NO_VERIFY switches to an accept-anything X.509 | tls.c:128-149 |
| Threading | every BearSSL call runs on core 1 through `platform_run_on_core1`; core 0 spins until it returns. Core 1 stack 12 KB static | `BlueSCSI_platform.cpp` hunk "g_core1_tls_stack"; tls.c:520-531 |
| Build | `Pico_2_DaynaPORT` only (`BLUESCSI_TLS` in that target block); excluded from the bootloader build | CMakeLists.txt hunks |
| Cipher/TLS versions | BearSSL 0.6 `br_ssl_client_init_full`: TLS 1.0-1.2, no TLS 1.3 (BearSSL has none; macTLS README says the same) | tls.c:123; [macTLS](https://github.com/mplsllc/macTLS) |

Review state: one comment from erichelgeson (2026-11-30: "enable this in Ultra/Wide/SCA targets?", on CMakeLists.txt:255), one from polpo (put roots in flash), jcs replied that SD-card roots are deliberate and the core 1 use could be dropped if stack moved out of SCRATCH_Y. No approval yet (`gh pr view 464`).

## Host sequence (from Detritus)

Sources: [scsi.c](https://amendhub.com/jcs/detritus/files/scsi.c), [request.c](https://amendhub.com/jcs/detritus/files/request.c). Detritus is a classic Mac System 6 browser; the host does its own TCP.

1. Find the device: INQUIRY on IDs 0-7, match vendor `BlueSCSI` and product starting `TLS` (scsi.c:117-118).
2. Open: build `tls_init_request` (hostname, `MAC_TO_UNIX_TIME`, flags) and send INIT; the id returned is a host counter, first id 2 (scsi.c:55,129-153; request.c:734-757). 0 means failure.
3. Open the TCP connection to the server itself.
4. Loop `request_data_shuffle` (request.c:471-602), busy-polling with no delay: STATUS each pass, then act on the bits:
   - SENDREC (0x2): READ_CIPHER, send the bytes out the TCP socket.
   - RECVREC (0x4): read what the TCP socket has, up to the cipher space STATUS reported, WRITE_CIPHER.
   - SENDAPP (0x8): WRITE_PLAIN the request bytes (up to the plain space reported).
   - RECVAPP (0x10): READ_PLAIN (reads of 1024, request.c:913-917) and hand to the HTTP parser.
   - CLOSED (0x1) alone: stop.
   - Repeat while status is non-zero (request.c:599). The handshake is the same loop; plaintext starts flowing when SENDAPP appears.
5. Close: CLOSE (request.c:457-458 in `request_xfree`).

Reads of unknown size: Detritus reads the 2-byte length, then the payload as a second transfer (scsi.c:295-315). A tolerated phase error is accepted at the end (scsi.c:343).

Detritus issues found while reading (not ours to fix; for the owner to decide whether to mention to jcs): `tlen` is a signed short compared against an unsigned length (scsi.c:295-303); `scsi_tls_status` returns 0 both for failure and for a real state of 0.

## Fit with our patches

Method: cloned upstream, applied our patches with `git am` on `5e64e3b` (our base): all nine apply. Then cherry-picked #464's three commits on top of the patched tree, and tried each patch on `main` (`14cf349`, includes #462/#463) and on the #464 head (`9f1b27a`). Scratch clone, nothing pushed.

| Patch | Overlap with #464 | Verdict | Evidence |
|---|---|---|---|
| 0001 hosted LUNs | Same files: `src/BlueSCSI.cpp` (findHDDImages), `scsi.c`, `BlueSCSI_disk.cpp`, `BlueSCSI_settings.cpp`. #464 shifts the ID/LUN character position by one for `TLS` names; 0001's `hostedLunFromName` reads fixed positions 2 and 3 (`HDIMG_ID_POS 2`, `BlueSCSI_config.h:79`), so a TLS image can never be a hosted LUN and needs its own SCSI ID | Textual (one hunk) + design note, no resource conflict | 0001 applies clean to `main`; on #464 head `git apply --check` fails at `src/BlueSCSI.cpp:664`, the `is_tls` line lands inside its hunk; #464 cherry-picked onto the patched tree merged without conflict |
| 0002 deeper queue, block reads | Not #464: upstream #463 (merged 2026-12-04, revert of the CDB[5] bit-6 gate) rewrites the same READ(6) lines. #464 does not touch `network.c`/`network.h`; `Pico_2_DaynaPORT` does not set `NETWORK_PACKET_QUEUE_SIZE` in CMake (only the RP2040 audio targets do, CMakeLists.txt:369) | Real conflict, caused by #463 | `git apply --reject` of 0002 on `14cf349`: hunks 2, 3, 4 rejected (`network.c:233` region). Our `daynaport_command_spec.md` already records that `main` has no gate |
| 0003 Toolbox reboot | `BlueSCSI_Toolbox.cpp/.h` only | No conflict | applies clean to `main` and #464 head |
| 0004 pad to 128 B | Same READ(6) lines as 0002; applies only after 0002 | Real conflict (inherited from 0002) | not separately applied on `main`; chain stops at 0002 |
| 0005 doorbell | `scsiPhy.cpp/.h`, `network.c`, `BlueSCSI.cpp` main loop. #464 does not touch `scsiPhy` or `network.c`. The doorbell runs from the main loop on core 0; #464's core 0 spin during a crypto call would delay it (see below) | Textual: none from #464; behaviour interaction | chain applies on `5e64e3b` with #464 cherry-picked; not applied on `main` (stacks on 0002). Spin: `BlueSCSI_platform.cpp` `platform_run_on_core1` loop; 0005's `scsiNetworkDoorbellPoll` is called from the main loop |
| 0006 counters | `network.c` only | Inherited from 0002/0005 | as above |
| 0007 Wi-Fi awake | `BlueSCSI_platform_network.cpp` only | No conflict | applies clean to `main` and #464 head |
| 0008 padded WRITE | `network.c` only | Inherited from 0002/0004 | as above |
| 0009 USB host build | `CMakeLists.txt` (bootloader define filter, line ~562), `BlueSCSI_platform.cpp`, tusb files. #464 edits the same `list(FILTER ... EXCLUDE REGEX ...)` line to add `BLUESCSI_TLS` | Textual, one line; each side adds a name to the same regex | cherry-pick of 840aade onto patched tree: one conflict, `CMakeLists.txt` line 565-569 (`BLUESCSI_USB_HOST` vs `BLUESCSI_TLS`). Neither side uses core 1 for USB |

Resources (Pico 2 W, 520 KB SRAM; no map file read yet, so no free-RAM figure; builds run here via `C:suild_p2d.sh`):

| Resource | Ours | #464 adds | Note |
|---|---|---|---|
| Frame queue | `packets[64][1520]` = 97,280 B (stock 20 = 30,400 B): +66,880 B (0002, `network.h`) | nothing | 64 kept on `Pico_2_DaynaPORT` |
| TLS context | none | 16,709 B record buffer plus BearSSL client/X.509/decoder structs (not measured, needs a build) | one context, static (`tls.h`) |
| Root certificates | none | about 58 KB heap, author's figure | cap 128 anchors (tls_anchors.cpp:35); I did not count the certificates in OpenBSD's `cert.pem`, so the cap may bite |
| Core 1 stack | none | 12,288 B static, core 1 otherwise unused on this target | `audio_*.cpp` is the only other core-1 user and is not in this build |
| Estimated extra on top of stock | | 16.7 KB + 12 KB + 58 KB + structs, about 87 KB or more | plus our +67 KB: about 154 KB over stock. Total stock use unknown; build both and read the link map before deciding |
| SCSI ID / LUN | NE on LUN 1 behind one ID via 0001 | one more ID for `TLS<n>` | 0001 slots are `S2S_MAX_TARGETS`; a TLS device takes one |
| Opcode space | 0x1C Wi-Fi control, only on the network device | 0x1D, only on the TLS device | dispatch is by `cfg->deviceType` (`scsi.c` `process_Command` hunk), so no clash |
| Doorbell / reselection | selects the host with SEL only (0005, `RESELECT_PINS.md`) | none | #464 adds no disconnect: TLS commands run to completion on the bus (tls.c:232-239 spin on `scsiIsWriteFinished`) |

Behaviour interaction (inference, unmeasured): `tls_engine()` blocks core 0 until core 1 finishes each BearSSL call (RECVREC_ACK carries the handshake crypto). While it spins, core 0 does not run `platform_poll`/CYW43 polling (`pico_cyw43_arch_poll`) or the doorbell. The host is held on the bus for that command anyway, but received Wi-Fi frames wait; our 64-frame queue is the cushion. Measuring the stall needs a build with timing around `tls_engine`.

## Windows 95 client options

Our pieces: DAYNAIOS already sends any 6-byte CDB to any device through IOS (`DAYNAIOS.ASM:4-9`; code 2 header `+0 DCB, +4 CDB length, +5 direction, +8 length, +12 timeout, +16 CDB`, `DAYNAIOS.ASM:33-42`); `dntray.c` sends opcode 0x1C this way (`dntray.c:23,82-107`, `wifi()` builds `{0x1C, sub, 0, len_hi, len_lo, 0}`). A TLS client would do the same with 0x1D, and find the device by listing (code 1) and matching vendor `BlueSCSI` product `TLS`, like `find_dayna` (`dntray.c:~400`). Unverified: whether IOS creates a DCB for a type-0x09 device (DaynaPORT is type 0x03 and works); whether `T130X.MPD` passes the short DATA-IN that READ_* returns (the DaynaPORT READ already ends short, so likely).

Bus rates used: I/O 5.695 us/byte byte-wide (measured 2026-09-20 on the 5160, `docs/iowidth_measured_2026_09_20.md`; DaynaPORT rates in `docs/daynaport_network_writeup.md`); measured DaynaPORT 1 MB copies, [features/bluescsi.md](../features/bluescsi.md) Results: host reads (labelled "PC to 5160") 71-100 KB/s, host writes ("5160 to PC") 102-127 KB/s. I take 85 and 110 KB/s. TLS device transfers are not measured; I assume they run at the same rate, which holds only if the miniport block path is used for them (unverified).

| Option | Cost to build | Bus cost on the 5160 | Risk |
|---|---|---|---|
| A. Proxy on a modern PC on the LAN ([WebOne](https://github.com/atauenis/webone), [Crypto Ancienne `carl`](https://github.com/classilla/cryanc), [oldssl-proxy](https://hub.docker.com/r/valdikss/oldssl-proxy)); browser set to that proxy | None for us: install and point the browser at it | Plain HTTP only: about 1 KB per 11.8 ms (85 KB/s), no handshake traffic | Needs a second machine on; the 5160 does not check server certificates, the PC does (or does not: WebOne's wiki does not say, carl cannot validate ECDSA, [oldssl-proxy](https://hub.docker.com/r/valdikss/oldssl-proxy) presents a self-signed cert). Old browser must trust the proxy's root |
| B. Local proxy on the 5160, plain HTTP in, TLS on the BlueSCSI. Winsock TCP over DAYNANET, crypto via DAYNAIOS 0x1D | Win32 console/GUI program: listener, TCP to server, Detritus-style shuffle loop, INIT time from system clock. Needs #464 merged or our own build of it, plus patches rebased. A few hundred lines of C | Download: about 3 crossings per byte (cipher in over DaynaPORT READ, cipher out over WRITE_CIPHER, plain back over READ_PLAIN): about 11.8 + 9.1 + 11.8 = 33 ms/KB, ceiling about 30 KB/s versus 85 KB/s for option A. Handshake: assume 4 KB of server certificates and hello: about 47 ms READ + 36 ms WRITE_CIPHER + about 10 ms for the client's small messages, about 0.1 s of bus time, plus at least 10 to 20 commands of unmeasured overhead, two Wi-Fi round trips and the Pico's crypto time (unmeasured) | One session at a time (`TLS_CONTEXT_COUNT 1`): a browser opening 4 connections must be serialised, so the proxy must queue them. No TLS 1.3 (some sites need it). Host clock must be right for cert dates, or use NO_VERIFY (then it protects only against eavesdropping). Core 0 stall while the Pico does crypto. Roots on the SD card are the trust anchor, not the 5160 |
| C. Same proxy, TLS in software on the 486 (BearSSL or [Crypto Ancienne](https://github.com/classilla/cryanc), both portable C; `carl` has no Win32 build per its README) | Port a TLS library and proxy to Win32 | None extra beyond option A's plain bytes | CPU: Crypto Ancienne reports trouble below about 40 MHz and 22 s for a short TLS 1.2 request on a 25 MHz 68030; the 486 at 83.5 MHz is faster but no figure for it exists; measure before assuming. Competes with the browser for the same CPU |
| D. Winsock LSP / replacement WSOCK32 so every program gets TLS | Large; Winsock 1.1 on Win95 and an LSP SDK | As B | Highest effort; every app needs SNI and certificate policy; not worth it before B works |

What the existing retro proxies do ([WebOne wiki](https://github.com/atauenis/webone/wiki/HTTPS-and-SSL)): accept plain HTTP from the old browser, fetch the HTTPS page, and for HTTPS-through-proxy re-encrypt with its own CA to old SSL/TLS versions (SSL 2.0 to TLS 1.3 clients, Windows 95 IE listed). Crypto Ancienne `carl` ([README](https://github.com/classilla/cryanc)): library plus a proxy for browsers that do not insist on CONNECT, TLS 1.3 client, no ECDSA, certificate checking not enabled in `carl`. [macTLS](https://github.com/mplsllc/macTLS) started as a local proxy on 127.0.0.1:8765 but dropped it (Open Transport cannot bind to a chosen address); it now links BearSSL into the browser, about 50 KB per connection, 61-305 ms for one handshake step on a G4 (contributor figure). Win95's Winsock can bind loopback, so a local proxy is not blocked the same way (not tested).

Trade-off, plainly: for a 5160 that must browse today, option A is the better deal. It uses no extra bus time, supports TLS 1.3 sites through the PC, and the PC does the real certificate work. Option B exists to make the 5160 stand alone and to use the BlueSCSI as a crypto card, which is the point of Andrew's idea; it costs about 2.7 times the bus time per downloaded byte and one connection at a time. B's benefit is independence from a second machine, not speed.

## Next steps (ranked)

1. Rebase 0002/0004/0005/0006/0008 onto `main` (#463 conflict) and carry the 0001 and 0009 one-hunk fixes; verify with `git am` and a build. Cost: 1 to 2 hours; the toolchain is here (`C:s`). Prerequisite for everything else; our patches are written against `5e64e3b`, upstream has moved.
2. Build `Pico_2_DaynaPORT` with our patches plus #464; read the link map for free RAM; check the queue still holds 64 frames. Cost: build time plus 1 boot. Answers the largest unknown (RAM).
3. Option A today: start WebOne or `carl` on the PC and point the 5160 browser at it. Cost: minutes, no firmware; gives a baseline for browsing.
4. On the real 5160 (card trip, batch with others): `DNTEST`-style probe of the TLS device: list devices, INQUIRY, one INIT/STATUS/CLOSE to a LAN HTTPS host with NO_VERIFY. Cost: one card trip; answers whether IOS and `T130X.MPD` pass type 0x09 and short DATA-IN, and gives the first real timings.
5. Measure the core 0 stall during a handshake (timing in `tls_engine`, doorbell log). Cost: small patch plus a run.
6. Build option B as a console proxy `TLSPROXY.EXE` (serialised connections). Cost: days of work. Do only if steps 2 and 4 pass and the owner wants it standalone.
7. Decide what to tell jcs and the BlueSCSI reviewers (the Detritus signed-length note; whether a Win95 client exists). The owner writes and posts any of it; nothing was sent.

## Not found

- Any host client for the TLS device other than Detritus: no DOS, Windows or Linux code found in jcs's repos or by search (earlier note, still true). I did not re-run the repository search.
- Any performance figure for the TLS device (handshake time on the Pico 2, bytes per second): not in the PR, comments, commits, or the Detritus post (https://jcs.org/2026/11/25/detritus mentions the device only as a link).
- Sizes of BearSSL's client and X.509 context structs on ARM (needs a build), and the count of certificates in OpenBSD `cert.pem`.
- The free RAM of our current `.uf2` build; no map file kept.
- Whether the 5160's clock is reliable enough for certificate dates: not checked.
- Whether IOS exposes a type-0x09 device to DAYNAIOS, and whether the T130B miniport accepts the READ_* short transfer plus the 80 us stall between the length and the data: not tested.
- Whether WebOne verifies upstream certificates: its wiki page does not say.
- #464 merge date or maintainer decision: none yet.
- Per-command latency through IOS on the 5160 (STATUS polling cost): not measured.
- Whether Crypto Ancienne, BearSSL or any retro proxy has a Windows 9x build: `carl` README says Windows is unsupported; I found no 9x build of any.
