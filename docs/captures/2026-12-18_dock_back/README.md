# Dock back in: volume, printer, dock pulled during sound (2026-12-18)

Targus ACP45EUZ dock powered before Windows started; owner at the speakers for each play. `WAVPLAY2.EXE`
(`drivers/docksnd/wavplay.c`, third argument = volume percent) on the 5160.

| Test | Firmware | Result |
|---|---|---|
| Dock sound, `SCALE.WAV` and `BEEPL.WAV` | `snd6` (58b126a1) | Silent. Firmware log: dock took the sound at full rate |
| Same | `usbfix4` (19f8a289) | Heard |
| Same | `snd7` (784d13c2, the committed 0061 source) | Heard |
| Volume 100 / 25 / 5 % | `snd7` | Each quieter, no crackle (owner) |
| One page, `PTEST.TXT` to `DOCK:` | `snd7` | Refused: "dock's printer is not connected". Port never set up at start-up |
| Same | `par1` (d82f0e85) | Clean page, 2,653 B, 86 held, 0 late, 0 refused |
| Dock power pulled 10 s into `BEEPL.WAV` | `par1` | Player finished 108.7 s, close 0; Wi-Fi in 14 s; 3Com stayed up |
| Dock power back during the same play | `par1` | Printer, serial, sound up in 3.5 s; beeps resumed ~5 s after replug (owner) |
| Windows restart after dock sound | `par1` | Agent back, boot 708 (owner watched the screen) |

- `snd6` carried a test switch that was removed before the 0061 commit. It was never heard on the dock; do not flash it.
- `snd7` start-up: the PL2305's set-up never ran after two USB data-sequence errors at 6.5-7.5 s: no "up", no "failed"
  line. `par1` sets up a printer port that is still attached but not up: once if it never started, up to 4 tries a
  second apart if it fails, then stops. Not yet seen to recover on the card (it came up first time).
- The headset (Bluetooth = 3, address saved, headset off) is called every 25 s while the dock plays. The first Wi-Fi
  rejoin after the pull reported the network "not found" during one such call.
