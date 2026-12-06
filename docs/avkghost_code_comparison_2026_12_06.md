# Code comparison with avkghost's DaynaPORT work, 2026-12-06

Read-only. Nothing posted, starred, forked, committed. Follows [avkghost_review_2026_12_06.md](avkghost_review_2026_12_06.md).

Read: his repository at `a52a33d` (2026-11-17), cloned to a scratch directory; [`win10-11/shared/daynaport.h`](https://github.com/avkghost/daynaport-scsilink-windows-driver/blob/a52a33d/win10-11/shared/daynaport.h) (311 lines, GPL-2.0, Flitton and Kazialetski), `win10-11/daynaportfn/daynaportfn.c`, `win10-11/daynaportnd/daynaportnd.c`, `win9x/` (`scsilink.c`, `scsilink.inf`, `daynasc/daynasc.vxd.c`, `README.md`), `docs/validation-matrix.md`. His firmware: [avkghost/BlueSCSI-v2 5addbfc67](https://github.com/avkghost/BlueSCSI-v2/commit/5addbfc67) and the tree at that commit. Reference firmware: [BlueSCSI-v2 main 14cf34983 (2026-12-04) `network.c`](https://github.com/BlueSCSI/BlueSCSI-v2/blob/14cf34983/lib/SCSI2SD/src/firmware/network.c) and `docs/daynaport_command_spec.md`. Ours: `drivers/daynaport/`, `bluescsi/firmware/`.

## Summary

- The protocol cores agree on everything the stock firmware does. His differences are small and mostly lean his way on input checking (record bounds, counting bad records), ours on recovery and throughput.
- Ours is better where it matters on a 5160: re-enable after a target restart, one WRITE for all queued frames, 4-32 ms polling or a doorbell instead of 80 ms, 5 s command timeout. His win9x tree cannot run (ASPI stub), so nothing of his is a working reference there.
- His firmware commit (`5addbfc67`) lifts the 2-frame cap and the Mac delays in blind mode. Our patch 0002 does the same for block mode, on the same lines. They conflict as text, not as behaviour; ours supersedes it. Nothing to take.
- Two things worth reimplementing, both small: a hard upper bound on RX record length (his `daynaport.h:165-168`), and a count of garbled records. One idea to test, not adopt: ENABLE multicast (0x0D) on the Wi-Fi chip, which neither driver sends.
- INF: nothing makes our install simpler. His INF is not a working 9x INF (no `Class=Net`, no hardware ID, NT-only `AddService`). Its one idea, discover the device later and retry, is a rewrite, not a tweak.

## Protocol

Firmware ground truth: spec = `docs/daynaport_command_spec.md`; MAIN = [`network.c` 14cf34983](https://github.com/BlueSCSI/BlueSCSI-v2/blob/14cf34983/lib/SCSI2SD/src/firmware/network.c) line numbers as fetched. His driver paths: H = `win10-11/shared/daynaport.h`, FN = `win10-11/daynaportfn/daynaportfn.c`, ND = `win10-11/daynaportnd/daynaportnd.c`, 9x = `win9x/scsilink.c`. Ours: `drivers/daynaport/DAYNANET.ASM` (DN) and `DAYNAIOS.ASM`.

| Item | Theirs | Ours | Which is right / source |
|---|---|---|---|
| CDB layout | `daynaport_cdb6`: op, 0, 0, len hi, len lo, flag (H:83-92) | Same: `08 00 00 LL LL XX` (DN:1013-1014) | Equivalent. Length is CDB[3..4], CDB[1..2] unread (spec, "All commands are 6-byte CDBs"); we use CDB[2] only for the doorbell ID, our patch 0005 |
| READ flag | `0xC0` (H:35); length 4096 (FN:38) | `0xC0`, `\|=0x20` block, `\|=0x10` doorbell; 4096 (DN:1013-1023) | Equivalent on stock firmware. MAIN ignores CDB[5] on READ; the BASE tests bit 6 only (spec, READ table). Ours adds our own bits |
| RX record header | 2-byte big-endian length (incl. FCS), flag at byte 5 only read in chunk mode (H:158, 267) | Same length; flag byte 5 bit 4 = "another record follows" (DN:1196, 1211-1215) | Ours matches firmware semantic: flag `0x10` = more in this transfer, `0x00` last (MAIN network.c:`done ? 0 : 0x10`; spec, Record). His walk ignores it and stops on a zero length (H:122-131, 162). Equivalent for stock; his zero-tail rule needs the buffer pre-zeroed (FN:288) |
| Length checks | Rejects `<60`, `61-63`, `>1518`; counts an error and stops (H:165-183) | Stops if `<18` or the record overruns the data (DN:1180-1190); no upper bound, no error count | Firmware always sends 64 to 1518 (pads to 60, adds 4 CRC: MAIN network.c:477-487). His check is stricter; a record of 1519+ that still fits the 4096 buffer is passed up by ours. Rare, but his is safer. See ranking |
| FCS | Strips 4 bytes, except a record of exactly 60 which is delivered whole (H:188-191) | Always strips 4 (DN:1199) | Equal against BlueSCSI: no 60-byte record exists (spec, Record). His 60-byte case accommodates something else; source not found in his repo, not in BlueSCSI |
| Multi-frame | `daynaport_rx_parse` walks to the zero tail (H:145-201) | Walk by flag `0x10`, 128-byte step in block mode (DN:1175-1215) | Equivalent. Ours also parses the padded block mode, which his parser cannot |
| Chunk reassembly (flag `0x20`, 512-byte reads) | `daynaport_rx_chunk`, TX chunks of 506/512 with CDB[5]=`0x20` (H:72-74, 235-289; FN:408-430) | None | Not a protocol of stock or our firmware: for his USB/raw bridge only (H:56-71). Not applicable. See Firmware for the clash |
| MAC read | Opcode 09, 18 bytes, first 6 (FN:233-244) | Same (DN:431-441) | Equivalent. Counters in bytes 6-17 are always zero (spec, 0x09; MAIN network.c:320-329) |
| Enable | `0E 00 00 00 00 80`; once at probe, retry once after 500 ms (FN:218-230, 537-547) | Same bytes, once at start (DN:443) and again after a failed READ (DN:1003-1008, 1116-1120) | Ours is better. ENABLE also empties the queue and a restarted target comes up disabled and drops every frame (MAIN network.c:408-421, `scsiNetworkEnabled`). His driver never re-sends it after probe (no other caller of `IOCTL_DAYNAFN_ENABLE`; grep) |
| ENABLE then wait | `DaynaFnWaitMs(500)` after ENABLE, then STATS (FN:228-229, 535-554) | STATS first, ENABLE, no wait (DN:431-443) | Equivalent on BlueSCSI: no delay in `case 0x0e`. His wait is Linux/real-hardware lore (spec, Order the Linux driver uses). Harmless |
| Disable | Opcode 0E, flag 0 via IOCTL only; not sent at halt | Not sent | Equivalent |
| Multicast (0x0D) | Never sent. Software filter on the host (ND:312-350); list of 16 | Never sent. Software list, 16 (DN:1297-1315, 1506) | Equal. Firmware does forward 0x0D to the Wi-Fi chip (MAIN network.c:391-406; `cyw43_wifi_update_multicast_filter`, `BlueSCSI_platform_network.cpp:166-171`). Whether the chip drops unlisted multicast was not tested. See ranking |
| Set mode / set MAC (0C, 40, 80) | Not sent | Not sent | Equivalent; ignored by the firmware (spec) |
| TX | One frame per WRITE, CDB[5]=0, padded to 60, clamped 1514 (FN:395-408) | Up to five frames per WRITE with 4-byte headers, CDB[5]=`0x80` (`0xA0` with 128-byte pad on our firmware) (DN:918-960) | Both valid. CDB[5]=0 is "single raw frame"; non-zero is the header loop (MAIN network.c:339-380; spec, WRITE). Ours fewer SCSI commands |
| Retries | None on READ/WRITE; the Win9x tree rescans the bus every 5 s while not found (9x:91, 686) | A failed READ re-enables and retries after a pause (DN:1116-1120) | Ours better on a target restart. His rescan is a different thing: discovery, not recovery |
| Errors | Counts per poll: bad record, failed READ, dropped (FN:278-345; ND:309-ND:345) | `nd_rcv_err` incremented on a failed READ only (DN:1120); a garbled record just stops the walk | His reporting is better; behaviour the same |
| Sense | Pass-through reports transport status only (FN:100-140) | Reads SRB status 1 or 12h, sense area allocated (DN:1090-1099, DAYNAIOS) | Equivalent. The network handler sets no ASC anyway (spec, Dispatch and status) |
| Statistics | OID refresh from 09 counters (ND:779-792) | Host-side counters (DN:229-231, 1579-1583) | Ours is right for BlueSCSI: the device counters are always zero, so his refresh returns zero. Real SCSI/Link may count |
| Timeouts | 10 s per command (FN:40) | 5 s per request (DN:547, 881) | Neither is in the firmware spec. Equivalent |
| Empty queue | Reply is 6 zero bytes; parser sees length 0 and stops (H:162) | Same, or 128 zero bytes in block mode, armed bit in byte 2 for the doorbell (patches 0004, 0005) | Stock firmware sends the 6 bytes (MAIN network.c:231-246). Equivalent |
| Poll rate | Idle 80 ms, fast 20 ms, 16 fast polls after a unicast frame; back-to-back after any data (ND:47-50, 420-439; H:301-309) | 4 ms doubling to 32 ms when idle; immediate after traffic or a send; doorbell parks the READ behind T130X (DN:43-44, 1140-1160) | Ours lower latency. His 80 ms idle adds up to 80 ms to the first reply |
| Fast-poll trigger | Unicast frames only, so broadcast chatter does not hold it fast (H:136-141, 301-309) | Any frame resets to immediate (DN:1135-1140) | Not a defect: ours drops back to 4 ms on the next empty READ. His hold of 16 polls keeps latency low through a TCP burst. Possible small gain |
| Concurrency | One worker thread, single command slot (FN, ND:405-440) | A READ and a send may be in flight together (DN header comment, `nd_go`) | Firmware has no per-command slot, and the BlueSCSI is a target with no disconnect; we measured this working on the 5160 (`dist/daynaport/README.md`, Measured) |
| MAC override, filters | Software filter, `PROMISCUOUS`, `ALL_LOCAL` (ND:320-355) | Filter mask `2Fh` (DN:56, 1235-1260) | Equivalent |
| Device search | INQUIRY scan, type 0x03, vendor "Dayna", product "SCSI/Link" (9x `daynasc.vxd.c:155-170`) | INQUIRY, vendor "Dayna"; optional `ScsiTarget`, `ScsiLun` (DN header; DAYNANET.INF) | Equivalent. Ours has the manual override |

Not found, looked for: 0x0D, 0x0C or 0x40 sent by either driver (none); a TEST UNIT READY in either; any use of the `1C` Wi-Fi commands in his drivers; a disable at unload in either; real-device captures anywhere in his repo (none).

## Firmware

His change, [`5addbfc67`](https://github.com/avkghost/BlueSCSI-v2/commit/5addbfc67) (2026-08-27), touches `lib/SCSI2SD/src/firmware/network.c` only (+16 -4); `AmigaWIFI.c` is not in that commit (`gh api` file list). In blind mode (CDB[5] bit 6) it skips the 2-frame guard `total >= (DAYNAPORT_SCSI_PACKET_MAX + 6) * 2` and both `sleep_us` delays. Polled mode unchanged.

| Aspect | His `5addbfc67` | Ours 0002, 0004 | Relation |
|---|---|---|---|
| Trigger | CDB[5] bit 6 (`multiPacket`) | CDB[5] bit 5 (`blocked`, implies `multiPacket`) | Different bit; both leave bit 6 behaviour of stock |
| 2-frame guard | `!multiPacket` | `!blocked` | Same line, different variable: textual conflict |
| Mac delays | Skipped when `multiPacket` | Skipped when `blocked` | Same |
| Size cap | `total + DAYNAPORT_SCSI_PACKET_MAX + 6 > size` (already in the BASE) | `total + slot > size`, slot padded to 1536 | Same idea; ours pads |
| Padding, queue, doorbell | None | 128-byte records, queue 64, full ring drops the new frame, doorbell, padded WRITE | Ours only |
| Ring full | Stock: write index wraps onto read index, queue reads empty (his tree, `network.c`, same as BASE) | Fixed (0002) | Ours only |

- **Conflict.** Both patches edit the same condition in the same function. They cannot be applied together without a hand merge. Ours covers his case: set bit 5 and the guard and delays go. His covers a driver that sends only `0xC0`, which ours never does on our firmware (it sends `0xE0`).
- **Would his change break our driver?** No. Our driver sends `0xC0`, `0xE0` or `0xF0` and, on his firmware, bit 5 would be ignored: the batch then arrives unpadded, not on 128-byte boundaries, and our block-mode walk (DN:1211-1215, rounds up to 127) would misread every record after the first. DAYNANET picks block mode only when a 128-byte empty reply shows it (DN:455-468 region, `nd_block`), so on his firmware the probe fails and it falls back to plain `0xC0`. That fallback path was run on the card only before T130X block mode (`dist/daynaport/README.md`, What was not tested).
- **Would ours break his driver?** No for the default path: his READ is `0xC0` with length 4096, no bit 5; it gets stock batches on our firmware (3060-byte cap, delays kept, since `blocked` is clear). Not run. His bridge modes (`UsbBridge`, `RawBridge`) send WRITE CDB[5]=`0x20` and expect chunk reassembly; on our firmware `0x20` means "padded WRITE", and the firmware would read a header loop. Those modes only target his initiator bridge, not our firmware.
- **Base.** His fork predates the upstream revert: [BlueSCSI-v2 main 14cf34983](https://github.com/BlueSCSI/BlueSCSI-v2/blob/14cf34983/lib/SCSI2SD/src/firmware/network.c) no longer has `multiPacket`; it always batches up to about two frames with the delays. His patch has nothing to apply to on main. Our patches were checked against `5e64e3b` (the spec header), not main; we have not re-based onto 14cf34983.
- **Could ours gain?** Only if we wanted plain-`0xC0` hosts on our firmware to skip the delays. No such host exists here. No.
- **Could his gain?** A Linux or his Windows driver on a native-SCSI BlueSCSI could use the padded and doorbell paths only with a driver change. He has not asked for them.
- **His other firmware edits (diff of his `network.c` against main).** `0C` with CDB[4]=4 turns the interface on (`scsiNetworkBroadcastEnabled`); trace helpers; his Wi-Fi comment and debug line say the sub-command is in CDB[2], main says CDB[1] (main line 437). Whether his switch really reads CDB[2] was not traced; if it does, `DNTRAY.EXE` would not work on his fork. Not run.

Not found: an Amiga change in this commit; any padded, doorbell or block-mode code in his firmware; any queue fix.

## Install

| Aspect | His `win9x/scsilink.inf`, README | Ours `DAYNANET.INF`, `dist/daynaport/README.md` |
|---|---|---|
| Class | No `Class=Net` in `[Version]` | `Class=Net` |
| Hardware ID | `%DeviceDesc% = scsilink.ndi`, none | `SCSI\DAYNA___SCSI/LINK_______2` |
| NDIS | `Ndi\Service`, `AddService` (NT directive), `ServiceBinary = scsilink.sys`; upper `ndis3`, lower `ethernet` | `DevLoader=*ndis`, `DeviceVxDs=daynanet.vxd`; NDIS 3.0A |
| Companion | `daynasc.vxd` under `VMM32Files` by registry string; README: "requires a real Win9x setup test" | `DAYNAIOS.VXD` into `IOSUBSYS` via `CopyFiles` |
| Parameters | None in the INF; registry DWORDs under `Services\scsilink\Parameters` | `ScsiTarget` and `ScsiLun` enums on the Advanced tab |
| Tested | No. Matrix: "Not ready for hardware validation" (`docs/validation-matrix.md`) | Yes, 5160, `ConfigFlags=20` route |
| Add New Hardware | Not offered: no hardware ID to match | Not tried (README: "Add New Hardware or Update Driver were not tried") |

- Our INF already matches the SCSI devnode's hardware ID, which is what Add New Hardware needs. Why we use `ConfigFlags=20`: the owner's card flow, recorded in `docs/captures/2026-12-05_daynanet_card/README.md`. Nothing in his INF improves it.
- His design lets the Network panel add the adapter because discovery happens after install, with a 5 s rescan loop (9x:91, 686). Ours says the opposite in DAYNANET.INF: a root devnode starts before the bus scan and cannot find the DaynaPORT. His loop is a possible answer to that, but it needs the NDIS adapter to register before the device is found, and DAYNAIOS can only reach a device once IOS has it. Large change, untested, no gain over the working route.
- His README install is Network, Add, Adapter, Have Disk. Not run by anyone, per his matrix.

Not found: a Windows 9x INF with a working `Ndi\params`, a catalogue, or any install record.

## Other

- **Settings.** His: `PollMs`, `Poll0Ms`, `FastHold`, `TxBurst`, `RxReqLen` (2048-16384 clamp, FN:39), `UsbBridge`, `RawBridge`, `Debug` (README, FN:720). Ours: `ScsiTarget`, `ScsiLun` only; poll limits, `RX_SIZE`, `TX_SIZE` are build constants (DN:43-47). His clamps each value to a range and logs the clamp (9x:1316-1322).
- **Diagnostics.** His: `Debug` DWORD bitmask (per-command CDB trace, per-256-read stats, first-error breadcrumbs, FN:43-45, 347-370). Ours: `DNTEST net` stage log in `HKLM\Software\DaynaPORT+`, `DNTEST bell`, `DNTEST t130x` counters (`dist/daynaport/README.md`, Check it works), `DeviceIoControl 1` (DN:1527). Ours tells you why start-up stopped; his tells you what a running poll did. Different jobs.
- **Evidence policy.** His `docs/validation-matrix.md` lists what to record per test (OS, kit version, signing mode, hardware ID, firmware branch, traffic). Our records already hold most of this (`docs/captures/`); the matrix is a checklist.
- **Test code.** `tests/daynaport_core_test.c` runs his protocol core on a host in CI (CDB build, RX parse, chunk reassembly). We have no host-side test of our record parser; `dntest.c` runs on the 5160 only.
- **Licence.** `daynaport.h` and the drivers: GPL-2.0, copyright Flitton and Kazialetski (header). Ours: MIT. Copying code needs a licence decision; reading it and reimplementing an idea does not.

## Worth adopting

Ranked. Reimplement, never copy.

| # | What | Cost | Risk | Gain |
|---|---|---|---|---|
| 1 | Reject a record over 1518 bytes in `nd_receive`, and count a garbled record in `GEN_RCV_ERROR` (his H:165-183) | A few instructions at DN:1180-1190 plus one counter; one card rebuild and boot (the rebuild is bed work, not a card trip) | Low. A wrong bound drops frames; firmware sends 64 to 1518 only | A corrupt record no longer goes up to the stack as a giant frame; garbles become visible in the counters |
| 2 | Test whether multicast needs 0x0D: from DNTEST, send `0D 00 00 00 06 00` with a group address and see if a multicast frame (mDNS, 224.0.0.251) reaches the card | One DNTEST command; no driver change to test | None for the test. If frames do not arrive without it, the driver change is a WRITE in the multicast-list OID path (DN:1506) | Multicast and IPv6 neighbour traffic on Wi-Fi. Win95 IPv4 uses unicast and broadcast; no known need. Park unless a symptom appears |
| 3 | Keep the fast-poll hold for 16 empty polls after a unicast frame (H:301-309), where ours falls back to 4 ms at once | An extra counter in `nd_rcomplete` | Low, but costs CPU on a 5160 that is already slow (a bed over-prices this, `docs/worklist.md` rule on bed benches) | Maybe lower latency through a TCP burst. Unmeasured; ours is 4 ms idle already. Not worth it without a measurement |
| 4 | Clamp configurable values and log the clamp (9x:1316-1322) | Only if we expose poll settings | None | Nothing today; ours has none to clamp |
| 5 | A host-side test of the record parser, fed with captured READ replies | An hour of C; assembler parser needs a C twin | None | Catches parser regressions without a card trip. Low value: parser has run on the card since 2026-12-05 |

## Nothing to adopt

- His INF and install flow: not working 9x (no `Class=Net`, `AddService`, no ID).
- His 9x architecture (NDIS 4 `.sys` plus ASPI VxD, ring-0 `CreateFileW` and threads): unbuilt, ASPI call is a stub (`daynasc.vxd.c:81`). Ours runs on the IOS layer.
- His chunking and bridge modes (`UsbBridge`, `RawBridge`, `0x20` chunk flags): for his own initiator bridge, not for a target.
- His 500 ms wait after ENABLE: BlueSCSI has no delay (spec); harmless, unneeded.
- His 80 ms/20 ms polling: slower than ours.
- His single-command-slot arbitration: ours overlaps a READ and a send and ran clean on the card.
- His one-frame-per-WRITE TX: ours batches.
- His OID-based statistics refresh from 09 counters: they are always zero on BlueSCSI.
- His firmware batching change `5addbfc67`: ours covers it in block mode; the base it patches is gone from main.
- `win2kxp/`, `winnt4/`, `win10-11/`: not for Windows 95.
- Software multicast filtering on the host: both have it.

## Not checked

- Any binary or run of his code: none exists.
- Whether the Wi-Fi chip drops multicast frames that were never added with 0x0D.
- Which of CDB[1] or CDB[2] his fork's Wi-Fi sub-command really reads when it is built (read from source only).
- His other 56-behind branches, the Linux driver (`daynaport-scsilink-linux-driver`) and its `reference/daynaport.md` beyond what `docs/daynaport_command_spec.md` already cites.
- Our patches 0001, 0003, 0006, 0007, 0009 against his fork.
- Our `DAYNANET.ASM` line numbers are from the checked-out file at `963677db`; they shift with any edit.
