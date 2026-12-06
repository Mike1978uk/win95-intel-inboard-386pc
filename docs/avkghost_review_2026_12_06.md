# Review of avkghost's repositories, 2026-12-06

Read-only. Nothing posted, starred, forked or sent.

## Summary

- avkghost's Windows DaynaPORT repository is source only: no binaries, no build log, no hardware record. Its own docs say so.
- Its Windows 9x tree is an NDIS 4.0 .sys plus a VxD whose ASPI call is a stub, "not ready for hardware validation". Ours is NDIS 3.0, runs on a real 5160, and was written independently.
- No code or structure in ours matches it. Its only shared ancestor with the whole field is Flitton's Linux driver, which we did not use.
- Of 45 public repositories, three bear on this project: the Windows driver, a BlueSCSI v2 fork branch (USB bridge, not usable for us), and `iomega_tools` (reference only). The rest: none.
- GPL-2.0 throughout; we may read it, and copying into ours would need our licence checked first.

## DaynaPORT driver comparison

Sources: [repo](https://github.com/avkghost/daynaport-scsilink-windows-driver) (README, `docs/validation-matrix.md`, `win9x/README.md`, `win9x/scsilink.c`, `win9x/daynasc/daynasc.vxd.c`, `win9x/scsilink.inf`), [post, 2026-08-16](https://iamavk.info/blog/bluescsi-daynaport-linux-windows/). Ours: `drivers/daynaport/`, `features/bluescsi.md`, `bluescsi/firmware/`.

| Aspect | Theirs | Ours |
|---|---|---|
| Trees | win10-11 (KMDF + NDIS 6), win2kxp (NDIS 5.1), winnt4 (NDIS 4), win9x | Windows 95 only |
| Win9x NDIS | NDIS 4.0 miniport `scsilink.sys` (C, ntddk, built with the 9x DDK `build`) | NDIS 3.0 `DAYNANET.VXD` (assembler) |
| Route to the SCSI device | .sys opens `\\.\DAYNASC` through ntkern; companion VxD `daynasc.vxd` sends ASPI SRBs. `DaynascAspiSend()` is a stub; README leaves "ASPI service or the IOS path" open | `DAYNAIOS.VXD` on Windows' IOS layer, no ASPI |
| State | Source-level. README: "no committed driver binaries, catalogs, build logs, or hardware-test records". Win9x matrix row: "Not ready for hardware validation". Only host-side protocol tests run in CI | Working on a real IBM 5160 with a BlueSCSI v2, 2026-12-05 (`docs/daynaport_windows_prior_art_2026_12_06.md`) |
| Latest commit | 2026-11-17 (5 commits, 2026-08-16 to 2026-11-17) | see git log |
| Licence | GPL-2.0, SPDX in each file | MIT, the repository's licence for its own work; the driver files carry no header of their own. GPL-2.0 code could not be copied into ours without relicensing |
| Receive | Polling, worker thread (`PollMs` 80, `Poll0Ms` 20, adaptive) | Doorbell from patched firmware wakes the host; polling is the fallback |
| Transfers | READ(6) up to `RxReqLen` 4096; `RawBridge`/`UsbBridge` 512-byte chunking for his own BlueSCSI fork | Block-mode reads, 128-byte-padded records, deeper queue (firmware patches 0002, 0004, 0008) |
| Multicast, filters, statistics | Yes in NT-era trees: `OID_802_3_MULTICAST_LIST`, add/delete multicast, packet filter, multicast counters (win9x `scsilink.c` carries the same OID set; untested) | Filters mask 2Fh (directed, multicast, all-multicast, broadcast, promiscuous); multicast list OID present. Counter parity not compared |
| Settings | Registry DWORDs: PollMs, Poll0Ms, FastHold, TxBurst, RxReqLen, UsbBridge, RawBridge, Debug | Settings read through NdisReadConfiguration; start-up stage logged to `HKLM\Software\DaynaPORT+` |
| INF | `$CHICAGO$` INF, VxD copied as a static VxD; README: VMM32Files registration "still requires a real Win9x setup test" | `DAYNANET.INF`, installed and tested |
| Tray / Wi-Fi | None | `DNTRAY.EXE`, Wi-Fi tray icon |
| Hosted LUN | None seen | Hosted LUNs behind one SCSI ID (firmware patch 0001) |
| Test tools | `tests/daynaport_core_test.c` (CDB build, RX parse, chunk reassembly) | `DNTEST.EXE` |
| Firmware | Fork `avkghost/BlueSCSI-v2`, branch `avkghost/birdge-with-daynaport`: 12 commits ahead, 56 behind upstream; BlueSCSI as SCSI initiator bridging to a USB MSC device (not the SCSI-target emulation we patch) | Nine patches in `bluescsi/firmware/` against the target-side DaynaPORT |

Debt to Flitton: the README names [jflitton/daynaport-scsilink-linux-driver](https://github.com/jflitton/daynaport-scsilink-linux-driver) (GPL-2.0, last push 2026-06-18) as "the source of truth for the protocol"; each Windows tree "tracks" a Linux kernel generation (win9x and NT4 track `linux-2.0`) and the shared header `daynaport.h` is vendored from it. Copyright header credits Flitton for the originals and Kazialetski for the ports. The Windows 9x tree is therefore a port of a Linux 2.0 driver's structure (worker thread, single command slot, ENABLE then ~0.5 s wait, MAC from RETRIEVE STATS 0x09).

Ours was written without knowledge of his repository, which this project first found on 2026-12-06 ([search](daynaport_windows_prior_art_2026_12_06.md)). Derivation check: compared names and structure. His `scsilink.c` is C with ntddk, `SCSLINK_*` macros, a worker thread and a `daynasc.h` command block. Ours is MASM, `nd_*` labels, VMM global events, IOS. No shared names, layout or comments. The protocol facts match because both describe the same device. Ours is independent as far as I can see; I found nothing suggesting otherwise either way. Not checked: whether either of us read the other's repository before writing.

Technical doubt, for the owner's judgement, not a test result: his 9x design calls `CreateFileW`, `DeviceIoControl`, `CreateThread` from a ring-0 NT-style .sys through ntkern. His README lists that as unverified. We did not try it.

Not contained in the sources: any Win9x build output; any bench figures for Windows (the post's 2.7 and 5.35 Mbit/s are a Jaz drive behind a BlueSCSI bridge, not a Windows network driver); an actual validation of the Win10/11 or XP trees.

## Other repositories

Source: `gh api users/avkghost/repos --paginate` (45 public). Forks marked F.

| Repository | What it is | Last push | Value |
|---|---|---|---|
| [daynaport-scsilink-windows-driver](https://github.com/avkghost/daynaport-scsilink-windows-driver) | Windows drivers, above | 2026-11-17 | Reading only |
| [daynaport-scsilink-linux-driver](https://github.com/avkghost/daynaport-scsilink-linux-driver) F | Fork of Flitton's Linux driver; branches `main`, `kernel-2.4`, `multi-kernel` | 2026-08-27 | Protocol reference, GPL-2.0 |
| [BlueSCSI-v2](https://github.com/avkghost/BlueSCSI-v2) F | BlueSCSI fork; one branch of his work (USB bridge, initiator speed-ups); other branches are upstream's | 2026-08-27 | Low: initiator side, not the target we patch |
| [iomega_tools](https://github.com/avkghost/iomega_tools) | SCSI passthrough for Jaz/Zip, QIC-122 extractor, `scsi_probe` | 2026-08-19 | Reference: we have an internal Zip on the 5160. GPL-2.0 |
| [win-aic7xxx](https://github.com/avkghost/win-aic7xxx) | Adaptec AIC7xxx driver, Windows 7-11 x64 | 2026-08-23 | none (not 9x, not our hardware) |
| [FDTester](https://github.com/avkghost/FDTester) | Arduino floppy-drive mechanical tester | 2026-08-09 | Marginal: could check a drive without a PC; no data decoding |
| [Windows-driver-samples](https://github.com/avkghost/Windows-driver-samples) F | Microsoft samples | 2026-08-12 | none (modern WDK) |
| [linux](https://github.com/avkghost/linux) F, [poky](https://github.com/avkghost/poky) F, [ingress-nginx](https://github.com/avkghost/ingress-nginx) F | Kernel, Yocto, Kubernetes ingress | 2026-11-22; 2025-02-11; 2026-11-23 | none |
| [bgpd-simple](https://github.com/avkghost/bgpd-simple) | BGP/OSPF/MPLS daemon in C | 2026-08-09 | none |
| [agent-loop](https://github.com/avkghost/agent-loop), [kafka-chat-architecture](https://github.com/avkghost/kafka-chat-architecture), [stats](https://github.com/avkghost/stats), [llm.asm](https://github.com/avkghost/llm.asm) F, [Kilomind](https://github.com/avkghost/Kilomind) F | LLM agent, Kafka chat, log analyser, x86-64 LLM in assembly, fork | 2026-12-04; 2026-11-03; 2026-12-03; 2026-12-04; 2026-11-30 | none (llm.asm is x86-64, not 386 real mode) |
| [litex](https://github.com/avkghost/litex) F, [litex-boards](https://github.com/avkghost/litex-boards) F, [linux-on-litex-vexriscv](https://github.com/avkghost/linux-on-litex-vexriscv) F | FPGA SoC builder and boards | 2025-02-11; 2026-08-09; 2024-09-07 | none |
| [ahb_lite_eic](https://github.com/avkghost/ahb_lite_eic) F, [ahb_lite_sdram](https://github.com/avkghost/ahb_lite_sdram) F, [ahb_lite_uart16550](https://github.com/avkghost/ahb_lite_uart16550) F, [mipsfpga-plus](https://github.com/avkghost/mipsfpga-plus) F, [schoolMIPS](https://github.com/avkghost/schoolMIPS) F, [micro-besm](https://github.com/avkghost/micro-besm) F, [Amber-Marsohod2](https://github.com/avkghost/Amber-Marsohod2) F, [polychip](https://github.com/avkghost/polychip) F | FPGA and CPU cores, netlist tool | 2017-2023 | none (FPGA/MIPS/ARM, not x86) |
| [TMS9129VDPTest](https://github.com/avkghost/TMS9129VDPTest) F | Arduino test of a TMS9129 video chip | 2020-09-18 | none |
| [WeatherStaion](https://github.com/avkghost/WeatherStaion), [MG811_sensor_library](https://github.com/avkghost/MG811_sensor_library) | Arduino weather station, CO2 sensor | 2015-11-27; 2025-08-25 | none |
| [DocumentSASS](https://github.com/avkghost/DocumentSASS) F, [glslEditor](https://github.com/avkghost/glslEditor) F, [MetalToy](https://github.com/avkghost/MetalToy) F, [gpudetect](https://github.com/avkghost/gpudetect), [Open3D_TrueDepth_registration](https://github.com/avkghost/Open3D_TrueDepth_registration) F, [RESLAM](https://github.com/avkghost/RESLAM) F, [libcaer](https://github.com/avkghost/libcaer) F | GPU/graphics/vision | 2018-2025 | none |
| [IOS-DFU-Library](https://github.com/avkghost/IOS-DFU-Library) F, [xiaomi-miband-android](https://github.com/avkghost/xiaomi-miband-android) F, [xiaomi-miband-cocoa](https://github.com/avkghost/xiaomi-miband-cocoa) F, [miband-notifier](https://github.com/avkghost/miband-notifier) F | BLE and wearable code | 2014-2024 | none |
| [pnstest-asp.net](https://github.com/avkghost/pnstest-asp.net), [postgres-operator-examples](https://github.com/avkghost/postgres-operator-examples) F, [rms-support-letter.github.io](https://github.com/avkghost/rms-support-letter.github.io) F, [avkghost](https://github.com/avkghost/avkghost) (profile) | Misc | 2022-2026 | none |

[iamavk.info/projects](https://iamavk.info/projects/) lists ten projects, every one on GitHub (above). It adds nothing off GitHub. The page does not mention Windows 9x. Blog posts exist for Kafka chat, agent loop, bgpd-simple, FDTester (Roland MT120), iomega tools and the DaynaPORT post; only the last was read here.

Not looked at: contents of `iomega_tools` source beyond the README; the Win10/11 and XP trees' code.

## What we could use

- `docs/validation-matrix.md` "Evidence policy" wording (what to record per hardware test): a template for our own test records. Idea only, GPL text not to be copied.
- `win2kxp/scsilink.c` and `win10-11/`: nothing for Windows 95. Possibly useful if the project ever targets NT-family; not a goal.
- `win10-11/shared/daynaport.h` (C89, GPL-2.0): a second written statement of the protocol (CDB layout, RX record format, chunk rules) to check our assembler against. Cross-check only. Our device-side facts come from the real BlueSCSI.
- His fork's `network.c` and `AmigaWIFI.c` changes ("batch frames in blind/multi-packet mode", 2026-08-27): another view of multi-frame reads in BlueSCSI. Compare against our patches 0002, 0004 and 0008 for ideas or conflicts; not read in detail.
- `iomega_tools` `scsi_probe` (MMC speed output, ATA identify): a possible host-side check of our 5160's Zip, run from a modern PC. Marginal.
- Nothing in the other repositories.

## Possible contact

Contact made 2026-12-06: [issue #1 on his repository](https://github.com/avkghost/daynaport-scsilink-windows-driver/issues/1) (owner's choice; the repository has no Discussions). The options below are kept as written.

Options for the owner, who makes all contact himself. His only stated address is support@iamavk.info (from the post); he has no issues or discussion thread with us.

1. Tell him a Windows 95 DaynaPORT driver exists and ran on a real PC/XT, with the link to DaynaPORT+ for Windows. His README states the 9x tree is the least validated; a working driver saves him the work or can be linked from his README.
2. Offer the findings that apply to his 9x tree, if he continues it:
   - The NDIS DDK builds with `-Zdp` (/Zp byte packing): structures need no pad after version bytes, so the name pointer in NDIS_MAC_CHARACTERISTICS sits at +32h (`docs/t130b_miniport_plan.md`, `drivers/daynaport/DAYNANET.ASM`). Matters for any 9x NDIS structure written in C with default packing.
   - The IOS route to a SCSI device instead of ASPI, which his README leaves open.
   - The doorbell and block-mode firmware patches, in `bluescsi/firmware/`, as an alternative to polling and 512-byte chunking.
3. Ask whether a shared protocol note (CDB layout, RX record format) would help either side. Flitton's repository is the existing reference.
4. Say nothing: the repositories are independent (his GPL-2.0, ours MIT), and nothing needs agreeing.

If contact is made: thank him for his continued work and for publishing it, and credit Flitton by URL. If he answers, add a row to `docs/contributor_input_ledger.md`.
