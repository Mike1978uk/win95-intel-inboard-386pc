# Next session (after 2026-12-15 morning)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State

- Goal: headset sound without losing the card. Findings: end of `docs/bluetooth_plan.md`.
- Card: second dock (AX88772, Prolific printer and serial, C-Media). `bluescsi.ini` has `Bluetooth = 3`,
  `BluetoothTone = 0`. Runs bt6 (`FW Version` 09:46:31). Recovery `C:\bs\P2H21_ram2.uf2`. Build: `C:\bs\build_p2h21bt.sh`.
- bt6 = bt5 plus the remote-control service (AVRCP) and "loudest sample" in the per-stream log line.

## Results with bt6 (headset and dock)

- The owner spotted it: the link drops because the sound stops arriving. Fed a 100 s file, Windows stopped after
  about 5 s; the card then suspended after 5 s of silence and dropped the link 25 s later, as designed.
- The same stall happens on the dock with the headset off, so it is our Windows driver (`DOCKSND.DRV`/`.VXD`),
  not Bluetooth. Ping loss is no worse with the headset (1 of 134) than with the dock alone (3 of 55).
- Real sound left the card (loudest sample 10752), remote control connected, headset volume 127 of 127, and the
  headset still played nothing in about 5 s of sound (about 19 s with bt5).
- Killing the player makes the driver send a format command, which calls the headset again for nothing
  (loudest sample 0). Call on the first sound data, or ignore a format that follows a reset.

## Do next

1. `DOCKSND` stall: feeding stops after 4-19 s and `WAVPLAY` never finishes; needs no headset. Suspects, unread:
   the driver's one-shot 50 ms timer and wake (`docksnd.c` `mover`/`wake`), the VxD's `ds_timer`/`ds_event` losing
   a wake-up. It worked on 12-14, so first run the 12-14 `SCALE.WAV`, then again after a Windows restart: the
   BlueSCSI has restarted under this Windows session four times today.
2. Headset silent: needs a stream that stays fed for over a minute. Either after item 1, or `BluetoothTone = 1` with
   the 5 s suspend lifted. The 12-14 tone came late in a 160 s stream, so time the first sound heard.
3. Sound Blaster silent from Sound Recorder: not looked into; may be the same Windows session fault.
4. The controls in `docs/bluetooth_plan.md` (taskbar item, one output at a time, off by default); `DOCK:` failing
   at once with no dock.
5. The guard that leaves Bluetooth off after a hang is untested. `.71` back 16, 39 and 31 s after restarts today.

## Late addition: driver fix built, not yet run

- Likely cause of the stall, from reading `docksnd.c`: the 50 ms wake-up can fire before `timeSetEvent` returns; the
  mark set afterwards is never cleared and no other wake-up is set. Fixed in the source and built
  (`drivers/docksnd/build/DOCKSND.DRV`, md5 in the commit that follows). NOT installed; the card still has the old one (e23fc8f0).
- The Windows restart to test it did not complete: for over 8 minutes both addresses answered ping and refused the
  agent's port. Either the shutdown is stuck (the killed players are a suspect) or Windows is waiting at a prompt;
  the screen decides. Nothing had been changed on the 5160.
- Then: old driver on a fresh Windows, three plays of `BEEPS.WAV`; install the new one; restart; the same again plus
  `BEEPL.WAV` (100 s). Headset off.
- Blue screen at shutdown seen by the owner on 12-14, after the sound driver went in: fatal exception 0D at 06E7:0B60,
  16-bit code (`bsod_bt.jpg`, owner's photos). `DOCKSND.DRV` returned from DRV_FREE without waiting for its task or
  its timer, so either could run in freed code; it now waits, 2 s at most. The address is past the end of our code
  (8A8h), so this fits but is not proven: the test is clean shutdowns after playing a sound.
- 12-15, owner read the screen after the first stuck restart: the same error. A second restart, with no sound played
  since power-on, stuck the same way (screen not yet read). So the shutdown fault does not need a sound played, and
  the DRV_FREE fix may not be the cure. The card's driver was an earlier build (2,808 bytes, 12-14 16:01), backed
  up as `C:\WINDOWS\TEMP\DOCKOLD.DRV`; `WININIT.INI` swaps in the new one (2,942 bytes) at the next Windows start.
- Next: confirm the swap, play `BEEPS.WAV` x3 and `BEEPL.WAV`, restart. If it still faults, take `wave1=` out of
  SYSTEM.INI (`SNDBACK.BAT`) and restart: that says whether the driver is involved at all.
- Owner's reading of the second stuck restart: no blue screen, stuck on "please wait". So two shutdown faults: the
  06E7:0B60 crash after sound has played, and this hang with none played. The owner dates both to the afternoon the
  sound driver went in (12-14). `DOCKSND.VXD` is unread for the hang: what it has outstanding (time-out, SCSI
  command, DAYNAIOS registration) when Windows closes.
- Running at the time of writing: new `.DRV` checked in place, then the stall test (output prints "returned" and
  "close: 0" for each play that finishes). Do not restart Windows without the owner beside the machine.
- If all plays finish: headset on, play `BEEPL.WAV` (100 s), time the first sound heard.
- STALL FIXED: new `DOCKSND.DRV` (f88313c2, 2,942 bytes) in place; `BEEPS.WAV` x3 and `BEEPL.WAV` all finished and closed
  (100 s file: buffers back after 99.2 s). Headset off. Fresh Windows as well as new driver, so not a pure A/B.
  Next: the same 100 s file with the headset on. Shutdown not yet retested with the new driver.

## HEADSET PLAYS WINDOWS SOUND (12-15, owner's ear)

`BEEPL.WAV` through `DOCKSND` to the headset, bt6 and the new `.DRV`: scales heard, "playing good", to the end of 105 s.
The link held; the card, SCSI and the network stayed up.

- Call to playing 1.68 s (with pairing), first packet 35 ms later. First sound came after "connected"; the owner's
  gap was not timed: measure it, and whether a second sound on a held link starts at once.
- `.71`: 14 of 118 pings lost, 52 over 60 ms. Worse than earlier runs, but those stalled and carried little sound;
  there is no 100 s dock-only run with the new driver to compare. Do that first.
- Longest wait to send 520 ms, 2.5 s of playing time dropped in 105 s (109,895 samples): the radio pauses now and then.
- Longest main-loop pass 39 ms, encode 6.3 ms at worst, free memory 124 KB.

Next: 1. dock-only 100 s for the ping baseline; 2. delay at first sound; 3. shutdown faults with the owner present;
4. taskbar controls (off by default, dock or headset, search, pair, Forget), keys kept over a restart.
- Shutdown with the new `.DRV`, after 105 s of sound: clean (owner, Start > Shut Down). One pass: the 06E7:0B60 crash
  needs a few more clean ones to call it cured, and the "please wait" hang with no sound played is not retested.
  New driver published in `dist/docksnd/` (md5 f88313c2).
