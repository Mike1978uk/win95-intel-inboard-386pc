# Next session (after 2026-12-18)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State of the 5160

- Windows up, **dock attached and powered**, speakers on the dock and on the Sound Blaster (two sets).
- **5160 powered down by the owner at session end (12-19).** Dock network cable unplugged for the Wi-Fi test.
- BlueSCSI runs `set3` (`FW Version` Dec 19 12:35:44, md5 912d8f5b) = committed source, patches 0065-0067 (12-19).
  `C:\DAYNA\DNTRAY.EXE` = repo build (md5 ccfb86bd), old one `DNTRAY.A32`. (Corrected 12-20: the card had saved a wrong key from the 12-19 tests on 0066; the owner re-entered it 12-20, docs/captures/2026-12-20_wifi_join/.)
  Fallbacks `C:\bs\P2H21_dock8.bin` (0065), `C:\bs\P2H21_dock4.bin` (0064). `C:\DAYNA\DNTEST.EXE` = repo build
  (md5 738052c2, `ini`/`set`); previous `DNTEST.B07`. The card's `bluescsi.ini` as of 12-19: `card_archive\bluescsi_ini\`
  (untracked, holds the password: never stage it).
  Recovery `C:\bs\P2H21_ram2.uf2`. Build `C:\bs\build_p2h21st.sh`, flash `tools\bluescsi\card_flash.ps1 <bin>`.
- `C:\WINDOWS\SYSTEM\IOSUBSYS\DAYNAIOS.VXD` = repo build (c3569ad5); previous kept as `DAYNAIOS.V3`.
  `C:\DAYNA\DNTRAY.EXE` = repo build (CRC A32B5DAA); previous `DNTRAY.B19`. `C:\WINDOWS\BACKOUT.BAT` puts both back.
- Tell the owner before any sound plays and wait for "go".

## Done 12-18

Volume, dock print, dock pull during sound, restart after sound, BSMON/DOCKSND published, set-up retry (0062),
headset only without dock sound (0063), tray: one icon, dock dot, blue headset, read only on change (0064,
DAYNAIOS DeviceIoControl 4). Results: `docs/captures/2026-12-18_dock_back/README.md`.

## Next, in order

Done 12-19: dock reset proven (0065); retro follow-ups W3, W5-W7; settings kept from the host and tray joins (0066-0067).
Next 12-20: Bluetooth pairing (below), W2 `DOCKSND.VXD` buffer-level polling (48/s), W4 shutdown check, the tray's
"no longer accepted" question (needs a changed key, e.g. the phone's hotspot).

1. (done 12-19) **Dock reset when its chips never start**. Was: (worklist, Dock). After a BlueSCSI restart with the dock left powered,
   only the network chip starts (twice running). `dock7` (`docs/captures/2026-12-18_dock_back/dock7_full.diff`,
   not committed) found the stuck port and its reset brought all four chips up in 2-4 s, but it looped:
   - hub 11 port 1 holds a low-speed device (status 0303, likely the dock's PS/2 adapter) that never starts on
     this host: skip ports with bit 200h;
   - the software unplug clears the try count (`hcd_port_connect_status` reads false): reset tries only on an
     unplug we did not cause.
   Test by flashing (the fault follows flash restarts); watch the log for a loop before leaving it on the card.
2. **Pairing** (owner, 12-18): stored devices with link keys in a protected SD file, tray search/pair/list/Forget,
   events not polling. `docs/bluetooth_plan.md`.
3. CM108 unmute and volume on attach; blue headset icon test (needs the headset).

Parallel EPP/ECP through the dock: not possible without reverse-engineering (`docs/dock_chips_research_2026_12_18.md`).
