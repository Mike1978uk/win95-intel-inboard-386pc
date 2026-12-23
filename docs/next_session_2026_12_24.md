# Next session - after 2026-12-23

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

## 1. First: the next build

Headset tests are done except the dock itself: docs/captures/2026-12-23_headset/README.md. In one firmware, tray and sound
driver build:

1. While the headset is let go, or connected for under about 9 s, report it as away, so the sound card plays; a declined
   sound starts the reconnect.
2. Remove the 5-minute question, its menu item and `BluetoothQuiet`.
3. Signal quality in the hover text and Bluetooth menu, sent on change.
4. Radio off again after a search that paired nothing, if it was off before.
5. Counters for the slow dock sound on the wire (packets, samples taken).

Then with the owner at the machine, one trip: dock sound by ear, dock unplugged, volume steps, the clock's speaker icon,
Forget and Bluetooth off while connected. Then publish firmware, tray and sound driver together.

## 2. Done 12-23

- Fall-back to the installed card, tick, menu name, stay connected, the question: docs/bluetooth_plan.md, last section.
- Dock sound takes 25 % of the CPU, was 60 %: docs/captures/2026-12-23_dock_sound_cost/README.md.
- SD guards, hub diagnostics, sound chip unmute closed (docs/worklist_done.md).

## 3. Not proven

- The SD guards ran on a PC only: a failure on the card would cost the live disk image.
- The dock reset for a cut-off port (0082) has not run. After the `btui6` flash the dock never started and the network went to
  Wi-Fi; the next flash brought it back.
- A PC with no sound card (the dock is then used) was not tried.

## 4. Rollback

- Sound drivers and tray: from DOS, `C:\WINDOWS\TEMP\SNDBK23.BAT`.
- Firmware: `C:\bs\P2H21_btui3.uf2`.

## 5. Then

The running order in `docs/worklist.md`: shared RAM pools, Update BlueSCSI in the tray, T130X waits. MicroWeb+ on screen (owner):
`docs/next_session_2026_12_22.md` section 1.
