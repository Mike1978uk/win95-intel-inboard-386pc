# The Inboard 386/PC in 86Box, and what went upstream

The Intel Inboard 386/PC is part of [86Box](https://github.com/86Box/86Box), the open-source PC emulator. This project ported the hardware model, fixed what real-machine measurement showed wrong, and added a parallel-port drive, a network card and the ATI Mach8 video card. 24 pull requests (PRs) are merged upstream; state checked on GitHub on 2026-12-06.

**Status:** Shipped and merged. The emulator build in the releases is a fork that predates some upstream changes; test on current upstream 86Box where you can (see Try it).

## The problem

Without a model of the card, none of the Windows 95 work could be tried safely, and the real machine is in a cellar. The emulator also had to be right: several bugs (a missing 4-bit DMA page latch, wrong shadow-RAM windows) hid the very failures being hunted.

## What we built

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

All 24 show state MERGED on GitHub. Also reported from here and fixed by 86Box without a PR from us: [#7805](https://github.com/86Box/86Box/issues/7805), the Machine settings dialog rounding 5120 KB to 4096 (found by @andrew-hoffman; fixed by OBattler). Details of each: [README Upstream section](../docs/archive/README_2026_12_06.md#upstream). Mach8 detail: [mach8-driver.md](mach8-driver.md).

## Results

- Windows 95 runs to the desktop in 86Box on this model, with the 1982 XT and 5150 ROMs as well as the 1986 ones ([README](../docs/archive/README_2026_12_06.md#upstream), [doc](../docs/issue10_old_bios_2026_09_27.md)).
- Mach8: ATI's own test program passes every test ([#8289](https://github.com/86Box/86Box/pull/8289)).

## Try it

[Emulator build](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip): Windows 64-bit, ROMs and config included; add a disk image from the [releases](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases). Or use current upstream 86Box and choose the Inboard 386/PC machine. One local difference: delivering IRQ 9 as IRQ 2 on a machine with no second interrupt controller is in the fork only (`pic.c`, [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42)); without it the emulated 3C509B at IRQ 9 never interrupts on the XT.

**ROMs.** [`roms/`](../roms/README.md) is in 86Box's folder layout: the 86Box ROM set unchanged, plus ROMs read from this project's real cards: the ATI Mach8 BIOS (`roms/video/ATI_MACH8.bin`), Mach8 EEPROM images, Sergey Kiselev's Multi-Floppy BIOS and the XT-CF card ROM ([dump list](../docs/rom_and_eeprom_dumps.md)). The README states the Mach8 BIOS dump as a real hardware dump not known to be available elsewhere online; that is the project's own statement, not independently checked.

## How it was done

- Each upstream bug was measured against the real card, then fixed with the smallest diff ([`upstream-submission/`](../upstream-submission/README.md) is the first submission).
- The fork carries tracing hooks that cost about 3.45x in guest speed, so it is for reproducing traces, not for measuring behaviour ([README](../docs/archive/README_2026_12_06.md#upstream)).

## Not done yet / not tested

- The LS-120 on LPT2 and the vendor DOS driver were not tested for [#8078](https://github.com/86Box/86Box/pull/8078).
- Other 1980s XT BIOS revisions on the Inboard are untested.

## Links

[`86box_full/`](../86box_full/) | [`upstream-submission/`](../upstream-submission/README.md) | [`roms/`](../roms/README.md) | [worklist_done.md](../docs/worklist_done.md)
