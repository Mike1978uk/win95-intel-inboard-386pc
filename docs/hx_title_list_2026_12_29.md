# X29: titles to run under HX, 2026-12-29

Work-list item "#58 DirectXT under DOS". Desk research. Nothing run. No title downloaded.
Builds on [hx_dos_directx_2026_11_18.md](hx_dos_directx_2026_11_18.md) (how HX works, step 1 on the 5160) and
[dx_titles_for_dos_2026_11_18.md](dx_titles_for_dos_2026_11_18.md) (wider list, mostly from memory).

**No public report was found of any DirectDraw game running under HX on a 486.** The lists below are candidates.

## Limits that decide the order

- 5160: 2,836 KB free for a Win32 program and our DLLs, no swap ([step 1](hx_dos_directx_2026_11_18.md#7-step-1-on-the-5160-2026-11-19)).
  A title that says 8 MB is unlikely to fit there (inference). It may on a 16 MB machine.
- HX's own `DDDRAW.DLL` needs a VESA 2.0 linear frame buffer, ignores colour keys, and returns "not implemented" for
  the methods new in DirectDraw 4 and 7 ([DDDRAW.TXT](https://raw.githubusercontent.com/Baron-von-Riedesel/HX/master/SrcEmu/DDDRAW/DDDRAW.TXT)).
  Our library has to honour colour keys for sprite games.
- HX has no Direct3D. Direct3D titles wait for ours.
- HX lists DirectSound, DirectInput and WinMM; sound needs a Sound Blaster Pro or 16 (`HXGUI.TXT` in
  [HXGUI224.zip](https://github.com/Baron-von-Riedesel/HX/releases/tag/v2.24)). DirectPlay is not listed.

## Candidates, best first

No source states an FPU need for any row. CPU for the SDK samples: none stated.

| # | Program (year) | DirectDraw | Memory, CPU | Free download | Evidence and cautions |
|---|---|---|---|---|---|
| 1 | DX SDK `flip2d` (1996-98) | 1 (`DirectDrawCreate`, no newer interface in the source) | Small | Yes, in the SDKs | Already run on our card under Windows. Needs DirectInput. Source read: `references/dx61samples/ddraw/src/flip2d/` |
| 2 | DX SDK `memtime` (1996-98) | 1 | Small | Yes, in the SDKs | A console-style report of Lock and Blt speed. Source read |
| 3 | DX SDK `ddex1` to `ddex3` (1998 build) | 4; `ddex2`, `ddex3` set colour keys | Small | Yes, in the SDKs | Smallest ladder. Prebuilt in `references/dx61samples/ddraw/bin/`. The DX 3 SDK copies would avoid DirectDraw 4 (not checked) |
| 4 | DX SDK `wormhole` (1998 build) | 4, 8 bpp palette animation | Small | Yes, in the SDKs | [readme list](test_titles_2026_11_13.md) |
| 5 | DX SDK `donuts` (1998 build) | 4, colour-keyed `BltFast`, DirectInput, DirectSound | Small | Yes, in the SDKs | Expect it to look wrong on HX's DDDRAW (colour keys; inference). Good test of ours |
| 6 | Foxbear, DX 3a SDK (1996) | Imports `DDRAW`, `DSOUND`, `GDI32`, `WINMM` (exe read) | Surfaces about 1 MB (not verified) | Yes, [archive.org](https://archive.org/details/directx3asdk) | Sprites and scrolling; needs colour keys. Hangs on our card under Windows (parked) |
| 7 | Dink Smallwood (1997) | Version not verified | Not found | Yes, freeware since 1999 ([FreeDink](https://www.gnu.org/s/freedink/about)); the original Windows build's download not checked | 8 bpp sprite game (not verified) |
| 8 | Doom 95 shareware (1996) | Imports `DDRAW`, `DSOUND`, `WINMM`, `DPLAY` (exe read) | 486/50, 8 MB ([DOOM.HLP](https://discmaster.textfiles.com/file/6198/BILA_VRANA.iso/010A/DOOM95.ZIP/DOOM.HLP/DOOM.pdf)) | Yes, shareware ([archive.org](https://archive.org/details/DOOM_95)) | `DPLAY.DLL` is not in HX: expect a load failure without it (inference). DOS Doom is the better Doom |
| 9 | Shockwave Assault demo (1996) | DirectDraw, 8 and 16 bpp builds; version not verified | 486-66, 8 MB, 1 MB video ([readme](https://discmaster.textfiles.com/view/6137/The%20Best%20of%20Select%20Top%2050%20Volume%201.iso/sw_demo/read_me.txt)) | Yes, demo | Local copy; imports not checked (still packed) |
| 10 | Red Alert Win95 demo (1996) | DirectDraw, 8 bpp, DirectX 3 | Not in its readme; 486-66 for the DOS game (secondary page) | Yes, demo ([page](https://cncnz.com/downloads/red-alert-downloads)) | Large for 5 MB; imports not checked |

## Known to run under HX, but not for a 486 with 5 MB

| Program | Evidence | Why not here |
|---|---|---|
| Quake 2 | HX's own list, `DOC/COMPAT.TXT` in [HXRT224.zip](https://github.com/Baron-von-Riedesel/HX/releases/tag/v2.24); one user: "runs like crap" ([VOGONS](https://www.vogons.org/viewtopic.php?t=19298), search extract) | Pentium-class game |
| Heretic 2 | Same list, needs HX GUI and `DPMILDR=16` | Pentium-class game |
| Neko Project II (PC-98 emulator) | [VOGONS](https://www.vogons.org/viewtopic.php?p=82965), search extract: HX's DirectDraw 2 is good enough for it | Emulating a PC on a 486 is too slow (inference) |
| Aspectrum 0.1.8, Atari800 2.0.2 (8-bit emulators) | `COMPAT.TXT`; Aspectrum uses Allegro and HX GUI | Possible on a 486 (inference). DirectDraw use of the Atari800 build not verified |

`COMPAT.TXT` is otherwise console programs (compilers, packers) and SDL or OpenGL programs.

## Not suitable

- Warcraft II demo: WinG, not DirectDraw ([readme](https://discmaster.textfiles.com/view/22821/PCA0496.ISO/demos/warc_2/readme.txt)). HX lists no WinG.
- Fury3 trial: 486DX/66, 8 MB, but DirectDraw use not verified.
- Hellbender, Monster Truck Madness: Direct3D, Pentium class.

## Not found

- A list of DirectDraw games tested with HX. Searched: web, HX's repository and release files, VOGONS (search extracts only).
- japheth.de did not answer (HTTP 526). VOGONS and uvlist.net refused the fetch (403).
- DirectDraw version or memory need for Dink Smallwood; FPU need for any title.
- Any Direct3D 5 or earlier program that could run: HX has no Direct3D.

## Next, when the item is picked up

`flip2d` and `memtime` under HX's own DDDRAW on a bed with a VESA card, then on our `VESA32.DLL`
([step 2 design](hx_dos_directx_2026_11_18.md#8-step-2-design-2026-11-19-parked-for-the-card-levers-work)). Colour keys first matter at `donuts`: with HX's
DDDRAW kept, they are ignored whatever `VESA32.DLL` does.
