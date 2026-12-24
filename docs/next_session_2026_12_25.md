# Next session - after 2026-12-24

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `mem1`, `T130X.MPD` md5 `37BE00C4...`, both as published in `dist/`. AUTOEXEC.BAT is the original. Start 790, all 14 SCSI devices.
**On hold (owner): scanning and CD-RW tests.**

## 1. First, unmanned

1. **Network during disk reads:** try the always-split SCSI driver (`build.ps1 -Cut 16 -CutAlways`, md5 `84CB19CC...`) on the
   5160, with the AUTOEXEC rollback and the device list before and after. If it helps, split for a set time after the last
   network command; if not, drop the idea. docs/captures/2026-12-24_split_reads_5160/README.md
2. Wi-Fi with dock sound; network with secure connections (docs/bluescsi_what_runs_together.md).
3. Explorer scrolling: a cheaper changed-pixel check, bed first. Browser buffers taken at first use.

## 2. Owner's checks

- [ ] Headset by ear: `COUNT2.WAV` alone, then with programs starting; Windows start-up sound; far away; Bluetooth off; Forget and pair again
- [ ] Dock unplugged: boot, a sound, a print to `DOCK:`; each gives an error, none hangs
- [ ] Volume steps and the clock's speaker icon
- [ ] MicroWeb+ on screen with the simplified pages; the same in IE
- [ ] Tray: one Wi-Fi join with the key; bars with Wi-Fi not connected
- [ ] Cold start (power off): Wi-Fi joins first time, dock ports all up
- [ ] Router: port forwarding page, nothing to the 5160
- [ ] Graphics trip, eyes on the monitor: X45, B2-B5, X50/X51, X18/X31, X30
- [ ] Wording of the BlueSCSI upstream offer: `bluescsi/firmware/upstream/PR_DRAFT.md`

## 3. Done 12-24

- Dock sound in 4 KB pieces; flashing the BlueSCSI from DOS; Zip, Jaz and MO on 64 KB requests. docs/captures/2026-12-24_dock_sound_4k/README.md
- Sound keeps playing while a page prints. docs/captures/2026-12-24_print_with_sound/README.md
- What the BlueSCSI can do at once. docs/bluescsi_what_runs_together.md
- SIV 5.89: tooltips work; owner replied to Ray. docs/captures/2026-12-24_siv/README.md
- Empty A: and B: give an error in 8 s, no freeze.
- Split disk reads: data right, no gain on the 5160, not shipped.
- Retro: docs/retro_2026_12_24_session.md

## 4. Not proven

- The freeze while SIV read the drives, and the one on start 784: cause unknown.
- The Yamaha CD-RW has gone missing twice, each time after a SCSI driver trial with heavy disk use; a power cycle brought it
  back the second time. Present on starts 789 and 790.

## 5. Rollback

- SCSI driver: `C:\WINDOWS\TEMP\T130X.CUR` is the published one; from DOS copy it over `C:\WINDOWS\SYSTEM\IOSUBSYS\T130X.MPD`.
- Firmware: `C:\bs\P2H21_btui16.uf2`.
- Left on the 5160: `C:\SIV589` (SIV 5.89) can be deleted.

## 6. Work list count, 12-24

98 open, 129 done since the list was rebuilt on 12-02.
