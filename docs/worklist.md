# Work list

At most 30 open items, one or two lines each, every one tied to a GitHub issue or marked *local*. An item
here is being worked or is next; the rest waits in `docs/worklist_backlog.md` (search, do not load). Done
items move to `docs/worklist_done.md` in the commit that lands them. Detail lives in the linked doc, never here.
Mach8 changes follow `docs/mach8_driver_method.md`: bed for pixels, card for speed (`tools\m8_card_cycle.ps1`).

## Now

- [ ] **X49 Doom 95 640x400** (#58) - cause: no 640x400x8 in the HAL, so SetDisplayMode failed and Doom drew into the 16 bpp desktop. Mode added (640x480 timings, V_DISP 400, sync moved for a letterbox); bed: Doom draws, 0.58 fps, 3,067 page-ins (no oneshadow, trace on). 320x200 on the VGA half stays the Doom route. Owed: card letterbox look; whether Doom draws doubled rows (bed census EngineWrites 0); 86Box ignores V_DISP 400 (`vid_ati_mach8.c:3265`). -> docs/directdraw_modex_vga_half_2026_11_21.md
- [ ] **Bench noise** (*local*) - idle-priority M8FINE fixed mem_to_mem/cursor_move in 5 of 6 card runs; card_x48_1 slow again (mem 72, text_gui 252): a second cause. bmp_card 114 vs 128 mode too.
- [ ] **Locked RAM** (*local*) - 1.8 MB of 5 MB locked, holders unknown: list VxDs/resident drivers, M8MEM before/after; lead: Deb386 (VMM debugger) to name the holders.
- [ ] **Bed parity round 2** (*local*) - I/O pricing inflates timed polls (bed boot 3.5 min vs card 40 s; unpriced exe for build work); memory cache-hit cost; Mach8 engine busy time. Source: ronnyroy111/inboard386 PAL/PROM equations.
- [ ] **X14 Test titles** (#58) - SDK samples left, Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender; WinBench 96. -> docs/test_titles_2026_11_13.md
- [ ] **X36 DirectXT showcase** (#58) - step 3 M8SHOW scene as Direct3D on Windows; step 4 DirectXT vs it.

## Next card trip

- [ ] **X18 + X31 flip2d Lock read-back and GetDC rows** (#58) - 28 of 55 Locks read back; GDI into a surface not marked dirty. `M8EPOCH.EXE 30`, owner present.
- [ ] **X19 DirectDraw blue screen** (#58) - GPF `0001:49DB` then `0E at 0137:BFF9A07C`; two more unisolated. Card 12-02: pg640d, pg640d, pg640 -> CreateSurface fails, desktop at 640x480 in black and white; later the second pg640d of a boot hung before setmode (power cycle). Bed runs clean: card-only, look at the flip/mode path. -> docs/directdraw_raise_bsod_2026_11_15.md
- [ ] **X39 Hung before the taskbar, 2 of 3 boots** (*local*) - 12-02: boots 548/549 clean, logs identical, CONFIG.BMD = CONFIG.SYS but menudefault. BOOTLOG ends at driver init; after the next hang read BOOTLOG.PRV: complete = shell/StartUp stage (M8FINE).
- [ ] **X30 FS3 via `CUSTOM.GRA`** (#58) - step 2 card run owed. -> docs/indy500_fs_renderer_2026_11_18.md
- [ ] **X45 columns: CLOCK_SEL divide-by-2** (#58) - no engine stretch on the Mach8 (guide, ATIM8, XFree86 read 12-02); try the pixel clock /2 on the 8514 side at 640x400, owner watching the monitor.
- [ ] **X50 VGA half: unchained (Mode X) page flips (owner, 12-02)** - X1 is mode 13h, one 64 KB page, each flip a copy (delta flip on the card); unchained 256 KB gives 3-4 pages at 320x200 and a flip is a start-address write. 11-02 ddraw Mode X died in SetPalette: build it in our HAL as X1 was. Demoscene method. -> docs/directdraw_modex_vga_half_2026_11_21.md
- [ ] **X51 Start-address scrolling, both halves (owner, 12-02)** - scroll by CRT_OFFSET (8514) or 0Ch/0Dh (VGA) instead of redrawing; first use a scrolling DirectDraw program. Owner at the monitor. -> docs/directdraw_modex_vga_half_2026_11_21.md
- [ ] **B2-B5 28800 and Mach8 bus knobs** (#43) - one probe per field, M8BUS then soak; combine winners with TEST.COM. -> docs/mach8_card_coverage.md

## Open, by issue

- [ ] **#49 Driver order** - device bitmaps, glyph cache (font + character), PATT_DATA brushes, polygon fill, colour compare, FIFO slot counting. D1, D2, D4, D8c, D9 in backlog.
- [ ] **#49 Mach8 upstream** - A1/A3/A4/A8/A10 model work and #8289 siblings. Backlog A-items.
- [ ] **#58 DirectDraw/3D engine** - L6 whole card for 3D (owner's primary focus 11-19), X10 D3D approximations, X17 describe-at-Unlock. -> docs/l6_card_for_3d_2026_11_19.md
- [ ] **#58 DirectSound** - X26 stability A/B; S6 stage 2 and 5. -> docs/sbds_mixer_plan.md
- [ ] **#58 DirectXT under DOS** - X29 HX title list, X38 desktop store port, X40 own game.
- [ ] **#58 Distribution** - X25 Have Disk INF (owner checks), refresh after X19.
- [ ] **#47 FastDoom** - X12 VGA-half whole-frame pushes; settings for SB sound.
- [ ] **#50 BlueSCSI** - bridge work; hot-swap media change via sense.
- [ ] **#41 Pace spinning drivers** - T130.MPD 500 Hz poll per command (seen 12-01), HSFLOP, ELNK3.
- [ ] **#52 xtide_mpd** - WINDISK ideas: retry + soft reset, media-change counter, real sense; X4(E) wedged-drive recovery; review finding 1.
- [ ] **#57 Mach8 levers to other drivers** - after DirectDraw. -> docs/cross_driver_levers_2026_11_01.md
- [ ] **#18 Floppy DMA above 1 MB** - repro bed never built.
- [ ] **#60 AVI playback** - VGA-half write ~1.15 us/B (X1 card); DirectDraw players can use X1's 320x200, GDI players draw via StretchDIBits on the 8514 half. Next: which player, decode cost. -> docs/video_playback_plan_2026_11_12.md
- [ ] **#51 Filesystem** - CHKDSK, then metadata share counted in xtide_mpd; leads FAT16 clusters, CH376 file-level, WINUDF.
- [ ] **Timer** (*local*) - T2 DOS box and serial at MinTimeSlice; T3 cost per tick; lead: lordofmice TimerRes.
- [ ] **X28 DOS agent** (*local*) - C4 live tail, stray connection, Esc at the keyboard.
