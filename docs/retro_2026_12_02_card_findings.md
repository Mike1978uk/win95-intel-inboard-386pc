# Retrospective: three card findings of 2026-12-02

Static read of the code and docs; nothing built or run. Findings: (1) SUBSYS_STAT bit 0 is a VBLANK latch,
acknowledged by SUBSYS_CNTL bit 0; (2) EXT_SHORT_STROKE (C6EEh) reads its direction bits through LINEDRAW_OPT
bit 3 (DIR_TYPE); (3) a CMD write sets LINEDRAW_OPT's line bits (7:5, 3, 2) from its own. Evidence for the
findings: `docs/captures/2026-12-02_d3_ssv4/README.md`, `docs/mach8_levers.md:220`,
`next_session_2026_10_10.md:101` (finding 3 was measured on 10-10 by M8LOPT/M8LEND, not new today).

Write counts are port writes (7.64 us each on the card). Confidence: H = read from code, M = follows from code
plus a card measurement, L = needs a card run.

## Finding 1: SUBSYS_STAT bit 0 is a latched VBLANK

Result of the search: the latch is already the project's only vsync source. No code reads DISP_STATUS (02E8h)
or 3DAh for timing in the drivers or in `tools/dos3d`. Only the probes `tools/m8seq/M8FLIP*.ASM`, `M8VFLIP.ASM`,
`M8RAST.ASM` poll them. No code treats bit 0 as an enable: every 42E8h write is 900Fh/500Fh (reset, which
also acknowledges bits 3:0) or 0001h (acknowledge).

| where | today | opportunity or risk | est. writes saved | confidence |
|---|---|---|---|---|
| `drivers/mach8_display/src/m8hw.c:306-317` `m8_hw_wait_vblank` | Acknowledge, then read every ~84 us for up to 37 ms. Called only from `poly3d.c:241-243` (copy at blank) | Correct as is. Called inside a blank it returns at once (the bit sets again while the blank lasts), so "start of blank" is early by up to ~1.2 ms | 0 | H |
| `tools/dos3d/m8dos.c:616-660` `page_done`/`page_wait`; `m8cube32.c:680-712`; `m8dd32.c:2523-2560` `m8dd_page_wait` | Three copies of the same acknowledge / see-it-clear / see-it-set logic | Correct. Copies differ (m8dos tick fallback, m8dd feed marker); drift risk, no bug found | 0 | H |
| `m8d3d.c:1168` | Reads the latch (no ack) as a marker in the fed queue; the ack is queued with the flip | Correct | 0 | H |
| `m8dd32.c:73`, `dd16.c:48,351-353` | `wait_vblank` was declared and never assigned (`m8dd32.c:5410` assigns `m8dd_wait_vblank` since `d2c0f9ca`), so the DDHAL `WaitForVerticalBlank` callback is never installed; no `GetScanLine` either | DirectDraw then waits by its own means (the VGA's 3DAh, which is the VGA CRTC, not the 8514 CRTC that is displayed at 8 bpp). A HAL callback using the latch (ack, wait for 1; block-end: ack until it stays 0) is ~1 write + reads at 84 us spacing. Not verified what DX5's fallback does | 0 writes; fixes sync and saves 3DAh reads (5.7 us/B) | M |
| `m8hw.c:417-445` `m8_hw_set_palette` | DAC writes with no sync; 768 B is ~4.4 ms, longer than the ~1.2 ms blank | A start-of-blank sync would only trim the start of a palette load, not fit it in the blank | 0 | L |
| `tools/m8seq/M8FLIP.ASM:18`, `M8FLIP2/3.ASM`, `M8VFLIP.ASM:42`, `M8RAST.ASM` | Poll 02E8h bit 1 or 3DAh | Probes only; 02E8h reads cost ~100 us under Windows (`m8hw.c:305`) but these run in DOS. No action | 0 | H |
| VGA-half pages (X49 Doom 320x200) | Not using the latch | The latch runs while the VGA half drives the monitor, but at the 8514 CRTC's rate: `mach8_levers.md:205` counts 6,397-7,006 polls per 8514 frame against 5,019 for VGA. So it paces frames but does not lock a VGA flip to the VGA picture; 3DAh stays the VGA retrace | 0 | M |
| `mach8_frame_rate_plan.md:149-151` O12/O14 | Latch as a ~1 ms look; PIT re-phased from it | Still open. Today's result makes O14 possible with the 8514 half undisplayed, at the 8514 rate | n/a | L |

## Finding 2: EXT_SHORT_STROKE with DIR_TYPE = 08h

One write is two vectors, eight directions, length 0-15, extended data path. Setup is CUR_X, CUR_Y, one write per
two vectors, and LINEDRAW_OPT 08h once after the last CMD. `tools/m8seq/M8SSVT.ASM` (untracked, no result file
yet) prices it against LINEDRAW. Not measured in degree mode: pixels drawn for length L (its comment assumes L+1),
whether the second vector's first pixel repeats the first's last, whether a move vector (bit 4 clear) advances the
pen (M8SSV3 saw only "a move draws nothing"), and mono patterns through C6EE.

| where | today | opportunity or risk | est. writes saved | confidence |
|---|---|---|---|---|
| `tools/dos3d/m8dos.c:1659-1694` `m8_line` (callers: `m8dtest.c:110-113` only) | 7 writes (OPT 0, INDEX, 4 coords, OPT restore) + colour; header `m8dos.c:16` says 6 | Axis or 45-degree line of up to 16 px: CUR_X, CUR_Y, SSV = 3 (+ OPT 08h once per run). Longer, up to 32 px: 4. Clipping stays in software | 3-4 per eligible line | M |
| `tools/dos3d/m8show.c:651-663` `digit`, `677-692` `draw_hud` | One `m8_rect` (5 writes) per lit segment: 48 segments over ten digits, 4.8 on average; 8 digits per HUD frame is ~190 writes, ~230 with lamps | A 1-px stroke font as SSV paths: ~6-9 writes a digit against ~24. 2-px segments (today's look) double the strokes. Debug readout only | ~100-120 a HUD frame (of ~1,700 per frame, `l6_card_for_3d_2026_11_19.md:41`) | L |
| `m8dos.c:915-919`, `977-982`, `793-804`; `m8d3d.c:1239-1257`, `1284-1306`, `2096-2099`, `3293-3331` | Polygon and triangle edges: LINEDRAW, 5 writes for the first edge, 2 per further vertex | Not a fit: arbitrary slopes. Horizontal edges are already skipped (`m8dos.c:842`, `m8d3d.c:2081`) | 0 | H |
| `m8dos.c:1626-1651` `m8_hline`, `m8_rect` 1592 | SCAN_TO_X 3 writes; rect 5 | SSV is also 3 for a span of 16 px; no gain | 0 | H |
| `drivers/.../m8hw.c:611-637` `m8_hw_line_fast`; `m8hw.c:1773-1801` `m8_line_solid`; `screen.c:3216-3272` `m8_out_short` | GDI Polyline/LineTo: OPT, INDEX, 2 per point = 6 for a 2-point line (+ colour) | A 2-point H/V/45 line of up to ~31 px: OPT 08h, CUR_X, CUR_Y, SSV = 4 (3 if OPT is known; built 12-02 with OPT written each call: 5 writes up to 30 px). Needs the last pixel dropped (length n-2 for n pixels) and the share of such lines measured first | 2 per eligible line | L |
| `m8hw.c:1723-1768` `m8_hw_dash_fast`; `1815-1890` `m8_hw_polyline` | Dashed 2-point line: OPT, INDEX, x, y, PATT_INDEX, x, y = 7 (+ colour, bg) | H/V dashes up to ~31 px via C6EE: PATT_INDEX + CUR_X, CUR_Y, SSV. Mono pattern through C6EE is untested | ~2 per line | L |
| `m8hw.c:581-606` `m8_hw_fill_fast` (SetPixel, `screen.c:3507`) | 1x1 fill: CUR_X, CUR_Y, CMD = 3 | SSV is also 3; no gain | 0 | H |
| Glyphs, text, cursor (`m8hw.c` mono blits, `m8_hw_plane_mix`) | Bitmap fonts by mono expansion; software cursor by blits | Not strokes; no fit | 0 | H |
| FS3/Indy `CUSTOM.GRA` via m8dos (`fs3_gra_log_2026_11_18.md:11,17`) | 12.3 lines a frame at ~6 writes | Instrument lines may be H/V; share unknown. At most ~3 saved a line, ~35 a frame | <= 35 a frame | L |
| `m8cube32.c`, `m8d3d.c` DirectDraw 3D path | No lines drawn except polygon edges | See polygon row | 0 | H |

Where it would not help: general triangle edges and wireframe at arbitrary angles (LINEDRAW polylines stay at 2
writes a vertex), single pixels, spans, rectangles.

## Finding 3: CMD write sets LINEDRAW_OPT's line bits

CMD constants in use (`m8.h:186-192`, `m8dos.c:51`): FILL 40F3h, HOST_WRITE 53B1h, HOST_READ 53B0h, BLIT C053h/
C0F3h, PLANE_BLIT C0B3h. All have bit 2 and bit 3 clear, so any of them clears LAST_PEL_OFF and DIR_TYPE and
sets direction bits 7:5 (FILL leaves LINEDRAW_OPT's low byte as E0h plus POLY_MODE as it was). POLY_MODE (bit 1)
is not touched (`vid_ati_mach8.c:4826` in `86box_auto`).

Windows driver: no latent bug. Every LINEDRAW site writes OPT first and nothing caches it: `m8hw.c:630, 784,
1379, 1413, 1749, 1783, 1863`; `m8d3d.c:1250, 2075, 3165, 3257`. Between each OPT write and its LINEDRAW stream
there is no CMD write (checked `m8d3d.c:2075-2099`, `3165-3335`: the fills go by DEST_Y_END, the clear
`m8d3d_join_clear_part` comes after the streams). `m8dd32.c` draws no lines.

| where | today | opportunity or risk | est. writes saved | confidence |
|---|---|---|---|---|
| `tools/dos3d/m8dos.c:11-14` (header) and `1800` | States the engine rests with LINEDRAW_OPT last pixel off, "every path restores it". `1800` sets it and `1805` `q_rect` (CMD FILL) clears it at once | The invariant holds only until the next rect or clear, both CMD writes | 0 | H |
| `m8dos.c:968-989`, outline of a filled polygon when no plane path ran (`planes == 0`) | LINEDRAW writes with no OPT write; relies on the header's invariant, which a prior `m8_clear` or `m8_rect` has cleared, so segments end with the last pixel drawn | Possible bug. Replace mix: same pixels, no visible effect. Under XOR or blend (`poly_mix` set at `966`) the joints would draw twice. Not run; a bed probe with an XOR polygon outline answers it. Fix is one OPT write before the loop | 0 (adds 1 per batch) | L |
| `m8dos.c:1685,1691` `m8_line` | Writes OPT 0, then LAST_OFF after the line | The trailing write restores a state the next rect clears anyway; it protects only the `968-989` path above. Settle that path first, then the trailing write can go | 1 per line | M |
| `m8cube32.c:453` | Writes OPT LAST_OFF before the outline loop, unconditionally | Correct | 0 | H |
| `m8hw.c:629, 783, 1782, 1861` comments "not cached" | Each LINEDRAW call writes OPT | Correct, and costs 1 write a call. A flag set at the ~16 CMD sites (`m8hw.c:574, 605, 672, 1277, 1297, 1466, 1505, 1552, 1946, 2022, 2030, 2079, 2107`, `m8dd32.c`, `m8d3d.c:1219, 1622`) would let a run of lines skip it. An engine reset keeps LINEDRAW_OPT (`next_session_2026_10_08.md:136`). Wide change for 1 of 6 writes | 1 per consecutive line | M |
| Any future C6EE code | Needs 08h after the last CMD | Same rule; DIR_TYPE is lost on every CMD above | n/a | H |

## Docs that are stale or incomplete

Not edited.

| file:line | current text | suggested correction |
|---|---|---|
| `docs/mach8_levers.md:23` | "EXT_SHORT_STROKE ... implemented, **not card-measured**" | "card-measured 12-02 (M8SSV4): eight directions with LINEDRAW_OPT 08h, diagonals with 00h" |
| `docs/mach8_levers.md:48` | "EXT_SHORT_STROKE (C6EE) ... one probe" (open-probe list) | Remove or mark answered by M8SSV4; open item is cost (M8SSVT) |
| `docs/mach8_card_coverage.md:227` | "implemented; not card-measured" | "ok/card for direction (M8SSV4); cost, pixel count per length, move vectors and patterns not measured" |
| `docs/mach8_card_coverage.md:208` | LINEDRAW_OPT row has no CMD coupling | Add: a CMD write sets bits 7:5, 3, 2 (M8LOPT, 10-10); relevant to DIR_TYPE |
| `docs/mach8_card_coverage.md:40` | SUBSYS_STAT "partial: VBLANK" | Add: bit 0 is a latch, set at every vblank (also with the VGA half displayed), cleared by SUBSYS_CNTL bit 0, set again while the blank lasts |
| `docs/mach8_driver_design.md:184-185` | "Ruled out by measurement: ... EXT_SHORT_STROKE (diagonals only, M8SSV3)" | Remove from the ruled-out list; DIR_TYPE (12-02) |
| `docs/mach8_unused_silicon_audit.md:13` | "only four diagonals ... Drop, unless LINEDRAW_OPT changes it (untested)" | It does (M8SSV4); status: lever, cost unmeasured |
| `docs/open_items_review_2026_11_17.md:97` | "Card does 45 degree only (M8SSV3) \| Low \| Close" | Reopen; same row's 9EE8 entry (line 88) applies to C6EE too |
| `docs/silicon_for_d3d_2026_11_09.md:79` | "EXT_SHORT_STROKE C6EE: card does 4 diagonals only" | "eight directions with LINEDRAW_OPT 08h (M8SSV4)" |
| `docs/mach8_frame_rate_plan.md:213-214` | Ruled out: "EXT_SHORT_STROKE C6EE (diagonals only)", "LINEDRAW_OPT bit 3" | Both answered 12-02: bit 3 is DIR_TYPE and decides C6EE's directions |
| `docs/mach8_3d_research.md:126` | "C6EE follows the guide, not the card." | The model follows DIR_TYPE and equals the card (`bed run d3_m8ssv4_fix`) |
| `docs/next_session_2026_10_17.md:25` | "EXT_SHORT_STROKE draws only diagonals" | Dated handoff; leave, or add "(see 12-02 correction)" |
| `docs/mach8_frame_rate_plan.md:51` | "V V_BLANK latch, looked at every 1 ms: 170 per s ... not one per frame ... Unexplained" | Explained: the bit sets again for as long as a blank lasts (~1.2 ms), so a 1 ms look without an acknowledge between hits counts one blank 2-3 times |
| `docs/mach8_pr_draft.md:45` | "SUBSYS_STAT's monitor-ID and vblank bits differ" | The vblank latch was fixed in the model 12-02 (`worklist_done.md:5`); only monitor ID remains |
| `tools/dos3d/m8dos.c:16` | "line 6" | 7 writes as coded (M8SSVT arm 6 also says 7) |

`docs/mach8_levers.md:197-201` and `214-219` are history preceding the 12-02 correction at line 220; left out
as corrected.

## Top 5 actions, cheapest first

1. **Correct the docs above** (15 lines, no run). Stops three documents steering the next session away from
   C6EE and one from a "latch unexplained" dead end.
2. **Bed probe for the `m8dos.c` outline path** (finding 3): an XOR polygon with `planes == 0` after an
   `m8_clear`. If joints double, write OPT LAST_OFF before the loop at `968-989` and fix the header
   (`m8dos.c:11-14`); then drop the trailing write in `m8_line`. Bed pixels only.
3. **Run `M8SSVT` on the card**, with four arms added: pixels per length in degree mode, the pair's junction
   pixel, move-vector pen advance, a mono pattern through C6EE. One sitting; it gates every item below.
4. **Count line shapes in the Windows driver** (H/V/45-degree share and length of 2-point lines from
   `m8_stats`/Output calls), no card needed. If a third or more qualify, add an SSV branch to
   `m8_hw_line_fast` (4 writes against 6) and an OPT-dirty flag set at the CMD sites.
5. **Install DirectDraw `WaitForVerticalBlank` (and `GetScanLine` if it fits) from the latch** in
   `m8dd32.c`/`dd16.c`. First confirm what DX5 does without the callback; one DirectDraw bed run for pixels,
   one card run to see the wait is the 8514's blank.
