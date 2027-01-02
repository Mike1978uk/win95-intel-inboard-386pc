# Next session, from 2027-01-02 (night)

Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says so.

**First:** replies ([list](replies_to_check.md)): Vortex286 (answered: the 3Plus BIOS needs no `PhaseChangeDelay`; ours to answer), maniek86 (discussion 4).

**State**

- 5160: `T130X` 11, `XTIDEMP` 10, `T130ASPI` 6, boot 857, lighter agent `lighter-card1`, both disks tested. Back: `T130X.OLD`, `XTIDEMP.BAK` in `C:\WINDOWS\TEMP`; the guards are disarmed.
- Published: four DOS SCSI drivers, version numbers in five Windows drivers, `TICKTEST`, all five ZIPs.

**Next:** the 3Plus driver as its BIOS does it ([findings](captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)); the lighter agent's pull request (branch `lighter-agent` in `V9x-lighter`), draft waits for the owner. Or #50 dock sound.

**Traps**

- Our cards are in 86Box's `version/next`, not `master`. Build it with `MSYSTEM=MINGW64` in a new folder, or `bed_launch.ps1` refuses it. Today's build: `86box_plain\build_0102m`.
- A copied bed asks "moved or copied?" until `uuid` is out of its `86box.cfg`.
- The Longshine's registers sit in its BIOS window: with the BIOS address off, the card is gone.
- `BUS_NOATN=1` with `86box_noatn` makes every drive ignore ATN.

Work list: [worklist.md](worklist.md).
