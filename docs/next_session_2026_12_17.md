# Next session (after 2026-12-17)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State of the 5160

- Windows up, **dock unplugged**, network on Wi-Fi (`.71`) and 3Com (`.62`). Printer queue empty. Speakers on the Sound Blaster.
- BlueSCSI runs `snd6` (`FW Version` 17:21:13, md5 58b126a1). Committed source builds `C:\bs\P2H21_snd7.bin` (784d13c2): the same
  without a test switch and one log text; not flashed. Recovery `C:\bs\P2H21_ram2.uf2`. Build `C:\bs\build_p2h21st.sh`,
  flash `tools\bluescsi\card_flash.ps1 <bin> -WindowsHost 192.168.68.62`.
- `bluescsi.ini`: `Bluetooth = 3`, headset address saved. The headset needs pairing mode after every BlueSCSI restart.
- New in `C:\WINDOWS\SYSTEM` since the 17:28 restart: `BSMON.DLL` (27f752d5), `DOCKSND.DRV` (2e7da888), `DOCKSND.VXD` (2c1e5c2c).
  Old ones `BSMON.SAV`, `DOCKSNDD.SAV`, `DOCKSNDV.SAV`; `C:\WINDOWS\BACKOUT.BAT` puts them back from DOS.
  `T130X.MPD` is the published cd1e2d1a.

## Done 12-17

- Dock sound and printer data in blocks; `T130X.MPD` published.
- Printing through the second Targus dock: freeze, refused data, lost and doubled packets
  (`docs/captures/2026-12-17_print_freeze/README.md`). Clean page; no paper: waits and resumes.
- No dock: print error, sound that never ended, headset over Wi-Fi (`docs/captures/2026-12-17_no_dock/README.md`).

## Do next, owner at the machine

1. Volume: play `C:\WINDOWS\TEMP\BEEPL.WAV` with the volume down. Untested in every part. Windows' volume window may not list a device
   that has no mixer driver; Media Player's slider is the other way in.
2. Dock back in: every device returns, network goes to the wire, one page prints with the new `BSMON.DLL`.
3. Pull the dock during a sound. Then a Windows shutdown after sound (the 12-14 blue screen, `docs/worklist.md`).
4. If 1-3 pass: publish `BSMON.DLL` and `DOCKSND.*` to `dist/` with md5s.
5. Cold start with 5160 and dock both off: the dock-network retry storm was not seen in the restarts since `usbfix1`.

## Do next, no one needed

- Sound during a print: dock sound falls to about 9 % while a page prints.
- Keep the headset's pairing over a restart (key on the SD card; see "Secrets" in `docs/bluetooth_plan.md`).
- Fewer status reads in `DOCKSND.VXD`; a stereo test file.
- Taskbar item: dock device states and the sound/network choice.
- Upstream LUN patch: branch `hosted-luns` in `C:\bs\up_luns`, draft `bluescsi/firmware/upstream/PR_DRAFT.md`; "tested on" line empty,
  owner approves the wording.

## Unproven

- The 13:31 freeze: gone since `usbfix1`, cause not proven.
- The double-send fix: the case has not come up since (log: "ended late").
- `DOCKSND.DRV` refusing to open: only happens with no dock and no headset address, not run.

Agent screenshots fail at 16 bpp (work list X54): read `v9xctl windows` instead.
