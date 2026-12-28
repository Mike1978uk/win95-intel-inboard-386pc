# SCSI cache settings viewer for Windows 95 (`SCSICACH.EXE`)

Shows whether the write cache and read cache are on for every SCSI device Windows 95 can see.

**Made by:** Ours.
**Status:** Ran on the real 5160; example output is in `docs/captures/2026-10-21_scsicache/`.

## Install

1. Copy `SCSICACH.EXE` to the Windows 95 machine.
2. Run it.
3. Open `C:\SCSICACH.TXT`: one line per device.

## Files

| File | md5 |
|---|---|
| `SCSICACH.EXE` | `f8a7e2e81b324b5c4c7e931c7261745d` |

## Remove

1. Delete `SCSICACH.EXE` and `C:\SCSICACH.TXT`. (Not tested.)

Lists every target Windows 95's ASPI layer (`WNASPI32.DLL`) can see, with its caching page
(MODE SENSE page 8): write cache (WCE) and read cache (RCD). Read only - it never changes a
setting. Works with any adapter Windows 95 drives, miniports included.

Run `SCSICACH.EXE`; it writes `C:\SCSICACH.TXT`, one line per device. A device with no caching
page reports `no page 8` with its sense key and ASC.

Source: [`tools/scsicache/scsicach.c`](../../tools/scsicache/scsicach.c), Open Watcom
(`wcl386 -bt=nt -l=nt`; the full command line is not recorded). Example output from the 5160: `docs/captures/2026-10-21_scsicache/`.
