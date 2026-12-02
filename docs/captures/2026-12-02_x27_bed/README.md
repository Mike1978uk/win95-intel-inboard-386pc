# X27: the bed's polygon fill drew nothing - 2026-12-02

`M8DTEST tileprobe` in the DOS bed `vm_6695_w2`, `86box_auto` build.

| run | top-left mesh, background pixels inside |
|---|---|
| `run/` - model as of `26fd9ec4c` | 261,924 (of 264,000: no fills) |
| `fix1/` - with the fix below | **0**, and the 18 tileprobe lines match the card's (`2026-11-19_join_card/RB.TXT`) except the bench timings |

## Cause

The fill was innocent. A one-line diagnostic at the fill blit (`MACH8_POLYLOG`, `polylog/86box.log`)
showed correct registers (source x 640, pitch 1024, scissors 0-1023) and **no outline bits in the
scratch**: `scratch_hits=0` on every fill.

m8dos draws the outlines with LINEDRAW (FEEE) and LINEDRAW_OPT bit 1 set. The guide (REG688000-15,
LINEDRAW_OPT) defines bit 1 as POLY_MODE, a polygon boundary line. The model's direct-linedraw path
read it as a fill toggle instead: read the source, write only while "filling". On an empty scratch
that wrote nothing.

## Fix

Direct linedraw on the Graphics Ultra now treats POLY_MODE as the 8514/A path's measured boundary
draw already does: no source read, the last pixel of each scan line written, X clamped to the left
scissor. With the fix: `scratch_hits` 79-128 per fill, one or two per row.
