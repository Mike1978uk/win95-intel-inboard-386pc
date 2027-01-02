# ATI Mach8 display driver for Windows 95, with DirectDraw and Direct3D (`M8DISP.DRV`)

Replaces the picture-drawing file of Windows' own ATI Graphics Ultra (Mach8) driver with one that
draws on the card's engine, sends far less over the 8-bit bus, and adds DirectDraw and Direct3D.

**Made by:** Ours, built on the vmdisp9x driver frame (MIT licence).
**Status:** Preview. These are the exact files running on the project's 5160. Read "Known problems" first.
**Latest:** version 10, 2027-01-02. It ends a blue screen on shutting down or restarting. [Which version have I got?](#versions)

A Windows 95 display driver for the **ATI Graphics Ultra (Mach8, 38800)**, written for an IBM 5160 with an
Intel Inboard 386/PC, where every byte crosses an 8-bit ISA bus. It draws with the Mach8's 8514/A engine
and adds a DirectDraw and Direct3D HAL, which ATI's own Windows 95 driver does not have.

## Install

1. Copy `M8DISP.DRV` and `M8DD32.DLL` to `C:\WINDOWS\SYSTEM`. Windows' own "ATI Graphics Ultra (mach8)"
   driver must already be installed (see Requirements below).
2. Double-click `M8DISP.REG` and answer Yes.
3. Restart Windows.
4. Optional, 16-bit colour: Display Properties, Settings: High Color (16 bit) at 640x480 or 800x600, then
   restart again.
5. Optional, DirectX settings: copy `M8D3D.INI` to `C:\`.
6. Optional, for 16-bit colour: copy `M8FINE.EXE` into the StartUp group
   (`C:\WINDOWS\Start Menu\Programs\StartUp`) and `M8FINE.VXD` to `C:\WINDOWS\SYSTEM`.

Notes:

- Windows 95 asks for a restart on every colour-depth change.
- The driver reads `M8D3D.INI` from that exact path. The card's own file holds only the keys it changes
  from the defaults (`[ddraw] masks=1`, `[DOOM95.EXE] oneshadow=1`, `[M8TWIST.EXE]` and `[MONSTERX.EXE]`
  `lores=0`).
- `M8FINE.EXE`: when the screen has been still for a moment, it asks the driver to resend still areas with
  a finer, non-repeating dither instead of the 4x4 cross-hatch. The painted background (below) looks much
  better with it. With `M8FINE.VXD` it asks nothing once the screen is done: the driver wakes it when
  something new is drawn. Without the VxD it asks once a second.

## Remove

1. From Windows: double-click `ATIM8.REG` (puts ATI's driver back) and restart.
2. If Windows will not start: boot to the command prompt (F8, "Command prompt only"), copy `ATIM8.REG` to
   `C:\` and run `REGEDIT C:\ATIM8.REG`, then restart.
3. If you did step 6 of Install: delete `M8FINE.EXE` from `C:\WINDOWS\Start Menu\Programs\StartUp`, restart, then
   delete `C:\WINDOWS\SYSTEM\M8FINE.VXD`. (Not tested.)

## Files

| File | What it is | MD5 |
|---|---|---|
| `M8DISP.DRV` | the display driver (16-bit); the 5160 runs this file as `M8X65.DRV` | `470EC52FD3AE58E208082338290D4615` |
| `M8DD32.DLL` | DirectDraw / Direct3D HAL (32-bit), loaded by the driver | `1A05656E504147E820AD7A6A5D8106C0` |
| `M8FINE.EXE` | optional, 16-bit colour: resends still screen areas with a finer dither, only while nothing else runs | `1BE1269564B028114728C7E9232BB2E8` |
| `M8FINE.VXD` | goes with `M8FINE.EXE`: the driver wakes it through this, so it does not ask on a timer | `A7A5BED7FF62C0CA9A34244798CD0F9B` |
| `BGPAINT.REG` | sets the desktop colour to magenta (RGB 255 0 255) for the current user | |
| `M8DISP.REG` | selects `m8disp.drv` and adds the 16-bit colour modes | |
| `ATIM8.REG` | puts ATI's driver back | |
| `M8D3D.INI` | optional settings for DirectX programs; a template with the defaults, the card's own file is shorter (see below) | `712AC560AE93A9C00521E69955A3943A` |

Built from `drivers/mach8_display/src` (`build.ps1`, Open Watcom). `M8DISP.DRV` is on the 5160 since 2027-01-02: it ends the blue screen when
Windows shuts down or restarts ([record](../../docs/captures/2027-01-02_mach8_after_disable/README.md)). Since 2026-12-31, in 16-bit colour: polygons 1.8x,
ellipses 2.2x and flood fill 5x as fast, with the same pictures ([record](../../docs/captures/2026-12-31_mach8_spans/README.md)).
The build before it ended the blue screen after a change of colour depth ([record](../../docs/captures/2026-12-31_mach8_selectors/README.md)).

**Correction, 2026-12-31:** this page said the 5160 had run the 2026-12-20 file (`M8X60.DRV`, commit `b7f48466`). It had not: the file was on its
disk, but Windows kept loading the build before it, `M8X59.DRV`. That file was published without having run there.
`M8FINE.EXE` and `M8FINE.VXD` are built from `tools/fb16test/M8FINE.C` and `M8FINEV.ASM` (`build_fine.ps1`), in the
same commit; on the 5160 since 2026-12-20. A rebuild of the EXE differs only in the PE link time (2 bytes at 88h). `M8DD32.DLL` has run on the 5160 since 2026-12-03 (boot 586); later builds differ only in the link time. Source licence
GPL-3.0-or-later ([`COPYING-GPL3.txt`](COPYING-GPL3.txt)); the driver frame is from boxv9x / vmdisp9x, MIT
([`LICENSE-MIT.txt`](LICENSE-MIT.txt)).

Since the 2026-12-01 build (`1bf7109`):

- X48: `[NAME.EXE] oneshadow=1` in `C:\M8D3D.INI` keeps one shadow copy per program (Doom 95: 0.79 to 1.24 fps on the card; `78aaa522`, `3a9992d5`; [worklist_done.md](../../docs/worklist_done.md)).
- 640x400x8 is listed for full-screen programs, and GDI draws on A0000 in 320x200 (`8f5132fb`, `86108ec2`).
- X4: flat colours copy with the engine at any offset, 0 pixels sent for 2,2 and 4,4, one engine copy plus 6,912-7,680 pixels at odd offsets (`27caf28f`, `f8bd084b`; [2026-12-02_x4_bed](../../docs/captures/2026-12-02_x4_bed/README.md)).
- X52: after a fill, scanline fill or copy only the cut edge pieces of the fine-dithered desktop are resent (200x120 fill: 7,680 pixels, was about 26,880; `9cb34b80`, `6b2cbb43`, `ff2c2371`; [2026-12-03_x52_card](../../docs/captures/2026-12-03_x52_card/README.md)).
- The 16-bit 386 helpers save the full ESI/EDI (`7da34bc5`); GDI short strokes were tried and switched off (`d2c0f9ca`, `f6e62584`).
- `M8FINE.EXE` refines the desktop only when the CPU is idle (`aa017cf`; same file as before).
## Requirements

- An ATI Graphics Ultra (Mach8). The 8514/ULTRA add-on uses the same chip but has **not** been tried.
- Windows 95, with Windows' own **"ATI Graphics Ultra (mach8)"** display driver already installed
  (Control Panel, Display, Settings, Change Display Type; it comes from `msdisp.inf` on the Windows CD).
  This driver replaces only ATI's `.drv` file and keeps ATI's `ati.vxd`.
- For DirectDraw and Direct3D: DirectX installed. Tested with DirectX 7.0a only.
- A monitor that takes 800x600.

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

## What it does

- **Modes:** 256 colours at 640x480, 800x600 and 1024x768 drawn on the card; 16-bit colour at 640x480 and
  800x600, kept in system RAM and sent to the card as 256 colours (the Mach8 has no 16-bit mode).
- **GDI:** fills, copies, lines and text on the Mach8 engine; only what changed crosses the bus.
- **Painted background:** at 16-bit colour, a generated pattern replaces a wallpaper bitmap and saves about
  2.3 MB of memory (see "Painted desktop background").
- **DirectDraw:** full-screen 256-colour programs, with two-page flipping at 640x480.
- **Direct3D:** triangles drawn by the card's engine, not the CPU. Settings per program in `C:\M8D3D.INI`.

## Measured

M8BENCH, 36 drawing tests, on the 5160. The first 2026-12-31 build (`M8X61`, before the faster shapes above) against `M8X59`: pixels identical in every test, 0.96
times its speed ([figures](../../docs/captures/2026-12-31_mach8_selectors/bench_5160.txt)). Polygons and ellipses took twice as long there, as they now reach the screen; `FB16CHK`: 0 pixels differ. The 2026-12-03 build (`m8x52.drv`) against `m8x45.drv`
(2026-12-02), pixels identical in all 36, 0.975 times the speed (geometric mean) in one run: five tests faster,
four slower, `mem_to_mem` 0.29 (its known slow mode), the rest 0.93 to 1.28
([bench_vs_x45i.txt](../../docs/captures/2026-12-03_x52_card/bench_vs_x45i.txt)). FB16CHK: 0 pixels differ.
Earlier build, `1bf7109` against `4e3b64f` (2026-12-01): pixels identical in all 36, 1.039 times the speed.
## Known problems

- Fixed 2027-01-02: now and then a blue screen (`fatal exception 0D at 033F:000004F8`, `:00000783` or `:000007EA`) while Windows shuts down or
  restarts, most often after a DOS program was ended by force ([record](../../docs/captures/2027-01-02_mach8_after_disable/README.md)).
- Fixed 2026-12-31: a blue screen (`fatal exception 0E at 0137:BFF9A07C`) when the next program started after a
  full-screen one had changed the colour depth. Update if your `M8DISP.DRV` is older. One 2026-11-15 case in 86Box, without a change of depth, is not explained.
- Programs that draw their own pixels through Lock (the DirectX SDK's flip2d, for example) run at a few
  frames a second on an 8-bit bus.
- Tested on one machine: IBM 5160, Inboard 386/PC with a 486 Blue Lightning at 83 MHz, 5 MB, and in 86Box.
  Not tried on any other PC or card.

## Versions

`M8DISP.DRV` has no number in the file yet: tell versions apart by size or MD5.

| Version | Date | Size | MD5 | What changed | Tested on |
|---|---|---|---|---|---|
| 10 | 2027-01-02 | 94,304 | `470EC52F` | No blue screen on shutting down or restarting | The 5160, 86Box |
| 9 | 2026-12-31 | 94,208 | `EE30221E` | Polygons, ellipses and flood fill faster in 16-bit colour | The 5160 |
| 8 | 2026-12-31 | 93,664 | `7CA460F7` | No blue screen after a change of colour depth | The 5160 |
| 4 to 7 | 2026-12-20 | 93,008 to 93,648 | `3CD4C3D7`, `449D6A5B`, `96E0CB04`, `2F9A2512` | `M8FINE` woken by the driver; polygons reach the screen | 86Box only |
| 3 | 2026-12-05 | 92,896 | `C48B30DA` | The build of 2026-12-03 | The 5160 |
| 2 | 2026-12-01 | 90,112 | `1ADFE015` | Painted background | The 5160 |
| 1 | 2026-11-17, 11-22 | 72,608, 78,496 | `3BE3D088`, `022233E2` | First releases | The 5160 |

## For the project

Update this folder only with files that have run on the 5160, with their MD5 and source commit, in the same
commit as the change to this README. Work in progress: `docs/worklist.md` (sections D and X).
