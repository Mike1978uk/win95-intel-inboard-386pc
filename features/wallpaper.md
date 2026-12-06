# The DirectXT wallpaper, and a desktop background that costs almost no memory

A generated 800x600 desktop picture ("DirectXT" lettering over an aperiodic rhomb pattern), the scripts that make it, and a second route where the display driver paints the same look itself. The scripts are small and reusable for any lettering, any size, and any 8-bit or 16-bit desktop.

**Status:** The scripts are shipped in the repo. The painted background is part of the Mach8 driver preview ([`dist/mach8/`](../dist/mach8/)); it ran on the real 5160 and in 86Box.

## Download

| | Files |
|---|---|
| Wallpaper | [DXTWALL.BMP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/DXTWALL.BMP) · [BGPAINT.REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/BGPAINT.REG) |
| Make your own | [make_wallpaper.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_wallpaper.py) · [make_tile.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_tile.py) |

How to use them: [Make your own wallpaper](#make-your-own-wallpaper) and [the painted background](#the-painted-background-no-file-at-all) below.

![The generated wallpaper at 800x600](images/DXTWALL.png)

*Output of `make_wallpaper.py`, unchanged. The driver's painted version, captured in 86Box, is [here](../docs/captures/2026-12-01_x41/bed_painted_fine_owner.png).*

## The problem

A wallpaper is the largest picture on the screen, and on this machine its pixels cross an 8-bit bus. Windows also holds the loaded bitmap in RAM: on the 5160 an 800x600 wallpaper cost about 2.3 MB of memory (committed memory went from 14.01 to 11.67 MB with it removed, one reading each at different uptimes, per [the design note](../docs/x41_painted_background_2026_12_01.md)). On a machine with 5 MB that is a large share. Sending it is slow too: a pixel through the engine costs 3.82 us a byte on the real card, so 480,000 pixels is about 1.8 s (arithmetic from [that measurement](../docs/captures/2026-11-06_probes/README.md)).

## What we built

| Piece | What it does |
|---|---|
| [`make_wallpaper.py`](../tools/wallpaper/make_wallpaper.py) | Draws the full 800x600 picture: gradient, Penrose-style rhomb tiling, shaded lettering with outline and shadow, a subtitle. Writes a 24-bit `DXTWALL.BMP` and a preview PNG |
| [`make_tile.py`](../tools/wallpaper/make_tile.py) | Makes a small repeating tile (three variants) instead of the whole picture |
| [`m8pal_wall.py`](../tools/wallpaper/m8pal_wall.py) | Dithers any picture into the Mach8 driver's 16-bit-colour palette as an 8-bit BMP |
| [`pentagrid.py`](../tools/wallpaper/pentagrid.py) | A model, in integer maths, of the pattern the driver paints |
| Painted background (`bgpaint=1`, [`BGPAINT.REG`](../dist/mach8/BGPAINT.REG)) | The driver paints the pattern and lettering itself, so no wallpaper file is loaded |

## Make your own wallpaper

Needs Python 3 with Pillow (`pip install pillow`). From the repository root:

```
python tools/wallpaper/make_wallpaper.py my_output_folder
```

The folder is created if missing; with no argument it writes to `tools/wallpaper/out`. It writes `DXTWALL.BMP` (24-bit, what Windows 95 loads) and `DXTWALL.png` (preview). Run on 2026-12-06 it wrote a 1,440,054-byte BMP.

To put your own words on it, give them on the command line:

```
python tools/wallpaper/make_wallpaper.py my_output_folder "YOUR TEXT" "Your subtitle" path/to/font.ttf
```

Each of the last three is optional; left out, you get "DirectXT", the project subtitle and Arial Black
(`C:\Windows\Fonts\ariblk.ttf`, a Windows path, so give a font on any other system). The lettering is
120 pixels high and centred, so a word much longer than "DirectXT" needs the `120` in the script's
`truetype(FONT, 120)` call made smaller. The picture is 800x600 (`W, H` at the top of the script); the
gradient colours are the `top, bottom` pair in `main()`.

Use Windows' Display Properties, Background, Browse to select the BMP.

## Make it cost tens of KB

`make_tile.py` explains the trade in its own header: a Penrose pattern never repeats, so it cannot be a tile, but "tumbling blocks" (three rhombs to a hexagon) can. The tile's sides are multiples of 4 so the driver's 4x4 dither lines up across tile edges. Windows holds a wallpaper at its own size, so a tile costs tens of KB where the full picture cost about 2.3 MB. The script's output, run 2026-12-06:

| Tile | Size | File | Held at 16-bit colour |
|---|---|---|---|
| TILE1 | 64x112 | 7,238 B | about 21,574 B |
| TILE2 | 128x224 | 28,774 B | about 86,118 B |
| TILE3 | 96x168 | 16,198 B | about 48,454 B |

```
python tools/wallpaper/make_tile.py my_output_folder
```

It writes `TILE<n>.BMP` (8-bit) and a preview of the tile repeated over 800x600:

![TILE2 repeated across 800x600](images/tile2_preview.png)

In Display Properties choose the tile BMP as the wallpaper and tile it. `m8pal_wall.py in.bmp out.bmp preview.png` goes the other way for any picture: it dithers into the driver's 16-bit palette so the desktop shows its pixels as they are, 480 KB at 800x600 against 1.44 MB for 24-bit (from the script's header). Its palette must match the driver's table; the script says to change both together.

## The painted background (no file at all)

At 16-bit colour and 800x600 the driver paints an aperiodic pattern (de Bruijn's pentagrid, blue to teal) with the lettering over every desktop pixel in magenta. The README gives about 2.3 MB of memory saved and a few KB of driver code and data used ([dist README](../dist/mach8/README.md)). The method ([design note](../docs/x41_painted_background_2026_12_01.md)):

- The desktop colour is set to magenta (255 0 255) in [`BGPAINT.REG`](../dist/mach8/BGPAINT.REG). The driver treats a solid fill of that colour as "paint the background here". Magenta is always stored exactly at 16-bit colour; another colour would be dithered and only some pixels would match.
- The pattern is computed from five integer projections of each pixel, not stored. The lettering is a 1-bit mask of about 14 KB.
- A card-side copy of shown background pieces makes re-exposing the desktop an engine copy, not a recompute.

To turn it on: 16-bit colour at 800x600, `bgpaint=1` under `[display]` in `SYSTEM.INI`, import `BGPAINT.REG`, wallpaper set to (None), restart. Full steps: [dist README](../dist/mach8/README.md). `M8FINE.EXE` makes it look better by resending still areas with a finer dither.

## Why it matters on an 8-bit bus

The cheapest pixel is the one never sent. A wallpaper is redrawn whenever a window uncovers it; a stored bitmap pays the bus and the RAM each time, a tile pays a fraction, and a painted background computed once and kept on the card pays almost nothing. The same idea is the project's rule for every display change: keep data on the card and send commands ([Mach8 driver](mach8-driver.md)).

## Not done yet / not tested

- The 2.3 MB figure is one reading each way on the real card. The design note, written before the build, lists per-pixel repaint cost on the card as still to measure.
- Explorer's icon labels may draw boxes in the magic colour; the design note, written before the build, lists this as still to confirm.
- At 640x480 the pattern is painted without the lettering.
- The scripts were run on Windows only.

## Links

- Scripts: [`tools/wallpaper/`](../tools/wallpaper/)
- Design: [painted background](../docs/x41_painted_background_2026_12_01.md); driver files [`dist/mach8/`](../dist/mach8/)
- Related pages: [Mach8 driver](mach8-driver.md), [DirectX on an XT](directx.md)
