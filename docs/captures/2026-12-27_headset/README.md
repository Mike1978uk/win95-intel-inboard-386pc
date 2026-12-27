# Headset, with the owner listening, 2026-12-27

Firmware `mem1`, published sound driver, Goodmans Metallic ENC TWS, wired network. Beeps (`COUNT3.WAV`, 14.7 s: groups of 1 to 6, two long
tones; made again, `COUNT2.WAV` was gone) started over the network; figures from the BlueSCSI log.

| Check | Heard | Log |
|---|---|---|
| Beeps alone, owner upstairs | All groups and both tones, minor loss | 0.8 s dropped, longest wait 306 ms, signal -24 to -1 |
| While Notepad, Calculator and WordPad open | Played | 0.1 s dropped, longest wait 210 ms |
| Beeps again | - | 0.04 s dropped, longest wait 84 ms |
| Bluetooth off in the tray | Beeps played | Headset disconnected, radio off; sound went to the sound card, no error |
| Volume from the menu | Tested by the owner earlier | - |

- **Disconnected 30.7 s after it first connected.** The firmware holds a new connection for 30 s and then lets go of a headset that is not
  the chosen sound device. It fits: once the owner ticked the headset it stayed. Read from the source, not traced.
- Cold start, from the log of the BlueSCSI's power-up that morning: Wi-Fi joined first time at 5.5 s, wired network 6.2 s, printer, serial and sound by 7.2 s.

Left: Windows start-up sound, forget and pair again, the clock's speaker icon, a start with the dock unplugged.
