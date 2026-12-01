# X41: the desktop background painted by the driver (2026-12-01)

Owner, 12-01: the 800x600 `DXTWALL.BMP` costs **~2.3 MB** on the 5160 (card M8MEM, committed 14.01 -> 11.67 MB
and swap in use 6.28 -> 4.42 MB with it removed; one reading each, different uptimes). Windows holds the loaded
24-bit DIB and the 16 bpp copy. Goal: the same look for ~14 KB. Interim: `tools/wallpaper/make_tile.py`
(TILE2, 128x224, ~86 KB held).

## Design

1. **Trigger: a magic desktop colour.** Display Properties sets the desktop to one 5-6-5 colour nothing else
   uses. A solid fill of exactly that colour at 16 bpp (`m8_fb16_solid` and the paths that reach it) paints
   the background instead: the pattern goes into the RAM frame buffer, so RAM and card agree and FB16CHK
   holds, and the fingerprints send only what changed.
2. **Aperiodic shapes, computed, not stored.** De Bruijn's pentagrid: five integer projections of (x, y)
   give the P3 rhomb a pixel lies in; its type and centre height pick the shade (the wallpaper's night blue
   to teal gradient), distance to a grid line draws the edge. Fixed point only; no tables beyond five
   (cos, sin) pairs.
3. **Lettering.** A 1-bit mask of "DirectXT" and the subtitle (~14 KB) as a driver resource: loaded on
   demand, pageable. Shaded per pixel by the same gold-to-orange gradient as `make_wallpaper.py`.
4. **Cost of repaint.** The background store (`m8_fb16_bg*`) keeps card copies of shown background pieces,
   so a re-exposed desktop is an engine copy; the computed paint runs when a piece is first shown or the
   store was emptied.

## Open before code

- Per-pixel cost on the card: measure the pentagrid inner loop (cycles a pixel) with M8TIME before relying
  on full-screen repaint speed.
- Explorer's icon labels: with no wallpaper they are drawn opaque in the desktop colour through
  ExtTextOut, not a solid fill; their boxes would show the magic colour unless that path maps it too.
- Which entry points carry USER's desktop fill at 16 bpp (PatBlt PATCOPY with the desktop brush; Output
  rectangles): confirm on the bed with the trace build before hooking.

## Test

Bed then card: M8MEM committed/swap against `DXTWALL.BMP` and against none; FB16CHK 0 after full refine;
M8BENCH pixels equal in all tests (no bench fill uses the magic colour); a desktop repaint timed by eye
and by M8TIME.
