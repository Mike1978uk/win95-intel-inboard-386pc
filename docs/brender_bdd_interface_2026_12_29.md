# BRender `.BDD` driver interface (X24), 2026-12-29

Desk reading only. Nothing built or run. "Inference" marks what is not read from a file.

## Answer

- Writing a DOS driver: practical. The `mcga` driver is MIT source, 1,482 lines.
- One driver for Mach8 and Mach32: practical (inference). In mode 13h it needs no card-specific code.
- Making a game faster with it: not shown. The frame is drawn in system memory and copied over the 8-bit bus.
  320x200x8 is 64,000 bytes; at 1.86 us a byte that is 119 ms, about 8 fps at most before drawing (arithmetic).
- The Mach8 engine cannot shorten that copy: its pixel port is slower (3.84 us a pixel). Figures: `docs/mach8_3d_research.md`.

## Sources

| Short name | URL and commit read |
|---|---|
| `132` (1998) | https://github.com/foone/BRender-v1.3.2/tree/d88d0ed41122664b9781015b517db64353e16f19 |
| `97` | https://github.com/foone/BRender-1997/tree/4e319d61ee474cc5536ef52fe254c2d327d5ea98 |
| `112` (1995) | https://github.com/foone/BRender-v1.1.2/tree/da3f07d8666599fbba34a2ea3907015de6b79e29 |
| `dethrace` (Carmageddon rebuilt) | https://github.com/dethrace-labs/dethrace/tree/845a91a44d55984ecf61df96816c1f46ed1e5df6 |
| Fork of `132` | https://github.com/dethrace-labs/BRender-v1.3.2 |

## 1. How a `.BDD` is found and loaded

| Point | Finding | Where |
|---|---|---|
| Format | 32-bit i386 PE DLL with relocations. BRender has its own loader; DOS has no host loader. | `132` `core/fw/loader.c`; `core/host/himage.c:14-19` |
| Shipped binaries | `mcga.bdd` 12,800 bytes, `vesa.bdd` 30,720 (headers parsed). | `132` `dll/` |
| Export | One: `_BrDrv1Begin`. `br_device *BrDrv1Begin(char *arguments)`. | `132` `drivers/mcga/driver.c:21`; `core/fw/devlist.c:129` |
| Imports | By name from the game's own `BRCORE1`, `BRPMAP1`, `BRHOST1`. A missing name fails the load. | `loader.c:264-301`; `core/fw/fwsetup.c:157`, `core/pixelmap/pmsetup.c:47`, `core/host/hstsetup.c:19` |
| Version check | None at load. The driver only reports BRender 1.3.0 and DDI 1.1.0 when asked. | `devlist.c:110-135`; `drivers/mcga/device.c:39-41`; `ddi_inc/brddi.h:12` |
| By name | `BrDevBegin("mcga,...")`: if no device "mcga" is registered, it loads it. | `132` `core/fw/devsetup.c:186-245` |
| File names | `name.BDD` (evaluation builds try `.BED` first), then `.DLL`. | `132` `core/fw/image.c:129-149` |
| Folder | Current folder, then `BRENDER_PATH`. Default path includes `dat` and `dll` and parent copies. | `132` `core/std/stdfile.c:48`; `core/fw/sys_conf.c:17` |
| Environment | `BRENDER_DRIVERS` (`name,args;name`), `BRENDER_DEVICES`, `BRENDER_DEFAULT_DEVICE`, `BRENDER_PATH`. | `sys_conf.c:58-67`; `devlist.c:21-35,175` |
| Config file | `BRender.ini` is **not** read in DOS: the DOS reader returns failure. | `sys_conf.c:78-84`; `core/host/hostcfg.c:319-343` |
| Default in DOS | `MCGA`, used only when the game passes no string. | `hostcfg.c:19` |
| Static drivers | A game may link a driver in (`BrDevAddStatic`). Then no file is opened. | `devlist.c:145`; `drivers/mcga/makefile` (`LIB` target) |

By version:
- 1.1.2: no driver model. MCGA and VESA are linked in (`112` `DOSIO/DOSGFX.C:31-45`). The PE loader tries `.DLL`
  and `.BDD` (`FW/LOADER.C:43-66`), but nothing loads a display driver with it.
- 1997: `BrDevAdd` and `.BDD` (`97` `fw/devlist.c:110`, `fw/image.c:113-149`). No DOS `mcga` or `vesa` in the tree.
- 1.3.2: as 1997, with `mcga` and `vesa` source and binaries.

Carmageddon asks for `MCGA,W:320,H:200,B:8` and `VESA,W:640,H:480,B:8` (`dethrace`
`src/DETHRACE/pc-dos/dossys.c:33-34,410`; a rebuild). Whether the shipped game links those drivers in or opens files
is **not found**. A forum snippet about renaming a driver to `mcga.bdd` suggests it opens one:
https://www.vogons.org/viewtopic.php?p=227454

## 2. What the driver must fill in

Four objects, each a table of function pointers. The `mcga` tables fill every slot except four reserved NULLs
(assume every slot must be filled: inference). "Own" = we write it. "Lib" = point it at BRender's code:
`mem` (`core/pixelmap/pmmem.c`), `gen` (`pmgen.c`), `null` (`pmnull.c`) or the object helpers.
Declarations: `132` `core/fw/dev_objs.cgh`, lines given.

| Entry (line) | What it does | Need |
|---|---|---|
| `BrDrv1Begin` | Make the device and its output modes; NULL if the card is absent | Own, required |
| **All four objects** (212, 420, 543, 777) | | |
| `free` | Release the object; for the screen, restore the video mode | Own |
| `identifier`, `device` | Return the name; return the owning device | Own, one line each |
| `type`, `isType`, `space`, `templateQuery` | Say what the object is, its size and readable properties | Own, short |
| `query`, `queryBuffer`, `queryMany`, `queryManySize`, `queryAll`, `queryAllSize` | Read properties | Lib |
| **Device and output facility** (container, 160-196) | | |
| `listQuery` | Return the list of child objects | Own |
| `tokensMatchBegin`, `tokensMatch`, `tokensMatchEnd` | Pick a child by properties | Lib |
| `addFront`, `removeFront`, `remove`, `find`, `findMany`, `count` | Manage children | Lib |
| **Output facility** (514-526) | One per mode | |
| `validSource` | Can this object feed the output (return OK) | Own |
| `pixelmapNew` | Set the mode and make the screen pixelmap | Own, required |
| `clutNew`, `queryCapability` | Another palette; capability query | Own, both return fail |
| **Palette** (829-842) | | |
| `entrySet`, `entrySetMany`, `entryQuery`, `entryQueryMany` | Write and read palette entries | Own, set required |
| **Screen pixelmap** (595-764) | | |
| `validSource`, `resize`, `match`, `allocateSub` | Source check, resize, make back and depth buffers, sub-window | Lib `mem` |
| `copy`, `copyTo` | Send a whole frame to the screen | Lib `mem` (CPU window) or own |
| `copyFrom`, `fill` | Read the screen back; clear it | Lib `mem`; own or engine optional |
| `doubleBuffer` | Show the back buffer (calls `copy`, or stretch) | Lib `gen` (`pmgen.c:79`) |
| `copyDirty`, `copyToDirty`, `copyFromDirty`, `fillDirty`, `doubleBufferDirty` | Same, for a list of rectangles | Lib `gen` |
| `rectangle`, `rectangle2` | One- and two-colour outlines | Lib `gen`; engine lines optional |
| `rectangleCopy`, `rectangleCopyTo`, `rectangleCopyFrom`, three `...StretchCopy` | Block and scaled copies | Lib `mem` or own |
| `rectangleFill`, `pixelSet`, `line`, `copyBits` | Fill, pixel, line, 1-bit glyphs | Lib `mem`; engine optional |
| `text`, `textBounds` | Text | Lib `gen` |
| `rowSize`, `rowSet`, `rowQuery`, `pixelQuery`, `pixelAddressQuery`, `pixelAddressSet`, `originSet` | Scanlines, pixel read and address, origin | Lib `mem`, or `null` with no CPU window |
| `flush`, `synchronise`, `directLock`, `directUnlock`, `getControls`, `setControls` | Wait for hardware, direct access, settings | Lib `gen`; own if the engine runs behind |

The `mem` calls need a CPU address for the screen. `mcga` has one (A0000h) and writes little itself
(`drivers/mcga/devpixmp.c:161-231`). `vesa` shows the banked case (`drivers/vesa/devpmw.c`, `devpmwb.c`).

## 3. The simplest existing driver

`mcga`: 1,482 lines (`.c`, `.h`, `.asm`); 320x200, 8 bpp (`driver.c:37`); its own code is the INT 10h mode set, DAC
palette and tables. `vesa`: 4,791 lines; 8 to 32 bpp (`outfcty.c:78-142`); adds a mode list and banked copies.

Toolchain (`132` `make/watcom.mak:132-150`): Watcom `wcc386`, `wlink`, `wlib`, a MASM-style assembler, dmake-style
makefiles, `ddi_lib/*w.lib` (in the tree), the `brdstub.exe` stub. Whether Open Watcom builds it is **not checked**.

## 4. Where rendering happens

- The software renderer writes into a memory pixelmap. The driver's `match` makes it in system memory.
  `doubleBuffer` or `rectangleCopy` then sends it to the screen (`dossys.c:415,503,511`).
- That copy uses 64-bit FPU loads (`core/pixelmap/memloops.asm:2611`). We have a 387.
- A driver **can** take triangles: it offers a primitive library (`3dfx_dos` is the example; `pentprim` is the
  software one). BRender looks for it on the render destination first (`devsetup.c:667-694`).
  A memory back buffer therefore gets the software one (inference).

| Work | Mach8 engine |
|---|---|
| Frame copy, mode 13h | No help: VGA memory, engine not used |
| Frame copy, 8514 mode | Through the pixel port, slower than VGA memory |
| Screen clears, 2D rectangles, lines, on-card copies | Yes, in 8514 mode; games do these mostly in system memory (inference) |
| Flat triangles | Possible with our own primitive library and a program that renders to the card. Game must sort, no Z |
| Textured, Gouraud or Z-buffered triangles | No |

## 5. Colour depths

8 bpp palette first: it is all `mcga` offers and what Carmageddon asks for in software. 15/16 bpp only for a program
that requests it (renderer: 8, 555, 565, 888, `drivers/pentprim/match.c:568-571`). It doubles the copy time.

## 6. Mach8 against Mach32 (from `docs/mach32_groundwork_2026_12_26.md`)

| Item | Mode 13h driver | Accelerated-mode driver |
|---|---|---|
| Mode set and palette | Same (BIOS, VGA ports) | Separate: different clock chip and DAC (Mach32 DAC is 6 or 8 bit) |
| Source compare 92EE/EAEE | Not used | Missing on Mach32; only keyed engine copies need it |
| `EXT_GE_CONFIG`, `MAX_WAITSTATES`, pitch and offsets | Not used | Different layouts; set our own, never the Mach8 values |
| CPU window to video memory | Both | Mach32 only, 64 KB banks: the copy need not use the pixel port |

The work list says only the mode set differs; these rows add to that.

## 7. Effort

1. Build set-up (Watcom, assembler, makefile); rebuild `mcga` unchanged. Likely the awkward part (inference).
2. Card detect and a mode table; a copy routine suited to our bus; changed-area copy if it pays.
3. Optional accelerated mode: mode set and palette per card, own rectangle and pixel code, engine waits.
4. Optional, much larger: a primitive library for flat triangles. Useful to our own programs only.
First test, in an emulator, no build:
- Take a DOS BRender game (Carmageddon or its demo; availability not checked here).
- Note its BRender version string if it shows one. Put a junk `MCGA.BDD` beside the program and start it.
- If it fails with "Could not start driver", it loads files and X24 can reach it. If nothing changes, it either
  links the driver in or looks elsewhere; watch its file opens to tell which.
- Then put `132` `dll/mcga.bdd` there. If it runs, the game's framework satisfies the 1.3.2 imports.
  Do the same with `vesa.bdd` for 640x480.

## Not found

Which shipped DOS games load a `.BDD`, and their BRender versions. Source for `RAGE_DOS` (`132` has `rage_win` and
`3dfx_dos`). Argonaut's driver documentation. Any `pentprim` or game frame rate on a 486 like ours.
