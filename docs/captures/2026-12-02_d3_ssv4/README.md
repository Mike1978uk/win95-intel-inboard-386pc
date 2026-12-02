# D3: EXT_SHORT_STROKE and LINEDRAW_OPT DIR_TYPE - 2026-12-02

`tools/m8seq/M8SSV4.ASM`: M8SSV3's 18 cases twice, LINEDRAW_OPT (A2EEh) 00h then 08h. Card run from the
DOSNET boot (V9x DOS agent 0.20.1).

| file | what |
|---|---|
| `5160_M8SSV4.BIN` | the card |
| `bed_M8SSV4.BIN` | `86box_auto` before the fix (forces DIR_TYPE = degree) |

- **LINEDRAW_OPT 08h: eight directions**, 0-315 degrees, as the guide's IBM SSV. Bed = card.
- **LINEDRAW_OPT 00h: octant bits** (7 YDIR, 6 YMAJOR, 5 XDIR); with no Bresenham terms every vector is a
  diagonal. Arm 0 = M8SSV3 byte for byte. The guide (9-22) says DIR_TYPE applies to short stroke vectors.
- Model fix: take DIR_TYPE from LINEDRAW_OPT. Bed run `docs/captures/2026-10-10_a6/d3_m8ssv4_fix/` = card, all 36.
- EXT_SHORT_STROKE is a lever: one write, two vectors, eight directions, extended data path, after one
  LINEDRAW_OPT write. Its cost against SHORT_STROKE (9EE8h) is not measured.

## Cost and details, same day (DOSNET runs)

- **M8SSVT** (`5160_M8SSVT.BIN`, 20,000 a arm, BIOS ticks): one write ~5.5 us net. A stroke pair (18 px)
  costs one write, 9EE8h and C6EEh alike: the engine keeps up. CUR_X + CUR_Y + C6EE 13.7 us; LINEDRAW
  (5 writes) 19.2; m8dos `m8_line` (7) 27.5. A primitive's cost here is its write count.
- **M8SSV5** (`5160_M8SSV5.BIN`, card = bed): length n draws n+1 pixels, n with LAST_PEL_OFF (LINEDRAW_OPT
  0Ch); the pen ends on the end point, so a corner shares its pixel; a move vector moves the pen its
  length and draws nothing.
- **M8COLS** (`5160_M8COLS.BIN`, card = bed): a 1-pixel column blit keeps MAJ/MIN_AXIS, so 5 writes a
  column (CUR_X, CUR_Y, DESTX, DESTY, CMD); CUR_Y and DESTY move after each blit, so 3 writes do not
  work. Timing at N 20,000 (`5160_M8COLS_n20k.BIN`): 38.4 us a 64-high column with 7, 5 or 3 writes,
  76.9 at 128 high: **engine-bound, ~0.6 us a pixel**; the writes overlap the copy. 5 writes still frees
  bus and CPU. A 320-column view averaging 100 rows: ~19 ms of engine time a frame, CPU free meanwhile.
- **First use: M8SHOW's HUD digits** as strokes (`m8_strokes` in m8dos; 25 vectors a digit, any digit).
  Bed A/B, `docs/captures/2026-12-02_d3_hud/ab/run/`: 1,450 -> 1,357 writes a frame (-93, 6.3%); the
  grab decodes every digit exactly (`../2026-12-02_d3_hud/run/M8SHOW.RAW`).
- Tried and reverted: writing m8dos dither-tile sizes once a run. Tiles are 384x512, so at 640x480 no two
  tiles in a row match: 0 writes saved (M8DTEST card 918 = 918, screens identical).
- LINEDRAW_OPT (M8LDO, card, `5160_M8LDO.BIN`): LAST_OFF kept across a DEST_Y_END fill and a SCAN_TO_X
  span; a CMD write resets it (x 108 drawn), as the control without LAST_OFF.
