# DirectX on an XT: DirectDraw, Direct3D, DirectSound and DirectXT

DirectX (Microsoft's 1990s game layer: DirectDraw for 2D, Direct3D for 3D, DirectSound for audio) running on a 1983-design IBM 5160 with an Intel Inboard 386/PC and an ATI Graphics Ultra (Mach8) card. The project wrote a DirectDraw and Direct3D driver layer (`M8DD32.DLL`), a DirectSound driver (`SBDS.VXD`), a 320x200 route for Doom 95, and DOS demos.

Last checked against the work: 2027-01-02

**Status:** Mixed, per item in the table below. The goal, in [issue #58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58), is a machine that passes dxdiag's tests and runs DirectX 5-7 era games; it is not there yet.

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [SBDS.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/directsound/SBDS.VXD) | Ours | DirectSound for the Sound Blaster Pro | Copy to `C:\WINDOWS\SYSTEM`, add `device=SBDS.VXD` under `[386Enh]` in `SYSTEM.INI`, restart |
| [M8DD32.DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) · [M8D3D.INI](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8D3D.INI) | Ours | DirectDraw and Direct3D, part of the Mach8 driver | Install the [Mach8 driver](mach8-driver.md#download-and-install) |
| [M8SHOW.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/demos/M8SHOW.EXE) · [M8CUBE32.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/demos/M8CUBE32.EXE) · [M8DTEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/demos/M8DTEST.EXE) | Ours | The DOS demos (DirectXT), see [Demos](#demos) | Copy anywhere; run from a plain DOS prompt, not a DOS box. Esc or any key stops `M8SHOW` and `M8CUBE32` |
| [M8D3DF.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/demos/M8D3DF.EXE) · [M8DDB.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/demos/M8DDB.EXE) | Ours | Direct3D and DirectDraw tests under Windows | Copy anywhere; run `M8D3DF test1` or `M8DDB test1` from Start, Run. Each ends by itself |
| [twist_full_patch.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/m8d3dtest/twist_full_patch.py) · [tunnel_full_patch.py](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/m8d3dtest/tunnel_full_patch.py) | Our scripts; Microsoft's samples not included | Make Microsoft's SDK samples `twist` and `tunnel` start full screen | Run against the SDK's `twist.exe` / `tunneldp.exe` ([steps](../dist/demos/README.md#microsofts-sdk-samples-made-to-run-full-screen)); Esc stops them |

Detail, and what each demo shows on the card: [`dist/demos/README.md`](../dist/demos/README.md), [`dist/directsound/README.md`](../dist/directsound/README.md).

![Project test program M8DTEST drawing polygons through the Mach8 engine, photographed on the real 5160](../docs/captures/2026-11-18_m8dtest_card/m8test_photo.png)

*The project's own polygon test (`M8DTEST`) on the monitor of the real 5160, 2026-11-18. A frame still from a phone video.*

## The problem

Windows 95 DirectX expects a display driver that answers its calls. ATI's own driver has no DirectDraw or Direct3D support ([dist README](../dist/mach8/README.md)), so DirectX falls back to software emulation. On this machine that means pixels written by the CPU across an 8-bit bus: at 16-bit colour a full-screen frame costs about 80 ms to write plus 64 ms to read back ([frame-rate plan](../docs/mach8_frame_rate_plan.md)). Measured on the card, a pixel sent through the engine takes 3.82 us a byte, against about 1.07 us for the VGA half ([probes](../docs/captures/2026-11-06_probes/README.md)). The way round is to send commands (fill, copy, polygon) and let the card draw.

## What we built

| Piece | What it does | Status |
|---|---|---|
| DirectDraw HAL (`M8DD32.DLL`, in [`dist/mach8/`](../dist/mach8/)) | Full-screen 256-colour programs, two-page flipping at 640x480; 16-bit colour modes | Preview |
| Direct3D HAL (same DLL) | Triangles drawn by the card's polygon-fill engine, not the CPU; per-program settings in `C:\M8D3D.INI` | Preview |
| Doom 95 route | Doom 95 asks for 320x200; the driver publishes that as its own mode on the card's VGA half and flips only the changed rows | Works without sound; see Results |
| DirectSound for the Sound Blaster Pro (`SBDS.VXD`, [`dist/directsound/`](../dist/directsound/)) | Gives DirectSound a direct path to the card (one DMA buffer; DMA = the chip that moves sound data without the CPU), and stops the card completely when idle | Shipped, tested on the real 5160 2026-11-26 |
| DirectXT (DOS) | Direct3D-style rendering from plain DOS on the same card, see below | In progress |
| Demos and benchmarks | Our own programs, see below | Mixed |

The VGA half (the Mach8 card also contains an ordinary VGA) takes writes at about 1.07 us a byte, against 3.82 us through the engine, which is what makes the 320x200 route possible. Design: [VGA half and Mode X](../docs/directdraw_modex_vga_half_2026_11_21.md).

## Results

On the real 5160 unless stated. Every number is as its source gives it.

| Measurement | Result | Source |
|---|---|---|
| dxdiag | "all four tests pass on the card (owner, 11-24) and in the emulator bed" | [issue #58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58), comment of 2026-11-25 |
| Doom 95, 320x200 on the VGA half | playable with sound off at about 11 fps; with sound it hung about 1 run in 3 (a 16-bit Windows fault in the sound path), intermittent | [issue #58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58), 2026-11-25 |
| 320x200 frame push | 13.4 fps full frames; 45 fps with the delta flip on the `mx_flip` test | [issue #49](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/49), 2026-11-25 |
| Direct3D SDK demo `twist` | 6.73 fps (2026-11-17) | [issue #49](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/49), 2026-11-18 |
| DirectDraw SDK sample `flip2d` | 4.33 fps, after 2.8 and 3.37 earlier the same day | [status draft](../docs/issue_status_drafts_2026_11_25.md) |
| 640x480 page-in test `pg640d` | 0.79 to 1.24 fps with one shadow copy per program | [work list, done](../docs/worklist_done.md) |
| Own polygon test `M8DTEST`, 50 triangles | 36.41 fps (28.45 with vsync), 2,002 port writes a frame | [capture](../docs/captures/2026-11-18_m8dtest_card/M8DTEST.TXT) |
| DirectSound, Doom 95 with sound, two sessions | 2 buffer underruns in 3,770 ticks, good by ear; DirectDraw benchmark pixels identical before and after | [capture](../docs/captures/2026-11-26_sbds_card/README.md) |
| DirectSound idle cost | emulated DirectSound costs a game about a fifth of its frame rate even when silent; idle test on the card: 13.3 ops/s with `SBDS.VXD`, 12.5 with emulation, 14.95 with no sound (the source calls these a baseline, not a result); playing is not cheaper yet | [README](../dist/directsound/README.md), [issue #58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58) |

## DirectXT: DirectX-style 3D under DOS

"DirectXT" is the project's name for DirectX-type 3D from plain DOS on the same card. Two parts exist:

- `m8dos` ([`tools/dos3d/m8dos.c`](../tools/dos3d/m8dos.c)): a DOS library that sets 640x480 on the engine and draws batched polygons, depth-tested by the card's compare hardware, with the CPU doing only the geometry. About 40 port writes a triangle, and the cost does not grow with the triangle's size ([census](../docs/l6_card_for_3d_2026_11_19.md)).
- The HX DOS extender ([notes](../docs/hx_dos_directx_2026_11_18.md)): a way to run Windows DirectX programs under DOS, with our own VESA and Direct3D layers over `m8dos`. Status: HX has run a Win32 program; a [title list](../docs/hx_title_list_2026_12_29.md) exists from desk research, none of it run, and no Direct3D layer is written ([work list](../docs/worklist_detail.md)).

So the 3D is shown today by our own DOS demo, not by existing DirectX games under DOS.

## Demos

| Demo | What it shows | Run it |
|---|---|---|
| `M8SHOW` ([source](../tools/dos3d/m8show.c)) | A turning checkered platform with shaded solids, shadows, a spotlight and a glass cube, drawn by the card; fps and port writes a frame on screen. **36.78 fps** on the 5160 (200 frames, 1,093 writes a frame), 29.37 with the first floating-point version ([capture](../docs/captures/2026-11-20_m8show_card/RESULTS_FIXED.TXT)) | `M8SHOW.EXE [frames] [nv]` from a plain DOS prompt; keys D, P, S, L, G, H, V, Esc ([header comment](../tools/dos3d/m8show.c)) |
| `M8CUBE32`, `M8DTEST` ([`tools/dos3d/`](../tools/dos3d/)) | Flat-shaded cubes and a polygon stress test | `M8CUBE32 [frames] [objects] [nv]` |
| `M8DDB` ([`tools/m8ddbench/`](../tools/m8ddbench/M8DDB.C)) | DirectDraw timed the same way under any display driver; pixels are hashed so two drivers' output can be compared. Modes for 16-bit full screen, 320x200 Mode X, and page-in under memory pressure | `M8DDB <label>` in Windows; about 15 s |
| `tools/demo_run.ps1` | Starts one demo (twist, tunnel, `m8d3df`, `M8DDB`, `pg640`) on the real machine or an emulator through the remote agent, closes it and collects the output | `demo_run.ps1 -Demo twist -Target card` ([script header](../tools/demo_run.ps1)) |

There is an older, unrelated `M8SHOW.COM` in `tools/m8seq/`: a short bar-pattern probe of the 8514 output, not the demo.

### Existing games and demos tried

The ranked list is in [test titles](../docs/test_titles_2026_11_13.md); most are planned, not run. State as recorded:

- DirectX SDK samples under the driver in 86Box, 2026-11-15: wormhole and switcher work; overlay samples fail cleanly as they should ([capture](../docs/captures/2026-11-15_x14_ddraw_bed/README.md)). Since then the full-screen-window sample (`fswindow`) was fixed, with the card's benchmark pixels unchanged ([work list](../docs/worklist.md)).
- Doom 95: 320x200 as above. FastDoom 1.2.0 (DOS): runs with `-xt` and no sound, freezes with Sound Blaster sound, settings sweep not done ([issue #47](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/47), status of 2026-10-21).
- Monster Truck Madness trial (Direct3D) and Foxbear: parked; Foxbear hangs on its loading screen on the card ([work list](../docs/worklist.md)).
- Red Alert, Fury3, Hellbender, Shockwave Assault, WarCraft II: listed, not yet run ([work list](../docs/worklist.md)).

## Try it

Display and DirectX layer: [`dist/mach8/`](../dist/mach8/) (needs the [Mach8 driver](mach8-driver.md), DirectX 7.0a). DirectSound: [`dist/directsound/`](../dist/directsound/) (a Sound Blaster Pro installed with Windows' own driver, DirectX 7). The DOS demos are built from `tools/dos3d/BUILD.BAT`.

## How it was done

- Send commands, not pixels; count port writes a frame ([census](../docs/l6_card_for_3d_2026_11_19.md)).
- Doom 95's 320x200 is the driver's own mode on the VGA half, not DirectDraw's Mode X ([research](../docs/directdraw_modex_vga_half_2026_11_21.md)).
- Pixel-identical checks (hashes) before and after every speed change ([`M8DDB`](../tools/m8ddbench/M8DDB.C)).
- DirectSound: one DMA buffer, position from the DMA count so it takes no interrupt, stop everything when idle ([design](../docs/sbds_design_2026_11_23.md)).
- DirectX 7 mixes sound by itself only when it sees a 486-class floating-point unit; the card has one ([issue #58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58)).

## Not done yet / not tested

- **Blue screen when Windows shuts down or restarts:** fixed 2027-01-02 ([record](../docs/captures/2027-01-02_mach8_after_disable/README.md)).
- **DirectDraw blue screen:** fixed 2026-12-31. The display driver freed other programs' memory handles after a change of colour depth ([record](../docs/captures/2026-12-31_mach8_selectors/README.md)). Open: 3 of 8 DirectDraw starts failed in a soak on 2026-12-02, not repeated since ([watch list](../docs/watch_list.md)).
- Programs that draw their own pixels through Lock run at a few frames a second.
- Doom 95 with sound: intermittent hang; DirectSound is not yet cheaper while playing; a dxdiag Music-tab fault on the card only.
- DirectInput (joysticks, mouse, keyboard paths): a test program is written, not yet run on the real machine; no tested DirectX game other than Doom 95 and SDK samples.
- DirectXT under DOS: no Direct3D layer, no game list. 3D on the Windows side was tested with SDK demos only.
- Tested on one machine and in 86Box.

## Links

- Issues: [#58 DirectX](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58), [#49 Mach8 driver](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/49), [#47 FastDoom](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/47)
- Source: [`drivers/mach8_display/src/`](../drivers/mach8_display/src/), [`drivers/sbds/`](../drivers/sbds/), [`tools/dos3d/`](../tools/dos3d/)
- Docs: [HX and DirectXT](../docs/hx_dos_directx_2026_11_18.md), [3D showcase candidates](../docs/showcase_3d_candidates_2026_11_14.md), [test titles](../docs/test_titles_2026_11_13.md)
- Related pages: [Mach8 driver](mach8-driver.md), [wallpaper](wallpaper.md)
