# Windows 95 SCSI driver for WD33C93 cards (`WD33X.MPD`)

To use it, read [`dist/wd33c93/`](../../dist/wd33c93/README.md). This page is for changing it.

| Choice | Reason |
|---|---|
| WDATXT-FASST and Maynard without an interrupt; a timer looks every 1 to 16 ms while a drive is slow | Works on a PC with no free line, and Windows goes on meanwhile |
| `Polling` set in the install file for those two | Otherwise SCSIPORT connects IRQ 0, the timer |
| The 3Plus needs its interrupt | Its chip cannot be read while it uses the card's memory |
| 16-bit reads of base+1 on the WDATXT-FASST | Its ports repeat, so one access gives the byte and the next status |
| Drives that ignore ATN, and the one repeat: as in the [DOS driver](../wd33_aspi/README.md) | One fault, both drivers |
| Chip registers put back after every command | The card's BIOS shares the chip when Windows leaves for DOS |

Build: `build.ps1` (Windows 95 DDK and MinGW GCC). Tests: [captures](../../docs/captures/2026-12-30_wd33c93_drivers/README.md).
