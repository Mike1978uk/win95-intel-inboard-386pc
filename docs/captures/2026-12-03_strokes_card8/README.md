# GDI short strokes on the card at 8 bpp - 2026-12-03

Card switched to 800x600x8 (`C:\BPP.REG`, 16 bpp settings backed up to `C:\V9XREMOTE\BPP16.REG` and restored after).
Control `card_s8c1` = `7ee0ab1b` (before d2c0f9ca); `card_s8n1` = HEAD with strokes (`m8_hw_line_fast`).

Result (`M8BENCH_compare.txt`): `lines` pixels DIFFER, every other test same; lines 0.97x, lines_hv 0.97x,
rubber_band 0.95x, rectangle 0.96x; geomean 0.989. The bed (86Box model) drew the same pixels as LINEDRAW in all
36 tests, so the card and the model disagree on EXT_SHORT_STROKE as the GDI path drives it (two vectors a write,
a zero byte padding an odd count, LAST_PEL_OFF + DIR_TYPE). Which pixels differ is not measured.

Action: GDI strokes switched off (`M8_GDI_STROKES 0`, m8hw.c); no gain to keep them for. M8SHOW's HUD strokes
(DOS, card-verified) are unaffected.

## Probes, same day (card DOSNET boot, bed `vm_6695_w2` on fork `auto-irq9`)

- **M8SSV6** (`tools/m8seq/M8SSV6.ASM`, cases from `M8SSV6_GEN.py`, compare `m8ssv6_cmp.py`): 44 polylines -
  eight directions x lengths 1/3/15/16/20 and four corners - by LINEDRAW (OPT 04h) and by strokes exactly as
  `m8_hw_line_fast` sends them (OPT 0Ch, CUR_X/CUR_Y, two vectors a word, 00h pad). Card = bed byte for byte, and
  strokes = LINEDRAW in all 44 (`../2026-12-02_d3_ssv4/5160_M8SSV6.BIN`, `../2026-10-10_a6/ssv6_bed/`).
- **M8SSV7**: LINEDRAW, ten-vector strokes, LINEDRAW, strokes, with and without idle waits between them: same
  540 pixels either way (`5160_M8SSV7.BIN`). No race on the LINEDRAW_OPT write.
- So the strokes are right in isolation; M8BENCH `lines` (hash 6fd0736c in every 8 bpp card run since 10-10, 93176798
  with strokes) differs through state left by other Windows drawing. Next, if wanted: an 8 bpp SCRGRAB of `lines`
  with and without strokes to find the differing lines (two card cycles). Gain at stake: 2 writes per short H/V/45
  line, 8 bpp only.
