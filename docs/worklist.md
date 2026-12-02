# Work list

At most 30 open items, one or two lines each, every one tied to a GitHub issue or marked *local*. An item
here is being worked or is next; the rest waits in `docs/worklist_backlog.md` (search, do not load). Done
items move to `docs/worklist_done.md` in the commit that lands them. Detail lives in the linked doc, never here.
Mach8 changes follow `docs/mach8_driver_method.md`: bed for pixels, card for speed (`tools\m8_card_cycle.ps1`).

## Graphics (Mach8, VGA half, DirectDraw/3D, video model)

- [ ] **A3 Model fixes from A1/A2** - open: (6) fixed-pattern fill draws one row of four; (7) reads outside scissors = FFh; (8) blit source past x=1023; (9) SUBSYS_STAT monitor-ID bit; A6 8514/A crawl (`[M8P]` trace per 1x1 fill, `tools/a6_finish.sh`); gate Mach32 M8CONF tests 3-6/54 to Graphics Ultra. -> docs/captures/2026-10-11_m8probes/, docs/captures/2026-10-10_a6/
- [ ] **D3 3D probes (M)** (bed first, polygon fill fixed by X27) - polygon-fill triangle cost, pre-scaled column blits; Vectrex model: short strokes (9EE8) as vector list, re-probe EXT_SHORT_STROKE; read M8POLY first. -> tools/m8seq/M8POLY.ASM
- [ ] **X2-X5 16 bpp check** (#49) - check `b58beddb`/`d2e0a4d3` against card surfaces at 16 bpp (X2), GDI caches in spare rows (X3), exact-colour copies at any offset (X4), fewer row set-ups per send (X5); close what they cover, return the rest to the backlog.
- [ ] **X14 Test titles** (#58) - fswindow done 12-02 (fix b; card bench pixels same in 36, `card_x14b`); Foxbear PARKED 12-02 (owner, like MTM): hangs on its loading screen on the card, Lock-bound on the bed; back only when the cause is understood or the driver changes; switcher, memtime numbers, Foxbear, Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender; WinBench 96. -> docs/test_titles_2026_11_13.md, docs/captures/2026-11-15_x14_ddraw_bed/README.md
- [ ] **X36 DirectXT showcase** (#58) - step 3 M8SHOW scene as Direct3D on Windows; step 4 DirectXT vs it.
- [ ] **X18 + X31 flip2d Lock read-back and GetDC rows** *card trip* (#58) - 28 of 55 Locks read back. X31 not reproduced 12-02: bed flip2d counter advances (frame 92 -> 100), bed flips 8 bpp (model `26fd9ec4c`). `M8EPOCH.EXE 30`, owner present.
- [ ] **X19 DirectDraw blue screen** *card trip* (#58) - GPF `0001:49DB` then `0E at 0137:BFF9A07C`. Card 12-02: pg640d, pg640d, pg640 -> CreateSurface fails; boot 549's "hang" was M8BENCH faulting in DIBENG Output on a pen with style FFFF (GDI heap overwritten) after a pg640d. Card soak 12-02 (pg640d, pg640, M8BENCH x6) hung in round 1 inside M8BENCH setup (ellipses into memory bitmaps; no dialog, hourglass); setup now logs each step. Second soak: pg640d/pg640 failed 3 of 8 (exit -1), round 5 hung at DirectDraw start (only the header line). Bed same sequence clean: card-only. Owner: likely resource exhaustion. Not forced again (owner 12-02): capture when one occurs (photo, M8BENCH/M8DDB step lines; M8DDB availphys reads 0 on every card run, so use M8MEM). -> docs/directdraw_raise_bsod_2026_11_15.md
- [ ] **X30 FS3 via `CUSTOM.GRA`** *card trip* (#58) - step 2 card run owed. -> docs/indy500_fs_renderer_2026_11_18.md
- [ ] **X45 columns: CLOCK_SEL divide-by-2** *card trip* (#58) - no engine stretch on the Mach8 (guide, ATIM8, XFree86 read 12-02); try the pixel clock /2 on the 8514 side at 640x400, owner watching the monitor. Same trip: the X49 640x400 letterbox look (86Box ignores V_DISP 400).
- [ ] **X50 + X51 Start-address page flips and scrolling (owner, 12-02)** *card trip* - X50 VGA half unchained (Mode X): X1 is mode 13h, one 64 KB page, each flip a copy (delta flip on the card); unchained 256 KB gives 3-4 pages at 320x200 and a flip is a start-address write. 11-02 ddraw Mode X died in SetPalette: build it in our HAL as X1 was. X51 scroll by CRT_OFFSET (8514) or 0Ch/0Dh (VGA) instead of redrawing; first use a scrolling DirectDraw program. Demoscene method; owner at the monitor. -> docs/directdraw_modex_vga_half_2026_11_21.md
- [ ] **B2-B5 28800 and Mach8 bus knobs** *card trip* (#43) - one probe per field, M8BUS then soak; combine winners with TEST.COM. -> docs/mach8_card_coverage.md
- [ ] **#49 Driver order** - device bitmaps, glyph cache (font + character), PATT_DATA brushes, polygon fill, colour compare, FIFO slot counting. D1, D2, D4, D8c, D9 in backlog. Glyph cache shipped `29419f9a`, slot counting in the fast paths `a517d007`; their WIP branches deleted 12-02.
- [ ] **#49 Mach8 upstream** - A1/A3/A4/A8/A10 model work and #8289 siblings. Backlog A-items.
- [ ] **#58 DirectDraw/3D engine** - L6 whole card for 3D (owner's primary focus 11-19), X10 D3D approximations, X17 describe-at-Unlock. -> docs/l6_card_for_3d_2026_11_19.md
- [ ] **#58 DirectXT under DOS** - X29 HX title list, X38 desktop store port, X40 own game.
- [ ] **#58 Distribution** - X25 Have Disk INF (owner checks), refresh after X19.
- [ ] **#47 FastDoom** - X12 VGA-half whole-frame pushes; settings for SB sound.
- [ ] **#60 AVI playback** - VGA-half write ~1.15 us/B (X1 card); DirectDraw players can use X1's 320x200, GDI players draw via StretchDIBits on the 8514 half. Next: which player, decode cost. -> docs/video_playback_plan_2026_11_12.md

## Sound

- [ ] **#58 DirectSound** - X26 stability A/B; S6 stage 2 and 5. -> docs/sbds_mixer_plan.md

## Storage and peripherals

- [ ] **#50 BlueSCSI** - bridge work; hot-swap media change via sense.
- [ ] **#41 Pace spinning drivers** - T130.MPD 500 Hz poll per command: `push 7D0h` (2,000 us) before `push 10857h` (HwTimer) at file offsets 0x8B4 and 0x970, dwords at 0x8B6/0x972 (12-02); test a longer interval on the bed with an AIN-on CD, latency vs bus time. HSFLOP, ELNK3.
- [ ] **#52 xtide_mpd** - WINDISK ideas: retry + soft reset, media-change counter, real sense; X4(E) wedged-drive recovery; review finding 1.
- [ ] **#18 Floppy DMA above 1 MB** - repro bed never built.
- [ ] **#51 Filesystem** - CHKDSK, then metadata share counted in xtide_mpd; leads FAT16 clusters, CH376 file-level, WINUDF.

## System (memory, timing, beds, benches)

- [ ] **Bench noise** (*local*) - one question left: mem_to_mem is still bimodal on the card (82, 109 vs 328 in card_noise1/2) with idle M8FINE, so a second cause; the two runs otherwise agree within 12%, geomean 1.011. Next: one bench with a per-test idle line.
- [ ] **Locked RAM** (*local*) - bed 12-02: fresh boot 1,728,512 B locked; after pg640d 1,859,584 then 1,753,088 after a second: no DirectDraw leak, the count swings ~130 KB. Unneeded loads (card BOOTLOG): DRVSPACX 54 KB, MTRR 12 KB (init fails), TORISAN3, ATAPCHNG 11 KB each; UMAXIS11 stays (scanner fitted). Lead: Deb386.
- [ ] **Bed parity round 2** (*local*) - I/O pricing inflates timed polls (bed boot 3.5 min vs card 40 s; unpriced exe for build work); memory cache-hit cost; Mach8 engine busy time. Source: ronnyroy111/inboard386 PAL/PROM equations.
- [ ] **#57 Mach8 levers to other drivers** - after DirectDraw. -> docs/cross_driver_levers_2026_11_01.md
- [ ] **Timer** (*local*) - T2 DOS box and serial at MinTimeSlice; T3 cost per tick; lead: lordofmice TimerRes.

## Tools

- [ ] **X28 DOS agent** (*local*) - C4 live tail, stray connection, Esc at the keyboard.
