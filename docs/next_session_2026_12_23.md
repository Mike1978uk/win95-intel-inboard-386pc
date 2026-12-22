# Next session - after 2026-12-22

## How we work (standing, every session)

- **Opus (main):** driver code, diagnosis, reading measurements, card runs.
- **Haiku agent:** every commit and push - PowerShell, exact paths, never
  `git add -A`, message via temp file + `git commit -F`; report hash + push line.
- **Sonnet agent:** research, write-ups, prescribed chores from a brief. No
  commits, no diagnosis. **No Fable** unless the owner says so.
- Stage a rollback that needs no agent before any boot or driver change on
  the card. Tell the owner at once if the agent goes silent. `exec`, never
  `shell`, on the card for programs.
- Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`.
  Settle first: `C:\M8IDLE.EXE 10 10 600`.
- Every 86Box start via `tools/bed_launch.ps1`; close own beds at session end.

## 1. First: how long the headset stays connected (owner, 12-22)

The owner paired from the tray and it worked, but the headset seemed to
disconnect before sounds had a chance to play; 30 s is too short. He wants it
to behave like a phone: connected until the headset is switched off. His
thoughts: a choice in the menu, short to long, and a limit only when Wi-Fi is
in use, since Wi-Fi is the only thing the headset competes with.

Now: `bt_radio.cpp` stops the stream after 5 s without sound (`PLAY_MS`) and
drops the link after 30 s (`HOLD_MS`). The next sound has to call the headset
again, so a short sound may be over first. Likely, not confirmed.

1. Read the BlueSCSI log of the 12-22 pairing if it is still on the SD card.
2. Measure Wi-Fi with the headset off, connected but silent, and playing. The
   cost of a silent link decides whether Wi-Fi needs a limit at all.
3. Proposal to put to the owner with those figures: on the wire (or with Wi-Fi
   off) stay connected until the headset goes off; on Wi-Fi follow
   **Bluetooth headset > Stay connected** (1, 5, 15, 30 min, always).
4. Sound that starts while the headset is being called: hold it, do not lose it.
5. A paired headset switched on later should connect by itself (the firmware
   accepts the call; not tested).

## 2. Finish the sound and headset controls

Firmware `btui3` (patch 0078) and `DNTRAY.EXE` (md5 `9e85bf69`) are on the card.

| Tested 12-22 | Result |
|---|---|
| Choose dock or Sound Blaster in the tray | Setting changes at once; owner heard the dock |
| Play test sound | Dock: 6,600 of 6,600 samples. Sound Blaster: no error, not confirmed by ear |
| Bluetooth on with no restart | Radio away 1.5 s, one ping lost |
| Search, pair, connect, blue icon | Owner did it from the menu |
| Bluetooth setting and dock choice kept over a BlueSCSI restart | Yes |

Still to test:

- Pairing kept after a power cycle (the 5160 was switched off after pairing).
- Headset off -> dock; dock unplugged -> the installed card (owner requirement).
  The driver reports "no device" and Windows should pick the next card: not
  proven. If it does not, the tray switches to the installed card and back.
- Headset volume steps, Forget, Bluetooth off while connected, sound during a print.
- Whether the speaker icon by the clock controls the dock and headset at all.
- `DNTEST dock ini` shows no Bluetooth key.

Then: CM108 unmute (script ready: `C:\bs\edit\cm0079.py`, not applied), publish
firmware and tray together in `dist/daynaport`, retro (Sonnet).

## 3. Update BlueSCSI from the tray (owner, 12-22)

`docs/bluescsi_inplace_flash_acceptance.md` rows 5-8. First prove, on a spare
board, that a bad image can be recovered from without opening the machine.
An older version is a warning, not a refusal; releases need a version number.
If Windows runs from the BlueSCSI's own disk: copy only, install at next power-up.

## 4. Then the running order at the top of `docs/worklist.md`

MicroWeb+ on screen (owner) is still untested: steps in
`docs/next_session_2026_12_22.md` section 1.

## Card state

- Owner switched the 5160 off after pairing.
- Playback was last set to the headset; Bluetooth on.
- Jaz 2GB now at SCSI ID 4 (tape drive removed): it is F:, the BlueSCSI disk is
  G: (serial 5A91-4911). Previous tray: `C:\DAYNA\DNTRAY.C22`.
- Firmware recovery: `C:\bs\P2H21_btui2.uf2`, before that `P2H21_chk1.uf2`.

## Needs the owner

- Nothing to approve: #61 (12-21) and #50 (12-22) status blocks are posted.
- MicroWeb+ on screen; the headset and dock-unplugged tests above.
