# GDI short strokes on the card at 8 bpp - 2026-12-03

Card switched to 800x600x8 (`C:\BPP.REG`, 16 bpp settings backed up to `C:\V9XREMOTE\BPP16.REG` and restored after).
Control `card_s8c1` = `7ee0ab1b` (before d2c0f9ca); `card_s8n1` = HEAD with strokes (`m8_hw_line_fast`).

Result (`M8BENCH_compare.txt`): `lines` pixels DIFFER, every other test same; lines 0.97x, lines_hv 0.97x,
rubber_band 0.95x, rectangle 0.96x; geomean 0.989. The bed (86Box model) drew the same pixels as LINEDRAW in all
36 tests, so the card and the model disagree on EXT_SHORT_STROKE as the GDI path drives it (two vectors a write,
a zero byte padding an odd count, LAST_PEL_OFF + DIR_TYPE). Which pixels differ is not measured.

Action: GDI strokes switched off (`M8_GDI_STROKES 0`, m8hw.c); no gain to keep them for. M8SHOW's HUD strokes
(DOS, card-verified) are unaffected.
