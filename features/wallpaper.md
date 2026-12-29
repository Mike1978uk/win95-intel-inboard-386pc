# A desktop background painted by the display driver, and the DirectXT wallpaper

![The real 5160's desktop, painted by the driver](images/desktop_5160.png)

*The IBM 5160's own desktop, 800x600 at 16-bit colour, grabbed on the machine on 2026-12-27. There is no wallpaper file: the
display driver works out the pattern and lettering as it draws.*

On this 5 MB machine an ordinary 800x600 wallpaper cost about 2.3 MB of memory. Painting the same look costs a few KB of driver.
The picture is also here as a normal wallpaper for any PC, with scripts to make your own.

**Status:** Painted background: preview, part of the Mach8 driver ([`dist/mach8/`](../dist/mach8/)), in daily use on the 5160 since
2026-12-01. Wallpaper and scripts: shipped.

Last checked against the work: 2026-12-29

## Painted Desktop: choose your own, on any graphics card

![The window](images/paintdesk_window.png)

[`PAINTDSK.EXE`](../dist/paintdesk/README.md) is a small Windows 95 program: 14 patterns, nine colour schemes or your own two colours, your own text
or none, and a preview. A pattern without text costs 38 KB at 256 colours, and nothing stays running.

![The patterns](images/paintdesk_patterns.png)

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [PAINTDSK.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/paintdesk/PAINTDSK.EXE) | Ours | Painted Desktop | Run it ([more](../dist/paintdesk/README.md)). Any display driver |
| [DXTWALL.BMP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/DXTWALL.BMP) | Ours | The wallpaper, 800x600 | Copy to `C:\WINDOWS`; Display Properties, Background, choose it. Any display driver |
| [BGPAINT.REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/BGPAINT.REG) | Ours | Turns on the painted background (no file at all) | Needs the Mach8 driver and one `SYSTEM.INI` line: [steps](#turn-it-on) |
| [make_wallpaper.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_wallpaper.py) · [make_tile.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_tile.py) · [pentagrid.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/pentagrid.py) | Ours | Make your own: wallpaper, small tile, or painted text | Python 3 with Pillow: [make your own](#make-your-own-wallpaper), [change the painted text](#change-its-text) |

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

## The painted background (no file at all)

At 16-bit colour and 800x600 the driver paints an aperiodic pattern (de Bruijn's pentagrid, blue to teal) with the lettering over every desktop pixel in magenta. The README gives about 2.3 MB of memory saved and a few KB of driver code and data used ([dist README](../dist/mach8/README.md)). The method ([design note](../docs/x41_painted_background_2026_12_01.md)):

- The desktop colour is set to magenta (255 0 255) in [`BGPAINT.REG`](../dist/mach8/BGPAINT.REG). The driver treats a solid fill of that colour as "paint the background here". Magenta is always stored exactly at 16-bit colour; another colour would be dithered and only some pixels would match.
- The pattern is computed from five integer projections of each pixel, not stored. The lettering is stored as runs per row: 8,464 bytes for the default text.
- A card-side copy of shown background pieces makes re-exposing the desktop an engine copy, not a recompute.

### Turn it on

Needs the Mach8 driver installed ([how](mach8-driver.md)).

1. Display Properties, Settings: High Color (16 bit) at 800x600.
2. Keep a copy of `C:\WINDOWS\SYSTEM.INI`, then add `bgpaint=1` under `[display]` (add the section if
   it is missing).
3. Double-click [`BGPAINT.REG`](../dist/mach8/BGPAINT.REG): it sets the desktop colour to magenta, the
   colour the driver paints over. In Display Properties, Background, set Wallpaper to (None).
4. Restart Windows.

`M8FINE.EXE` with `M8FINE.VXD` makes it look better: once the screen is still, it resends the picture with a finer dither ([install](../dist/mach8/README.md#install)).

### Turn it off

Remove the `bgpaint=1` line, choose any other desktop colour in Display Properties, Appearance, and
restart. With `bgpaint=1` left in but another desktop colour, nothing is painted either.

### Change its text

The lettering is built into the driver, so changing it means a driver rebuild. From the repository
root, on Windows with Python 3 and Pillow:

```
python tools/wallpaper/pentagrid.py export drivers/mach8_display/src/bglogo.h "YOUR TEXT" "Your subtitle"
powershell drivers/mach8_display/src/build.ps1
```

The first line rewrites the lettering table; a font file can follow the subtitle. The second builds
`M8DISP.DRV` with [Open Watcom](https://github.com/open-watcom/open-watcom-v2) (give `-Watcom <folder>`
if it is not in the script's default place). Copy the new `M8DISP.DRV` to `C:\WINDOWS\SYSTEM` and
restart. Keep the text about as long as the default: the table lives in the driver's code segment.
With no text given, the export reproduces the shipped table byte for byte (checked 2026-12-06); a
driver built with other text has not yet been run.

## Why it matters on an 8-bit bus

The cheapest pixel is the one never sent. A wallpaper is redrawn whenever a window uncovers it; a stored bitmap pays the bus and the RAM each time, a tile pays a fraction, and a painted background computed once and kept on the card pays almost nothing. The same idea is the project's rule for every display change: keep data on the card and send commands ([Mach8 driver](mach8-driver.md)).

## Make your own wallpaper

![The generated wallpaper at 800x600](images/DXTWALL.png)

*Output of `make_wallpaper.py`, unchanged.*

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

To turn it on, copy the BMP to `C:\WINDOWS`, then in Display Properties, Background, choose it as the
wallpaper. To turn it off, set Wallpaper to (None). Works with any display driver.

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

## Not done yet / not tested

- The 2.3 MB figure is one reading each way on the real card. The painted version has not been measured the same way.
- Only 800x600 at 16-bit colour gets the full picture. In other colour depths the painted background is not used.
- At 640x480 the pattern is painted without the lettering.
- The scripts were run on Windows only.

## Links

- Scripts: [`tools/wallpaper/`](../tools/wallpaper/)
- Design: [painted background](../docs/x41_painted_background_2026_12_01.md); driver files [`dist/mach8/`](../dist/mach8/)
- Related pages: [Mach8 driver](mach8-driver.md), [DirectX on an XT](directx.md)
