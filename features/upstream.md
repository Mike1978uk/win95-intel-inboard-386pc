# Upstream: what this project gave back

Work done for this machine that is useful to everyone goes back to the project it came from. So far
that is four projects: the 86Box emulator, the V9x Remote Agent, the Watt-32 TCP/IP stack, and next,
the BlueSCSI firmware. Each row links the upstream repository and the submission; state checked on
GitHub on 2027-01-02.

Last checked against the work: 2027-01-02

| Project | Repository | What we contributed | State |
|---|---|---|---|
| **86Box**, the PC emulator | [86Box/86Box](https://github.com/86Box/86Box) | The Intel Inboard 386/PC itself, the 3Com 3C509B network card, a parallel-port LS-120 SuperDisk and CD-ROM, five SCSI cards, a SCSI network adapter, and fixes to the XT, the Inboard, the ATI Mach8 and the T130B, measured against the real cards | 35 pull requests merged, plus 5 for ROMs ([below](#86box)) |
| **V9x Remote Agent**, remote control for Windows 9x and DOS | [michaeldale/V9x-Remote-Agent](https://github.com/michaeldale/V9x-Remote-Agent) | The DOS agent (run programs and copy files on a DOS PC over the network), and a tray option that stops needless redraws | 2 pull requests, shipped in 0.19.0 and 0.20.0; a third agreed and being prepared ([below](#v9x-remote-agent)) |
| **Watt-32**, a TCP/IP stack for DOS | [gvanem/Watt-32](https://github.com/gvanem/Watt-32) | A bug report with the cause: a buffer 46 bytes short broke DOS's memory chain | Fixed upstream ([below](#watt-32)) |
| **BlueSCSI v2**, SCSI device emulator firmware | [BlueSCSI/BlueSCSI-v2](https://github.com/BlueSCSI/BlueSCSI-v2) | Firmware patches (list on the [BlueSCSI page](bluescsi.md#firmware-patches-bluescsifirmware)): several devices behind one SCSI ID, faster network transfers, a doorbell so the PC need not poll, remote reboot, USB host | Not yet offered; the several-devices patch goes first ([below](#bluescsi-v2)) |

Every submission is recorded here the session it is made, with its link and state.

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [86Box-Inboard-emulator-win64.zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) | 86Box, with our changes | This project's 86Box build | Unzip and run `86Box.exe`; or use current [86Box](https://github.com/86Box/86Box/releases) |
| [V9XAGNT.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/V9XAGNT.EXE) · [all files](../dist/dos-agent/README.md) | Michael Dale's V9x Remote Agent; its DOS version is our contribution | The V9x Remote Agent for DOS | See [Tools and skills](tools-and-skills.md#download-and-install) |

## 86Box

The Intel Inboard 386/PC is part of [86Box](https://github.com/86Box/86Box), the open-source PC emulator. This project ported the hardware model, fixed what real-machine measurement showed wrong, and added a parallel-port drive, a network card and the ATI Mach8 video card.

**Status:** Shipped and merged; five SCSI cards, a SCSI network adapter and a network fix merged 2026-12-28 to 30, and T130B and Mach8 changes on 2027-01-01. The emulator build in the releases is a fork that predates some upstream changes; test on current upstream 86Box where you can (see Try it).

### Why it mattered

Without a model of the card, none of the Windows 95 work could be tried safely, and every try on the real machine is slow. The emulator also had to be right: several bugs (a missing 4-bit DMA page latch, wrong shadow-RAM windows) hid the very failures being hunted.

### The model and the pull requests

The model is in this project's fork at [`86box_full/src/device/inboard386.c`](../86box_full/src/device/inboard386.c) (and [`inboard386.h`](../86box_full/src/include/86box/inboard386.h)). It is a port of SuperFury's [UniPCemu](https://superfury.itch.io/unipcemu) `hardware/inboard.c`. The submitted copy is in [`upstream-submission/`](../upstream-submission/README.md).

| PR | What it fixed or added | Merged |
|---|---|---|
| [#7626](https://github.com/86Box/86Box/pull/7626) | The Inboard 386/PC itself | 2026-08-06 |
| [#7749](https://github.com/86Box/86Box/pull/7749) | The machine defaulted silently to the 1982 ROM and failed POST code 101; 386DX ran no POST fix-ups; memory timing was throttled twice | 2026-08-23 |
| [#7760](https://github.com/86Box/86Box/pull/7760) | A guest could crash 86Box by walking page tables through unbacked memory | 2026-08-25 |
| [#7761](https://github.com/86Box/86Box/pull/7761) | The reserved RAM block is 128 KB at a fixed address, not 64 KB derived from RAM size | 2026-08-25 |
| [#7765](https://github.com/86Box/86Box/pull/7765) | "bad extended memory" on every boot: the high BIOS-shadow alias must read RAM, not ROM | 2026-08-25 |
| [#7766](https://github.com/86Box/86Box/pull/7766) | POST 1801 on every boot: no longer defaults to an IBM 5161 expansion unit | 2026-08-25 |
| [#7771](https://github.com/86Box/86Box/pull/7771) | XT 4-bit DMA page latch: an Inboard was given the 8-bit register it does not have, so DMA-reach bugs could not reproduce | 2026-08-25 |
| [#7858](https://github.com/86Box/86Box/pull/7858) | XT-IDE logging wrote to nothing on the plain card | 2026-09-04 |
| [#8010](https://github.com/86Box/86Box/pull/8010) | A parallel-port LS-120 SuperDisk drive (Shuttle EPAT bridge) | 2026-09-21 |
| [#8012](https://github.com/86Box/86Box/pull/8012) | A parallel-port CD-ROM (Micro Solutions BackPack) | 2026-09-21 |
| [#8076](https://github.com/86Box/86Box/pull/8076) | The 3Com EtherLink III ISA (3C509B) network card, modelled on the card in the 5160; also confirmed by others under NT 3.5 and Linux | 2026-09-24 |
| [#8078](https://github.com/86Box/86Box/pull/8078) | Parallel-port drive fixes: no phantom BackPack on LPT1, port settings kept, menus and drive identity | 2026-09-25 |
| [#8099](https://github.com/86Box/86Box/pull/8099) | The vendor LS-120 drivers (DOS and Windows 95) run on the model | 2026-09-25 |
| [#8102](https://github.com/86Box/86Box/pull/8102) | A 3C509B found by 3Com's DOS drivers came up with no IRQ after Plug and Play support landed | 2026-09-25 |
| [#8216](https://github.com/86Box/86Box/pull/8216) | Inboard memory map: the card's own 256 KB of extended memory; shadow windows follow port 670h bit 0 | 2026-10-05 |
| [#8217](https://github.com/86Box/86Box/pull/8217) | The 08NOV82 XT BIOS offered again; a real 5160 runs Windows 95 on it | 2026-10-05 |
| [#8219](https://github.com/86Box/86Box/pull/8219) | Memory was slowed to XT-bus speed whenever port 670h bit 0 was clear, for example under `SHADRAM.VXD` | 2026-10-05 |
| [#8289](https://github.com/86Box/86Box/pull/8289) | ATI Graphics Ultra (Mach8) measured on the real card: ATI's `TEST.COM` passes every test, Paintbrush fill works, new cards start with a real card's EEPROM | 2026-10-11 |
| [#8294](https://github.com/86Box/86Box/pull/8294) | Default Mach8 EEPROM runs 8514/A modes at 60 Hz, not 72 Hz (spotted by @andrew-hoffman) | 2026-10-12 |
| [#8339](https://github.com/86Box/86Box/pull/8339) | Cursor drew as a black square under ATI's Windows 3.x driver | 2026-10-15 |
| [#8351](https://github.com/86Box/86Box/pull/8351) | Windows 3.1's `8514.DRV` drew text backgrounds transposed | 2026-10-16 |
| [#8394](https://github.com/86Box/86Box/pull/8394) | Windows 3.0 Solitaire hung on the Mach8 | 2026-10-18 |
| [#8994](https://github.com/86Box/86Box/pull/8994) | 86Box crashed when a program finished the 8514/ULTRA FIFO test | 2026-11-19 |
| [#8995](https://github.com/86Box/86Box/pull/8995) | Mach8 8 bpp page flips now show; the second page never appeared | 2026-11-19 |
| [#10603](https://github.com/86Box/86Box/pull/10603) | A network card on IRQ 9 works in a PC or XT | 2026-12-28 |
| [#10604](https://github.com/86Box/86Box/pull/10604), ROM in [roms #734](https://github.com/86Box/roms/pull/734) | The Future Domain TMC-850M SCSI card. Windows 95 runs it with its own driver | 2026-12-28, `version/next` |
| [#10608](https://github.com/86Box/86Box/pull/10608), ROM in [roms #735](https://github.com/86Box/roms/pull/735) | The Seagate ST01 SCSI card. Our drivers for it, Windows 95 and DOS, are in [`dist/tmc850_st01`](../dist/tmc850_st01/README.md) | 2026-12-28, `version/next` |
| [#10682](https://github.com/86Box/86Box/pull/10682), ROM in [roms #740](https://github.com/86Box/roms/pull/740) | The Western Digital WDATXT-FASST SCSI card, from Vortex286's board tracing ([tests](../docs/captures/2026-12-29_wdatxt_86box/README.md)) | 2026-12-29, `version/next` |
| [#10626](https://github.com/86Box/86Box/pull/10626), ROM in [roms #736](https://github.com/86Box/roms/pull/736) | The Future Domain TMC-840 SCSI card ([tests](../docs/captures/2026-12-28_tmc840_86box/README.md)) | 2026-12-29, `version/next` |
| [#10619](https://github.com/86Box/86Box/pull/10619) | The Dayna DaynaPORT SCSI/Link, an Ethernet adapter on the SCSI bus ([tests](../docs/captures/2026-12-28_daynaport_upstream/README.md)) | 2026-12-29, `version/next` |
| [#10686](https://github.com/86Box/86Box/pull/10686), ROM in [roms #741](https://github.com/86Box/roms/pull/741) | The CE-Infosys 3Plus SCSI card, from Vortex286's board tracing ([tests](../docs/captures/2026-12-29_cei3plus_86box/README.md)). Corrected by #10724, below | 2026-12-30, `version/next` |
| [#10625](https://github.com/86Box/86Box/pull/10625) | Four build and test errors that failed every pull request to `version/next` | 2026-12-29, `version/next` |

**Merged 2027-01-01, `version/next`:** [#10841](https://github.com/86Box/86Box/pull/10841) makes the Trantor T130B behave like the real card, and [#10842](https://github.com/86Box/86Box/pull/10842)
brings ATI Graphics Ultra (Mach8) fixes measured on ours ([tests of both](../docs/captures/2026-12-31_86box_two_requests/README.md)).

`version/next` is 86Box's branch for its next version; the SCSI cards and the 2027-01-01 changes are there, not yet in `master`. None of the five has been checked by us
against a real card.

**Merged 2026-12-30, a correction of our own mistake:** [#10724](https://github.com/86Box/86Box/pull/10724) offers the CE-Infosys 3Plus in 16-bit slots only. In #10686 we
said the card also works in an 8-bit slot, because the emulated one did. Vortex286, who traced the real board, pointed out that one of its two memory
chips has no path to an 8-bit slot, so the real card cannot.

All 35 show state MERGED on GitHub, and so do the five ROM requests. Also reported from here and fixed by 86Box without a PR from us: [#7805](https://github.com/86Box/86Box/issues/7805), the Machine settings dialog rounding 5120 KB to 4096 (found by @andrew-hoffman; fixed by OBattler). Details of each: [README Upstream section](../docs/archive/README_2026_12_06.md#upstream). Mach8 detail: [mach8-driver.md](mach8-driver.md).

### Results

- Windows 95 runs to the desktop in 86Box on this model, with the 1982 XT and 5150 ROMs as well as the 1986 ones ([README](../docs/archive/README_2026_12_06.md#upstream), [doc](../docs/issue10_old_bios_2026_09_27.md)).
- Mach8: ATI's own test program passes every test ([#8289](https://github.com/86Box/86Box/pull/8289)).

### Try it

[Emulator build](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip): Windows 64-bit, ROMs and config included; add a disk image from the [releases](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases). Or use current upstream 86Box and choose the Inboard 386/PC machine. A network card on IRQ 9 needs 86Box from 2026-12-28 or later ([#10603](https://github.com/86Box/86Box/pull/10603), [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42)); before it the emulated 3C509B never interrupts on the XT.

**ROMs.** [`roms/`](../roms/README.md) is in 86Box's folder layout: the 86Box ROM set unchanged, plus ROMs read from this project's real cards: the ATI Mach8 BIOS (`roms/video/ATI_MACH8.bin`), Mach8 EEPROM images, Sergey Kiselev's Multi-Floppy BIOS and the XT-CF card ROM, and the BIOSes for the [SCSI cards we added](../roms/README.md#scsi-cards-we-added-to-86box) ([dump list](../docs/rom_and_eeprom_dumps.md)). The README states the Mach8 BIOS dump as a real hardware dump not known to be available elsewhere online; that is the project's own statement, not independently checked.

### How it was done

- Each upstream bug was measured against the real card, then fixed with the smallest diff ([`upstream-submission/`](../upstream-submission/README.md) is the first submission).
- The fork carries tracing hooks that cost about 3.45x in guest speed, so it is for reproducing traces, not for measuring behaviour ([README](../docs/archive/README_2026_12_06.md#upstream)).

### Not done yet / not tested

- The five SCSI card models (TMC-850M, TMC-840, ST01, WDATXT-FASST, CEI 3Plus): against a real card.
- The LS-120 on LPT2 and the vendor DOS driver were not tested for [#8078](https://github.com/86Box/86Box/pull/8078).
- Other 1980s XT BIOS revisions on the Inboard are untested.

## V9x Remote Agent

Michael Dale's [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent) controls a Windows 9x
PC over the network. This project uses it to run benchmarks on the 5160 unattended, and built its DOS
version. The first two changes were applied in his main repository with co-author credit.

| Submission | State | What it does |
|---|---|---|
| [PR #1](https://github.com/michaeldale/V9x-Remote-Agent/pull/1) | Shipped in [0.19.0](https://github.com/michaeldale/V9x-Remote-Agent/releases/tag/v0.19.0), 2026-11-18 | `tray_flash=0` keeps the tray icon still while busy. On the 5160 each icon change was a taskbar repaint across the 8-bit bus: 53 redraws in 20 s busy, 2 with the option set |
| [PR #2](https://github.com/michaeldale/V9x-Remote-Agent/pull/2) | Shipped in [0.20.0](https://github.com/michaeldale/V9x-Remote-Agent/releases/tag/v0.20.0), 2026-11-29; [0.20.1](https://github.com/michaeldale/V9x-Remote-Agent/releases/tag/v0.20.1) the same day | The DOS agent: runs a program with the agent unloaded so the program has the machine, then restarts; reads memory, ports, screen and keyboard; reboots. 0.20.1 tested on the 5160 ([results](../docs/captures/2026-11-30_v9x_dos_0201_card/README.md)); binaries in [`dist/dos-agent/`](../dist/dos-agent/README.md) |
| Screenshots in strips ([branch](https://github.com/Mike1978uk/V9x-Remote-Agent/tree/screenshot-strips)) | Offered 2026-12-31; [he asked for a pull request](https://github.com/michaeldale/V9x-Remote-Agent/pull/2#issuecomment-8294975878) 2027-01-02, on 0.21.0 and without the capability bit. Being prepared | Sends a screenshot a few rows at a time. On the 5160 a full one takes 4.5-7.6 s against about 29 |

## Watt-32

Gisle Vanem's [Watt-32](https://github.com/gvanem/Watt-32) is the TCP/IP stack the DOS agent runs on.

| Submission | State | What it does |
|---|---|---|
| [Issue #133](https://github.com/gvanem/Watt-32/issues/133) | Fixed upstream 2026-11-19 ([9dab1c2](https://github.com/gvanem/Watt-32/commit/9dab1c237f5e3b2c3139aaf4248236cb6dec570c)); fix confirmed on the 5160 ([our reply](https://github.com/gvanem/Watt-32/issues/133#issuecomment-7015760902)) | The fast packet receiver sized its transmit buffer 46 bytes short of what it clears, which broke DOS's memory chain: the DOS agent could not start programs |

## BlueSCSI v2

The firmware patches in [`bluescsi/firmware/`](../bluescsi/firmware/) are against
[BlueSCSI/BlueSCSI-v2](https://github.com/BlueSCSI/BlueSCSI-v2) `14cf3498` plus [#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464) and are written to be offered
upstream: each is opt-in and changes nothing when off. They will be offered once they have passed their
tests on real hardware; nothing has been submitted yet. The order planned: the several-devices patch alone, then the USB host patches, then a note to Mike Brutman about the DOS driver's LUN option. What each does: [BlueSCSI page](bluescsi.md#firmware-patches-bluescsifirmware).

## Links

[`86box_full/`](../86box_full/) | [`upstream-submission/`](../upstream-submission/README.md) | [`roms/`](../roms/README.md) | [worklist_done.md](../docs/worklist_done.md)
