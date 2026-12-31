# Windows 95 SCSI driver for the Future Domain TMC-840, 841, 850, 880, 881 and the Seagate ST01/ST02 (`TMCX.MPD`)

Our own SCSIPORT miniport. To use it, read [`dist/tmc850_st01/`](../../dist/tmc850_st01/README.md); this page is for changing it.

Both cards are a window in memory. They differ in one thing: the control register is at +1C00h (TMC-950 chip) or +1A00h (ST01). The data register is
200h higher. An access to it acknowledges the byte.

## Choices, and why

| Choice | Reason |
|---|---|
| The first 16 and last 4 bytes of each block wait for the drive, the 492 between do not | The card holds the CPU for a byte on its way, but only for about 13 us. Drives pause between blocks |
| The first status with only one of MSG and C/D decides how the card wires them | The TMC-840, 841, 880 and 881 swap the two. SCSI has no phase with MSG alone, so one look is enough; it is decided once |
| 32-bit moves for the 480 | 9 % less time than bytes on Simon's real card, in a DOS test |
| A slip is found, and the command run again, waiting for every byte | A lost byte leaves the drive with more to move after we have counted them all. That drive stays on the careful way until the next start |
| No interrupt | Works on a PC with no free line. While a drive is slow, a timer looks at the card every 1 to 16 ms instead: one read of its status |
| Slow drives may let go of the bus; disk reads and writes may not | A disk answers sooner than the timer would. Everything else can take seconds |
| A drive that keeps the bus without asking for a byte is left there after 2 ms (a disk: 20 ms) | Old drives do that. The timer goes on with it. Windows' own time limit for the drive applies, then the bus is reset |
| No new request is asked for while a drive keeps the bus | SCSIPORT would start its clock for a request that cannot run. After a reset the driver has to ask again, or the card stands still |
| 64 KB requests | `ScatterGather` and `BufferAccessScsiPortControlled` both on; otherwise disk reads arrive 4 KB at a time |

## Windows 95 traps met here

- **SCSIPORT.PDR exports 37 functions, fewer than SCSIPORT.LIB links.** `ScsiPortReadRegisterBufferUlong` and its relatives are inside it as text but not
  exported. A driver that imports one is refused before it runs; `BOOTLOG.TXT` says only `Init Failure`. `build.ps1` now checks every name.
- **The card's address arrives as 0.** SCSIPORT passes on a memory range only when it is marked as RAM, and one from an install file is not. So the driver
  looks for the card itself, as Microsoft's does. It writes one byte, only where 255 bytes already read the same, and puts it back if it was not our card.

## Build

`pwsh -File build.ps1`: needs the Windows 95 DDK (`LINK.EXE`, `SCSIPORT.LIB`, headers) and MinGW GCC. The paths are at the top of the script.

Tests: [`docs/captures/2026-12-28_tmcx/`](../../docs/captures/2026-12-28_tmcx/README.md).
