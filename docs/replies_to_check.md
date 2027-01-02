# Replies to look for

At the start of each session: run the numbers first; if a count has moved, or it has been two days, open the pages. Drop a row once the talk has ended.

| Where | Who or what | Last looked |
|---|---|---|
| [VOGONS, Inboard thread](https://www.vogons.org/viewtopic.php?t=112093&start=100) | Vortex286: [our reply 129 of 01-02](https://www.vogons.org/viewtopic.php?p=1466194#p1466194) asked whether the 3Plus BIOS finds the BlueSCSI with no `PhaseChangeDelay` line: yes (reply 130). Ours to answer, with a test driver | 2027-01-02 |
| [VOGONS, Rancho, Longshine and Corel drivers](https://www.vogons.org/viewtopic.php?t=113614) | maxtherabbit (12-31) has a ROMless 16-bit card with a similar NCR chip: [asked which card and chip, 01-02](https://www.vogons.org/viewtopic.php?p=1466034#p1466034); replied 01-02 00:23: card not to hand, will post a photo if found. rasz_pl (01-02 02:50) agrees it is a 53C94 and points to a [Zenith/Data Technology 6280SZ](https://www.ebay.com/itm/192320253401) SCSI/ESDI card. Nothing owed | 2027-01-02 |
| [VOGONS, WD33C93 drivers](https://www.vogons.org/viewtopic.php?t=113611) | anyone with a WDATXT-FASST, 3Plus or Maynard; Vortex286 ran versions 1 and 3 on a 3Plus, 01-02 (answered in the Inboard thread) | 2027-01-02 |
| [VOGONS, TMC-8xx and ST01 drivers](https://www.vogons.org/viewtopic.php?t=113592) | testers | 2027-01-02 |
| [VOGONS, XT-IDE driver](https://www.vogons.org/viewtopic.php?t=113620) | anyone with a real XT-IDE card | 2027-01-02 |
| [M8SBC-486, discussion 4](https://github.com/maniekx86/M8SBC-486/discussions/4) | maniek86: thanked 01-02, told of two faults read in their disk BIOS; nothing asked | 2027-01-02 |
| VCF direct messages | Simon: TMC-850; our message of 2027-01-02 is the last (DOS driver 6 and Windows driver 5 offered). Nothing owed. Not known: why the full Winstone 96 run stopped in the database test (12-29), and which driver version was in use | 2027-01-02 |
| No thread yet | Testers we would like: a real ST01/ST02 (Disruptor, for mkarcher's card, with and without 0 wait states), a TMC-830 (ask Vortex286), a Trantor T130 (then tell 86Box: its manual says I/O ports, the model uses memory) | - |
| [V9x Remote Agent PR #2](https://github.com/michaeldale/V9x-Remote-Agent/pull/2) | Michael Dale: [yes to a pull request](https://github.com/michaeldale/V9x-Remote-Agent/pull/2#issuecomment-8294975878) for the strip screenshots (01-02), moved to 0.21.0 and without the capability bit. [Opened as #4](https://github.com/michaeldale/V9x-Remote-Agent/pull/4) 01-02; [merged on his side](https://github.com/michaeldale/V9x-Remote-Agent/pull/4#issuecomment-8308253841) for the release after 0.21.0, he closes it then. [Our test results sent](https://github.com/michaeldale/V9x-Remote-Agent/pull/4#issuecomment-8310303248); nothing owed | 2027-01-02 |
| 86Box | [#10841](https://github.com/86Box/86Box/pull/10841), merged 01-01: TC1995 asked about the Trantor T128; [answered 01-01](https://github.com/86Box/86Box/pull/10841#issuecomment-8293399473); they have none. We will improve the model from its BIOS, told it may be a while. Their last word: "You can try :)"; our reply sent, nothing owed | 2027-01-02 |

```
python tools/watch_downloads.py
```

It shows what moved since the last run and records it in [`downloads.csv`](downloads.csv). GitHub counts downloads only for release files, which is why each driver
set has a ZIP in the [SCSI drivers release](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/scsi-drivers-2026-12-28); for `dist/` it gives page views over 14 days. A download is
someone interested, not yet a tester. The first download of `N53C400.ZIP` and of `WD33C93.ZIP` is our own check on 12-30.
