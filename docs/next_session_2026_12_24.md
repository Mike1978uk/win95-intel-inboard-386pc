# Next session - after 2026-12-23

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

## 1. First, with the owner: the headset tests

On the 5160 now: firmware `btui7` (0079-0082), `DNTRAY.EXE`, `DOCKSND.DRV`, `DOCKSND.VXD` of 12-23. The headset is the
chosen device. Everything below was proven only with the headset **off**.

1. Headset off: any sound plays on the Sound Blaster; the tick in **Select sound device** is on the Sound Blaster.
2. Switch the headset on. It should connect by itself (icon blue). Play test sound: heard on the headset, tick there.
   This also proves the pairing survives a power cycle.
3. Leave it quiet for a few minutes, play again: at once, no reconnect. On the wire no question should appear.
4. Pick **USB dock**, play a longer sound: clean with the new sound driver? On the wire it plays 12-16 % slow (known, not
   the driver); compare with the network cable out.
5. **Bluetooth headset > Disconnect until the next sound**, then play: it reconnects. Is the start of the sound lost?
6. Pull the dock's network cable (Wi-Fi). After 5 quiet minutes the question appears. Try both buttons, not the tick box first.
7. Wi-Fi speed with the headset off, quiet and playing (`tools\bluescsi\ab_rates.ps1`, `-Drive G`). If a quiet headset costs
   nothing, the question is not needed (owner agreed to measure, 12-23).
8. Unplug the dock: sound goes to the Sound Blaster or the headset.
9. Volume steps, Forget, Bluetooth off while connected; does the speaker icon by the clock control the dock and headset?

Then publish firmware, tray and sound driver together in `dist/daynaport` and `dist/docksnd`.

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
