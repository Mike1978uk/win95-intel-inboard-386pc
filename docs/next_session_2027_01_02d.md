# Next session, from 2027-01-02 (evening)

Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says so.

**First:** replies ([list](replies_to_check.md)): VCF, VOGONS, [V9x pull request 4](https://github.com/michaeldale/V9x-Remote-Agent/pull/4).

**State**

- 5160: T130B driver `399ab310`, Nero gone, 13 drives as before.
- T130B fix for Windows and DOS published ([tests](captures/2027-01-02_short_write/README.md)). The DOS one has not run on the 5160.
- Hidden DOS session: close it only as the last step before a restart ([why](captures/2027-01-02_spare_dos_session/README.md)). `card_restart.ps1` does.

**Small and ready to finish**

1. `N53CX.MPD` and `N53CASPI.SYS`: the same write fix is built; one bed run, then publish. Then TMC.
2. V9x agent: close the hidden session when a restart is asked for. The trial in `RiderProjects\V9x-spare` closes it too early: replace it, do not send it.
3. Tray closes itself when there is no BlueSCSI.

**Bigger, one per session:** XT-IDE "Hi-Speed" cards and error recovery; BlueSCSI features on every SCSI card; image of the 5160's disk.

Work list: [worklist.md](worklist.md), 45 open.
