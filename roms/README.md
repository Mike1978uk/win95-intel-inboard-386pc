# ROMs

Two kinds of file live here, in 86Box's folder layout so the emulator finds them.

## Ours: read from the real machine's cards

Option ROMs and configuration chips read from the cards in this project's IBM 5160, kept so others
with the same hardware, and emulator authors, have a known-good copy. Full list with checksums,
how each was read and what it was checked against: [`docs/rom_and_eeprom_dumps.md`](../docs/rom_and_eeprom_dumps.md).

| What it is | Where |
|---|---|
| **ATI Graphics Ultra (Mach8) video BIOS**, matching the real card's BIOS | [`video/ATI_MACH8.bin`](video/ATI_MACH8.bin) |
| **Mach8 configuration chip (EEPROM)** for the emulator, set to the real card's monitor settings; and reads of the real card's own chip | [`video/mach8/eeprom_*.nvr`](video/mach8/) |
| **Sergey Kiselev's Multi-Floppy BIOS** 2.2 and 2.7, the floppy ROM that lets a 1986 XT use 1.44 MB and 1.2 MB drives. On the 5160 it sits in the network card's boot-ROM socket at D0000h | [`floppy/sergey/`](floppy/sergey/) |
| **Lo-tech XT-CF card ROM** (XTIDE Universal BIOS), as found and as flashed | [`xtcf_card/`](xtcf_card/) |
| **XT-CF card ROM for the emulator** | [`hdd/xtide/ide_xtcf_lotech.bin`](hdd/xtide/ide_xtcf_lotech.bin) |

`xtcf_card/` also holds three unmodified Microsoft Windows 95 disk drivers (`*_reference.PDR`),
kept as the known-good originals the project's own drivers were compared against.

## SCSI cards we added to 86Box

The BIOS each emulated card starts with, as 86Box took them from us. They were not read from our own cards: they come from the sites named, whose
contributors dumped them. Makers' property, like the rest of the set.

| Card in 86Box | File | md5 | From | 86Box request |
|---|---|---|---|---|
| Future Domain TMC-850M, BIOS 8.5 | [`TMC850M.BIN`](scsi/futuredomain/TMC850M.BIN) | `d24ab2065e9f9d41171f7f83b1708658` | [minuszerodegrees](https://minuszerodegrees.net/rom/rom.htm) | [#734](https://github.com/86Box/roms/pull/734) |
| Future Domain TMC-840, BIOS 5.0C | [`TMC840.BIN`](scsi/futuredomain/TMC840.BIN) | `71d0bbb5c853d1b42e4105813c3a5dbc` | [The Retro Web](https://theretroweb.com/expansioncards/s/future-domain-tmc-841) | [#736](https://github.com/86Box/roms/pull/736) |
| Seagate ST01, BIOS 3.2 | [`ST01_V32.BIN`](scsi/seagate/ST01_V32.BIN) | `884d181151d721808c47a6e2c972e378` | [minuszerodegrees](https://minuszerodegrees.net/rom/rom.htm) | [#735](https://github.com/86Box/roms/pull/735) |
| Western Digital WDATXT-FASST, BIOS 3.33 | [`wdatxt_fasst_v3.33.bin`](scsi/westerndigital/wdatxt_fasst_v3.33.bin) | `042f0ce415779c5a6129e81a1c5e6297` | [VCF forum thread](https://forum.vcfed.org/index.php?threads/wd7000-asc-dos-drivers-and-tools.1254190/), pointed out by Vortex286 | [#740](https://github.com/86Box/roms/pull/740) |
| CE-Infosys 3Plus, BIOS 3.11 | [`3plus_scsi_v3.11.bin`](scsi/infosys/3plus_scsi_v3.11.bin) | `3d5df654807d4d217e19b6758af06617` | [Vortex286 on VOGONS](https://www.vogons.org/viewtopic.php?t=112093&start=100) | [#741](https://github.com/86Box/roms/pull/741) (open 12-30) |

To use them with 86Box, keep the folders: `roms/scsi/futuredomain/`, `seagate/`, `westerndigital/` and `infosys/`. The cards are in 86Box's development version.
Other BIOS versions, and which real card takes which: [BIOS list](../dist/tmc850_st01/BIOS.md).

## Third party: the 86Box ROM set

Everything else is the [86Box ROM set](https://github.com/86Box/roms), unchanged, so this
project's emulator build runs from a single clone. These ROMs belong to their manufacturers; the
86Box project collects them for emulation. For any other use, take them from
[86Box/roms](https://github.com/86Box/roms) rather than from here.
