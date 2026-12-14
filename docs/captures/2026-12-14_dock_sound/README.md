# Dock sound test, 2026-12-14

BlueSCSI logs from the Pico 2 W on the 5160. Wi-Fi network name replaced with `[ssid]`.
Notes: `docs/dock_sound_plan.md` (Results, 2026-12-14), `docs/next_session_2026_12_14.md`.

- `snd1_setting_not_read.txt` - snd1 (Dec 13 23:43:42): `DockSoundTest` read as 0 because it was read before the SD card was mounted; no tone.
- `snd2_first_boot_tone.txt` - snd2 (Dec 14 10:05:11): audio device found, alt 1, endpoint 06, test tone playing.
- `snd2_tone_off.txt` - snd2 with `DockSoundTest` off: no audio claim.
- `snd2_disk_only.txt` - tone with 12 local COPYs on the 5160, no network: ~99% of packets.
- `snd2_disk_plus_network.txt` - tone with the agent fetching an 848 KB file from the 5160's disk: ~63%.
- `snd2_network_only.txt` - tone with a 200 KB file fetched 48 times from Windows' cache: ~53%.
- `wch1_log_stops_3s.txt` - wch1 boot 1: log stops at 3.2 s after "USB port: device connected".
- `wch1_lastlog_stops_2s.txt` - wch1 boot 2: log stops at 2.6 s, same place.
- `snd7_split_send.txt` - snd7: sends split into 512-byte pieces while sound plays; sending 9,947-9,976, receiving ~9,360.
- `snd8_split_both.txt` - snd8: receives split too; sending 99.7-99.9%, receiving 9,994-10,002, no slot waits of 1 ms or more.
- `snd9_clean_tone_on.txt` - snd9 (md5 e5e56599, counters removed): tone on, sound 9,954-10,000 under load.
- `snd9_clean_tone_off.txt` - snd9 with `DockSoundTest` = 0 after restart: no audio claim.
