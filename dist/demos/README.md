# Demos and test programs for the Mach8

**Status:** Shipped. Every file here is the copy on the real 5160, fetched from it on 2026-12-06; the
results quoted are from runs on that machine.

Programs written or changed to show what the ATI Mach8 (Graphics Ultra) does under DirectX and from
DOS. All need an ATI Mach8 card. The DOS ones also need a 387 FPU or a 486 with one built in.

## Install

Copy the `.EXE` files to any folder. The ones run under Windows need the Mach8 driver first.

## Remove

Delete the files, and the `.TXT` result files they wrote. (Not tested.)

## From DOS (DirectXT)

Run from a plain DOS prompt: restart in MS-DOS mode, or boot to "Command prompt only". Not from a DOS
box inside Windows. The DOS extender is built into each program, so nothing else is needed.

| Program | What it shows on the card | Start | Stop |
|---|---|---|---|
| `M8SHOW.EXE` | The DirectXT demo: a turning checkered platform with shaded solids, shadows, a spotlight and a glass cube, all drawn by the card's engine; frames a second and port writes a frame on screen. 36.78 fps on the 5160 | `M8SHOW` | Esc |
| `M8CUBE32.EXE` | Flat-shaded turning cubes, one to eight, each face drawn by the card's polygon fill | `M8CUBE32 [frames] [cubes]`, e.g. `M8CUBE32 300 8` | Any key, or it stops after the frames (default 600) |
| `M8DTEST.EXE` | A still test card of every drawing call, then a triangle bench: 50 triangles a frame at 36.41 fps on the 5160 | `M8DTEST card` or `M8DTEST bench` | Ends by itself |

Keys while `M8SHOW` runs, each turning one card feature on or off so its cost shows in the readout:
D depth test, P checkered fill, S shadows, L spotlight, G glass cube, H readout, V wait for vertical
blank. `M8SHOW 200` draws 200 frames and stops. Each program appends its results to a `.TXT` file of
its own name in the current folder.

## Under Windows 95 (DirectX)

Need the [Mach8 driver](../mach8/README.md) and DirectX (DirectX 7 on the 5160). Run from Explorer or
Start, Run.

| Program | What it shows on the card | Start | Stop |
|---|---|---|---|
| `M8D3DF.EXE` | Direct3D at 16-bit colour: full-screen 640x480 page flipping and flat triangles, the same tests every run, each announced on screen (n of total); counts the pixels drawn | `M8D3DF test1` | Ends by itself, about 3 s a test; results in `C:\M8D3DF.TXT` |
| `M8DDB.EXE` | DirectDraw timed the same way under any display driver, so ours can be set beside ATI's; pixels are hashed, so equal hashes mean identical output | `M8DDB test1`; `M8DDB modex test1` for 320x200 full screen (as Doom 95) | Ends by itself, about 15 s; results in `C:\M8DDB.TXT` |

The word after the program name (`test1`) is a label written beside the results.

### Microsoft's SDK samples, made to run full screen

The DirectX SDK samples `twist` (DirectX 5 SDK) and `tunnel` (`tunneldp`, DirectX 6.1 SDK) try to
open a window, which does not fit beside an 800x600 desktop in the Mach8's 1 MB. Our scripts patch a
copy to start full screen; the originals come from Microsoft's SDK.

```
python tools/m8d3dtest/twist_full_patch.py twist.exe M8TWIST.EXE
python tools/m8d3dtest/tunnel_full_patch.py tunneldp.exe M8TUNF.EXE
```

Put `M8TWIST.EXE` beside `twist.exe`'s four `.ppm` textures, and `M8TUNF.EXE` beside `tex2.bmp`, and
run it. Stop with Esc. The twist script reproduces the card's copy byte for byte; the card's tunnel
copy also has its frame-rate text turned off (the byte at file offset 0xCA48 set to 0). On the 5160
`twist` drew 6.73 fps.

## Files

| File | Size | md5 |
|---|---|---|
| `M8SHOW.EXE` | 101,722 | `ca4cb38a538be4b878e85f10fbc11788` |
| `M8CUBE32.EXE` | 78,658 | `044803fdce8c358b5918694348e10bec` |
| `M8DTEST.EXE` | 74,174 | `13afee80361d41d62fe01bca4f418edd` |
| `M8D3DF.EXE` | 51,712 | `17ead24c0122c58011496ccecc726416` |
| `M8DDB.EXE` | 56,320 | `7617a720a341c3d4c3421c2b03dd696c` |

Sources: [`tools/dos3d/`](../../tools/dos3d/) (`m8show.c`, `m8cube32.c`, `m8dtest.c`, build with
`BUILD.BAT`), [`tools/m8d3dtest/M8D3DF.C`](../../tools/m8d3dtest/M8D3DF.C),
[`tools/m8ddbench/M8DDB.C`](../../tools/m8ddbench/M8DDB.C). Build commands, from the source headers
(Open Watcom; `<watcom>` is its folder):

```
wcl386 -q -bt=nt -l=nt_win -ox -i=<watcom>h -i=<watcom>h\nt -i=<watcom>h\nt\directx -fe=M8D3DF.EXE M8D3DF.C ddraw.lib
wcl386 -q -bt=nt -l=nt_win -ox -fe=M8DDB.EXE M8DDB.C advapi32.lib winmm.lib
```

`M8SHOW`, `M8DTEST` and `M8DDB` on the
card are older builds than the sources in the repo; the files here are the card's. The card's run log
of `M8SHOW`: [`M8SHOW.TXT`](../../docs/captures/2026-12-06_demos_card/M8SHOW.TXT).

Licence: GPL-3.0-or-later, as the Mach8 driver ([`COPYING-GPL3.txt`](COPYING-GPL3.txt)).

`M8SHOW.EXE`, `M8CUBE32.EXE` and `M8DTEST.EXE` have the DOS/32A extender bound in. This product uses DOS/32 Advanced
DOS Extender technology. Its licence: [`DOS32A-LICENSE.txt`](DOS32A-LICENSE.txt), from
<https://github.com/amindlost/dos32a/blob/master/license>.
