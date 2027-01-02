# Next session, from 2027-01-02 (evening)

Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says so.

**First:** replies ([list](replies_to_check.md)). Simon was told about DOS driver 6 on 01-02. Vortex286 was told about WD33C93 DOS driver 3 ([post](https://www.vogons.org/viewtopic.php?p=1466153#p1466153)). Waiting for the owner: whether to thank maniek86.

**State**

- 5160: new XT-IDE driver (`D8E73FF5`, back: `C:\WINDOWS\TEMP\XTIDEMP.BAK`), display driver `M8X65.DRV`, remote agent 0.21.0.
- Published today: that XT-IDE driver, the Mach8 restart fix, DOS drivers `TMCASPI.SYS` 6 and `WD33ASPI.SYS` 3 ([tests](captures/2027-01-02_lost_byte_check/README.md)).

**Next, same work-list item (published drivers side by side):** `T130ASPI` refusing calls during a BIOS disk call; `TMCASPI` resetting the bus for a stuck drive.

**Traps**

- 86Box drops a card it cannot start from the bed's settings without a word: old `86Box.exe`, or the card's BIOS missing from the bed's ROMs. Check `scsicard_1` after a run.
- A test that loses bytes must fail with the check off.
- On a 386 clone bed the Future Domain cards showed no drives; not looked into. The Inboard XT bed works.
- Kept for the next item: `vm_w_tmcnew` (Windows, TMC card, published driver). No bed is open.

**Bigger, one per session:** XT-IDE error recovery; a pretend BlueSCSI in 86Box, then the card table; image of the 5160's disk.

Work list: [worklist.md](worklist.md).
