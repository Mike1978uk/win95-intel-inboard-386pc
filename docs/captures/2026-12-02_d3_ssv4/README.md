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
