# 2026-12-23: headset tests with the owner listening

Firmware `btui7` (0079-0082), tray and sound driver of the same day, Goodmans headset, owner one floor up unless stated.
Sounds started over the network with `WAVPLAY`; figures from the BlueSCSI log.

| Test | Result |
|---|---|
| Headset switched on | Calls the BlueSCSI itself and connects, twice; the tray's tick moves to it |
| Quiet, then a sound | Still connected; sound starts 0.4 s after Windows sends it |
| Question after 5 quiet minutes on Wi-Fi | Appears by itself; Disconnect works |
| Sound on the wire | Five plays clean by ear and log; one crackled (1 s held up, longest wait 238 ms), same spot; one had gaps with a clean radio, not explained |
| Reading the BlueSCSI's log during a sound | Cut the sound: 6.1 s took 8.3 s. One run |

## First sound after a reconnect is lost

The BlueSCSI reconnects in 0.3-1.7 s, but this headset plays nothing for about 8-9 s after connecting. Counting
pips, one run each:

| Sound started, after connecting | Lost |
|---|---|
| 0.1 s | About the first 8-9 s of 12 (three groups heard) |
| 4.7 s | The first two groups, 4 s |
| 9 s | Nothing |

## Wi-Fi speed, average of three 1 MB copies (two while playing)

| Headset | To the 5160 | From the 5160 |
|---|---|---|
| Disconnected | 92 KB/s | 122 KB/s |
| Connected, quiet | 94 KB/s | 119 KB/s |
| Playing | 44 KB/s | 86 KB/s |

A quiet headset costs Wi-Fi nothing. While playing, the owner heard brief partial losses during the copies and clean
sound after them; 1.1 s held up in 105 s.

## Owner's decisions

- First sound after a disconnect plays on the installed sound card while the headset gets ready.
- Remove the 5-minute question and its menu item; the headset stays connected. "Disconnect until the next sound" stays.
- Signal quality in the tray's hover text and Bluetooth menu, sent on change; no bars in the icon.
- The radio goes off again after a search that paired nothing, if it was off before.

## Firmware `btui16`, owner at the desk upstairs

The headset connected by itself when switched on. Menu: "Headset signal: good (-27)".

| Played | Heard | BlueSCSI log |
|---|---|---|
| 12 groups of pips, 13.0 s, nothing else running | 12 | nothing skipped, longest wait to send 10 ms |
| Groups of 1 to 6 pips, then two single tones, 17.0 s, two programs started meanwhile | "I think" 1 to 5, then the two tones | radio held up once for 222 ms, 0.28 s skipped; signal -31 to -24 |

The 5160 fed the sound without a gap either time (`5160 late 1` is the end of the file). In the second the radio could not
send for 222 ms with a good signal; the cause is not known, and one run does not tie it to the programs. Whether the group of 6
was lost is not certain.
