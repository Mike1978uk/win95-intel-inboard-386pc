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

## As built (12-01 evening)

The driver paints in `fb16.c`, before a rectangle is sent: `[display] bgpaint=1` in `SYSTEM.INI` turns it
on, and the desktop colour must be **RGB(255, 0, 255)** (Control Panel > Display > Appearance > Desktop).
The arithmetic is in `drivers/mach8_display/src/bgpaint.h`, the lettering in `bglogo.h` (made by
`tools/wallpaper/pentagrid.py export_c`). Cost: a few KB of code and the lettering's 8 KB in `M8DD_TEXT`.

- **Why magenta.** The DIB Engine fills a brush it cannot hold exactly in 5-6-5 with a 4x4 dither in RAM.
  RGB(33, 65, 33) left about 1 pixel in 16 at the magic value (the rest stayed green); RGB(32, 64, 32) and
  RGB(64, 0, 64) left none. Channels at 0 or 255 are always exact. The card's own 256-colour dither of the
  16 bpp frame is separate and expected: the bitmap wallpaper went through it too.
- **Two hooks.** A flush whose first pixel is magic, and `m8_fb16_scan_sent`: USER fills the desktop's
  update region as scanlines, and a one-colour scan the palette holds goes to the engine as spans without a
  flush. A magic scan is painted over its whole box (its corner need not be in the region).
- **A run at a time.** The colour changes only where one of the five projections enters or leaves an edge
  or crosses a whole number, about every 12 pixels; `m8_bg_next` gives the distance, so the colour is worked
  out once a run. `tools/fb16test/bgpaint_test.c` checks it against every pixel computed from scratch (600
  whole rows, 20,000 partial rows with other pixels in them); a broken step fails it at row 0.
- **Re-exposed desktop** goes from the background store (card copies by fingerprint), as the bitmap did.

| Run | Pixels | Geomean B/A | Note |
|---|---|---|---|
| Bed `bg7_on1` vs `lk_head1` | same, 36/36 | 1.032 | `draw_icon` 35.5 and `scr_to_mem` 969: inside this tree's spread without the paint (35.6-41.9, 948-1063) |
| Card `card_x411` (`M8X41.DRV`) vs `card_seg1,2` | same, 36/36 | 1.039 | `text_sys` 0.68: the first test, run while the fine dither resends the painted desktop after the restart; a plain desktop costs that pass little. `setpixel` 0.93 |

Owner, on the card: looks as the preview, start-up sound clean (a stutter heard on the bed that evening was the bed's). Card set up 12-01: `[display] bgpaint=1` (original `SYSTEM.INI` kept as `C:\WINDOWS\SYSTEM.X41`), desktop RGB 255 0 255, no wallpaper. Not yet measured: M8MEM on the card against the 2.3 MB the bitmap cost; the gradient's faint bands (64 steps a screen); the one-off illegal-instruction trap in a bed boot (`86box.log`, `0117:B929`), not seen again.
