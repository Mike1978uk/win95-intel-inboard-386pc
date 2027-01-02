# Next session, from 2027-01-02 (evening)

Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says so.

**First:** replies ([list](replies_to_check.md)). Nothing owed.

**State**

- 5160: new XT-IDE driver (`D8E73FF5`, back: `C:\WINDOWS\TEMP\XTIDEMP.BAK`), display driver `M8X65.DRV`, remote agent 0.21.0.
- Published: the XT-IDE driver with Hi-Speed cards, the Mach8 restart fix.

**In hand: lost-byte check in the TMC and WD33 drivers**

- Written in `TMCX.MPD`, `TMCASPI.SYS`, `WD33X.MPD`, `WD33ASPI.SYS`. Not published.
- `build.ps1 -Lose n` makes a test build that loses bytes on purpose, always reading byte by byte. The same build with the check off must fail, or the test proves nothing.
- Results so far: [capture](captures/2027-01-02_lost_byte_check/README.md).
- `WD33X.MPD` needs a Windows bed with a WDATXT (`scsicard_1 = wdatxt`) and a Have Disk install.
- Then publish all four, zips too.

**Traps**

- `86Box.exe` older than a card drops that card from the bed's settings without a word. Rebuild first.

**Bigger, one per session:** XT-IDE error recovery; BlueSCSI features on every SCSI card; image of the 5160's disk.

Work list: [worklist.md](worklist.md).
