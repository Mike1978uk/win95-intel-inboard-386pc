# Next session, from 2027-01-02 (afternoon)

Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says so.

**First:** replies ([list](replies_to_check.md)). Michael Dale was answered 01-02; nothing owed.

**State**

- 5160: display driver `M8X65.DRV` (`470EC52F`, [blue screen on restart fixed](captures/2027-01-02_mach8_after_disable/README.md); back: `C:\V9XREMOTE\REG\M8X64.REG`), remote agent 0.21.0 with Michael's fixes (`strips-mf`), new tray program.
- Published: that driver, the short-write fix in the other SCSI drivers, the tray program.

**Ready to finish**

1. XT-IDE "Hi-Speed" driver: `drivers/xtide_mpd/build_hispeed/XTIDEMP.MPD` (`d8e73ff5`) passes in 86Box on all three card types ([results](captures/2027-01-02_xtide_hispeed/README.md)). One start on the 5160: it is the boot disk, so a way back from DOS first and the owner at the machine. Then publish, `XTIDE.ZIP` too, and take the warnings off the pages.

**Bigger, one per session:** XT-IDE error recovery; BlueSCSI features on every SCSI card; image of the 5160's disk.

Beds: `86box_next` has no XT-CF layout; use `86box_3c509b` for it.

Work list: [worklist.md](worklist.md), 45 open.
