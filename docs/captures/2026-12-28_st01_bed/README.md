# Seagate ST01 in 86Box: starts DOS from its own disk (2026-12-28)

Model: the TMC-950 device with a second register map, on the 86Box fork's `st01` branch. BIOS 3.2, md5 `884d1811...`, not in this repository.
Bed: 5160 with the Inboard, IBM's 1986 XT BIOS, card at C800, one 31 MB SCSI disk ([config](86box.cfg)).

| Check | Result |
|---|---|
| `FDPROBE` finds the card, its map, 128 bytes of RAM, the second copy 8 KB up | [yes](fdprobe.png) |
| Reads by byte, word and dword | every byte right |
| Seagate's BIOS finds the disk | only after the fix below ([before](before_fix_no_drives.png)) |
| DOS 5 `FORMAT C: /S` | [done](formatted.png) |
| Start with no floppy | [DOS starts from the ST01's disk](starts_from_st01.png) |

**Fault found in our card model, the TMC-850M included:** it granted the SCSI bus only if the bus was free at the moment of asking. Seagate's BIOS asks
straight after a command, before the disk has let go, and waited for ever. The chip grants it when the bus becomes free; the model now does too.

**Disk layout:** 86Box disks report one sector per track more than they have. With 63 that makes 64, which a PC BIOS cannot express: Seagate's BIOS
takes it as it is and DOS hangs at start. Use 62 or fewer (32 here).

**This BIOS takes over the start-up call (interrupt 19h)**, so the card starts a PC whose own BIOS never looks for a hard disk.

Not tested: Windows, the interrupt (the emulated bus has no reselection), the 8 KB ROM version, a real card. Speeds in the emulator mean nothing.
