# Painted Desktop on the 5160 and in the bed, 2026-12-29

`PAINTDSK.EXE` md5 `036bda4f2e482ab016f95f015a78792c` unless said otherwise. Times from `test/pdtime.c`.

## The real 5160: Mach8, our driver, 800x600 at 65,536 colours

All four pictures look right ([pictures](5160_mach8.png)). Its own desktop, which our Mach8 driver paints without a bitmap, came back
with the same settings each time.

| Whole-screen repaint, ms | first | second | Drawing and setting it, once |
|---|---|---|---|
| Painted by the driver (what is there now) | 3963, 3532 | 2097, 1794 | |
| Penrose tiles, large text | 3052 | 1179 | 7.3 s |
| Fractal, small text | 3025 | 508 | 23.0 s |
| Cubes, no text | 3102 | 538 | 1.8 s |
| Lattice, large text | 3434 | 505 | 15.6 s |

Memory for the bitmap, from its size, not measured: 75 KB for Cubes, 938 KB for the other three.

An earlier build took 16 s to set even a small pattern. 12 of them (measured in the bed) were Windows telling every program that a setting
had changed; the program no longer asks for that.

## In 86Box

| Card | Result |
|---|---|
| Mach8, our driver, 65,536 colours | patterns, window, preview and text work |
| Mach32, ATI's driver, 640x480 at 256 colours | works ([picture](mach32_256_colours.png)). A program that takes all 256 colours changes the desktop while it runs; after it closes only the clock differs ([picture](mach32_colours_taken_and_given_back.png)) |

Tseng ET4000AX, Trident TVGA 8900D, plain VGA and Oak OTI-067: [other cards](other_cards.md).

The Mach32 pictures are the same with our old and our updated 86Box fork, clock and tray apart.

On the build PC a repeated strip equals the whole screen for all 14 patterns, 3 sizes and 4 screen sizes (`build.ps1 -Test`).

`picture_wallpaper_16_colours.png` is the old 256-colour picture wallpaper on a 16-colour screen, for comparison.

## Not tested

Windows 98 and later, screens with 24 or 32 bits a pixel, a full disk, the Mach32 card itself.
