# A Windows 95 display driver for the ATI Graphics Ultra (Mach8)

The project's own Windows 95 display driver (`M8DISP.DRV`) for the ATI Graphics Ultra, an 8514/A-style accelerator card of 1991-92 vintage. It draws with the card's hardware engine, sends only what changed across the 8-bit bus, and adds 16-bit colour (a dithered stand-in, see below), DirectDraw and Direct3D; the dist README says ATI's own driver has no DirectDraw or Direct3D HAL.

Last checked against the work: 2027-01-02

**Status:** Preview. The files in `dist/mach8/` are the exact ones running on the real 5160 (`M8DISP.DRV` since 2027-01-02, `M8DD32.DLL` since 2026-12-31, `M8FINE` since 2026-12-20). Read "Not done yet" first.

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [M8DISP.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.DRV) · [M8DD32.DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) · [M8DISP.REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.REG) | Ours, on the vmdisp9x frame | The display driver, with DirectDraw and Direct3D | Copy the `.DRV` and `.DLL` to `C:\WINDOWS\SYSTEM`, double-click `M8DISP.REG`, restart. For 16-bit colour: Display Properties, Settings, High Color, restart again |
| [M8D3D.INI](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8D3D.INI) | Ours | Optional settings for DirectX programs | Copy to `C:\M8D3D.INI` |
| [M8FINE.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8FINE.EXE) | Ours | Optional, 16-bit colour: redraws still areas with a finer dither while the machine is idle | Copy into `C:\WINDOWS\Start Menu\Programs\StartUp` |
| [M8FINE.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8FINE.VXD) | Ours | Goes with M8FINE.EXE: the driver wakes it when something new is drawn, so it never asks on a timer | Copy to `C:\WINDOWS\SYSTEM` |
| [ATIM8.REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/ATIM8.REG) | Ours | Puts ATI's driver back | Double-click it and restart. If Windows will not start: F8, Command prompt only, `REGEDIT ATIM8.REG` |

Detail: [`dist/mach8/README.md`](../dist/mach8/README.md).

![The driver's painted desktop at 16-bit colour, 800x600, in 86Box](../docs/captures/2026-12-01_x41/bed_painted_fine_owner.png)

*The desktop background the driver paints itself (see [wallpaper](wallpaper.md)). This capture is from 86Box, not the real machine.*

## The problem

On the IBM 5160 every byte sent to the display crosses an 8-bit ISA bus (the expansion-slot bus of the 1983 PC/XT), and the same bus carries disk, network and sound. A display driver that writes pixels one by one starves everything else. Measured on the real machine, an 8514/A engine port word costs 7.64 us and a pixel sent through the engine's pixel-transfer register costs 3.82 us per byte, against about 1.07 us for a write to the card's VGA half ([probe table](../docs/captures/2026-11-06_probes/README.md)). Moving an 800x600 screen at 3.82 us a pixel is about 1.8 s (480,000 pixels; my arithmetic from that figure).

The emulator hides this: it charges a port write about 1 us where the real card takes 7.64 us, so speed tuned in 86Box can be wrong on the machine ([method, section 3](../docs/mach8_driver_method.md)). Every change was therefore checked for correct pixels in 86Box and for speed only on the real card.

The Mach8 has no 16-bit colour mode ([driver README](../dist/mach8/README.md); the DAC has none, [DirectDraw plan](../docs/mach8_directdraw_plan.md)), and Windows 95 shipped with Microsoft's own `ATIM8.DRV` for it ("ATIM8" below).

## What we built

| Piece | What it does | Status |
|---|---|---|
| Display driver (`M8DISP.DRV`) | Fills, copies, lines and text on the Mach8 engine; 256 colours at 640x480, 800x600 and 1024x768; 16-bit colour at 640x480 and 800x600, held in RAM and sent to the card as 256 colours | Preview |
| DirectDraw and Direct3D HAL (`M8DD32.DLL`) | Lets DirectX programs use the card; see [DirectX on an XT](directx.md). HAL = hardware abstraction layer, the DLL between DirectX and the card | Preview |
| Fine-dither helper (`M8FINE.EXE`) | At 16-bit colour, resends still screen areas with a finer dither, only while the CPU is idle; sleeps until the driver draws again (`M8FINE.VXD`) | Preview |
| Painted background (`bgpaint=1`, `BGPAINT.REG`) | The driver paints a generated desktop pattern instead of loading a wallpaper bitmap | Preview |

800x600 is the base mode; 16-bit colour is a dithered 256-colour picture of a RAM frame buffer, so it is a look, not true colour. The frame (Enable, DIB Engine thunks) comes from Michal Necasek's boxv9x via [JHRobotics' vmdisp9x](https://github.com/JHRobotics/vmdisp9x) (MIT), per the [source README](../drivers/mach8_display/src/README.md). Source licence GPL-3.0-or-later.

### ATI's Windows 3.x driver, used as a reference

`mach8_w31_display/` holds `MACHW3.DRV`, `MACHW3.3GR` and `MACHW3V.386`, ATI's Windows 3.x display driver files from the owner's working Windows 3.11 install on this card, added 2026-08-23 ([commit `15b3d065`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/commit/15b3d065)). `tools/deploy_mach8_w31_display.sh` can apply them to a card image. md5: `MACHW3.DRV` `33c995e1907846764f032a1ea22630d0`, `MACHW3.3GR` `15a5b428d358e8457efc0476daa32570`, `MACHW3V.386` `12685b227fdd4ff0988ca8f8802ecc32`. They were an early attempt for Windows 95 and did not work there ([what worked](../docs/what_worked_and_what_didnt.md)); the design doc lists them as "proprietary: study only" and they were read to learn the card ([design](../docs/mach8_driver_design.md)). Separately, 86Box's Mach8 model was fixed against ATI's Windows 3.x drivers (cursor, text, Solitaire hang) in upstream PRs 8339, 8351 and 8394 ([README, Upstream](../docs/archive/README_2026_12_06.md)).

## Results

All on the real 5160 unless stated.

| Measurement | Result | Source |
|---|---|---|
| Speed against ATI's driver (`ATIM8.DRV`), 35 drawing tests, same card and boot setup, 2026-10-20/21 | 1.045 times ATI overall; pixels identical to ATI's in all 35 | [run table](../docs/captures/2026-10-21_card/README.md) (`card_dash2`), [worklist entry](../docs/worklist_done.md) |
| 2026-12-03 build against the one before it, 36 tests | Pixels identical in all 36; 0.975 times the speed (five tests faster, four slower, one at 0.29) | [bench](../docs/captures/2026-12-03_x52_card/bench_vs_x45i.txt), [dist README](../dist/mach8/README.md) |
| First 2026-12-31 build (`M8X61`) against `M8X59` | Pixels identical in every test; 0.96 times the speed, polygons and ellipses at half as they now reach the screen | [figures](../docs/captures/2026-12-31_mach8_selectors/bench_5160.txt) |
| The build before the published one (`M8X64`) against `M8X61`, 16-bit colour | Same pictures in all 36 tests; polygons 1.8 times, ellipses 2.2 times, flood fill 5 times as fast | [record](../docs/captures/2026-12-31_mach8_spans/README.md) |
| Redraw after a fill on the fine-dithered desktop (200x120) | 7,680 pixels sent, was about 26,880 | [dist README](../dist/mach8/README.md) |
| Painted background against a wallpaper bitmap | A few KB of driver code and data instead of about 2.3 MB of memory | [dist README](../dist/mach8/README.md) |

The 1.045x figure predates 16-bit colour and DirectX; the current build has not been re-benched against ATI's driver (the later comparisons are against our own earlier builds). The 2026-10-21 run notes that ATI's and our runs followed different boot setups, so pixels compare across them and speeds only within one.

## Try it

[`dist/mach8/`](../dist/mach8/) has the files, MD5s and install steps. You need a Graphics Ultra, Windows 95 with its own "ATI Graphics Ultra (mach8)" driver already installed (our driver replaces only ATI's `.drv`), and a monitor that takes 800x600. `ATIM8.REG` puts ATI's driver back.

## How it was done

- One rule, in order: read the card's register guide, then ATI's own driver (disassembled), then the XFree86 3.3.6 Mach8 server, before writing a change ([method](../docs/mach8_driver_method.md)).
- The 86Box model carries the pixel checks; the real card carries the speed measurement, run twice, with an idle-CPU check first ([method, section 4](../docs/mach8_driver_method.md)).
- Count bus writes, not just time: a call's cost is mostly the port writes and cache lines it touches ([method, 4b](../docs/mach8_driver_method.md)).
- Use hardware ATI's drivers left unused, such as colour compare and polygon fill ([levers](../docs/mach8_levers.md)).
- Design and decisions: [design doc](../docs/mach8_driver_design.md).

## Not done yet / not tested

From the [dist README](../dist/mach8/README.md), "Known problems":

- Fixed 2027-01-02: a blue screen (`0D at 033F:...`) now and then while Windows shuts down or restarts ([record](../docs/captures/2027-01-02_mach8_after_disable/README.md)).
- Fixed 2026-12-31: the blue screen (`0E at 0137:BFF9A07C`) after a full-screen program changed the colour depth ([record](../docs/captures/2026-12-31_mach8_selectors/README.md)).
- Programs that draw their own pixels through DirectDraw Lock run at a few frames a second on an 8-bit bus.
- Tested on one machine (the 5160 with a 486 Blue Lightning at 83 MHz, 5 MB) and in 86Box. Not tried on any other PC, and the 8514/ULTRA add-on has not been tried.
- In progress: DirectDraw surfaces off-screen at 16-bit colour, icons and text kept off-screen, and a difference in the benchmark's line test with GDI short strokes, on the real card only ([work list](../docs/worklist.md), Graphics).
- Scrolling in Explorer is slow; being worked on ([capture](../docs/captures/2026-12-24_explorer_profile/README.md)).
- Not built: 16 colours at 800x600 and 1024x768 (4-bit mode).
- `M8DD32.DLL` was built from a commit plus uncommitted work, so no build reproduces it byte for byte.

## Links

- Files: [`dist/mach8/`](../dist/mach8/); source [`drivers/mach8_display/src/`](../drivers/mach8_display/src/); [`mach8_w31_display/`](../mach8_w31_display/)
- Issues: [#49 the driver](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/49), [#58 DirectX](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58)
- Docs: [method](../docs/mach8_driver_method.md), [design](../docs/mach8_driver_design.md), [levers](../docs/mach8_levers.md), [bus probes](../docs/captures/2026-11-06_probes/README.md)
- Related pages: [DirectX on an XT](directx.md), [wallpaper](wallpaper.md)
