# Mach8 display driver for Windows 95 (with DirectDraw and Direct3D)

A Windows 95 display driver for the **ATI Graphics Ultra (Mach8, 38800)**, written for an IBM 5160 with an
Intel Inboard 386/PC, where every byte crosses an 8-bit ISA bus. It draws with the Mach8's 8514/A engine
and adds a DirectDraw and Direct3D HAL, which ATI's own Windows 95 driver does not have.

**Status: preview.** These are the exact files running on the project's 5160. Read "Known problems" first.

## Files

| File | What it is | MD5 |
|---|---|---|
| `M8DISP.DRV` | the display driver (16-bit) | `1ADFE0155BA7F7D82B3B8AF9DA2EA7E7` |
| `M8DD32.DLL` | DirectDraw / Direct3D HAL (32-bit), loaded by the driver | `84262708A8A9C6AFC603EBC0CBA302C0` |
| `M8FINE.EXE` | optional, 16-bit colour: resends still screen areas with a finer dither, only while nothing else runs | `C641BCEA62CE05D3CC217C3EA19DABA6` |
| `BGPAINT.REG` | sets the desktop colour to magenta (RGB 255 0 255) for the current user | |
| `M8DISP.REG` | selects `m8disp.drv` and adds the 16-bit colour modes | |
| `ATIM8.REG` | puts ATI's driver back | |
| `M8D3D.INI` | optional settings for DirectX programs | |

Built from commit `1bf7109` of `drivers/mach8_display/src` (`build.ps1`, Open Watcom). `M8FINE.EXE` is built
from `tools/fb16test/M8FINE.C` (commit `aa017cf`). The driver files have run on the 5160 since 2026-12-01, `M8FINE.EXE` since 2026-12-02. Source licence
GPL-3.0-or-later; the driver frame is from boxv9x / vmdisp9x (MIT, `drivers/mach8_display/src/LICENSE-MIT.txt`).

## Requirements

- An ATI Graphics Ultra (Mach8). The 8514/ULTRA add-on uses the same chip but has **not** been tried.
- Windows 95, with Windows' own **"ATI Graphics Ultra (mach8)"** display driver already installed
  (Control Panel, Display, Settings, Change Display Type; it comes from `msdisp.inf` on the Windows CD).
  This driver replaces only ATI's `.drv` file and keeps ATI's `ati.vxd`.
- For DirectDraw and Direct3D: DirectX installed. Tested with DirectX 7.0a only.
- A monitor that takes 800x600.

## Install

1. Copy `M8DISP.DRV` and `M8DD32.DLL` to `C:\WINDOWS\SYSTEM`.
2. Double-click `M8DISP.REG` and answer Yes.
3. Restart Windows.
4. Optional: Display Properties, Settings: **High Color (16 bit)** at 640x480 or 800x600, then restart again.
   Windows 95 asks for a restart on every colour-depth change.
5. Optional: copy `M8D3D.INI` to `C:\`.
6. Optional, for 16-bit colour: copy `M8FINE.EXE` into the StartUp group
   (`C:\WINDOWS\Start Menu\Programs\StartUp`). When the screen has been still for a moment, it asks the driver
   to resend still areas with a finer, non-repeating dither instead of the 4x4 cross-hatch. The painted
   background (below) looks much better with it.

## Painted desktop background (optional)

At 16-bit colour, 800x600, the driver paints an aperiodic pattern (de Bruijn pentagrid, blue to teal) with the
"DirectXT" lettering over every desktop pixel in magenta. It replaces a wallpaper bitmap, which costs about
2.3 MB of memory on the 5160; the painted one costs a few KB of driver code and data. At 640x480 the pattern is
painted without the lettering. Picture: [bed_painted_fine_owner.png](../../docs/captures/2026-12-01_x41/bed_painted_fine_owner.png).
Design notes: [x41_painted_background_2026_12_01.md](../../docs/x41_painted_background_2026_12_01.md).

To turn it on (all four needed):

1. Use 16-bit colour (High Color) at 800x600 (step 4 of Install).
2. Keep a copy of `C:\WINDOWS\SYSTEM.INI`, then add the line `bgpaint=1` under the `[display]` section (add the
   section if it is missing).
3. Double-click `BGPAINT.REG` (desktop colour magenta). In Display Properties, Background, set Wallpaper to
   (None).
4. Restart Windows.

To turn it off: remove the `bgpaint=1` line, choose another desktop colour, restart. With `bgpaint=1` but
another desktop colour, nothing is painted.

Why magenta: Windows fills a desktop colour it cannot store exactly in 16-bit colour with a dither, so only some
pixels would carry the colour the driver looks for. Magenta (255 0 255) is always stored exactly.

## Back to ATI's driver

From Windows: double-click `ATIM8.REG`, restart. If Windows will not start: boot to the command prompt
(F8, "Command prompt only"), copy `ATIM8.REG` to `C:\` and run `REGEDIT C:\ATIM8.REG`, then restart.

## What it does

- **Modes:** 256 colours at 640x480, 800x600 and 1024x768 drawn on the card; 16-bit colour at 640x480 and
  800x600, kept in system RAM and sent to the card as 256 colours (the Mach8 has no 16-bit mode).
- **GDI:** fills, copies, lines and text on the Mach8 engine; only what changed crosses the bus.
- **Painted background:** at 16-bit colour, a generated pattern replaces a wallpaper bitmap and saves about
  2.3 MB of memory (see "Painted desktop background").
- **DirectDraw:** full-screen 256-colour programs, with two-page flipping at 640x480.
- **Direct3D:** triangles drawn by the card's engine, not the CPU. Settings per program in `C:\M8D3D.INI`.

## Measured

M8BENCH, 36 drawing tests, on the 5160 against the build it ran before (`4e3b64f`): pixels identical in all
36, 1.039 times the speed (geometric mean). The first test ran at 0.68x, probably because `M8FINE.EXE` was
resending the patterned desktop after the restart.

## Known problems

- **Blue screen after a full-screen program changes colour depth** (`fatal exception 0E at 0137:BFF9A07C`),
  usually when the *next* program starts. Workaround: set the desktop to the program's mode first (for
  example 640x480, 256 colours, for most DirectDraw samples), so no mode change happens.
- Programs that draw their own pixels through Lock (the DirectX SDK's flip2d, for example) run at a few
  frames a second on an 8-bit bus.
- Tested on one machine: IBM 5160, Inboard 386/PC with a 486 Blue Lightning at 83 MHz, 5 MB, and in 86Box.
  Not tried on any other PC or card.

## For the project

Update this folder only with files that have run on the 5160, with their MD5 and source commit, in the same
commit as the change to this README. Work in progress: `docs/worklist.md` (sections D and X).
