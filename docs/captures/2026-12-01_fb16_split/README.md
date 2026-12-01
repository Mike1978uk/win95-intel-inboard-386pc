# 16 bpp box split: built, card-tested, not kept (2026-12-01)

Lead from VideoWin (`captures/2026-12-01_videowin_bed/`): a bordered `Rectangle()` at 16 bpp is not one
colour, so `m8_fb16_flush` sent it whole as pixels. The split (`fb16_split.patch`, on 4bc4f87): a dirty
rectangle that is not one colour is scanned once; the tallest stack of rows sharing one longest one-colour run
is the box; if at least half the rectangle, it goes as `m8_fb16_solid` and the four pieces round it as fills or
pixels. Code in `M8DD_TEXT` (cold) plus a far wrapper; `_TEXT` 65,273 -> 65,417.

| Run | Pixels | Geomean B/A | Worst | Best |
|---|---|---|---|---|
| Bed, vs `b16base` (`bed_compare.txt`) | same, FB16CHK 0 | 0.836 | text_sys 0.42 | dstinvert 1.66 |
| Card `card_splt2` vs `card_cwb1,2` (`card_compare.txt`) | same | 0.915 | stretch_dib 0.47, fill_hatch 0.49, bmp_card 0.59 | dstinvert 2.80, fill_xor 1.59 |
| Card control `card_cwd1` (m8cw, unchanged) vs `card_cwb1,2` | same | 1.015 | - | - |

Why it loses (reading, not measured): `m8_fb16_send` already skips 32-pixel pieces whose fingerprint is
unchanged, and M8BENCH redraws the same bitmaps and text in place, so most of that was sending nothing. The
split fills its box every time and sends its border pieces whole (under `M8_FB16_HASH_MIN`, no fingerprint),
replacing near-nothing with a fill plus four sends. It wins only where the content really changes each time
(XOR fills, inverts).

Kept as a lead, not built: split only the rows the fingerprints say changed, so the skip stays in front.
Also: the bed's verdict (slower) was right; the guess that the bed misprices this change was wrong.

Card restored to `m8cw.drv` (control run above ran on it); bed back on `m8pcl.drv`.

## Second design, kept: split behind the fingerprints (M8FP)

The box is looked for only in a group of rows the fingerprints already found changed (`m8_fb16_emit` in
`m8_fb16_send`): unchanged content stays skipped, the box goes as `m8_fb16_solid_core`, the rest from the band.
A group whose middle row has no run over half its width costs one row read. `m8_fb16_refine` moved to the cold
segment to make room (`_TEXT` 65,273 -> 64,873).

| Run | Pixels | Geomean B/A | Notes |
|---|---|---|---|
| Bed `b16fp` vs `b16base` | same, FB16CHK 0 | 0.999 | losses gone |
| Card `card_fp2` vs `card_cwb1,2` + `card_cwd1` (`card_fp_compare.txt`) | same | 1.018 | dstinvert 1.41; bmp_card 0.94 |

The XOR-fill gain of the first design (1.59) did not carry over (0.99): to tune next. The card runs M8FP.DRV.
