# Next session - 2026-12-22

## How we work (standing, every session)

- **Opus (main):** driver code, diagnosis, reading measurements, card runs.
- **Haiku agent:** every commit and push - PowerShell, exact paths, never
  `git add -A`, message via temp file + `git commit -F`; report hash + push line.
- **Sonnet agent:** research, write-ups, prescribed chores from a brief. No
  commits, no diagnosis. **No Fable** unless the owner says so.
- Stage a rollback that needs no agent before any boot or driver change on
  the card. Tell the owner at once if the agent goes silent. Esc never stops
  the DOS agent. `exec`, never `shell`, on the card.
- Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`.
  Settle first: `C:\M8IDLE.EXE 10 10 600`. Boot menu default: LEAN, 5 s.
- Every 86Box start via `tools/bed_launch.ps1`; close own beds at session end.

## 1. First: MicroWeb+ on the 5160 (owner at the screen)

Built and installed 12-21, not yet run: `C:\MWEB\MWEB.EXE` (fork commit
`56ca7579`, patch `tools/microweb/patches/0003`). Restart the card; owner picks
**MWEB** at the boot menu (DHCP now runs at boot). Then:

1. `MWEB http://example.com` - opens at 800x600 with no menu (`MWEB.CFG`: `video=t`).
2. F9 - display page lists the modes, current one marked; pick **i** - the page
   returns at 640x480 with no restart. F9, pick **t** - back to 800x600.
3. Pointer after each switch: no trails, reaches the screen edges.
4. Esc, `MWEB` again - starts in the last mode. `MWEB -help` prints the options.
5. If a mode shows nothing: Esc, `MWEB -safe`. Stock fallback: `MICROWEB url`.

Faults to watch: a blank or garbled screen after F9 (the in-place switch,
`BIOSVideoDriver::ChangeMode`), the pointer range (mouse re-initialised).
Write-up: `tools/microweb/README.md`.

## 2. Then the work list (`docs/worklist.md`)

- Browser next: phase 4, the simplifier on the Pico; MicroWeb sends https:// as
  http:// (upstream's own "bit of a hack"): send it to the proxy as https.
- T130X IRQ hold for the CD-RW and scanner: measure their waits first
  (`DNTEST t130w`, needs media in the CD-RW and a scan).

## Done 12-21

- **XT-IDE**: requests up to 64 KB (`-SpcSg`) shipped, `dist/xtide_mpd`, 457 KB/s (+16%).
- **T130X**: the Zip held on IRQ 3 while it seeks; programs keep 62.9% of idle
  CPU during Zip use, was 55.7%. Shipped `dist/daynaport/T130X.MPD` (md5 `e201082a`).
  `docs/captures/2026-12-21_t130x_waits/README.md`.
- **BlueSCSI firmware 0077** (`chk1`, on the card): unsized replies chunked for
  HTTP/1.1 clients, so MicroWeb sees the page end. RAWGET gained a `1.1` option.
- **MWEB boot entry** (DOS, no agent, keyboard/mouse the user's; CuteMouse `/S1`
  on COM1). Stock MicroWeb ran on the card, page loaded at once.
- **MicroWeb+** forked (`C:\mw\src`, branch `microweb-plus`, Open Watcom at
  `C:\WATCOM`): 800x600 16 colours, own pointer, F9 display page, `MWEB.CFG`.

## Card state at session end

- Windows, LEAN. T130X = hold build `e201082a`; XT-IDE `068c72b2`; BlueSCSI `chk1` (0077).
- Backups on the card: `C:\CONFIG.MWB`, `C:\AUTOEXEC.MWB` (before the MWEB entry),
  `C:\AUTOEXEC.MW2` (before DHCP-at-boot). Firmware recovery: `C:\bs\P2H21_sw3.uf2`.
- COM1 now carries the serial mouse; the Lantronix (COMrade) is unplugged and can
  go on the dock's serial port (Windows only).

## Needs the owner

- MicroWeb+ goes out as one release with the firmware, DOS driver and Windows
  front end, not piecemeal: conditions in `docs/browser_design_2026_12_06.md`
  (Release). Nothing to jhhoward, Brutman or Chris until then.
- Status blocks drafted 12-21, waiting on the owner's wording: #61 (closed;
  T130X shipped, Zip on IRQ 3) and #50 (proxy 0077, MicroWeb+ in DOS). Post
  each once approved, then `python tools/progress_page.py` and commit
  `features/progress.md`.
- Dock PS/2 keyboard and mouse: untested (already on the work list).

## Not committed (local only, kept on purpose)

`drivers/xtide_mpd/build_spcsg`, `drivers/t130b_mpd/build_waits`, `build_probe`,
`build_hold` - build outputs. Fork source `C:\mw\src` and firmware `C:\bs\src` are
local repos; their patches are in the project.
