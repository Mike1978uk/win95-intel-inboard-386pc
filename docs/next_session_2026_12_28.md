# Next session - after 2026-12-27 (final, about 19:45)

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60` (3Com fallback .62); settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `replug4` (0094), `BSMON.DLL` md5 `37ee58ca...`, `DOCKSND.DRV` md5 `bb005d6e...` with `mixer1=docksnd.drv` in SYSTEM.INI,
`T130X.MPD` md5 `37BE00C4...`. Way back: `BSMON.OLD`, `DOCKSND.OLD`, `SYSTEM.BD` in `C:\WINDOWS\TEMP`; firmware `C:\bs\P2H21_find1.uf2`. The 5160 was shut down for the night.
Test tune: `C:\WINDOWS\MEDIA\DOCKTUNE.WAV`. **On hold (owner): scanning and CD-RW tests.**

## 1. First, with the owner at the machine

1. **Dock unplugged and plugged back in: fixed in the firmware, the real plug not tried yet.** On the 5160: firmware `replug4` (0094) and `DNTRAY.EXE`
   md5 `ac024c81...` with "Reset USB dock": the reset from the menu brings everything back in 7 s, network in 3 s.
   Test with the owner: pull the dock and plug it in three or four times, once with a sound playing. Then publish both in `dist/daynaport/`
   (still `find1` and the older tray). Way back: `C:\bs\P2H21_find1.uf2`, `C:\DAYNA\DNTRAY.BT1`. docs/captures/2026-12-27_dock_tests/README.md
   Open: why the dock's printer port sometimes does not start. Owner: the printer is connected but switched off, which may be why. The port also came up
   with status 80 in all three resets that evening, so compare several plug-ins with the printer off and on.
   **Then close #50's dock part:** the volume control passes on dock and headset; unplugging while Windows runs passes. Left: one start with the dock unplugged: Windows starts, network over Wi-Fi, a sound and a page to `DOCK:` give an error, none hangs.
2. **Tray: no Volume menu, and Bluetooth off when another output is chosen** (`DNTRAY.EXE` md5 `3c722007...`): passes, published. Left: default headset level in the firmware
   50 -> 75, as the 5160's `bluescsi.ini` has. A change made in
   Control Panel is not seen by the tray, so Bluetooth stays on there. One headset call 31 s after a disconnect went unanswered: probably range, the owner was a floor away.
3. **Split-request SCSI driver**, `drivers/t130b_mpd/build_cut16n/T130X.MPD` (md5 `7DFAB616...`): rollback armed, device list, network with the disk
   busy, every disk, the Jaz several times and once after its motor has stopped. If good, publish.
   docs/captures/2026-12-27_always_split_5160/README.md

**New from the owner, 12-27: USB sticks and cards as a network drive**, one route for every size, 32 GB included, letter coming and going with the card,
Eject in the tray, 8.3 names in DOS (compare EtherDFS and the mTCP tools). Plan: docs/usb_storage_plan.md. After the dock is closed off and the
memory item below. Hot plug is a standard test for every USB device added; the owner has several to try.

**BlueSCSI memory (owner, 12-27): idle means idle, reviewed at every firmware update.** No USB on/off switch: with nothing plugged in the code only
looks at the port. But about 38 KB of dock buffers and the 32 KB sound buffer are held when not in use: give them back before USB storage is added.
`fw_build.ps1` prints the fixed RAM (300,520 B in `replug4`) and the change. docs/bluescsi_ram_plan.md

## 2. Simon's card to 86Box

Branch `tmc950-pr` (`8c1211a7f`, on master of 12-27, 1 KB RAM added; local: the pushed copy is the older one).
- Done: Windows 95 starts on it without our interrupt 9 change; `SGTEST` through `fd8xx.mpd` (card BIOS off), 1 MB six ways, 0 wrong
  (`docs/captures/2026-12-27_tmc950_bed/sgtest_master_ram.txt`).
- Left: start from the card's own BIOS on this build; a machine without the card unchanged, and other video cards (G2, G11); attach from Settings
  (G3) and the owner's hands-on check (G10); BIOS image offered to the ROM collection; wording approved. Then tell Vortex.
- Wait for Simon's safe-list result first (owner, 12-27). In `vm_tmcpr` start with `menudefault=OFFLINE`: the network warning stops start-up programs.

## 3. Waiting on the owner

- [ ] Published Windows image, safe-list line: noted on the front page, the Windows 95 page and the release page (owner, 12-27). Left: the line itself in the next image; Simon (Cimon) to confirm it cures his.
  When he answers: add the SCSI report and its result to his entry (cimonvg) in `features/contributors.md`, the result to `docs/ios_safelist_howto.md`, and thank him.
  Public notes name him as Simon (Cimon)
- Brother M-1009 printer entry: **keep it** (owner, 12-27)
- [ ] Upstream offers and their wording (86Box, BlueSCSI `bluescsi/firmware/upstream/PR_DRAFT.md`): owner reviews once he is happy it works and Simon's latest result is in
- [ ] MicroWeb+ on screen; graphics trip before the Mach32 arrives (X45, B2-B5, X50/X51, X18/X31, X30)

## 4. Unmanned, in the owner's order (12-27)

1. Browser: JPEG to small GIF in the firmware, then TLS 1.3
2. Mach8: Explorer scrolling (cheaper check for short rows), X2/X3, A3
3. Printing to any wireless printer (ask the printer; simulated printer on the PC), then the set-up guide
4. Own TMC-950 driver from `t130x.c`
5. BlueSCSI buffers held only while in use (above): the owner wants it before USB storage

## 5. Done 12-27

- Printer that moved is found; a failed page is shown (0093). docs/captures/2026-12-27_dock_tests/README.md
- Windows' volume control for the dock: sliders and mutes pass on the 5160, on the headset too
- Simon's driver failure reproduced (safe list); their FDPROBE report in; reply sent
- Tray: another output switches Bluetooth off at once, by ear with the owner; published
- Dock back after a reset in 7 s and the network in 3 s (0094), on the 5160, not published until the plug test
- Work list, done list and issues linked together on the front page

## 6. For the retro

- A PowerShell helper named `md` is `mkdir`: a check that compares nothing still prints "matches". Name helpers Verb-Noun and prove a check can fail.
- After the firmware restart the network answered at 20 s, went quiet for some seconds, then recovered. Likely the same fault as after a dock reset: the LAN kept sending to the Wi-Fi side. 0094 announces the move; confirm at the next restart.
- The retro for this batch has not been run. Include the BlueSCSI memory review in it (owner).
- The dock fault was found by pulling the plug while running, not by the planned shut-down test: test the untidy way too.
- Simon's card on master has no network in the bed (interrupt 9 fix is ours): run tests from start-up, not over the agent.
