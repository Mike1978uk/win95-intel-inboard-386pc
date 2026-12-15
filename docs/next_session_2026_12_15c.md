# Next session (after 2026-12-15 morning)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State

- Goal: headset sound without losing the card. Findings: end of `docs/bluetooth_plan.md`.
- Card: second dock (AX88772, Prolific printer and serial, C-Media). `bluescsi.ini` has `Bluetooth = 3`,
  `BluetoothTone = 0`. bt6 was being flashed when this was written: check `FW Version` in the log
  (bt5 = 09:29:36, bt6 = 09:46:29). Recovery `C:\bs\P2H21_ram2.uf2`. Build: `C:\bs\build_p2h21bt.sh`.
- bt6 = bt5 plus the remote-control service (AVRCP) and "loudest sample" in the per-stream log line.

## Do next

1. Headset silent. Suspect: it holds audio back longer than the 23 s streamed (the 12-14 tone came late in a
   160 s stream). Headset on, play `C:\WINDOWS\TEMP\BEEPS.WAV` (11025 Hz 8-bit mono) several times back to back with
   `C:\WINDOWS\TEMP\WAVPLAY.EXE`; read "remote control", "headset volume" and "loudest sample" in the log.
   Loudest 0 = the fault is ours, before the encoder.
2. `WAVPLAY` never finishes and the second run stops feeding after 4 s. Run the same file on the dock with the
   headset off first: if it stalls there too, it is `DOCKSND`, not Bluetooth. Same run gives the ping loss of plain sound.
3. Sound Blaster silent from Sound Recorder: not looked into.
4. Then the controls in `docs/bluetooth_plan.md` (taskbar item, one output at a time, off by default), and
   `DOCK:` failing at once with no dock.
5. The guard that leaves Bluetooth off after a hang is untested. `.71` slow recovery: 16 s and 39 s today.
