# BlueSCSI with no dock: print, sound, Bluetooth headset (2026-12-17)

Dock unplugged while Windows ran. Headset one floor away from the 5160 unless stated. Ping once a second or so to both networks.

| Test | Result |
|---|---|
| Network | On Wi-Fi about 20 s after the dock was unplugged |
| Print, old `BSMON.DLL` | Windows' own Retry/Cancel message (owner) and a retry every 5 s until Cancel (`print_old_driver.txt`) |
| Print, new `BSMON.DLL` (27f752d5) | One message, job dropped, queue empty after OK, no retry (`new_drivers.txt`) |
| Sound, no headset, before | Opened, never finished; killed at 70 s (`sound_before.txt`) |
| Sound, no headset, firmware `snd5` on | Finishes: 34 s for a 20 s file, 15 s of it waiting for the headset (`sound_after.txt`) |
| Sound Blaster, dock out | Windows played it without error; not heard (owner out of earshot) |

## Headset and Wi-Fi on one radio

100 s of 11 kHz mono scales. "Lost" is playing time the radio could not send.

| Run | Lost | `.71` (Wi-Fi) | `.62` (3Com) |
|---|---|---|---|
| Before, run 1 (owner moved) | 51 s of 156 | 0 of 234, median 56 ms | 0 of 234, 11 ms |
| Before, run 2 (owner moved) | 65 s of 168 | 0 of 244, median 54 ms | 0 of 244, 9 ms |
| **Firmware `bt8`**, owner stayed upstairs | **0.9 s of 105**, no gaps heard | 2 of 106, median 329 ms, worst 1616 | 0 of 106, 8 ms |
| `bt8`, 10 s after the sound | | 0 of 25, median 22 ms | 0 of 25, 5 ms |

Four settings in turn in one play, 30 s each, same place (`headset_four_settings.txt`, second play):

| Setting | Lost of 30 s |
|---|---|
| As before | 16.2, and 11.2 when it came round again |
| Lower SBC bitpool only (28 for 38) | 17.7 |
| Wi-Fi dozes 20 ms after its last frame | 3.9 |
| Both | 0.6 |

- Wi-Fi was kept from dozing for a quick network, and so held the radio against Bluetooth. Letting it doze while the headset
  plays is the fix (owner's idea: give sound priority, put it back after). One 30 s sample per dozing setting, then the full run.
- The lower bitpool does nothing alone. It is used only while Wi-Fi shares the radio; with the dock's cable, or no
  Wi-Fi, the headset gets its full rate. Stereo is kept (owner).
- The earlier "needs the dock" limit: refused sound did not count as sound, so the headset was no longer wanted after 5 s.
- The quiet scales sounded "robotic": an 8-bit file cut to a fifth has about 16 levels. The new volume works on 16 bits.

Not run: headset close up, real stereo material, no Wi-Fi configured, dock plugged back in, dock pulled during a sound, the volume.
Also seen: while a page prints, dock sound packets fall to about 9 % of their rate (850 of 10,000 in 10 s), so sound during a print will break up.
