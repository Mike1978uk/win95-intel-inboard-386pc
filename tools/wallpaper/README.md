# DirectXT wallpaper and the scripts that make it (`DXTWALL.BMP`)

An 800x600 desktop picture ("DirectXT" lettering over a rhomb pattern), plus small Python scripts that make
your own wallpaper, a tile, or a picture in the Mach8 driver's palette.

**Made by:** Ours.
**Status:** The scripts are shipped in the repo. The wallpaper files are the scripts' output; the painted
background that replaces them is part of the Mach8 driver preview ([`dist/mach8/`](../../dist/mach8/)).

## Install

1. Copy `DXTWALL.BMP` to `C:\WINDOWS`.
2. Control Panel, Display, Background.
3. Choose `DXTWALL` as the wallpaper.

Notes: works with any display driver. `DXTWPAL.BMP` is the same picture dithered into the Mach8 driver's
16-bit-colour palette (8-bit, 481,078 bytes against 1,440,054 bytes); choose it the same way.

## Remove

1. Display Properties, Background: set Wallpaper to (None).
2. Delete the BMP from `C:\WINDOWS`. (Not tested.)

## Files

| File | What it is |
|---|---|
| `DXTWALL.BMP` | the wallpaper, 800x600, 24-bit, 1,440,054 bytes: output of `make_wallpaper.py` |
| `DXTWPAL.BMP` | the wallpaper in the Mach8 driver's 16-bit palette, 8-bit, 481,078 bytes: output of `m8pal_wall.py` |
| `make_wallpaper.py` | draws the full 800x600 picture (gradient, rhomb tiling, lettering with outline and shadow, a subtitle); writes `DXTWALL.BMP` and a preview PNG |
| `make_tile.py` | makes a small repeating tile instead of the whole picture (three variants, `TILE<n>.BMP` and a preview) |
| `m8pal_wall.py` | dithers any picture into the Mach8 driver's 16-bit-colour palette as an 8-bit BMP |
| `pentagrid.py` | a model, in integer maths, of the pattern the driver paints; `export` writes the driver's lettering table |

## Make your own

Needs Python 3 with Pillow (`pip install pillow`). From the repository root:

```
python tools/wallpaper/make_wallpaper.py my_output_folder
python tools/wallpaper/make_wallpaper.py my_output_folder "YOUR TEXT" "Your subtitle" path/to/font.ttf
python tools/wallpaper/make_tile.py my_output_folder
python tools/wallpaper/m8pal_wall.py in.bmp out.bmp preview.png
```

- `make_wallpaper.py`: the output folder is created if missing; with no argument it writes to
  `tools/wallpaper/out`. The text, subtitle and font are optional and default to "DirectXT", the project
  subtitle and Arial Black (`C:\Windows\Fonts\ariblk.ttf`, a Windows path, so give a font on any other
  system). The lettering is 120 pixels high and centred, so a word much longer than "DirectXT" needs the
  `120` in the script's `truetype(FONT, 120)` call made smaller.
- `make_tile.py`: a Penrose pattern never repeats, so it cannot be a tile; "tumbling blocks" (three rhombs
  to a hexagon) can. The tile's sides are multiples of 4 so the driver's 4x4 dither lines up across tile
  edges, and Windows holds a tile at its own size, tens of KB against about 2.3 MB for the full picture on
  the 5160. Choose the tile BMP as the wallpaper and tile it.
- `m8pal_wall.py`: the palette must match the driver's table (`m8_fb16_tables`); change both together.
- `pentagrid.py`: `python tools/wallpaper/pentagrid.py export drivers/mach8_display/src/bglogo.h "YOUR TEXT"
  "Your subtitle"` rewrites the lettering the driver paints; rebuild the driver after it. Keep the text about
  as long as the default: the table lives in the driver's code segment.

## More

Background, the painted version, and what was not tested: [`features/wallpaper.md`](../../features/wallpaper.md).
Painted-background steps for the Mach8 driver: [`dist/mach8/README.md`](../../dist/mach8/README.md).
