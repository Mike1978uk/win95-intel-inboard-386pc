# Contributors

Thank you to everyone below: they gave their time to this project for nothing, and several changed its direction.

**Status:** Credits as recorded in the [README](../docs/archive/README_2026_12_06.md#credits) and the [contributor ledger](../docs/contributor_input_ledger.md). Where a person is not an active participant, the credit is for a public write-up we relied on.

## People who engaged with the project

| Who | What it changed |
|---|---|
| [@andrew-hoffman](https://github.com/andrew-hoffman) | Called the 4-bit DMA page register from the hardware (merged as [86Box#7771](https://github.com/86Box/86Box/pull/7771)); the driver-audit method; the SCSI-driver lead that led to `T130.MPD`; the IOS SafeList find; the media-change floppy report still open as [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18); the idea of releasing unused shadow RAM; the 60 Hz Mach8 default |
| [@Fenix770](https://github.com/Fenix770) | Attached a VM that root-caused the shadow-RAM alias failure; reported 86Box#7638 |
| [@QuantumByteRider](https://github.com/QuantumByteRider) | Reported POST 101 on the Inboard PR, which led to the 1982 ROM fix |
| [@JoshRodd](https://github.com/JoshRodd) | Review of [86Box#8010](https://github.com/86Box/86Box/pull/8010); the rule here that comments are a canary for code gone wrong |
| [@Cacodemon345](https://github.com/Cacodemon345), [@waltje](https://github.com/waltje), [@Hinoserm](https://github.com/Hinoserm) | Tested the emulated 3C509B under NT 3.5 and Linux; commented as one of the card's designers; a Plug and Play fix that [86Box#8102](https://github.com/86Box/86Box/pull/8102) credits |
| [@OBattler](https://github.com/OBattler) (Miran Grca) | Developer of 86Box; fixed [86Box#7805](https://github.com/86Box/86Box/issues/7805) from our report; wrote the XT-IDE ATAPI CD-ROM driver now in [`drivers/xtide_cdrom/`](../drivers/xtide_cdrom/) |
| [@TC1995](https://github.com/TC1995) | Upstream Mach8 code: wrote the fix for the Mach8 self-test's "RAM addressing" error ([86Box#7944](https://github.com/86Box/86Box/pull/7944)); reported the regressions fixed in [#8339](https://github.com/86Box/86Box/pull/8339), [#8351](https://github.com/86Box/86Box/pull/8351) and [#8394](https://github.com/86Box/86Box/pull/8394) |
| [@yyzkevin](https://github.com/yyzkevin) (Kevin Moonlight) | Author of [COMrade](https://github.com/yyzkevin/COMrade), the serial link behind almost every real-machine measurement |
| Ahmad Byagowi | Ported COMrade to Windows 95 (`COMR95.EXE`) |
| [@michaeldale](https://github.com/michaeldale) (Michael Dale) | [velocity9x](https://github.com/michaeldale/velocity9x), the display-driver framework the Mach8 driver started from; the [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent), which released our DOS agent in 0.20.0 |
| [@gvanem](https://github.com/gvanem) (Gisle Vanem) | [Watt-32](https://github.com/gvanem/Watt-32); committed the fix for our Tx-buffer report ([#133](https://github.com/gvanem/Watt-32/issues/133)) |
| [@holzachr](https://github.com/holzachr) (Christian Holzapfel) | [`xga-win9x`](https://github.com/holzachr/xga-win9x): the working 16-bit build recipe for the Mach8 driver |
| [cimonvg](https://forum.vcfed.org/index.php?members/cimonvg.8268/) (VCFed) | Ongoing Inboard work and support; solved the IBM 5150 case in [#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10); his SCSI report led to the missing [safe-list line](../docs/ios_safelist_howto.md), and he confirmed the cure on his 5150. First to run our [TMC-850 SCSI drivers](../dist/tmc850_st01/README.md) on a real card, in DOS and Windows 95 |
| Al Williams | Hands-on 1990s Inboard experience; his A20 code matches this project's emulation ([correspondence](../docs/al_williams_inboard_a20_correspondence_2023.md)) |
| Michal Necasek ([OS/2 Museum](https://www.os2museum.com/)) | Confirmed `F000:FF53` as part of the PC architecture; the fix is upstream. His boxv9x display driver is the frame of the Mach8 driver (below) |
| [Vortex286](https://www.vogons.org/viewtopic.php?p=1465088#p1465088) (VOGONS, VCFed) | The hardware facts behind our SCSI work: how the Seagate ST01 and the Future Domain TMC-840, 850 and 830 differ, their BIOS versions and limits ([notes](../docs/future_domain_tmc950_2026_12_24.md)). Traced the Western Digital WDATXT-FASST and CEI 3Plus boards by hand and shared the port maps, a scarce data sheet and the BIOS ([write-up](../docs/research_wd33c93_cards.md)) |
| Disruptor, rasz_pl (VOGONS) | Disruptor: notes on the same SCSI cards, and an offer to test our drivers. rasz_pl: pointed us to the TMC-830 write-up and the history of Future Domain |
| red-ray, douglar (VOGONS) | red-ray's logs showed the CPU cache was not working; fixed. douglar corroborated the cause independently |

## People whose hardware or code the project is built on

| Who | What it changed |
|---|---|
| SuperFury, [UniPCemu](https://superfury.itch.io/unipcemu) | The Inboard hardware model is a port of its `hardware/inboard.c` |
| Stynx and Harrison Frazier (VCFed) | The 4 MB Inboard daughterboard; Windows 95 does not fit without it |
| [RonnyRoy](https://github.com/ronnyroy111/inboard386) | Reproduced the Inboard as cloned hardware; his netlist explained the memory-wait bits behind [86Box#8219](https://github.com/86Box/86Box/pull/8219) |
| [Bob Smith](https://github.com/sudleyplace) (Qualitas) | 386MAX source with Inboard support, evidence for the XT DMA ceiling; he had no involvement with the Inboard itself ([doc](../docs/386max_and_the_inboard.md)) |
| [viti95](https://github.com/viti95) | [FastDoom](https://github.com/viti95/FastDoom): a keyboard interrupt reference validated on real hardware |
| Kevin E. Martin and the XFree86 team | The XFree86 8514/A and Mach8 servers; the Mach8 off-screen glyph cache model |
| [JHRobotics](https://github.com/JHRobotics) | [vmdisp9x](https://github.com/JHRobotics/vmdisp9x) (MIT), which carries Michal Necasek's boxv9x: the Mach8 driver's frame (start-up, DIB Engine glue, headers) comes from it ([source README](../drivers/mach8_display/src/README.md)); [patcher9x](https://github.com/JHRobotics/patcher9x) for patching `VMM32.VXD` |
| [86Box](https://github.com/86Box/86Box) | The emulator the project is built on |

## Sources we relied on

Credit by reference; no contact implied.

- Feipoa, [CTCHIP/KTCHIP34 write-up](https://www.vogons.org/viewtopic.php?t=45756) (Vogons): register-level control of the 486 upgrade module; closed [#9](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/9).
- Feipoa, [IBM 486BL3 DIP-switch table](https://www.cpu-world.com/forum/viewtopic.php?t=33652&view=previous&) (cpu-world): showed cache flushing on every I/O access is a constraint, not a lever.
- Wim Osterholt, [XT, AT and PS/2 I/O port addresses](https://wiki.preterhuman.net/XT,_AT_and_PS/2_I/O_port_addresses) (1994): marks the `(XT only)` entries most bugs turn on.
- [XFree86 3.3.6 source](http://ftp.xfree86.org/pub/XFree86/3.3.6/source/) and Jake Richter and Bud Smith, [*Graphics Programming for the 8514/A*](https://archive.org/details/graphics-programming-for-the-8514-a): Mach8 register reference.
- [Windows 95 DDK](../docs/resources_and_sources.md): the source and toolchain behind the keyboard driver.
- [Dynabook support note](https://support.dynabook.com/support/viewContentDetail?contentId=108303): the IOS SafeList technique.
- Chris Lenderman ([@cml37](https://github.com/cml37), [daynaport-dos-packet-driver](https://github.com/cml37/daynaport-dos-packet-driver)) and Mike Brutman ([daynaport-dos-packet-driver-asm](https://github.com/mbbrutman/daynaport-dos-packet-driver-asm), `DP.COM`): the DaynaPORT DOS packet drivers, read for the command sequence and for the DOS route still to build ([notes](../bluescsi/LENDERMAN.md)).
- [Bitsavers](https://bitsavers.org/) and the [Internet Archive](https://archive.org/details/bitsavers_westernDigrWD7000SSTOwnersManualFASST3.36Jul90_5407528): scans of the WD33C93A data sheet and the SST owner's manual, which give the WDATXT-FASST's chip behaviour, jumpers and speed.
- Everything else, with what it did and did not contain: [`resources_and_sources.md`](../docs/resources_and_sources.md).

## Links

[README credits](../docs/archive/README_2026_12_06.md#credits) | [contributor ledger](../docs/contributor_input_ledger.md)
