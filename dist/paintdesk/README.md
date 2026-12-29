# Painted Desktop: patterned wallpaper from 38 KB (`PAINTDSK.EXE`)

![The program's window](../../features/images/paintdesk_window.png)

Choose a pattern, colours and, if you like, your own words; see it in the preview; press **Use this wallpaper**. Windows then
shows it as an ordinary wallpaper. Nothing stays running.

A pattern without text is stored as a narrow strip the height of the screen, which Windows repeats across it. At 800x600 that is 38 KB
of memory at 256 colours and 75 KB at 65,536, where a picture of the whole screen takes 469 KB and 938 KB.

**Made by:** Ours. The idea, the choice of patterns, colours and text, and the preview: the project's owner.
**Status:** Preview. Windows 95. Tested on an IBM 5160 with an ATI Mach8 at 65,536 colours, and in 86Box with a Mach32, Tseng ET4000AX and
Trident TVGA 8900D at 256 colours and a plain VGA at 16; on an Oak OTI-067 only one wallpaper was tried
([results](../../docs/captures/2026-12-29_painted_desktop/README.md)). It uses only standard Windows drawing, so other cards should work: tell us.

![The patterns](../../features/images/paintdesk_patterns.png)

## Install

1. Copy `PAINTDSK.EXE` and `PAINTDSK.INI` to a folder on the hard disk, for example `C:\PAINTDSK`.
2. Run `PAINTDSK.EXE`.

## Use

| Choice | |
|---|---|
| Pattern | 14. Lattice, Penrose tiles and Fractal do not repeat, so they always take a whole screen's memory; the window says how much |
| Size | small, medium or large pattern (not for Plain and Fractal) |
| Colours | nine schemes, or your own top and bottom colour |
| Text | none, small in the corner, or large. With text the picture is the size of the screen |

- `PAINTDSK set` draws the last choice again without the window. Use it after changing the screen's size or number of colours.
- `PAINTDSK back`, or **Previous wallpaper**, returns to the wallpaper from before the first use.
- Drawing and setting it takes 2 seconds on the 5160 for a pattern that repeats, 7 to 16 with text, 23 for the fractal. That happens once.
- On a 16-colour screen the picture is made from dots of those 16 colours, and Clouds visibly repeats.
- The font is `Arial Black` if you have it, else what Windows picks; another can be named in `PAINTDSK.INI`.

With our Mach8 driver at 65,536 colours, its own [painted background](../mach8/README.md) uses no bitmap at all: the better choice there if
you want the lettering.

## Remove

1. `PAINTDSK back`.
2. Delete the folder and `C:\WINDOWS\PAINTDSK.BMP`.

## Files

| File | md5 |
|---|---|
| `PAINTDSK.EXE` | `036bda4f2e482ab016f95f015a78792c` |
| `PAINTDSK.INI` | your choices are kept here |

Source: [`drivers/paintdesk/`](../../drivers/paintdesk/).
