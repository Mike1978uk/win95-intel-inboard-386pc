# Progress: what is being worked on, and what is done

Generated from the [GitHub issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues) by `tools/progress_page.py`;
each line is the issue's own status block. The detailed plan, in the project's shorthand, is
[`docs/worklist.md`](../docs/worklist.md), and finished plan items are in
[`docs/worklist_done.md`](../docs/worklist_done.md).

## Being worked on

### Graphics and DirectX

| Issue | Where it stands | Updated |
|---|---|---|
| [#49 Mach8 display driver: the project's own Windows 95 driver for the Graphics Ultra](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/49) | The driver runs on the card at 8 and 16 bit colour, with DirectDraw and Direct3D. Published result: 1.045 times the speed of ATI's own driver, pixels identical in all 35 drawing tests. That run predates 16 bit colour and DirectX and has not been repeated. Recent: glyph cache and register slot counting shipped. At 16 bit colour a screen copy in flat colours is an engine copy, and straight lines go as short strokes. The card does even x offsets; odd ones are still sent. Left: DirectDraw surfaces off screen at 16 bit, icons and text in spare rows, device bitmaps, colour brushes, polygon fill. | 2026-12-06 |
| [#58 DirectX on the 5160: DirectDraw, DirectSound, Direct3D](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58) | DirectDraw works at 8 and 16 bit colour; on the card, 8 bit two-page flips and a 320x200 mode on the VGA half work. A blue screen after a DirectDraw mode change is open: seen on the card only, not forced again, captured when it happens. DirectSound: our own driver (SBDS.VXD) passes dxdiag on the card and mixes channels itself. Open: stability tests and the later mixer stages. Direct3D: a driver runs; the twist demo gives 6.7 fps on the card. Next: use the whole card for 3D. DirectInput: a probe is written, not yet run on the card. Test titles: Foxbear is parked. | 2026-12-06 |
| [#60 Video playback (AVI) on the 5160: which path and frame size](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/60) | Not yet playing. A write to the VGA half costs about 1.15 us a byte. DirectDraw players can use the 320x200 mode on the VGA half; GDI players draw through StretchDIBits on the 8514 half. Not known: which Windows 95 player to use, and the decode cost of Cinepak or Video 1 on this CPU. Next: pick the player, then measure decode cost. | 2026-12-06 |
| [#47 FastDoom: find settings that give SB sound and a usable frame rate](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/47) | Not started as a sweep. FastDoom runs with -xt and no sound; with Sound Blaster sound it freezes. The CPU runs at 83.5 MHz. No frame rate with sound is measured. Related: Doom 95 under Windows has its own sound hang about 1 run in 3 (#58). Leads to try: PicoGUS's SB DMA handling, DMC100-Doom's no-music test. Work list: whole-frame pushes on the VGA half, then settings for SB sound. Thank you @andrew-hoffman for the reference with sound at 9-10 fps. | 2026-12-06 |

### Disks, SCSI and floppy

| Issue | Where it stands | Updated |
|---|---|---|
| [#61 Own T130B miniport to replace Trantor's T130.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61) | Our own T130B driver (T130X.MPD) runs on the card and is a preview build. It makes fewer port accesses per byte and moves network data in blocks: an empty network read fell from 5.44 to 4.06 ms; a two-frame read takes about 13 ms, against about 175 ms byte by byte. The BlueSCSI board cannot reselect, so a "doorbell" in the firmware wakes the host when a frame arrives. Next: a firmware change that holds a network read until a frame arrives, ended by an interrupt (emulator first, then the card); then a smaller driver footprint. | 2026-12-06 |
| [#52 What can xtide_mpd learn from WINDISK's PDR and IDE code?](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/52) | Not started; nothing measured on our hardware. Retry with a soft reset, a media-change counter and real error (sense) data are still ideas. The work list holds them with wedged-drive recovery for the XT-CF driver. Answered: reading several sectors per command (READ/WRITE MULTIPLE) saves nothing here, because this CF card reports one sector per block. Next: count status reads per sector in the XT-CF driver. | 2026-12-06 |
| [#51 Does a different filesystem cut bus bytes on Win95 OSR1?](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/51) | Not started; no measurement exists. First: one CHKDSK for cluster and FAT size, then count what share of bytes is metadata (FAT and directory sectors) inside the XT-CF driver. If under about 10%, stop: no filesystem helps. Leads, none run: FAT16 cluster size, CH376 file-level access (the chip does the FAT work, only file data crosses the bus), WINUDF. | 2026-12-06 |
| [#18 Floppy reads return garbage once the 32-bit driver loads (DMA buffer above 1 MB)](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18) | Parked. The 5160 runs the patched floppy driver (HSFLOP_XTDMA.PDR) and floppies read and write correctly; the fix for buffers above the 1 MB DMA reach is shipped. Not reproduced on the card. Open is @andrew-hoffman's emulator report: after a disk change, a trashed disk and a blue screen, with the Monster Floppy controller. The test setup (86Box, Monster Floppy, patched driver, a disk change) is not built; no disk change has been tested on the real 5160. Next: build that setup. Thank you for the report and the corrupt image. | 2026-12-06 |

### Network

| Issue | Where it stands | Updated |
|---|---|---|
| [#50 BlueSCSI v2 (Pico 2 W) as a multi-device SCSI bridge: storage, DaynaPort network, USB](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50) | The BlueSCSI is the 5160's network card (Wi-Fi through our DaynaPORT driver; the 3Com card stays installed as a fallback with no default gateway). It also gives the 5160 an internet clock, an HTTPS web proxy, and file and firmware updates from the PC (TBGET). Printing: Windows 95 prints through the board to an Epson ET-2850 on port BLUESCSI: (the board converts the DeskJet 500C output), and to a printer on a USB dock's parallel port on port DOCK:. USB dock: the 5160's network runs over the dock's wired Ethernet (96 KB/s to the 5160, 62 back), and the 5160 reaches the dock's serial port (115200 baud, both directions) and parallel port. Next: DOS printer and serial ports (DOCKDOS.COM), a Windows COM2, sound through the dock's audio chip, print status back to the print dialog, the Targus PA075 dock. Open: the first Wi-Fi join after boot sometimes reports a bad key (3 of 7 logs, not USB load); a SCSI handshake stall seen three times; Windows restarts hung under the full boot menu and not under LEAN, which has no LS-120 driver (suspected LS-120). Details: features/bluescsi.md, docs/dock_serial_parallel_2026_12_11.md, docs/restart_hangs_2026_12_11.md | 2026-12-13 |

### Whole-machine speed

| Issue | Where it stands | Updated |
|---|---|---|
| [#57 Apply the Mach8 driver's learnings to our other drivers and VxDs](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/57) | The review is written. Main finding: the storage drivers' data paths are bus-bound; the larger cost is background port access, since each one empties the L1 cache. XT-CF driver: two build switches (taskfile values in registers, drive/head select only on change) are written, off by default, not yet run on the card. Expected gain 0.5-1.5% of a one-sector read. Owed on the card: background I/O cost (three runs per state with the idle-cost program) and the BIOS in the L1 cache. Agent-free captures from the card exist but are not interpreted. Order: graphics first, then storage. | 2026-12-06 |
| [#43 IOCHRDY: what a held bus costs, and 86Box models none of it](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/43) | Not started beyond the fit in the issue's first post: per bus cycle 1.978 us (XT-CF ROM), 2.901 us (floppy ROM), 3.805 us (Mach8), with the same fixed term. 86Box models no bus stall, so the emulator cannot show this; only a probe on the card can. Remaining: one probe run on the existing I/O width test, with the access count varied. Not measured: the cost per device at a fixed byte count. The work list's Mach8 bus-setting tests (one probe per field, on the card) are related, and may be the same trip - unclear. | 2026-12-06 |
| [#41 Pace the polling in every driver that spins: T130.MPD, HSFLOP.PDR, ELNK3.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/41) | Done: the XT-CF driver waits on the card's measured latency and hands long writes to the timer (shipped, tested on the card). The floppy driver is not a target: completion comes by interrupt. Open: Trantor's T130.MPD polls at 500 Hz per command (a 2,000 us wait at two sites); a longer interval is still to be tried in the emulator. The 3C509B driver (ELNK3.VXD) has about 27 poll loops, not yet sized. Whether to keep pacing Trantor's T130.MPD now that our own driver (#61) replaces it is the owner's call. Same for the 3C509B driver, since that card is disabled. | 2026-12-06 |

## Done

| Closed | Issue |
|---|---|
| 2026-12-02 | [#48 Optimisation timeline: what each change bought, from first boot to now](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/48) |
| 2026-12-02 | [#54 Change detection by hash: rules learned on the Mach8 16 bpp driver](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/54) |
| 2026-12-02 | [#53 Leads from a survey of linked GitHub repositories](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/53) |
| 2026-12-02 | [#59 TODO for local Claude: tests waiting from the cloud session of 2026-10-23 to 2026-11-04](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/59) |
| 2026-11-25 | [#55 16 bpp: Windows restart hangs, SB Pro loops the shutdown sound](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/55) |
| 2026-11-25 | [#10 Idea: loadable BIOS-extension shim (2M-style) to make 1982-era 5150/5160 ROMs usable with Windows](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10) |
| 2026-10-21 | [#28 Per-component audit: walk every driver and VxD, six questions each](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/28) |
| 2026-10-21 | [#29 Measure DMA: reach, cost per byte, channel inventory, CPU overlap](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/29) |
| 2026-10-21 | [#35 Shadow RAM inventory, and memory-mapped storage in the emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35) |
| 2026-10-21 | [#45 Windows 95 settings and the timer tick: measure before adopting](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/45) |
| 2026-10-21 | [#31 SCSI chain: does it disconnect, and are the caches on?](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/31) |
| 2026-10-20 | [#33 DRAM refresh tuning: a tax every device pays](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/33) |
| 2026-10-04 | [#46 The vendor `SD120PPD.MPD` stalls every Windows boot by ~49 s, drive powered or not](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/46) |
| 2026-10-02 | [#34 Display mode as a bus lever: 1024x768 vs 800x600 vs 640x480](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/34) |
| 2026-09-27 | [#40 CPU upgrade module: the registers we never explored, and its switches](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/40) |
| 2026-09-26 | [#36 fatcp.py/fatls.py claim FAT12 support but are FAT16 only](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/36) |
| 2026-09-26 | [#7 Setup hangs to a black screen right before showing Help files (workaround: reboot)](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/7) |
| 2026-09-26 | [#42 T130B: an IRQ needs the 3C509B moved off 3 first](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42) |
| 2026-09-26 | [#15 Windows 3.0 [Inboard 386] faults after the splash screen in 386 enhanced mode](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/15) |
| 2026-09-26 | [#37 BackPack parallel CD-ROM: a second bridge, and we have the hardware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/37) |
| 2026-09-25 | [#44 86Box: the vendor LS-120 DOS driver does not initialise on the EPAT model](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/44) |
| 2026-09-24 | [#20 86Box has no 3C509B, so emulated networking cannot match the image](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/20) |
| 2026-09-21 | [#26 Owed: reply on VOGONS — disruptor's ST01 question, and red-ray's SIV test](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/26) |
| 2026-09-21 | [#30 XT-IDE: request merging, physical breaks, transfer loop](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/30) |
| 2026-09-21 | [#32 3C509B: packet buffer size, and is it drained in bulk?](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/32) |
| 2026-09-19 | [#22 LS-120 Windows 95 driver kills keyboard input (no probe-disable switches)](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22) |
| 2026-09-18 | [#8 ATI Mach 8 Rom ram test on boot in emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/8) |
| 2026-09-07 | [#25 Floppy drive geometry unverified: neither drive tested since HSFLOP.PDR began loading](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/25) |
| 2026-09-07 | [#24 Stride 1 has never executed; test it on the stock 86Box XT-IDE bed](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24) |
| 2026-09-07 | [#17 All drives run in MS-DOS compatibility mode; Windows names INBRDPC.SYS as the cause](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17) |
| 2026-09-06 | [#19 Trantor T130B: T130.MPD works in emulation, untested on hardware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/19) |
| 2026-09-05 | [#21 Write a 32-bit Win9x port driver for 8-bit XT-IDE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21) |
| 2026-08-27 | [#3 Browse button from have disk in add new hardware causes a fault](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/3) |
| 2026-08-25 | [#16 POST error 1801 on every boot - machine stops at "RESUME = F1 KEY"](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/16) |
| 2026-08-25 | [#11 I'm unable to get the extended memory to get recognized with the Inboard PC 386](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/11) |
| 2026-08-24 | [#9 Revto486.sys TSR halts during boot](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/9) |
| 2026-08-24 | [#12 86Box: Inboard BIOS-shadow alias is at the wrong address for every mem_size except 5120](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/12) |
| 2026-08-24 | [#13 86Box: guest can crash the emulator (0xC0000005) via rammap() NULL deref on a page-table walk](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/13) |
| 2026-08-24 | [#6 PS\2 Mouse appearing in Device Manager](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/6) |
| 2026-08-24 | [#2 Keyboard mapping issue # in place of \](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/2) |
| 2026-08-24 | [#4 ATI Mach 8 stock driver not working](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/4) |
| 2026-08-24 | [#5 Sound Blaster Pro causes vmad BSOD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/5) |
| 2026-08-06 | [#1 Any plans to upstream this to 86Box when it's done?](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/1) |

## Closed without doing

| Closed | Issue |
|---|---|
| 2026-11-25 | [#56 Card hung during dxdiag while a screenshot was taken over the V9x agent](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/56) |
| 2026-10-21 | [#23 XTIDEMP.MPD cannot drive the XT-IDE Hi-Speed register map](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/23) |
| 2026-09-26 | [#14 POST intermittently halts with 101, and only at mem_size 2688/3072](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/14) |
| 2026-09-26 | [#38 Wire lpt_epat.c to upstream's EPP callbacks - the transport the real hardware uses](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/38) |
| 2026-09-20 | [#39 3C509B: scope and prior art (record, not a commitment)](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/39) |
| 2026-09-20 | [#27 LS-120: the vendor DOS driver corrupts large transfers (Windows path unaffected)](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/27) |
