# DOS SCSI driver for WD33C93 cards (`WD33ASPI.SYS`)

To use it, read [`dist/wd33c93/`](../../dist/wd33c93/README.md). This page is for changing it.

| Choice | Reason |
|---|---|
| The chip runs whole commands (Select-And-Transfer) | Fewest port accesses for a command |
| Code for one kind of card sits at the end, and only what the card needs stays resident | About 3.7 to 4.2 KB, by card |
| All three bytes of the count are always written | The chip keeps the old ones; BIOS 3.33 leaves the high byte out in DMA mode |
| Shortest time per byte (register 11h) set to 20h, and the BIOS's value put back | 0.4 us a byte at 10 MHz, by the data sheet; the WDATXT's BIOS sets 40h, 0.8 us. 86Box ignores it, so only a real card shows the gain |
| Fast blocks only for whole blocks of a disk read or write; a drive that slips is read again and stays on the careful way | A lost byte leaves the drive with more to move after we have counted them all |
| A drive that asks for the command while the chip still waits to send IDENTIFY gets the command, and is selected without ATN from then on | SCSI-1 drives may ignore ATN |
| A command is repeated once at most, and only when the chip's phase register shows the drive never had all of it | A write or a tape command must not run twice |
| The block at offset 12h, after the device header, holds the chip's last answers | `WD33TEST` prints them, so a stranger's one run is enough |
| No interrupt, no disconnect | The caller may be inside the timer interrupt |

Build: `build.ps1` (Open Watcom). Tests: [captures](../../docs/captures/2026-12-30_wd33c93_drivers/README.md).
