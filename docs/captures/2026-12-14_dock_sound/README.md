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
