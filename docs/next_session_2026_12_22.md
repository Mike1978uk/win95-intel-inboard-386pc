# Next session - 2026-12-22

## How we work (standing, every session)

- **Opus (main):** driver code, diagnosis, reading measurements, card runs.
- **Haiku agent:** every commit and push - PowerShell, exact paths, never
  `git add -A`, message via temp file + `git commit -F`; report hash + push line.
- **Sonnet agent:** research, write-ups, prescribed chores from a brief. No
  commits, no diagnosis. **No Fable** unless the owner says so.
- Stage a rollback that needs no agent before any boot or driver change on
  the card. Tell the owner at once if the agent goes silent; never leave him
  waiting. Esc never stops the DOS agent. `exec`, never `shell`, on the card.
- Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`.
  Settle first: `C:\M8IDLE.EXE 10 10 600`. Card boot menu default: LEAN
  (`tools/dosagent/bootmode.ps1` now defaults to LEAN, was FULL).
- Every 86Box start via `tools/bed_launch.ps1`; close own beds at session end.

## Order (owner, 2026-12-21)

1. Prove the XT-IDE request-size fix on the 5160.
2. The same change in the T130B driver (`t130x.c`).
3. Back to `docs/worklist.md`.

## 1. XT-IDE on the 5160 - ready

Write-up: `docs/captures/2026-12-21_xtide_read_cost/README.md` s. 9.

SCSIPORT holds every request to 4 KB unless BufferAccessScsiPortControlled
is TRUE. `build.ps1 -SpcSg` sets it and routes all buffer access through
SCSIPORT (commits abe9ec59, d2af0d7b). Default build = w35 (code cea9be2f).

Test build: `drivers/xtide_mpd/build/XTIDEMP_t5latch.MPD`, code f92bcaea,
md5 2c1ffd37 (shipped options + `-Stats -PhysBreaks 17 -SpcSg`). Rebuild from
d2af0d7b if missing.

Proven on the bed (`vm_5160_dbg`, latch transport): boots; requests reach
64-127 and 128+ sectors; 9 system files (4.5 MB) read back byte-exact; a
1 MB pattern written and found byte-exact on disk; one clean shutdown.
One blue screen on an earlier shutdown (fatal exception 0D at 033F:000007EA,
16-bit app, ring 3) - not reproduced, not explained.

Not proven: the card's XT-CF stride-2 path (`ScsiPortRead/WritePortBufferUshort`)
under this driver. The T130B already uses those calls on this machine.

Safety: CF image taken 2026-12-21,
`C:\Users\lycet\OneDrive\Desktop\XT_21stdec_95_predisk.img` (2,038,063,104
bytes, holds test-1 driver md5 916f51e4). Card rollback to w35:
`C:\WINDOWS\TEMP\XTBACK.BAT` from DOS.

Card run:
1. Put f92bcaea at `C:\WINDOWS\SYSTEM\IOSUBSYS\XTIDEMP.MPD`, check sha256, reboot.
2. Agent `hash` the 9 files in `guest_hashes` (USER32, KERNEL32, GDI32,
   SHELL32, COMCTL32, VMM32.VXD, EXPLORER.EXE, MFC42, OLE32) and compare with
   the same files read from the CF image on the host (`tools/fatls.py --get`).
3. M8IDLE, then `XTSTATS zero`, `RDTIME x 4`, `XTSTATS`, `XTSTATS zero`,
   `XTSWEEP x C 60`, `XTSTATS`. Tools in `C:\WINDOWS\TEMP`.
   w35 baseline: RDTIME 345 KB/s (4 KB), 394 KB/s (64 KB); XTSWEEP 64
   sectors 86.5 ms; every request 8 sectors.
4. If faster: build without `-Stats`, A/B again, ship to `dist/` (md5 vs card),
   FIXES.md, feature page.

## 2. T130B

Same cap: `t130x.c` l.1048-1055 (ScatterGather, BAC FALSE). Data already via
`ScsiPortRead/WritePortBufferUshort`; direct buffer touches at l.419, 443,
567, 850 need routing through SCSIPORT (`ScsiPortReadRegisterBufferUchar`
copies memory into an SRB buffer under the emulation). F: sweep 25.0 ms /
8 sectors, 114.4 ms / 64 shows the same splitting. Test on a bed with the
T130B first.

## Bed notes

- `86box_auto` exe has `INBOARD_FAULTLOG=1` (ring-0 faults ->
  `<vm>\faultlog.txt`), uncommitted in that fork.
- dbg image original driver: `drivers/xtide_mpd/build/dbg_orig.MPD`
  (md5 a67fefc4), restored. dbg MSDOS.SYS BootMenuDelay 5 -> 30. A failed
  boot makes the next fall to Safe Mode ("HIMEM.SYS missing"): press 1.

## Other open items

- MicroWeb: example.com stalls at "parsing"; proxy reply lacks
  Content-Length - Pico proxy should buffer and add it.
- Start-up hangs after DOS/DOSNET use (boots 727, 729, also on w35):
  suspects DNTRAY, TIMESYNC, BlueSCSI state. Not tested.
- `bs_flash.ps1` uses `exec` (2f1ef50e), not yet run on the card.
