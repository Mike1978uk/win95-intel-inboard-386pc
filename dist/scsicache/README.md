# SCSI cache settings viewer for Windows 95 (`SCSICACH.EXE`)

Shows whether the write cache and read cache are on for every SCSI device Windows 95 can see.

**Made by:** Ours.
**Status:** Version 2, 2026-12-31: waits for a slow reply instead of letting go of the command. Ran on the real 5160 with eight devices; example output is in `docs/captures/2026-10-21_scsicache/`.

## Install

1. Copy `SCSICACH.EXE` to the Windows 95 machine.
2. Run it.
3. Open `C:\SCSICACH.TXT`: one line per device.

## Files

| File | md5 |
|---|---|
| `SCSICACH.EXE` | `911d5a94e4ffb11c6ef4c73fb1f0a84e` |

## Remove

1. Delete `SCSICACH.EXE` and `C:\SCSICACH.TXT`. (Not tested.)

Lists every target Windows 95's ASPI layer (`WNASPI32.DLL`) can see, with its caching page
(MODE SENSE page 8): write cache (WCE) and read cache (RCD). Read only - it never changes a
setting. Works with any adapter Windows 95 drives, miniports included.

Run `SCSICACH.EXE`; it writes `C:\SCSICACH.TXT`, one line per device. A device with no caching
page reports `no page 8` with its sense key and ASC.

Source: [`tools/scsicache/scsicach.c`](../../tools/scsicache/scsicach.c), Open Watcom
(`wcl386 -q -bt=nt -l=nt -os -s -w4 -fe=SCSICACH.EXE scsicach.c`). Example output from the 5160: `docs/captures/2026-10-21_scsicache/`.
