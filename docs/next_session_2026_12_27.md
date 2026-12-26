# Next session - after 2026-12-26

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `mem1`, `T130X.MPD` md5 `37BE00C4...`, both as published in `dist/`. AUTOEXEC.BAT is the original. Start 790, all 14 SCSI devices.
**On hold (owner): scanning and CD-RW tests.**

## 1. First, unmanned (as planned 12-24)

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

## 3. Done 12-26 (desk only, the 5160 stayed off)

- **Mach32 card bought (owner): ATI Graphics Ultra+, 2 MB, boxed with its mouse.** ATI lists it for 8-bit slots. The Mach8 gets
  finished first; nothing changes on the 5160 until the card arrives. docs/mach32_groundwork_2026_12_26.md
- Registers our Mach8 driver uses compared with the Mach32: the drawing set carries over; mode set, palette and source keys do not.
- `tools/m32day1`: DOS test for the card's first day. Works in the emulator; its speeds count only on the card.
- ATI's Windows 95 driver loads in the emulator but falls back to VGA. Next, in that bed: pick the Mach32 in
  Display Properties (it is still listed as a Mach8), then ATI's `INSTALL.EXE`.
  docs/captures/2026-12-26_mach32_bed/README.md
- Bus mouse port: the GlidePoint cannot use it. The card's own mouse is included, and the port is off unless switched on.
- Windows 3.1 source on archive.org: reported as a leak, no licence shown. Not opened; advice is to leave it alone.
- XT-IDE driver timer: read, no fault.
- Simon's SCSI card: no reply logged since 12-24. docs/future_domain_tmc950_2026_12_24.md

Owner's decisions, none urgent: bus mouse or not (undecided); whether the 3Com stays (only matters if the mouse needs IRQ 2).
Before the card goes in: look at jumper JU11, probably the video interrupt.

## 4. Not proven

- The freeze while SIV read the drives, and the one on start 784: cause unknown.
- The Yamaha CD-RW has gone missing twice, each time after a SCSI driver trial with heavy disk use; a power cycle brought it
  back the second time. Present on starts 789 and 790.

## 5. Rollback

- SCSI driver: `C:\WINDOWS\TEMP\T130X.CUR` is the published one; from DOS copy it over `C:\WINDOWS\SYSTEM\IOSUBSYS\T130X.MPD`.
- Firmware: `C:\bs\P2H21_btui16.uf2`.
- Left on the 5160: `C:\SIV589` (SIV 5.89) can be deleted.

## 6. Work list count, 12-26

97 open, 130 done since the list was rebuilt on 12-02.
