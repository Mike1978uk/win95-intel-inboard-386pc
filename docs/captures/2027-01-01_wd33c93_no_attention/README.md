# WD33C93 drivers on a drive that ignores the attention signal (2027-01-01)

Why: on Vortex286's real 3Plus, `WD33ASPI.SYS` version 1 finds the card but answers `nothing (14)` for every ID with a drive and `nothing (11)` for the
empty ones ([his results](../2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)). Everything here is 86Box only.

**Later (01-02):** this was not the cause on that card. The drive is a BlueSCSI, and `EnableSCSI2=0` makes even version 1 work
([his results](../2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)). The fix below still stands for drives that do ignore ATN.

## Reproduced

A host raises ATN when it selects a drive, and the drive then asks for an IDENTIFY message. 86Box's drives always do, so they never showed this.
[One private change](drive_ignores_attention.diff) makes them ignore ATN and ask for the command at once, as SCSI-1 drives may. It is not offered to 86Box.

| Drive ignores ATN | Version 1 | Version 2 |
|---|---|---|
| 3Plus, WDATXT-FASST, Maynard, DOS | `nothing (14)` with a device, `nothing (11)` without: his exact pattern | found, all tests pass |
| WDATXT-FASST, Windows 95 | no disk, no CD-ROM | both there, `SGTEST` passes ([output](win95_runs.txt)) |
| 3Plus, Windows 95 | not run | both there, `SGTEST` passes, 321-428 KB/s read |

The chip stops with status 4Ah at phase 10h: selected, no IDENTIFY sent, drive asks for the command. Version 1 took that for a protocol error and reset the bus.
**This matches what he saw; it does not prove his drive does it.** His run printed no chip status.

## The fix

- The drive asks for a command the chip has not sent: send it, and select that drive without ATN from then on. The LUN goes in the command.
- The chip stopped part way through the command: the drive cannot have begun it, so one more try, without ATN. Never more than one.
  Built but not exercised: no test drive stops there.
- The whole command had gone out: no repeat, the program gets the error. A write or a tape command could otherwise run twice.
- `WD33TEST` prints what the chip said (`chip 4A at 10`) for a failure or a rescue, so one run tells us the cause if it is something else.
- `/N` never raises ATN. `/P` now makes the CPU move the bytes on the 3Plus too.

## `SSTBIO.SYS`

| `SSTBIO.SYS` 3.35 (from "SST SCSI Utilities 3.35"), WDATXT-FASST | Version 1 | Version 2 |
|---|---|---|
| loaded before ours | DOS stops, or wrong data from its disk ([screens](sstbio_screens.png)) | says so, stays out, DOS carries on |
| loaded after ours | DOS stops | says so at the first use, answers only errors, DOS carries on |
| loaded, our driver on a 3Plus | not run | both work |

Version 3.33 from the WD7000 package did no harm; it was not checked whether it drove the card at all.

## No change for other drives

Version 2, nine DOS set-ups with normal drives (3Plus, WDATXT-FASST three ways, Maynard, 386 and 8088 XT, `/N`, `/P`): all pass, speeds within 1 KB/s of version 1's in the DOS set-ups it ran; `SGTEST` in Windows on the WDATXT-FASST reads 2,545-2,790 KB/s in 24 and 64 KB pieces, none wrong; on the 3Plus 335-443 KB/s, none wrong ([output](win95_runs.txt)).
Every version 2 run in the record is on the published build. [All output](dos_runs.txt).

## Our other SCSI drivers

T130B, Rancho/Longshine/Corel, Future Domain and Seagate, DOS and Windows: read, not run. The processor drives each phase there and the command goes out whenever the
drive asks, so they cannot fail this way. Left: with no IDENTIFY taken, they do not put the LUN in the command, so LUNs above 0 would answer as LUN 0.
