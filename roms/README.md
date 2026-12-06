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

## Third party: the 86Box ROM set

Everything else is the [86Box ROM set](https://github.com/86Box/roms), unchanged, so this
project's emulator build runs from a single clone. These ROMs belong to their manufacturers; the
86Box project collects them for emulation. For any other use, take them from
[86Box/roms](https://github.com/86Box/roms) rather than from here.
