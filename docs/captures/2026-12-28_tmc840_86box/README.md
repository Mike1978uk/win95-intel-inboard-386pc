# Future Domain TMC-840 in 86Box, 2026-12-28

The TMC-840 has the Seagate ST01's chip with the MSG and C/D signals swapped (Vortex, [VOGONS](https://www.vogons.org/viewtopic.php?t=112093&start=100)).
Added to 86Box `version/next` (`aca7547a2`) with BIOS 5.0C from [The Retro Web](https://theretroweb.com/expansioncards/s/future-domain-tmc-841):
8,192 bytes, md5 `71d0bbb5c853d1b42e4105813c3a5dbc`. The ROM is not kept here. The change: [tmc840.diff](tmc840.diff).

| Check | Result |
|---|---|
| Release build, warnings as errors (Windows, Qt 5) | Clean |
| BIOS 5.0C on an AT (ASUS ISA-386C) | Lists the disk ([picture](bios_lists_disk.png)) |
| MS-DOS starts from the card's disk, same AT | Yes ([picture](dos_from_card_disk.png)) |
| Settings: name, address, BIOS on or off | Right ([picture](settings.png)) |
| ROM missing | 86Box says the hardware is not available and leaves the card out |
| DOS driver `TMCASPI.SYS` on an XT: TMC-840, ST01, TMC-850M | PASS on all three ([output](dos_results.txt)) |
| ST01 and TMC-850M still start an AT from their disk | Yes |
| Windows 95 with `TMCX.MPD`, Inboard XT | 1 MB written and read six ways, no wrong byte; a file from CD identical; clean shutdown ([output](windows95_results.txt)) |
| PCs without the card: ET4000 and Cirrus GD5428 | Windows 3.11 starts as before ([picture](pcs_without_the_card.png)) |

**What the BIOS confirms:** it clears 128 bytes of RAM at 1800h, uses control and status at 1A00h and data at 1E00h, and it only finds a disk
because the two signals are swapped.

**Disk shape:** always 17 sectors, with heads = blocks / 1024 / 17 + 1. A disk laid out for another card does not start ("Missing operating system").

**With another disk controller:** the card's BIOS puts its own disk first, so a PC that starts from IDE needs "Enable BIOS" off.

**Changed in `TMCASPI.SYS` (owner's find):** it now names the TMC-840 and 880. Before, it called a TMC-840 a Seagate ST01/ST02. Only the text changed.

The Windows disk and CD tests, and the DOS tests, ran with the card's BIOS off. The build also had the fixes of [86Box #10625](https://github.com/86Box/86Box/pull/10625).

Not tested: a real TMC-840, 841, 880 or 881; starting an XT from the card.
