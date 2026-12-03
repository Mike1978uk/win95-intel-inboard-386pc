# Retrospective: the 12-02/12-03 batch (X4, strokes, vertical blank, X45/X48/X49/M8FINE)

Static read of the code and docs; nothing built or run. Line numbers are of the working tree on 12-03. One
uncommitted edit was in `fb16.c` while this was read (`m8_fb16_send_edges`, below); lines are approximate.

Pixel sent over PIX_TRANS ~3.8 us, so **one port write (7.64 us) = 2 pixels**; "writes saved" below is pixels / 2 plus
the fill's own few writes. Confidence: H = read from code, M = code plus a card measurement, L = needs a card run.

## Finding 1: a cut fine piece no longer refuses the engine op (X4, `f8bd084b`)

M8FINE refines idle desktop pieces (32 px of a row) to the fine dither and marks them (`m8_fb16_fine`). A rectangle
that cuts a marked piece at its left or right edge would leave the piece part fine, part redrawn, under one mark, so
`m8_fb16_edge_fine` made callers send whole pieces. X4: do the engine copy, then send only the two cut edge pieces.
Card (`card_x4e`): odd-offset copies 6,912-7,680 pixels sent, was 19,392-26,880.

Callers of `m8_fb16_edge_fine` (`fb16.c:448`): `m8_fb16_send` 603, `m8_fb16_solid` 797 (working tree; was 782 in
`HEAD`), `m8_fb16_copy_rect` 974, `m8_fb16_scan_sent` 1352. Nothing else in `m8hw.c`, `screen.c`, `m8dd32.c`,
`dd16.c`, `m8d3d.c` or `tools/dos3d` knows about fine pieces: the dos3d engine draws, never sends GDI pixels.

| where | today | opportunity or risk | est. port writes saved | confidence |
|---|---|---|---|---|
| `fb16.c` `m8_fb16_copy_rect` ~960-980 | Engine copy, then `m8_fb16_send_edges` | Done (X4) | done: ~6,000-9,700 per odd copy | M |
| `fb16.c` `m8_fb16_solid` ~795 (`HEAD`: sends the whole rectangle when the edges cut fine pieces) | The working tree already does the fill, then `m8_fb16_send_edges` (uncommitted, not on bed or card) | Window fill 400x300 at x=100: sent ~416x300 = 124,800 px, now fill (~8 writes) + 2 x 32 x 300 = 19,200 px: ~105,600 px, **~52,800 writes (~0.4 s)**. 200x120 panel at x=70: 26,880 px, now 7,680: ~19,200 px, **~9,600 writes**. Both edges aligned to 32: no cut, no change | ~9,600 per 200x120 panel; ~52,800 per window | M (the same shape as the measured X4 numbers; solid itself not run) |
| `fb16.c` `m8_fb16_scan_sent` 1352: `ix < 0 \|\| edge_fine` goes to `m8_fb16_flush` | A one-colour scanline list (polygon, ellipse, rounded rectangle fill) over a cut fine piece is sent as its box, though engine spans are exact for one colour | Run the spans, then `m8_fb16_send_edges( box )`. A 100x100 ellipse box on a refined desktop: ~10,000 px sent, now ~6,400 at worst (2 x 32 x 100) and often 0-3,200 (one edge cut): ~1,800-5,000 writes. Only when the box is not aligned and the desktop is refined | ~2,000-5,000 per shape | L |
| `fb16.c` `m8_fb16_send` 603-607 | If any row of the rectangle has a cut fine piece, **every** row widens to whole pieces | Widen only the rows whose mark is set, or the rows of a run. Widening adds up to 62 px a row; a 200x120 text box with 10 marked rows widens 120 rows now, 10 after: ~6,000 px, ~3,000 writes. The hash may already skip unchanged widened pieces (not checked), so the true gain may be lower | 0-3,000 per send | L |
| `m8_fb16_send_rect` solid=1 (`fb16.c` ~898-912) and `m8_fb16_batch` case 1 (~2136) | DirectDraw fills at 16 bpp reach `m8_fb16_solid` | Take the `m8_fb16_solid` change for free: a DirectDraw colour fill of a cut piece no longer sends the whole box | as the solid row | M |
| `fb16.c:1716-1748` background store (`m8_fb16_bg_keep` / `m8_fb16_bg_flush`) | Copies pieces whole, x a multiple of 32, with a `BG_FINE` flag that carries the mark | No cut edges; the phase is kept by construction (y offset not checked) | 0 | H (x), L (y) |

Plans this answers: `docs/worklist.md` has no line for it; `docs/mach8_levers.md` and `mach8_frame_rate_plan.md` do not
mention fine pieces at all (grep: no hit for "fine piece", "edge_fine", "M8FINE" in either).

## Finding 2: `m8_fb16_all_flat` and the multiple-of-4 gate (X4, `27caf28f`)

A region whose pixels each dither to one index at every phase is exact under any engine copy; the check reads RAM, no
bus. The gate `(sx - l) & 3 == 0 && (sy - t) & 3 == 0` exists in one place (`fb16.c:973`). The other `& 3` hits are the
dither lookups (`fb16.c:339-375, 1638-1650`, inherent) and DIB strides (`screen.c:269, 4733, 4885`, `m8dd32.c:4621`,
not a phase rule). `m8_fb16_bitblt` (`fb16.c:1427`) and `enable.c:586` (M8_ESC_FB16COPY) both go through
`m8_fb16_copy_rect`, so GDI blits, scrolls and DirectDraw screen-to-screen copies (`m8dd_copied`, `m8dd32.c:1888`) already
have the test.

| where | today | opportunity or risk | est. port writes saved | confidence |
|---|---|---|---|---|
| `fb16.c:973` copy gate | Flat regions at any offset are engine copies; anything with one non-flat pixel is sent whole | A mixed window scrolled by a non-multiple of 4 (text line 13 px): sent whole. Split each row into flat runs (engine copy) and non-flat runs (send)? Needs two passes over the source per row; the engine's per-copy set-up is 7 writes, so only runs over ~28 px pay. Window of 400 px, 60 % flat background: ~240 px of each row saved if the rows copy as one 240-px rectangle... only when flat and text columns line up; hard to price | ~0-20,000 per scroll | L |
| `fb16.c:972` `!m8_fb16_any_fine( source )` | A source that holds any fine piece refuses the copy | If the whole source is flat, a fine piece of flat pixels may equal the coarse one; not read (`m8_fb16_refine` uses a different table). A refined desktop scroll of the empty background would be an engine copy | up to a full scroll (15,000-60,000 px sent today) | L |
| `m8dd32.c` DirectDraw blits (`m8dd_copied`, 8 bpp rows) | 16 bpp surface-to-surface copies are in RAM and go as `FB16SEND`, not `FB16COPY`, so flat test never sees them | Only screen-to-screen DD blits use `FB16COPY`; off-screen-to-screen flat blits (sprite background, clear) are sent. A `solid` flag already exists for fills (`m8dd_send`, `solid` 1/2); a "flat copy" flag would be new | not priced; no DD title measured | L |
| `screen.c` `m8_out_short`, `m8dd32.c` 8 bpp path | 8 bpp has no dither; no phase rule exists | None | 0 | H |
| `dd16.c`, `m8d3d.c`, `tools/dos3d/*` | No `& 3` gate | None | 0 | H |
| `fb16.c:1352` `m8_fb16_scan_sent` | Already uses `m8_fb16_flat( c )` per colour | Done; it accepts only a one-colour list. A list of two flat colours (outline plus fill, owner-drawn buttons) falls to `flush` | ~2,000 per 2-colour shape | L |

Plan this answers: `docs/worklist.md` X2-X3 (16 bpp, what is left) does not mention flat copies; `worklist_done.md:74` is the
only record.

## Finding 3: short strokes in GDI (`d2c0f9ca`)

`m8_hw_line_fast` (`m8hw.c:649`): a polyline of up to 6 points whose segments are all H, V or 45-degree goes as CUR_X,
CUR_Y and one write per two 15-pixel vectors (`m8_strokes_of`, `m8hw.c:615`; up to 10 vectors, then LINEDRAW).
Writes for a 2-point line: LINEDRAW 7 (colour, OPT, INDEX, 4 coords), strokes 4 + ceil(vectors / 2): **5 up to 30 px, 6
up to 60 px, none after (needs `<`)**. Saved: 2 a line up to 30 px, 1 up to 60 px. Bed 8 bpp: pixels same in 36 tests;
card at 8 bpp **not run** (the card desktop is 16 bpp, where lines go through `fb16.c`). 12-03 card run at 8 bpp: GDI strokes drew different pixels in M8BENCH lines and were 0.95-0.97x; switched off (`M8_GDI_STROKES 0`), `docs/captures/2026-12-03_strokes_card8/`. The 12-02 retro estimate (4 vs 6)
assumed OPT known; the code writes OPT every call, so the saving is 2, not the 2-per-line plus 1.

What is done and what is open, against the 12-02 retro's rows:

| where | today | opportunity or risk | est. port writes saved | confidence |
|---|---|---|---|---|
| `m8hw.c:649` `m8_hw_line_fast` | Done: GDI Polyline/LineTo H/V/45 | Needs plain mix and registers shadowed; `count > 6` or a vector count over 10 or an arbitrary slope goes to LINEDRAW | 2 a short line | M (bed pixels, no card) |
| `tools/dos3d/m8show.c:688` `draw_hud` | Done: `m8_strokes( x + 1, y, vec, n, HUD_FG )` | The worklist D3 line records -93 writes a frame | ~93 a frame (recorded) | M |
| `tools/dos3d/m8dos.c:1703` `m8_strokes` | Done as a primitive; `m8_line` (1662, callers `m8dtest.c:110-112` only) stays LINEDRAW, 7 writes plus a trailing OPT write | Make `m8_line` fall to `m8_strokes` for H/V/45 lines up to 30 px (5 writes against 8); only a test uses it | 3 a line, test only | H |
| `m8hw.c:1779` `m8_hw_dash_fast` and `1871` `m8_hw_polyline` / `m8_line_solid` 1829 | Dashed lines and non-fast lines (other mix, clipped, count > 6): LINEDRAW, 7 writes plus colour | Not started. Dashes through C6EE: mono pattern through C6EE untested | ~2 a line | L |
| `m8hw.c:581` `m8_hw_fill_fast` (SetPixel) | 3 writes | No gain | 0 | H |
| `m8d3d.c` edge loops (1239-1257, 1284-1306, 2096-2099, 3293-3331), `m8dos.c` polygon outlines | Arbitrary slope | No fit; horizontal edges skipped already | 0 | H |
| `fb16.c` (16 bpp GDI lines) | A line is drawn in RAM, then its box is sent as dirty pixels; strokes never reach the card | A 16 bpp H/V line of N px sends ~N pixels plus piece widening, i.e. a 1-px line 200 px long is ~200 px / 2 = ~100 writes plus whole 32-px pieces; as one engine fill it is 3-5. Candidate: a flat-colour H/V line (`scan_sent`'s one-colour test applies to scanline lists only, not to `OS_POLYLINE`) | ~100 per 200-px line (but only for lines in colours that dither flat) | L |

Plan this answers: `docs/mach8_levers.md:23, 48` and the other C6EE rows (listed stale in the 12-02 retro) are still
uncorrected as of this pass; the work list D3 line is current. The last row is not on the work list.

## Finding 4: card 8514 refresh is 72-73 Hz, not 56 or 60 Hz

M8VBT on the card (`docs/captures/2026-12-02_x4_bed/card/M8VBT.TXT`): BLOCKEND 72.0 Hz, one blank per call; calls
8.4-19.0 ms are the time between a call and the next blank, not early ends (`worklist_done.md:72`). BLOCKBEGIN 51-69 Hz
is call rate under load. The bed's EEPROM (`roms/video/mach8/eeprom_flexview2x_56hz_800x600.nvr`) is 56 Hz; the
card's own is 72-73 Hz (`next_session_2026_10_12.md:62-67`); the fork's default EEPROM is 60 Hz (PR #8294).
Frame period: 72 Hz 13.9 ms, 73 Hz 13.7 ms; 56 Hz 17.9 ms; 60 Hz 16.7 ms.

**One result does not fit 72 Hz and is not explained by anything in the repo.** `l6_card_for_3d_2026_11_19.md:42, 125`
has vsync on at 28.4 and 28.67 fps with a 21-26 ms frame. Two refreshes at 72 Hz are 27.8 ms = 36 fps; two at 56-57 Hz are
35-36 ms = 28 fps, which is the figure. Either the page wait costs more than two refreshes at 72 Hz, or the card
refreshed at ~57 Hz that day (EEPROM change since?). Resolve before rewriting that doc.

| where | today | opportunity or risk | est. port writes saved | confidence |
|---|---|---|---|---|
| `docs/l6_card_for_3d_2026_11_19.md:42, 125` | "one refresh at 56 Hz is 17.6 ms", target "under 17.6 ms a frame" | Should read 13.9 ms (72 Hz) or say which refresh the measurement was at; see above | n/a | M |
| `docs/worklist_detail.md:14` | L6 "frame < 17.6 ms" | 13.9 ms at 72 Hz; 27.8 ms for 36 fps | n/a | M |
| `docs/mach8_frame_rate_plan.md:51` | "refresh ~56 Hz; the bed gave 72 = its refresh" | Card 72-73 Hz; the bed's EEPROM is 56 Hz, so "the bed gave 72" contradicts the bed EEPROM too: check which EEPROM that run had | n/a | L |
| `docs/mach8_frame_rate_plan.md:407` | "Budget 16.6 ms a frame" (60 fps goal) | A 72 Hz refresh: 13.9 ms for a frame per refresh, 27.8 ms for 36 fps; 16.6 ms fits no whole number of refreshes | n/a | H |
| `docs/mach8_frame_rate_plan.md:425` V14, `562` Y3 | "72 Hz halves to 36"; "60, 56 or 72 Hz chosen to fit" | Correct; Y3's row (a register row for 60 Hz) is the lever, and the fork's 60 Hz EEPROM exists for the bed | n/a | H |
| `docs/mach8_frame_rate_plan.md:542, 546` | "13.85 ms at 72 Hz, 16.67 ms at 60 Hz" | Correct | n/a | H |
| `docs/next_session_2026_12_03.md:17-19, 37` | "BLOCKBEGIN 51-58 Hz ... BLOCKEND calls of 8 ms showed it ending early ... still ends early (calls 11-16.6 ms)" | Superseded by `worklist_done.md:72`: 72.0 Hz is one blank a call; short calls are timeslice jitter | n/a | H |
| `docs/captures/2026-12-02_x4_bed/README.md` (M8VBT paragraph) | "still ends early" | Same | n/a | H |
| `drivers/mach8_display/src/m8dd32.c:2597-2598` | Comment: "card: BLOCKEND returned in 8 ms, faster than the refresh", so two clear reads | The reasoning is the superseded one; the two-read test may still be right (an acknowledge can read clear mid-blank), but its stated cause is not. Alert only, not changed (CLAUDE.md comments rule) | 0 | M |
| `drivers/mach8_display/src/m8dd32.c:2484` | `M8DD_PAGE_TICKS` 18000 = "15 ms ... over a frame at 72 Hz" | Correct (13.9 ms) | n/a | H |
| `docs/captures/2026-11-07_shape/README.md:31-38` | A 60 Hz row is rebuilt only for the bed/test; "60 Hz costs fps until a frame fits 16.67 ms" | Consistent with 72 Hz as the card's setting | n/a | H |

Grep ("56 Hz", "60 Hz", "16.7 ms", "17.9 ms", "frame budget", "17.6") over `docs/`, the driver sources and
`tools/dos3d`: no frame budget derived from 56/60 Hz in `fb16.c`, `m8hw.c`, `screen.c`, `m8dd32.c`, `dd16.c`, `m8d3d.c`,
`tools/dos3d` (the only time constant is `M8DD_PAGE_TICKS`, correct). Other hits are 60 Hz EEPROM history
(`next_session_2026_10_12.md`, `contributor_input_ledger.md`, `hygiene_audit_2026_10_21.md`) and ATI INF row quotes;
not frame budgets.

## Finding 5: the 12-02 results and where else they apply

| result | reuse elsewhere | on `docs/worklist.md`? | est. port writes saved | confidence |
|---|---|---|---|---|
| X45 doubled-row copy (`m8dd32.c:818-831` in `m8dd_unlock` held-page sends; `3249-3422` `m8dd_dfr_flush`): a row equal to the row above goes as an engine copy, 7 writes against ~320 | Both 8 bpp DirectDraw paths use it. **Not in `fb16.c`** (16 bpp): a doubled frame (StretchDIBits 2x, windowed Doom) dithers each row by y & 3, so a copied row is wrong at odd y; only exact with a multiple-of-4 offset or flat rows. Not in `tools/dos3d` (no pixel sends; its only PIX_TRANS use is a read-back, `m8dos.c:1906`) | No line; X45 columns is on it (CLOCK_SEL) | n/a | H |
| X45 columns | Same row test for **columns** (no engine stretch, so each column is a 5-write column blit at ~0.6 us a pixel, M8COLS) | Yes (X45 columns) | n/a | M |
| X48 one-shadow per program (`[NAME.EXE] oneshadow`, `dd16.c:157-190`) | Default off, per program in `C:\M8D3D.INI`. Doom 95's INI line is on the card only (state section of the handoff); the bed INI had none, so the bed's Doom 640x400 run still ran two shadows (3,067 page-ins). A default-on test for 8 bpp programs that use two pages is not on the list | No | page-ins 480 -> 170 and 634,880 -> 327,680 B measured on pg640d; not writes | M |
| X49 640x400x8 mode (`8f5132fb`, `dd16.c`) | Same trick (a mode on the 640x480 timings, fewer lines shown) for 640x350, 320x200 pixel-doubled by the engine, and 320x240/400x300 (CLOCK_SEL /2, X45 columns) | No separate line; X45 columns carries the CLOCK_SEL half | n/a | L |
| M8FINE at idle priority | The old build made benches bimodal and the same bimodality shows at `mem_to_mem` with the idle build (card_noise, worklist "Bench noise"). Not yet checked: does the timer's `M8_ESC_FB16FINE` call (`fb16.c:2003`) hold the bus during a refine (a refine sends pieces over PIX_TRANS), so it is a bus load, not just CPU? | Yes (Bench noise) | n/a | L |

## Docs that are stale

Not edited.

| file:line | current text | suggested correction |
|---|---|---|
| `docs/next_session_2026_12_03.md:17-19` | "card BLOCKBEGIN 51-58 Hz, BLOCKEND 64-72 Hz ... a blank now ends only after two clear reads" | "card refresh 72-73 Hz; BLOCKEND 72.0 Hz (M8VBT, one blank a call); BLOCKBEGIN 51-69 Hz is the call rate" |
| `docs/next_session_2026_12_03.md:37` | "BLOCKEND still ends early (calls 11-16.6 ms)" | "BLOCKEND 72.0 Hz; the 8-16 ms calls are the wait to the next blank (`worklist_done.md:72`)" |
| `docs/next_session_2026_12_03.md:22, 41` | "X4 ... Card not run"; "Retro batch for 12-02 still owed" | X4 card run is in `worklist_done.md:74` (card_x4e); the retro is this file |
| `docs/captures/2026-12-02_x4_bed/README.md` (M8VBT line, "still ends early") | same | as above |
| `docs/l6_card_for_3d_2026_11_19.md:42, 125` | "one refresh at 56 Hz is 17.6 ms ... under 17.6 ms a frame" | "the card's refresh is 72-73 Hz: 13.9 ms; the 28.4 fps vsync-on figure fits two refreshes at ~57 Hz, not 72 Hz: unexplained" |
| `docs/worklist_detail.md:14` | "frame < 17.6 ms" | "frame < 13.9 ms (72 Hz), or 27.8 ms for 36 fps" |
| `docs/mach8_frame_rate_plan.md:51` | "refresh ~56 Hz; the bed gave 72 = its refresh. Unexplained" | "card refresh 72-73 Hz; the latch sets again while a blank lasts (explained 12-02)" |
| `docs/mach8_frame_rate_plan.md:407` | "Budget 16.6 ms a frame" | add "(60 Hz; the card refreshes at 72 Hz: 13.9 ms)" |
| `docs/worklist.md` D3 line | "strokes in the Windows driver built 12-02 ... open: a card run at 8 bpp" | Current. Add: GDI lines at 16 bpp never reach strokes (`fb16.c` draws them in RAM) |
| `docs/worklist.md` X2-X3 | X2 "create16 takes primary + back only"; no mention of fine pieces or flat copies | Add one line for the solid/`scan_sent` edge fix once built |
| `docs/mach8_levers.md:23, 48` and the other C6EE rows in the 12-02 retro's stale table | EXT_SHORT_STROKE "not card-measured", "diagonals only" | Still uncorrected as of 12-03; apply the 12-02 retro's table |
| `docs/retro_2026_12_02_card_findings.md` row `m8hw.c:611-637 m8_hw_line_fast` | "2-point H/V/45 line ... OPT 08h, CUR_X, CUR_Y, SSV = 4 (3 if OPT is known)" | Built as `m8_hw_line_fast` 12-02 with OPT written each call: 5 writes up to 30 px, not 4 |
| `docs/retro_2026_12_02_card_findings.md` Finding 1 row `m8dd32.c:73, dd16.c:48` | "`wait_vblank` is declared and never assigned" | `m8dd32.c:5410` assigns `m8dd_wait_vblank`; installed in `d2c0f9ca` |
| `drivers/mach8_display/src/m8dd32.c:2597-2598` (comment) | "BLOCKEND returned in 8 ms, faster than the refresh" | Alert only: reason superseded by `worklist_done.md:72`; decide whether the two-read test stays |

## Carry-overs worth a work-list line

1. **Solid fill and one-colour scanline fills over cut fine pieces** (`fb16.c` `m8_fb16_solid`, `m8_fb16_scan_sent`).
   The solid edit is in the working tree, uncommitted; the `scan_sent` check at 1352 is not. ~9,600 writes for a 200x120
   panel, ~52,800 for a 400x300 window; scan list 2,000-5,000. Confidence M for solid (same shape as X4), L for scanlines.
2. **Resolve the 28.4 fps vsync figure against 72 Hz** (one `M8D3DS` or `M8CUBE` run with vsync on, with the card's
   refresh read by M8VBT in the same boot). The 17.6 ms target in four docs rests on it; the answer sets the real frame
   budget (13.9 ms or 27.8 ms). No writes; changes the 3D target. Confidence L.
3. **Narrow `m8_fb16_send` widening to rows that carry a mark** (`fb16.c:603-607`). Up to ~3,000 writes for a text box on
   a refined desktop; check first whether the fingerprint already skips unchanged widened pieces. Confidence L.
4. **Flat H/V lines at 16 bpp as one engine fill** (`fb16.c`, OS_POLYLINE path): ~100 writes per 200-px rule, only where
   the colour dithers flat; needs a count of how many GDI lines at 16 bpp qualify first. Confidence L.
5. **Source with fine pieces and a flat colour: allow the copy** (`m8_fb16_any_fine` refusal, `fb16.c:972`): a scroll of a
   refined, empty background is 15,000-60,000 px sent today. Needs one read of how a fine piece of one colour differs
   from a coarse one. Confidence L.
6. **Default `oneshadow` for 8 bpp two-page programs** (`dd16.c:157-190`): page-ins 480 -> 170 and 310 KB measured on one
   program; it is per program and default off, so every other title runs two shadows. Saves RAM and page-ins, not writes.
   Confidence M.
