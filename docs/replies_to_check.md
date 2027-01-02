# Replies to look for

At the start of each session: run the numbers first; if a count has moved, or it has been two days, open the pages. Drop a row once the talk has ended.

| Where | Who or what | Last looked |
|---|---|---|
| [VOGONS, Inboard thread](https://www.vogons.org/viewtopic.php?t=112093&start=100) | Vortex286: our answer of 01-01 (reply 124) is the last | 2027-01-02 |
| [VOGONS, Rancho, Longshine and Corel drivers](https://www.vogons.org/viewtopic.php?t=113614) | maxtherabbit (12-31) has a ROMless 16-bit card with a similar NCR chip: [asked which card and chip, 01-02](https://www.vogons.org/viewtopic.php?p=1466034#p1466034) | 2027-01-02 |
| [VOGONS, WD33C93 drivers](https://www.vogons.org/viewtopic.php?t=113611) | anyone with a WDATXT-FASST, 3Plus or Maynard; Vortex286 asked for one 3Plus run with version 2 ([our reply](https://www.vogons.org/viewtopic.php?p=1466026#p1466026), in the Inboard thread) | 2027-01-02 |
| [VOGONS, TMC-8xx and ST01 drivers](https://www.vogons.org/viewtopic.php?t=113592) | testers | 2027-01-02 |
| [VOGONS, XT-IDE driver](https://www.vogons.org/viewtopic.php?t=113620) | anyone with a real XT-IDE card | 2027-01-02 |
| VCF direct messages | Simon: TMC-850; our message of 12-31 is the last. Open: why the full Winstone 96 run stopped in the database test (12-29), and which driver version was in use | 2027-01-02 |
| No thread yet | Testers we would like: a real ST01/ST02 (Disruptor, for mkarcher's card, with and without 0 wait states), a TMC-830 (ask Vortex286), a Trantor T130 (then tell 86Box: its manual says I/O ports, the model uses memory) | - |
| 86Box | [#10841](https://github.com/86Box/86Box/pull/10841), merged 01-01: TC1995 asked about the Trantor T128; [answered 01-01](https://github.com/86Box/86Box/pull/10841#issuecomment-8293399473); they have none. We will improve the model from its BIOS, told it may be a while | 2027-01-02 |

```
python tools/watch_downloads.py
```

It shows what moved since the last run and records it in [`downloads.csv`](downloads.csv). GitHub counts downloads only for release files, which is why each driver
set has a ZIP in the [SCSI drivers release](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/scsi-drivers-2026-12-28); for `dist/` it gives page views over 14 days. A download is
someone interested, not yet a tester. The first download of `N53C400.ZIP` and of `WD33C93.ZIP` is our own check on 12-30.
