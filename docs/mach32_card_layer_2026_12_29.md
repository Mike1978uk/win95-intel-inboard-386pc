# One code base for Mach8 and Mach32: the card layer (2026-12-29)

A survey of the source and ATI's guide (`references/ati_mach32/guide.txt`, "g" below = line number). Nothing
here ran on a Mach32. Lines marked (inf) are inference. Background: `mach32_groundwork_2026_12_26.md`.
Source files are in `drivers/mach8_display/src/` unless a path is given; `dos/` = `tools/dos3d/`.

## 1. What differs

Class: SAME, VALUE (other value), METHOD (other method), MISSING (not on the Mach32).

| Where | Register / behaviour, purpose | Mach32 needs | Class |
|---|---|---|---|
| `m8hw.c:368,394` `m8_hw_set_mode`; `m8d3d.c:3784,3802` `m8d3d_lores_set` | 7AEE=0Ah, EXT_GE_CONFIG | 5:4 is pixel width, 0Ah = 4 bpp. 8 bpp word 001Ah (inf); DAC bits 13:12, 14 (g10177-10221) | VALUE |
| `m8hw.c:349-404` set_mode; `dos/m8dos.c:1796-1838` `m8_open`; `dos/m8cube32.c:720-740` | CRT_PITCH 26EE, never written | Mach8 resets it on ADVFUNC or MEM_CNTL writes, Mach32 does not: write 128 (g7519-7524, g9605-9618) | VALUE (new write) |
| `m8hw.c:62-75,370-393` mode table; `m8d3d.c:3776-3803` 320x240; `m8hw.c:375-382` 640x400 | 5AEE, 46EE, x2E8-1EE8, 4AEE: timings and clock | Same registers; clock words and timings from the card's clock chip and monitor setting (g9519, g16024). 46EE bit 6 also locks overscan (g9645) | VALUE |
| `dos/m8dos.c:1838`, `m8cube32.c` | ADVFUNC=3 relies on the BIOS's shadow set 1 and depth | Set CRT_PITCH and 7AEE; set 1's timings are whatever the BIOS loaded (inf) | METHOD |
| no read anywhere (`m8hw.c:62-70`) | Monitor id, EEPROM | ATI INSTALL.EXE stores timings in the EEPROM: read it (7EEE, g12730) or leave the BIOS's sets (inf) | METHOD |
| `m8hw.c:79-81`; `m8dd32.c:403`; `dos/m8dos.c:1801-1803` | 76EE, 6EEE, 72EE: GE pitch and offset | Same. Offsets no longer cleared by ADVFUNC (g7523); we clear them. Base may not be 0, see MEM_BNDRY | SAME |
| `m8hw.c:399-400`; `m8dd32.c:2503,2691,3459,4942`; `fb16.c:1136`; `dos/m8dos.c` | 2AEE/2EEE: scan-out start, page flip (HI = 2) | Same units for 8 bpp (g9595). Add the base if not 0 | SAME |
| `enable.c:318-330` `m8_vga_show`; `m8dd32.c:4728-4800`, Flip to A0000 | Mode 13h on the VGA half; 8514 memory survives it | One 2 MB shared: 13h writes over the desktop unless MEM_BNDRY divides it (g12296-12320). With the boundary on, the engine cannot write below it, so GE and CRT offsets need that base (inf) | METHOD |
| `m8.h:17,230-245`; `screen.c:1058,5189`; `dd16.c:150-228`; `m8dd32.c:562,2483`; `dos` `PAGE1_Y` | 1 MB as 1024x1024: caches, cursor save, second page | First 1 MB works unchanged; 1 MB spare. Size is in MISC_OPTIONS 3:2 (g9872) | VALUE |
| `m8hw.c:92`, `345`, `2031-2044`, `2094-2110` `m8_hw_copy_keyed`, `m8_hw_cursor_move` (called `screen.c:556,5345`) | 92EE/EAEE source compare: cursor | Not there; 92EE reads R_MISC_CNTL (g12770). See section 3 | MISSING |
| `m8dd32.c:406,971-1002` `m8dd_key_rect` (from 4074); `1721-1736` `m8dd_ovl_queue` | 92EE/EAEE: DirectDraw source keys, overlays | Same | MISSING |
| `m8d3d.c:1563,2364-2365` `m8d3d_stamp_copy`, `3500` | 92EE: stamped shapes with compare on colour 0 | Same | MISSING |
| `m8hw.c:417-443` palette; `m8d3d.c:3928-3960`; `dos/m8dos.c:498-502,1727-1733,1814-1820`; `m8cube32.c` | DAC 02EA-02ED, 6 bits a gun | Same ports (g7322). Keep 7AEE bit 14 = 0. Guide warns off REP OUTSB (`m8hw.c:26-29`) for slow DACs (g7300-7312); the ISA bus is slow (inf) | SAME |
| `m8hw.c` `m8_outsw`/`m8_insw`, `m8_hw_mono` (1722 odd byte), `m8_hw_write_xlat`; `m8dd32.c:495-520,2956`; `*.asm` | Word I/O to E2E8 in an 8-bit slot | Same if BIOS leaves HOST_8_ENA 0; "may not function in some ISA systems" (g9850-9880). Byte order bit 12 is honoured at 8 bit widths (g10042) | SAME (card test) |
| `m8hw.c:138-160,285`; `m8dd32.c:415,936,4453`; `m8d3d.c`; `drivers/m8feed/src/M8FEED.ASM:47`; `dos` `room` | 9AEE, 9AE8: FIFO room, idle, data ready | Same, 16 entries (g10070) | SAME |
| `m8hw.c:234,306-315`; `m8dd32.c:422,2541-2600`; `dos` flip | 42E8 reset (900F/500F) and vertical blank latch | Same | SAME |
| `m8hw.c:2170` `m8_hw_marker`, `-Trace` `M8_STEP` | 56EE marker writes | Reserved for the boot ROM (g12955): drop on Mach32 | VALUE |
| `dos/m8dos.c:1800`, `m8cube32.c:728` | BEE8 index 5 MEM_CNTL = 5006 | "Normally not used" (g7756); linear setting | SAME (inf) |
| `dos/m8dos.c` depth test, `1810` | EEEE destination compare, B2E8 value | Same in 8 bpp; per R, G, B in 16 bpp (g11407-11450) | SAME |
| all drawing: `m8hw.c`, `m8d3d.c`, `m8dd32.c`, `poly3d.c`, `*.asm`, `dos` | x2E8/xAE8, BEE8, CEEE, A2EE-AEEE, BAEE/B6EE, C2EE-E6EE, C6EE, CAEE, D2EE/D6EE/82EE/8EEE, FEEE | Same (g9975-10060). RD_MASK: rotated only for 8514 commands, as we do (g9155-9175) | SAME |
| none: detection is absent (`bed/M8INFO.REG:4` only names the chip) | Card identity | Add: R_SRC_X (DAEE) reads back on a Mach32, as `tools/m32day1/M32DAY1.C:208-228`. CHIP_ID (FAEE) is defined for -6 and later only (g12948), so it cannot prove a -3 | METHOD |
| `dist/mach8/M8DISP.REG`, `M8DD32` registry info | ChipType, DACType, PNP id `*PNP090A` | Second REG/INF entry | VALUE |

Not used by us: MAX_WAITSTATES 6AEE (different layout, g9806), SCRATCH_PAD_0, memory-mapped registers.

Bench results recorded as Mach8 facts need a re-run, not an assumption: FIFO and port cost, `M8PATT`, `M8ABORT`
(set-up survives a read abort), `M8MAJMN` (MAJ/MIN survive fills), the PIX_TRANS dword rejection.

## 2. The layer

Drawing is SAME, so the layer is small and no drawing path gains a test.

| Item | Holds | Replaces |
|---|---|---|
| `card_detect()` | Mach8, Mach32 | new; called from `Enable`, `DriverInit` in M8DD32, `m8_open` |
| `card_mode_set(mode)` (+ 320x240) | timings, clock, 7AEE, CRT_PITCH | `m8hw.c:349-404`, `m8d3d.c:3776-3803`, the DOS `ADVFUNC=3` |
| `card_engine_init[]` + reset | one table | `m8hw.c:76-93`, `m8dd32.c:401-407`, `dos` set-up blocks |
| `card_key_copy(src, dst, key)` | keyed blit | `m8_hw_copy_keyed`, `cursor_move` part 3, `m8dd_key_rect`, `ovl_queue`, `stamp_copy` |
| `has_src_cmp` | flag | `m8_cur_keyed` (`screen.c:5311`), DirectDraw and stamp choices |
| `base` | byte/4 offset of the 8514 half | GE and CRT offset writes |
| `rows` | off-screen limit | `M8_CURSOR_SAVE_Y`, heap and cache bounds (first step: keep 1024) |

Chosen once at start, never tested per call:

- `key_copy`: cursor move (interrupt time), overlay queue (per frame), stamp copy (per shape). A function pointer,
  or in `m8d3d.c` a replay routine picked at load; in the 16-bit driver the flag goes in `M8_HOT`.
- `base`: added into the page word once; flips write the stored value.
- Palette, FIFO, host transfers, fills, lines, spans: no change.

DOS and 32-bit Windows code cannot share the 16-bit driver's objects, so share headers: `card.h` with the register
numbers (now copied in `m8.h`, `m8dd32.c:218-270`, `m8d3d.c:42-75`, four `.asm` files, `m8dos.c`, `m8cube32.c`)
and the tables. Each build includes the same values.

## 3. Keyed copies without source compare (all untested)

From the guide only. A = arbitrary key colour.

| Method | Registers | Limits |
|---|---|---|
| a. Two passes with a prepared mask: clear the shape, then OR the image (transparent pixels stored as 0) | CEEE mono source = blit, BEE8 A, AEEE/AAEE rd and wrt masks, BAEE/B6EE | A by pre-processing; mask plane stored once; twice the engine work. `m8_hw_plane_mix` (`screen.c:563-565`, the unkeyed cursor) already works this way |
| b. One pass, mono from the same source pixels: RD_MASK=FF, "mono true" where pixel = FF, foreground ALU leave | CEEE fg and bg = blit, mono = blit | Key FF only. g9075-9082: with colour and mono both from the blit, bit 7 of colour is replaced by the mono bit: may rule it out except for 00/7F-style colours. Probe first |
| c. Opaque runs: split the sprite into rectangles once, plain blit each | A2EE-AEEE | A; many port writes; good for the cursor and fixed sprites, poor for changing content |
| d. Mask from the host: colour from VRAM, 1 bit a pixel through E2E8 | CEEE mono = PIX_TRANS, fg = blit | A; CPU builds the mask, 1/8 of the pixel traffic. Guide does not say this combination works |
| e. CPU merge through the A0000 window or host blit, as `m8dd_host_rect` and the overlay path in `fb16.c` | - | A; bus traffic per pixel; always works |

Start: cursor uses the hardware pointer (no keying at all); DirectDraw uses a, falling back to e.

## 4. Mach32 features worth using

| Feature | Guide | On 68800-3 | Would be used by |
|---|---|---|---|
| Hardware pointer, 64x64, 2 bpp: 0AEE/0EEE offset and enable, 12EE/16EE position, 1AEE colours, 1EEE hotspot | g12446-12660 | yes (not listed as excluded) (inf) | `screen.c` cursor: no save, restore or keyed copy. Offset counts 2 bpp units from start of memory |
| All memory through the 64 KB window at A0000, paged by the VGA bank | g7040-7047; aperture "may not always function in ISA" | 64 KB window yes; 5EEE 1/4 MB aperture out of reach here (inf) | `M32DAY1`, then `fb16.c`, Lock shadow in `dd16.c`, uploads. Paging register is on the ATI VGA side (1CE); not surveyed |
| 16 bpp to 1024x768 (chip), DAC-limited | g303-307, g6560-6600, RAMDAC table g16059 | yes; ATI68875 modes to 800x600 (inf from table) | replaces `fb16.c`'s dithering; DirectDraw 16 bpp; twice the upload bytes. DP_CONFIG DATA_WIDTH must be 1 |
| Second megabyte | g9872 | yes with 2 MB | `screen.c` caches, `dd16.c` heap, painted desktop, third page. Scissor and Y limits need checking past row 1535 |
| Not on a -3: 8x8 mono pattern, separate source pitch/offset, F2EE mask, block write, 64-bit fill, memory-mapped registers | g309, g7019-7027, g7060, g7099, g7131 | no | - |

## 5. Order of work

Mach8 check: "bytes" = same binary bar link timestamps (inf that Watcom is otherwise repeatable); "pixels" =
M8BENCH and M8DDB hashes equal to the last good run.

| Step | Change | Mach8 check | Emulated Mach32 |
|---|---|---|---|
| 1 | `card.h`: register numbers and values from one place | bytes | - |
| 2 | One engine table, one mode-set function | pixels; card run | - |
| 3 | `card_detect`, `has_src_cmp`, `base` (Mach8 values: today's) | pixels | detection |
| 4 | `key_copy` behind the pointer, Mach8 routine unchanged | pixels | - |
| 5 | DOS: `m8dos.c` mode set through `card.h` | `M8DTEST card` pixels | picture, `m8_read_shown` against Mach8 |
| 6 | Mach32 mode set: 7AEE, CRT_PITCH, timings, palette | pixels | desktop with `M8DISP.DRV`; needs step 3 |
| 7 | Mach32 keyed copies (a, b, e) | pixels | compare hashes with the Mach8 bed; probes for b and d |
| 8 | Mode 13h sharing (MEM_BNDRY, `base`) | pixels | yes, if the model honours 42EE (not checked) |
| 9 | Hardware pointer, then 16 bpp, then spare memory | pixels | pointer and 16 bpp are modelled |

What the bed cannot settle (`86box_auto/src/video/vid_ati_mach8.c`):

- It reports CHIP_ID 22F7 (line 6521), which decodes as "XX", a -6. It may offer features a -3 lacks.
- It correctly has no source compare (writes gated at 5563, use at 1412).
- Behaviour measured on the Mach8 is gated on `ATI_GRAPHICS_ULTRA` (for example 452, 950-956, 1229); the Mach32
  path there has not been checked against a real card.
- Port and memory costs are not priced; FIFO, wait states, 8-bit host data and the ISA window need the card.
- Hardware pointer is modelled (`mach32_hwcursor_draw`, line 8365).

## Optional leftovers (owner, 12-29)

- X7 raycaster, engine-drawn 3D at 8 bpp. [mach8_3d_research.md](mach8_3d_research.md)
- D1 TXTBENCH extensions: bitmap, long fill, palette tests; count port writes. Built, not run. [txtbench_extensions_2026_12_29.md](txtbench_extensions_2026_12_29.md)
- C4 pick the winner for driver and demo, TXTBENCH-style counts. [txtbench_extensions_2026_12_29.md](txtbench_extensions_2026_12_29.md)
- A3 GDI short strokes change M8BENCH `lines` on the 5160 only; next an 8 bpp SCRGRAB diff. [capture](captures/2026-12-03_strokes_card8/)
