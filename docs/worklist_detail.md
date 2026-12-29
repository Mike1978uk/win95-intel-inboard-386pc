# Work list detail

Longer text for items on `docs/worklist.md`, moved out of the backlog 12-02 (owner). Search, do not load;
each entry names the live item it belongs to by its ID or title.

## Merged into live items (12-02 triage, `docs/backlog_triage_2026_12_02.md`)

- [ ] **X29 DirectXT, DirectX under DOS via HX (owner, 11-18)** - HX runs a Win32 program (`8e8acf3`); Windows-vs-DOS compare started (`8f9f3b4`); title list made 12-29, nothing run. -> docs/hx_dos_directx_2026_11_18.md, docs/hx_title_list_2026_12_29.md
- [ ] **X40 Own playable flat-shaded 3D game (owner, 11-20)** - m8dos and Direct3D front ends from one source; also X36 step 3. -> docs/d3d_benchmarks_and_games.md
- [ ] **X32 DOS agent** - refuse a detached run of a missing file; make Esc exit at the card's keyboard (Esc build `6e5637c`, not tested on 0.20.1). -> docs/next_session_2026_11_19_pm.md
- [ ] **L4 Card sitting (M)** - open: EXT_SHORT_STROKE follow-up M8SSV3. -> docs/mach8_levers.md
- [ ] **A8 Siblings of #8289 (TC1995, Discord 10-12)** - widen gated fixes (118 lines on `ATI_GRAPHICS_ULTRA`) to the 8514/ULTRA add-on and Mach32 at 8 bpp; regress four cards (G11); boot add-on on #8294 build.
- [ ] **A10 Host-side harness for the 8514 family (skiretic, 10-12)** - replay `MACH8_WLOG` captures against device sources; step 1 tap `e8a50f66a` on `mach8-tap`; makes A8 cheap.
- [ ] **L6 Whole card for 3D (owner, 11-19: primary focus)** - open: P2 other two outline loops; P4 in Windows HAL Z; status-read census (182,605 reads for 342,811 writes); P5b tilings; P6 in Windows; full-width strips; frame < 17.6 ms. M8D3DF grab hung the card once. -> docs/l6_card_for_3d_2026_11_19.md
- [ ] **D2 Glyph cache in the driver (#49)**, then icon/brush/save-under caches, encoding bitmap path. (see Driver order 2)
- [ ] **S6 SBDS mixes - the aim for DirectSound (owner, 11-24)** - open: stage 2 (store cost), stage 5 engine path untested. -> docs/sbds_mixer_plan.md
- [ ] **P4 First playable DOS demos** (flat-shaded flight, raycaster)
- [ ] **X10 Direct3D playable approximations (owner, 11-07)** - D1-D12 in `mach8_frame_rate_plan.md`; open: cut-outs, mips, blends, bilinear, clip cost, speed to 60 fps; card hang needs a cause.
- [ ] **X12 VGA-half memory path for whole-frame pushes (11-12)** - 1.83 us/B, no flush; FastDoom (#47). -> docs/video_playback_plan_2026_11_12.md
- [ ] **X15 Own DOS 3D renderer (owner, 11-13)** - engine fills, mask strips, keyed copies, textures resident as rows, 320x240; seed X7.
- [ ] **X17 8 bpp Lock programs: describe at Unlock (owner, 11-17)** - open: recolour in place, shape cache (~384 KB), masks default off; flip2d 4.33 fps; next asm row pass, faces as polygons. -> docs/playable_3d_plan.md, docs/captures/2026-11-17_partclear_card/
- [ ] **X26 Own DirectX stability and DirectSound (#58)** - stability A/B open (D3DIM patch `69f3ece`); Doom 95 sound benches; DOS 3D driver (`594650a`) after X12. -> docs/sbds_design_2026_11_23.md, docs/next_session_2026_11_23.md
- [ ] **X38 Port the desktop store to DirectXT under DOS (owner, 11-20)** - after X29; fingerprint-skipped sends, background store in m8dos.
- [ ] **X4 (E) XT-CF wedged-drive recovery (Fable finding 7, owner 11-14)** - recovery must redo XUB's init after SRST; wedge in bed with `IDE_COMMIT_US`, card after. -> docs/fable_review_2026_11_13_xtide.md
- [ ] **Upstream timing and correctness fixes to 86Box** once driver work settles.
- [ ] **WINDISK ideas for xtide_mpd** - retry + soft reset, media-change counter, real sense (#52).
- [ ] **BlueSCSI hot-swap** - removable LUN media change via sense; read WINUSB for mass storage/HID on Win9x.
- [ ] **CH376 file-level FAT access** (#51) - chip does FAT; sources dfmcwhir repos, `docs/resources_and_sources.md`.
- [ ] **XT-IDE review leftovers (Fable 11-13)** - finding 1: `-SkipDrvHd` after SRST (run DEBUG `i 30c` or drop switch, owner decides); finding 8 (low). -> docs/fable_review_2026_11_13_xtide.md
- [ ] **Apply the Mach8 levers to the other drivers (owner, 11-01)** - after Mach8/DirectDraw. -> docs/cross_driver_levers_2026_11_01.md

## Full text of items on the work list (12-02)

- [ ] **Locked RAM (handoff, no ID)** - 1.8 MB of 5 MB locked, holders unknown: list VxDs and resident drivers, M8MEM before/after on bed. -> docs/next_session_2026_12_02.md
- [ ] **Bed alignment round 2 (handoff, no ID)** - cache-hit memory cost in `inboard386.c`, then Mach8 engine busy time, vs `card_fp2`/`card_cwd1`; align bed SCSI chain to the card's. -> docs/next_session_2026_12_02.md, docs/captures/2026-12-01_bed_iobus/README.md
- [ ] **X14 Test titles** - DX SDK ddraw samples (Fswindow, Donuts, Stretch, Memtime left), Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender; steps 2, 4-7 untouched. WinBench/Winstone 96 as system bench, bed first. -> docs/test_titles_2026_11_13.md, docs/period_benchmarks_and_titles_2026_12_01.md
- [ ] **X36 DirectXT showcase** - open: step 3 (M8SHOW scene as Direct3D on Windows, card fps), step 4 (DirectXT steps vs it); DOS fps is the yardstick. -> docs/captures/2026-11-20_m8show_card/RESULTS_FIXED.TXT
- [ ] **X18 flip2d Lock read-back** - 28 of 55 Locks read the page back (bed 0 of 1,269); suspect `cur_hide`; `tools/m8epoch/M8EPOCH.EXE 30`, owner present. -> docs/captures/2026-11-17_flip2d_card/
- [ ] **X19 DirectDraw blue screen** - 8 bpp from 16 bpp desktop, then PERFLOG: GPF `0001:49DB` then `0E at 0137:BFF9A07C`; two more (11-18, 11-24) unisolated. -> docs/directdraw_raise_bsod_2026_11_15.md
- [ ] **X30 FS3 on the 8514 side via `CUSTOM.GRA` (owner, 11-18)** - step 2 card run owed; step 3 a drawing GRA; Indy 500 after. -> docs/indy500_fs_renderer_2026_11_18.md, docs/fs3_gra_log_2026_11_18.md
- [ ] **X39 Windows hung before the taskbar, 2 of 3 boots (11-20)** - boot DOSNET, read BOOTLOG.TXT, CONFIG.SYS vs CONFIG.BMD, Run/StartUp; no agent traffic until taskbar.
- [ ] **B2 One probe per 28800 field (M)** - AB bits 0/5 (zero-wait-state writes, off on card): M8BUS timing then a soak; B6h bits 2/5/6, B0h. -> docs/mach8_card_coverage.md
- [ ] **B3 Mach8 knobs under load (M)** - FIFO_OPT W_STATE_ENA, MAX_WAITSTATES in a FIFO-full burst.
- [ ] **B4 Inboard write-through cache over A0000 (M)** - coherent for packed-256 if flushed on bank switch.
- [ ] **B5 Combine the winners** - M8CONF + TEST.COM after each (SNP 8A hung the 5160 once).
- [ ] **Driver order (owner, 10-20)** - (1) device bitmaps (`RC_DEVBITS`), one off-screen allocator; (2) glyph cache keyed by font + character, mono expansion from video memory (XFree86 51 us/glyph); (3) PATT_DATA brush cache; (4) polygon fill, short strokes, floodfill; (5) source colour compare; (6) FIFO slot counting, batched set-up, `-oi`; (7)-(9) DirectDraw HAL, 3D, more colours. -> docs/next_session_2026_10_21.md
- [ ] **X25 Publish the Mach8 driver package** - `dist/mach8` preview (`32bfaac`, refreshed `f53c39e`); next Have Disk INF (owner checks), refresh after X19. -> dist/mach8
- [ ] **X31 flip2d GetDC text never sent (11-18)** - GDI into a DirectDraw surface does not mark rows changed; mark ReleaseDC/GDI rows dirty; fix with X18. Driver bug.
- [ ] **T2 (B) DOS box and serial at the chosen MinTimeSlice**, then owner puts it on the card.
- [ ] **T3 (B) Cost per tick** - bus cycles per tick interrupt. -> docs/captures/2026-10-10_timer/
- [ ] **X28 DOS network agent (owner, 11-18)** - released 0.20.0, 0.20.1 on card (`74c11c3`); open: C4 live tail, stray connection, Esc at keyboard. -> docs/dos_agent_capability_plan_2026_11_18.md

## Detail kept from the old list (6f92739), by item

- **X19** - no DirectDraw on the card until fixed (old rule; owner to confirm it still stands); read every Disable / ReEnable / m8_screen_done path for a selector used after free or freed twice.
- **X25** - full release gate: X19 fixed and TEST.COM clean.
- **X45** - column doubling: no Mach8 stretch known; look for one (guide, ATIM8) before giving up; the same check helps Quake's low modes, MS Flight Sim, X10 titles.
- **X48** - risk mechanism: a program that redraws only what changed (expecting the frame from two flips ago in its back buffer) shows wrong frames.
- **X42/X46** - counter of texels against screen pixels per textured triangle (twist, tunnel, MONSTERX).
- **D5** - whether our GDI driver can leave pitch 1024 while DirectDraw is exclusive; one card probe: CRT_PITCH 100 + CRT_OFFSET flip, no tearing. Mach8 1 MB, VGA half 512 KB: the VGA half cannot double-buffer 640x480x256; flips at 640x400 and below. VGA half or Mach8 as a registry/Display Properties choice, default Mach8 HAL.
- **X1** - a DirectDraw mode of 320x240 or smaller goes to the VGA half by default.
- **X20** - twist 23-24 page-ins / 10-11 page-outs a second vs 1.6 / 1.1 idle (11-18).
- **A3/A6** - check head_mach32_fixed has DONE.TXT and cmp every BIN against base_mach32, head_8514a against base_8514a.
- **D9** - string cache done 10-16 in bit-planes (83% hits); the 51 us/glyph target is unproven until a timed 5160 run. Polyline points off the 0-1023 grid: card coordinate range unprobed.
- **L6 (f)** - one 15-px stroke a byte: long edges cost more than LINEDRAW's 5.
- **X26/S6** - 12-01 status: stages 1, 3, 4 done; 5 built, VGA-mode busy reverted (fac0d15), engine path untested; 6 done once 11-26 (8211307).

