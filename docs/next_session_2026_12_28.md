# Next session - after 2026-12-27 (evening)

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60` (3Com fallback .62); settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `find1` (0093), `BSMON.DLL` md5 `37ee58ca...`, `DOCKSND.DRV` md5 `bb005d6e...` with `mixer1=docksnd.drv` in SYSTEM.INI,
`T130X.MPD` md5 `37BE00C4...`. Way back: `BSMON.OLD`, `DOCKSND.OLD`, `SYSTEM.BD` in `C:\WINDOWS\TEMP`; firmware `C:\bs\P2H21_mem1.uf2`.
Test tune: `C:\WINDOWS\MEDIA\DOCKTUNE.WAV`. **On hold (owner): scanning and CD-RW tests.**

## 1. First, with the owner at the machine

1. **The dock did not come back after being unplugged and plugged in** (12-27, docs/captures/2026-12-27_dock_tests/README.md). Fix built, not run:
   `C:\bs\P2H21_replug1.bin`, change uncommitted in `C:\bs\src`; way back `C:\bs\P2H21_find1.uf2`. Test: unplug and plug in several times.
   Proposed to the owner, not answered: keep trying about once a minute; a "Reset USB dock" tray entry; no automatic reset while the dock's network works.
   Open: why hub 11 port 2 (the printer port that time) did not start.
   **Then close #50's dock part:** the volume control passes on dock and headset; unplugging while Windows runs passes. Left: one start with the dock unplugged: Windows starts, network over Wi-Fi, a sound and a page to `DOCK:` give an error, none hangs.
2. **Tray: no Volume menu, and Bluetooth off when another output is chosen** (`DNTRAY.EXE` md5 `3c722007...`, on the 5160; the old one is
   `C:\DAYNA\DNTRAY.OLD`): passes, published. Left: default headset level in the firmware
   50 -> 75, as the 5160's `bluescsi.ini` has. A change made in
   Control Panel is not seen by the tray, so Bluetooth stays on there. One headset call 31 s after a disconnect went unanswered; watch for it.
3. **Split-request SCSI driver**, `drivers/t130b_mpd/build_cut16n/T130X.MPD` (md5 `7DFAB616...`): rollback armed, device list, network with the disk
   busy, every disk, the Jaz several times and once after its motor has stopped. If good, publish.
   docs/captures/2026-12-27_always_split_5160/README.md

## 2. Simon's card to 86Box

Branch `tmc950-pr` (`8c1211a7f`, on master of 12-27, 1 KB RAM added; local: the pushed copy is the older one).
- Done: Windows 95 starts on it without our interrupt 9 change; `SGTEST` through `fd8xx.mpd` (card BIOS off), 1 MB six ways, 0 wrong
  (`docs/captures/2026-12-27_tmc950_bed/sgtest_master_ram.txt`).
- Left: start from the card's own BIOS on this build; a machine without the card unchanged, and other video cards (G2, G11); attach from Settings
  (G3) and the owner's hands-on check (G10); BIOS image offered to the ROM collection; wording approved. Then tell Vortex.
- Wait for Simon's safe-list result first (owner, 12-27). In `vm_tmcpr` start with `menudefault=OFFLINE`: the network warning stops start-up programs.

## 3. Waiting on the owner

- [ ] Release notes of the published Windows image: add the safe-list line; new image before any video
- [ ] Is the Brother M-1009 printer entry still wanted?
- [ ] Other fork fixes to offer 86Box; wording of the BlueSCSI offer (`bluescsi/firmware/upstream/PR_DRAFT.md`)
- [ ] MicroWeb+ on screen; graphics trip before the Mach32 arrives (X45, B2-B5, X50/X51, X18/X31, X30)

## 4. Unmanned, in the owner's order (12-27)

1. Browser: JPEG to small GIF in the firmware, then TLS 1.3
2. Mach8: Explorer scrolling (cheaper check for short rows), X2/X3, A3
3. Printing to any wireless printer (ask the printer; simulated printer on the PC), then the set-up guide
4. Own TMC-950 driver from `t130x.c`

## 5. Done 12-27

- Printer that moved is found; a failed page is shown (0093). docs/captures/2026-12-27_dock_tests/README.md
- Windows' volume control for the dock: sliders and mutes pass on the 5160, on the headset too
- Simon's driver failure reproduced (safe list); their FDPROBE report in; reply sent
- Work list, done list and issues linked together on the front page

## 6. For the retro

- A PowerShell helper named `md` is `mkdir`: a check that compares nothing still prints "matches". Name helpers Verb-Noun and prove a check can fail.
- After the firmware restart the network answered at 20 s, went quiet for some seconds, then recovered: cause not known, watch for it.
- Simon's card on master has no network in the bed (interrupt 9 fix is ours): run tests from start-up, not over the agent.
