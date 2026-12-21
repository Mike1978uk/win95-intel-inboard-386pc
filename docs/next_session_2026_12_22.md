# Next session - 2026-12-22

Standing rule: Opus diagnosis and driver work; Haiku every commit and push
(PowerShell, exact paths, `git commit -F`); Sonnet research and write-ups,
no commits; no Fable unless the owner says so.

## 1. XT-IDE request cap - the session's main result (#57)

Full write-up: `docs/captures/2026-12-21_xtide_read_cost/README.md` s. 9.

- SCSIPORT keeps every request at 4 KB unless BufferAccessScsiPortControlled
  (BAC) is TRUE (SCSIPORT.PDR 0x201a0b). Both our miniports had it FALSE.
- `build.ps1 -SpcSg` (commits abe9ec59, d2af0d7b): data via SCSIPORT
  port-buffer calls, replies and the latch transport via a bounce buffer and
  `ScsiPortRead/WriteRegisterBufferUchar`, ScatterGather + BAC TRUE.
  Default build unchanged (code cea9be2f = w35).
- Bed `vm_5160_dbg`, build f92bcaea (`-Stats -PhysBreaks 17 -SpcSg`,
  shipped options): boots, requests reach 64-127 and 128+ sectors.
- Open before the card: one blue screen at shutdown, fatal exception 0D at
  033F:000007EA (16-bit app, ring 3). Earlier builds without BAC shut down
  clean. Data integrity unproven.

Next, in order:
1. Integrity boot on the bed (f92bcaea): agent `put` a 1 MB pattern file,
   agent `hash` it and ~20 system files; after shutdown compare against the
   image read on the host (`tools/fatls.py --get`). Repeat shutdown 2-3 times
   to see whether the 0D recurs; then once with w35 for the base rate.
2. If clean: card A/B against w35 - M8IDLE 10 10 600, RDTIME 4, XTSWEEP C 60,
   XTSTATS. Rollback staged: `C:\WINDOWS\TEMP\XTBACK.BAT` (w35, DOS agent).
   Card is on test 1 (44d06c51, no YieldCommit, 17 breaks) - works like w35.
3. Then T130B (`t130x.c`): same cap (SG/BAC FALSE, l.1048-1055). Direct
   buffer touches at l.419, 443, 567, 850 need routing through SCSIPORT.
   F: sweep (25.0 ms / 8 sectors, 114.4 ms / 64) shows the same splitting.
4. Image the CF card once the driver settles (owner asked).

Bed notes: `86box_auto` exe now has `INBOARD_FAULTLOG=1` (ring-0 faults to
`<vm>\faultlog.txt`, uncommitted in that fork; pre-change exe kept in the
session scratchpad). dbg image original driver:
`drivers/xtide_mpd/build/dbg_orig.MPD` (md5 a67fefc4) - restore after runs.
dbg MSDOS.SYS BootMenuDelay raised 5 -> 30. A failed boot makes the next one
fall to Safe Mode -> "HIMEM.SYS missing": press 1 at the Startup Menu.

## 2. Other open items (unchanged today)

- MicroWeb: example.com stalls at "parsing"; proxy reply has no
  Content-Length (`Connection: close`). Pico proxy should buffer and add it.
- Start-up hangs (boots 727, 729, on w35 too) after DOS/DOSNET use; suspects
  DNTRAY, TIMESYNC, BlueSCSI state. Not tested.
- `bs_flash.ps1` now uses `exec` (2f1ef50e), not yet run on the card.
- DOS agent: Esc never stops it; stopping via OFF + detached exec left the
  keyboard dead. `bootmode.ps1 dos` leaves the menu default on DOSNET.
