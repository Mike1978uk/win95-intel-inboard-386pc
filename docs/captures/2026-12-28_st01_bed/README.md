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
| AT (ASUS ISA-386C), 86Box of 12-28 with all three offers merged (`91336fd23`) | [DOS starts from the ST01's disk](at_starts_from_st01.png) ([config](at_86box.cfg)) |
| The XT again on that build | DOS starts; seen by the owner, no picture kept |

**Fault found in our card model, the TMC-850M included:** it granted the SCSI bus only if the bus was free at the moment of asking. Seagate's BIOS asks
straight after a command, before the disk has let go, and waited for ever. The chip grants it when the bus becomes free; the model now does too.

**Disk layout:** 86Box disks report one sector per track more than they have. With 63 that makes 64, which a PC BIOS cannot express: Seagate's BIOS
takes it as it is and DOS hangs at start. Use 62 or fewer (32 here).

**This BIOS takes over the start-up call (interrupt 19h)**, so the card starts a PC whose own BIOS never looks for a hard disk.

## Windows 95

| Step | Result |
|---|---|
| Microsoft's `FD8XX.MPD`, address given 200h low (C9E00) | fails: Windows only takes addresses in 4 KB steps, and the driver is then looking in the wrong place |
| The same file with its register addresses changed (`drivers/st01/make_st01.py`) | card found, driver refused: no interrupt and no setting makes it ask for interrupt 5, the sound card's |
| `AdapterSettings=poll` added | starts, then loops: two reads of status at 1C01h had been missed, and hit the data register |
| Those two changed as well | [`Init Success`](win95_bootlog_st01.txt), disk is D: |
| `SGTEST D:\SGTEST.TMP 1 keep` | [PASS, 0 wrong bytes in all six passes](win95_sgtest.txt) |
| The same on a 2 GB disk, free space below 1.5 GB blocked so the file lies beyond it; 86Box with all three offers merged (`91336fd23`) | [PASS, 0 wrong](win95_sgtest_2gb.txt) |

Add New Hardware proposed CE000 once and DE000 once, not the card's CA000, which had [no other owner](win95_memory_owners.png). The address was set
in the registry (`ForcedConfig`); on a real PC, use Device Manager's Resources page. Not tried here: that page.

Not tested: the interrupt (the emulated bus has no reselection), the 8 KB ROM version, a real card. Speeds in the emulator mean nothing.
