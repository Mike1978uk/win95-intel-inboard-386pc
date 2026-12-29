# Next session (written 2026-12-02)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits, Sonnet researches. See `CLAUDE.md` "Models and agents".

Plan: `docs/worklist.md` (lean, 30 items, cap 30). Owner's order for graphics: X49 first, then the #49 driver
order in a fresh session each.

## Evening 12-02 - read this first

**State of the tree:** committed at the end of the session, with the open points below.

- **GDI lines as short strokes** (`m8hw.c` `m8_hw_line_fast`): a polyline whose segments are all H/V/45
  goes as EXT_SHORT_STROKE (CUR_X, CUR_Y, then one write per two 15-pixel vectors). Bed `vm_5160_dbg`
  800x600x8: pixels same as HEAD in all 36 M8BENCH tests. **Card at 8 bpp not run** (the card desktop is
  16 bpp, where lines go through the frame buffer).
- **DirectDraw WaitForVerticalBlank from the SUBSYS_STAT latch** (`m8dd32.c`): card refresh 72-73 Hz;
  BLOCKEND 72.0 Hz (M8VBT, one blank a call), BLOCKBEGIN 51-69 Hz is the call rate (was unsupported); a
  blank ends after two clear reads (`m8dd_vb_still`). **The two-read fix is not yet on the card.**
- **X4 exact-colour copies at any offset** (`fb16.c`): a screen copy whose pixels all dither to one index
  is an engine copy at any offset. First bed run sent everything: `m8_fb16_bitblt` gated on multiples of
  4; gate removed, bed rerun result in `docs/captures/2026-12-02_x4_bed/README.md`. Card run: `worklist_done.md:74` (card_x4e).
- **Card probes:** column blits engine-bound (~0.6 us a pixel, M8COLS); LINEDRAW_OPT LAST_OFF survives
  DEST_Y_END fills and SCAN_TO_X, only CMD resets it (M8LDO): m8dos outlines are right.
- **Retired** the 12-01 I/O pricing commit (fork `cb343b80b`): a rebuild had silently made every bed
  boot ~3 min. Any fork build is unpriced; check the boot time after a rebuild.
- **Card root tidy** (owner approved): 168 logs/backups MOVED to `C:\M8SEQ\OLDROOT`, root 468 -> 300
  entries; list and undo in `docs/card_tidy_2026_11_18/moved_2026_12_02.txt`. The DOS-agent switch had
  failed on a full root.
- **Wrong turn, recorded so it is not repeated:** `vm_5160_mcp` loads `m8ef.drv`, not `m8d3gg.drv`; four
  runs paired an old DRV with a new DLL and showed DOS-session hangs and blue screens that were the
  mismatch. Use `vm_5160_dbg` (`m8x49.drv`); check the M8BENCH header's driver name first.
- **DOS agent leaves no XMS** for DOS/32A programs (M8SHOW `fatal 4003`); .COM probes run. On X28.

**Card run done 12-02 late** (`docs/captures/2026-12-02_x4_bed/README.md`): pixels same, 0.971x, FB16CHK 0;
X4 works on the card at even offsets but odd-x copies still send (bed: 0) - first job, check M8FINE's fine pieces;
BLOCKEND 72.0 Hz; the 8-16 ms calls are the wait to the next blank (`worklist_done.md:72`).

**Next, in order:** one `tools/m8_card_cycle.ps1` run of the `%TEMP%\m8x4` build (strokes + vblank +
two-read + X4): bench vs `card_x45i_1,card_x45i_2`, then `M8VBT`, `M8X4`, `FB16CHK` on the card. Then
X3 (icons/text in spare rows), X2, X5. Retro batch: `docs/retro_2026_12_03_batch.md`.

## Done 12-02

- Work list made lean: 30 items tied to issues; backlog and done files; audit restored lost detail (`b37ddae`).
  Own-log issues #59, #53, #54, #48 retired. Rule in `CLAUDE.md` ("The work list stays lean").
- **X45 merged** (`eb77548`): card pg640d 0.92 -> 1.15-1.21 fps, pixels same in all M8BENCH tests.
- **X48 one-shadow per program:** `[NAME.EXE] oneshadow` in `C:\M8D3D.INI`, else `[ddraw]`, default off
  (`dd16.c`, the task database's module name at mode set). Bed 3/3 cases; card pg640d 0.79 -> 1.24 fps,
  page-ins 480 -> 170, shadow 634,880 -> 327,680 B.
- **M8FINE at idle priority:** the old one took the CPU from busy off-screen work. mem_to_mem/cursor_move
  were bimodal on the card for weeks (75-100 / 330-440 usually; 250-335 / 1,290-1,340 one run in five):
  card_x411 (12-01) was a fast-mode run, so X45's "4x regression" was noise. Idle build: 5 of 6 runs fast.
- New card baseline: **`card_x45i_1,card_x45i_2`** (X45, idle M8FINE), 1.065x vs the X41 control.
- M8BENCH "started" lines carry the tick time; `m8_card_cycle.ps1 -Rename` adds WININIT lines to its restart.
- Column stretch (X45 columns): no engine stretch on the Mach8 (guide, ATIM8, XFree86); one lead, CLOCK_SEL
  pixel clock /2, needs the owner at the monitor. Report: Sonnet's, summarised in the work list.

## Done 12-02 afternoon

- **X49 cause:** the HAL listed no 640x400x8, so Doom's `SetDisplayMode(640,400,8)` failed and Doom drew 8 bpp into
  the 16 bpp desktop (quarter picture). Read from source; velocity9x saw the same on a SiS. Fix `8f5132f`: 640x400x8
  on the 8514 side, 640x480 timings, V_DISP 400, V_SYNC_STRT 450 (letterbox). M8DDB `m400`. Bed Doom 640x400 draws,
  0.58 fps, 3,067 page-ins (bed INI had no oneshadow for Doom, trace on). 86Box ignores V_DISP 400
  (`86box_auto/src/video/vid_ati_mach8.c:3265`), so the letterbox is card-only. 320x200 on the VGA half stays the
  Doom route; owner keeps 640x400 for other titles.
- **X48 closed:** card rowcheck (boot 549, first DirectDraw run of the boot): 2,160 rows copied, read back, 0 differed.
- **Card hang (boot 548):** the second pg640d of a boot hung before setmode; power cycle. Added to X19.
- **X50 (Mode X page flips) and X51 (start-address scrolling)** in the backlog, owner's: next up now the list is 29.
  320x200 today is mode 13h (one chained page), not Mode X.

Card hung again on boot 549: `m8_card_cycle -BenchOnly` failed at its first exec, after one pg640d (rowcheck)
and file reads; cause not looked at, owner restarting. Bench-noise runs not taken.

Unexplained, not looked at: boot 548's first rowcheck run copied 0 rows at 0.64 fps (census 7,440 before and after);
the bed's Doom 640x400 census had EngineWrites 0. Whether Doom's 640x400 is doubled rows is unknown.

## Findings for the next session

1. **Doom 95 never reaches our 8 bpp DirectDraw path on the card (X49).** Owner picked 640x400 in Doom's
   launcher: quarter-size picture top-left, wrong colours, very slow menus (photo
   `C:\Users\lycet\OneDrive\Desktop\XT_project\photos\doomed.jpg`). Census: 8 bpp locks and X45 rows did not
   move; 12 flips took 26.7 s; flipwhy unknown 8, cardunknown 8, slow 9. Same as the 11-21 note in
   `docs/directdraw_modex_vga_half_2026_11_21.md` (SetDisplayMode accepted, no real mode change). Plan:
   find why on the bed (log the mode-set and CreateSurface path for DOOM95.EXE), then route Doom at 320x200
   to the VGA half: the VGA doubles it in hardware, 64 KB a frame by memory writes instead of 256 KB by
   PIX_TRANS. Owner's choice 12-02. No owner Doom run until a fix is on the bed.
2. **X19 is card-only.** Card: pg640d, pg640d, pg640 -> pg640's CreateSurface fails, desktop left at
   640x480 geometry in black and white (photo `...\photos\crash.jpeg`), agent unreachable, power cycle needed.
   Bed: the same four runs clean (pg640 2.4 fps). The bed cannot flip 8 bpp pages: look at the flip and
   mode-change path on the card.
3. **A second bench-noise cause:** card_x48_1 had mem_to_mem 72 and text_gui 252 with idle M8FINE; X48 does
   not touch those paths. bmp_card also has a 114 vs 128 mode (seen with both M8FINE builds). Refine log
   showed only 3 refines in a 72 s bench, none in bmp_card. Bench twice before believing either test.
4. The restart through Start > Shut Down missed 2 of 3 times with a 15 s wait; 30 s worked.

## State

- **Card:** `M8X48.DRV` + X45 `M8DD32.DLL`; idle M8FINE in StartUp (old as `M8FINE.B41`, logging build as
  `M8FINE.LOG`); `C:\M8D3D.INI` has `[DOOM95.EXE] oneshadow=1`; `C:\M8BENCH.EXE` is the timestamped build
  (old `C:\M8BENCH.B41`).
- **Bed `vm_5160_dbg`:** `M8X48`, unpriced exe; closed at session end.
- `dist/mach8/M8FINE.EXE` is the idle build the card ran (owner signed off 12-02).

## Next, in order

1. X49 on the bed (above), then one owner Doom run at 320x200.
2. X48: card read-back check (`[diag] rowcheck=1` in the existing `[diag]` section), then close it.
3. #49 driver order, one item per session: check each item's real state in `docs/mach8_driver_design.md`
   first; device bitmaps and the glyph cache are bigger than one session.
4. Card trip with the owner: X18/X31, X19 flip path, CLOCK_SEL /2.

## Done 12-02 evening

- **X27 fixed:** the model drew nothing for LINEDRAW with LINEDRAW_OPT POLY_MODE (read it as a fill toggle).
  Fork `auto-irq9` `1de1577b4`; tileprobe in the DOS bed now equals the card's; A6 set unchanged except
  M8STAT (timing, varies every run). `docs/captures/2026-12-02_x27_bed/README.md`.
- **One working branch each:** fork `86box_auto` branch `auto-irq9` now pushed to `mike` (it never had been);
  every fork commit goes there and is pushed. Project repo: cloud branches merged (BlueSCSI hosted LUNs for #50,
  AVIINFO, DINPROBE, driver review/IDLECOST), all merged branches and agent worktrees deleted, both WIP driver
  branches found superseded (glyph cache `29419f9a`, slot counting `a517d007`) and deleted. Master only.
- **Foxbear parked** (owner, like MTM): pulled from runs until the hang is understood or the driver changes.

## Next

- A3 model fixes on the DOS bed (`vm_6695_w2`, `tools/a6_regress.sh`, control = pre-fix exe): (7) reads outside
  the scissors = FFh first, then (6) fixed-pattern fill one row of four. Diff A6 labels with cmp.
- X18 Lock read-back on the card needs the owner present.


## Backlog triage applied (12-02, owner)

- Backlog 92 -> 48. Detail for live items now in `docs/worklist_detail.md`. B6 dropped; X23 F4 dropped;
  BRender (X24) kept parked.
- **Graphics pass next session includes X2-X5:** check `b58beddb`/`d2e0a4d3` against them and close what they
  cover, alongside A3 and D3.

## Lists grouped by component (12-02, owner)

- `docs/worklist.md` and the backlog (since merged into it, below) are now grouped Graphics / Sound / Storage and peripherals /
  System / Tools; graphics work stays together. Card-trip items carry a *card trip* tag instead of a section.
- Live list: 18 graphics, 1 sound, 5 storage, 5 system, 1 tools. Backlog: 35 graphics, 3, 3, 3.
- X2-X5 moved from the backlog into live Graphics as one check item; X50 and X51 merged (same doc, same trip)
  to hold the 30 cap. Graphics runs bed items first, then *card trip*, then the issue umbrellas.
- Next session works the top of Graphics: A3, D3, X2-X5 check, all on the bed.
- Later the same day (owner): the 30 cap was artificial. Backlog merged into `docs/worklist.md` as a `### Later`
  block per section (75 items), `worklist_backlog.md` removed, X50/X51 split again. Graphics is worked first.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **Bed parity round 2** (*local*) - I/O pricing inflates timed polls (bed boot 3.5 min vs card 40 s; unpriced exe for build work); memory cache-hit cost; Mach8 engine busy time. Source: ronnyroy111/inboard386 PAL/PROM equations.
