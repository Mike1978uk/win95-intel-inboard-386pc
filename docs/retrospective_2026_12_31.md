# Retrospective: 12-31 - T130B driver fixes, one page per SCSI card, freeze times

From [session_log.md](session_log.md), the [driver](captures/2026-12-31_t130b_drivers/README.md) and [freeze-time](captures/2026-12-31_freeze_times/README.md)
captures and the [work list](worklist.md). Nothing built or run for this page. **Stated** = a source says it; **inferred** = ours.

## Results

- T130B drivers: DOS version 3, Windows 95 version 8. DOS works in standard 86Box, where the published one failed. Same speed on the 5160.
- Disk work holds Windows up 72-78% of the time, on either disk. Longest stop 871 ms, on the T130B. Not explained.
- One kind of page for each SCSI card. Work list 96 open to 95: two closed, one added.

## Lessons

**1. Work on one card pays back on another.** Our T130B faults were found by writing drivers for sister cards (the Rancho group).
- Ask: which other published drivers share code with a newer one and have not had its fixes?

**2. Our own build of 86Box hid a fault.** The published DOS driver failed for anyone on standard 86Box.
- Rule candidate: every published driver gets one run in standard 86Box.
- Open: Windows version 8 is not proved there; standard 86Box closes before that bed's desktop.

## Mistakes

| Mistake | Next time |
|---|---|
| An old `BOOTLOG.TXT` on a copied disk was read as a driver failure | Delete old logs from a copied test disk before the run |
| A test disk was put on the SCSI ID of the bed's Zip drive | Check which IDs the bed uses first |
| A public post gave 80 ms for a 64 KB request; that was the 32 KB figure | Check each number in a post against its source line |
| A restart's time was misjudged, briefly reported as a four-minute shutdown | Take times from the record, not from a guess |

## What worked

- A one-off DOS job on the 5160 (`C:\DPTEST\VISIT.BAT`) whose first line restores the Windows start.
- Test beds run side by side.
- Old driver measured the same day as the new one; four runs of the new before calling a write-speed difference noise.

## Which other parts of the system could use each win

| Win | Could use it (inferred) |
|---|---|
| Sister-card drivers expose faults | Other drivers that share a chip or code: SCSI family, DOS and Windows pairs |
| Standard 86Box run | Every page in `dist/`; our open 86Box requests |
| Self-restoring DOS job | Any DOS-only test on the 5160: floppy, dock, network |
| Beds side by side | Release checks across machine types |
| Same-day old against new | Mach8, XT-IDE and network speed claims |
| Gap timing (`GAPS`) | Network, sound and graphics drivers that may hold Windows up |

## Next steps

1. **Added to the work list:** list published drivers that share code with a newer one, and the fixes each lacks.
2. **Added:** one standard 86Box run for each published driver, including T130B version 8 under Windows.
3. **Added:** bed preparation clears old logs and checks SCSI IDs in use.
4. **On the [work list](worklist.md)** (XT-IDE item): cut long disk requests; look at the T130B driver's longer stops first.
5. **On the work list:** remaining T130B gates, then the two 86Box requests.
6. **On the work list:** look for replies and real-card testers.
