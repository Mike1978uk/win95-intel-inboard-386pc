# Work list triage, 2026-12-03

Read-only pass over `docs/worklist.md` (74 open items). Evidence: `worklist_done.md`, `worklist_detail.md`, handoffs 12-01..12-04, `retro_2026_12_03_batch.md`, `review_2026_12_01_plan_status.md`, `git log`. Nothing closed or edited; estimates are rough. Parked items (Foxbear, MTM, BRender) stay OPEN-OWNER.

| Item | Class | Evidence or next step | Estimate |
|---|---|---|---|
| A3 Model fixes from A1/A2 | OPEN-BED | Items 6-9 done (worklist_done.md:3); left: 8 bpp SCRGRAB diff of GDI strokes, A6 8514/A crawl, gate Mach32 M8CONF 3-6/54 | 6-10 h |
| X2-X3 16 bpp leftovers (#49) | OPEN-BED | X2 DD off-screen surfaces, X3 icons/text in spare rows; design items S9b | 10-16 h |
| X52 Fine pieces cut by draws | OPEN-BED | Solid edges done 9cb34b80; open: scan_sent, any_fine copy, send widening (retro_2026_12_03_batch.md carry-overs 1,3,5) | 5-8 h |
| X14 Test titles (#58) | OPEN-OWNER | fswindow done 12-02; Foxbear PARKED (owner); remaining titles are game runs | owner-driven |
| X36 DirectXT showcase (#58) | OPEN-BED | Steps 1-2 done; step 3 (M8SHOW scene in D3D on Windows) and 4 open (review_2026_12_01_plan_status.md P3.4) | 8-12 h |
| X18+X31 flip2d Lock read-back | OPEN-OWNER | X31 not reproduced 12-02 (4de0a69f); X18 needs M8EPOCH with owner present | 2 h, owner |
| X19 DirectDraw blue screen | OPEN-OWNER | Card-only, not to be forced (owner 12-02); capture photo + step lines when it occurs | event-driven |
| X30 FS3 via CUSTOM.GRA | OPEN-CARD | Step 2 card run owed (indy500_fs_renderer_2026_11_18.md) | 2-3 h |
| X45 columns CLOCK_SEL /2 | OPEN-OWNER | Owner at monitor; same trip as X49 letterbox look | 1-2 h, owner |
| X50 Unchained Mode X page flips | OPEN-CARD | Build in HAL on bed, verify on card; plan in directdraw_modex_vga_half_2026_11_21.md | 8-12 h |
| X51 Start-address scrolling | OPEN-OWNER | Owner at monitor; needs a scrolling DirectDraw program first | 4-6 h, owner |
| B2-B5 28800 / Mach8 bus knobs (#43) | OPEN-CARD | One probe per field then M8BUS soak; a hang needs a power cycle (restart request) | 6-10 h |
| #49 Driver order | OPEN-BED | Glyph cache 29419f9a and slot counting a517d007 shipped; left: device bitmaps, PATT_DATA brushes, polygon fill, colour compare | 12-20 h |
| #49 Mach8 upstream | DUPLICATE | Umbrella for A1/A3/A4 (own rows) and A8/A10 (worklist_detail.md); merge into A3 and the Later A rows | 0.2 h |
| #58 DirectDraw/3D engine | OPEN-BED | Umbrella: L6 P2-P6, X10, X17 (worklist_detail.md); real work remains | 20+ h |
| #58 DirectXT under DOS | OPEN-BED | X29 title list, X38 store port, X40 game: not started beyond 8e8acf37/8f9f3b41 | 10-16 h |
| #58 Distribution | OPEN-OWNER | Have Disk INF needs owner check; dist/mach8 is e3544f3 build (review_2026_12_01_plan_status.md P6.1) | 2 h + owner |
| #47 FastDoom | OPEN-BED | X12 VGA-half whole-frame pushes (1.83 us/B measured); SB sound settings | 6-8 h |
| #60 AVI playback | OPEN-DESK | Next step is to pick a player and size decode cost (video_playback_plan_2026_11_12.md); AVIINFO merged 1ef6cfe7 | 2-3 h |
| XOR-fill tuning of 16 bpp box split | OPEN-BED | Gain 1.59 did not carry (0.99), captures/2026-12-01_fb16_split/README.md:38 | 3-5 h |
| X1 sub: Alt-Tab / DOS box from VGA mode | OPEN-CARD | Not tested on card (directdraw_modex_vga_half_2026_11_21.md:135); untouched in review_2026_12_01_plan_status.md | 1-2 h |
| A1 Ch.9 coverage (desk) | OPEN-DESK | Write ATI extended registers into mach8_card_coverage.md; owner: after PR | 4-6 h |
| A4 Appendices (desk) | OPEN-DESK | EEPROM map, BIOS interface, CRT params, clocks, RAMDAC vs model | 4-6 h |
| A7 follow-up INMOS IMSG176 DAC | OPEN-BED | Model work, not started (A7 merged #8289) | 4-6 h |
| B1 28800 knobs, static sources | OPEN-DESK | Register table from VVESA, aticlock.c, Ferraro ch.19 | 3-4 h |
| C4 Pick winner for driver and demo | OPEN-CARD | TXTBENCH-style counts; no result recorded | 2-3 h |
| L3 Desk leftovers | OPEN-DESK | EEPROM byte map vs rom_and_eeprom_dumps.md, ROM mode tables, 72DDh args | 3-4 h |
| D1 TXTBENCH extensions | OPEN-BED | Bitmap, long fill, palette tests, count port writes | 3-4 h |
| D4 More than 256 colours | DUPLICATE | Dithered fills via PATT_DATA = X34 part A (16 bpp fills on pattern registers); palette split/error diffusion left over, fold into X34 | 0.2 h |
| D5 DirectDraw, Mach8 first | OPEN-BED | (a) HAL ships; (b) VGA-half back end + registry choice open (mach8_directdraw_plan.md) | 8-12 h |
| D6 VGA-half framebuffer driver on VFLATD | OPEN-BED | 640x480/800x600x256 fallback, not started | 16+ h |
| D9 New league | DUPLICATE | Colour-compare, bitmap cache, styled pens = Driver order items (4)-(5) and #49 Driver order; merge | 0.2 h |
| D8c Parity with ATIM8 modes | OPEN-BED | 16 colours 800x600, 1024x768 4-bit mode open; 256 colours built 9bd77c2 | 6-10 h |
| P1-S Spread every learning (S1-S8) | OPEN-DESK | Audit of each place; status per S in review_2026_12_01_plan_status.md (S1a/S1d, S8a todo) | 3-4 h |
| P1 Finish DirectDraw lessons | DUPLICATE | asm masks/hash = X17 next step (asm row pass); 'X19 gates' = X19; review says P1.1/1.2 done 3768ba1/312e5aa | 0.2 h |
| P2 Three Windows titles, one D3D | DUPLICATE | Same as X14 Test titles (+X10 D3D approximations); P2.1/P2.2 status in review_2026_12_01_plan_status.md | 0.2 h |
| P3 Engine core, DOS back end, Win-vs-DOS number | DUPLICATE | P3.2 done (92c1ee2, 456010b); remaining P3.3/P3.4 = X36 steps 3-4 | 0.2 h |
| P5 Period API reads, then port | DUPLICATE | Same as X16 (DOS 3D API) / X24; reading in p5_api_reading_2026_11_17.md, SGL read e94fe3a | 0.2 h |
| P6 Distribution | DUPLICATE | Same as '#58 Distribution' (dist refresh, Have Disk INF) | 0.2 h |
| X7 3D stage 2 engine 8 bpp | OPEN-BED | Wireframe done as m8dos outline (5a97d35a) but item text says not started; raycaster columns measured (7ee0ab1b); decide scope | 6-10 h |
| X9 Frame rates, RAM, paging | DUPLICATE | Order of work is mach8_frame_rate_plan.md = X10 D1-D12; card hang = X19/no-forced-repro rule | 0.2 h |
| X11 Burst-shaped sends | OPEN-BED | FIFO-wait trim at stop points, burst shape of Flip: not started | 4-6 h |
| X13 MTM on our D3D HAL | OPEN-OWNER | Parked by owner 11-13 | parked |
| X16 Showcase on existing 3D software | OPEN-OWNER | Owner's showcase pick; own-8514/A-mode titles, then CGL | owner decision |
| X21 Per-program display mode | OPEN-OWNER | Launcher table vs pop-up is the owner's decision; 8 bpp from 16 switches 32bfaac | owner, 4 h |
| X23 Fable leftovers | OPEN-DESK | F2 4, F3 4, F3 5 open; F4 dropped 12-02 (fable_review_f2/f3.md) | 2-3 h |
| X24 BRender .BDD lead | OPEN-OWNER | Parked by owner 11-20 | parked |
| X34 P6 in Windows driver (A+C) | OPEN-BED | A pattern-register fills, C aperiodic dither for D3D: not recorded done | 6-10 h |
| X35 16 bpp polish | OPEN-BED | (a) dropped via X41 1bf71098; (b) grid order, (c) palette retune, (d) gradients untouched; owner judges look | 4-8 h |
| X43 Computed surfaces for own scenes | OPEN-BED | For X36/X40; not started | 4-6 h |
| X46 Own texture per game texture | OPEN-BED | Counter first (texels vs pixels), then load-time few-colour version via m8_bg_next | 6-10 h |
| Mach8: queue writes per call | OPEN-BED | Fill 55d5624, replay 1a18626, joins ffe9df0, spans 3768ba1 done; copy and lines open | 4-6 h |
| X20 Paging in 8 bpp Lock path | OPEN-BED | Two-page shadow = X48 DONE (worklist_done.md, 12-02); open: hash only locked rows, VCACHE 128/256 | 4-8 h |
| #58 DirectSound | OPEN-CARD | X26 stability A/B (D3DIM 69f3ece), S6 stages 2 and 5 (stage 5 engine path untested) | 6-8 h |
| S4 Mix on 486 into one stream | DONE | SBDS mixes DirectSound channels on the 486 into one DMA stream: 804d5884, 55d37f3e; card bench 8211307 (sbds_mixer_plan.md) | 0 |
| S5 Demoscene end (speaker/DAC) | OPEN-DESK | Later study; no work recorded | open-ended |
| dxdiag Music tab fault, card only | OPEN-CARD | USER.EXE 0004:4E8E on slider drag; no repro in bed; try via V9x agent clicks | 2-3 h |
| #50 BlueSCSI | OPEN-BED | Hosted LUN merged 96b33733; hot-swap media change via sense open | 6-10 h |
| #41 Pace spinning drivers | OPEN-BED | Patch sites found (T130.MPD 0x8B4/0x970); test longer interval on bed with AIN-on CD | 2-4 h |
| #52 xtide_mpd | OPEN-BED | WINDISK retry + soft reset, media-change counter, real sense; X4(E) recovery; review finding 1 | 6-10 h |
| #18 Floppy DMA above 1 MB | OPEN-BED | Repro bed never built (Monster Floppy + patched HSFLOP + disk change) | 6-10 h |
| #51 Filesystem | OPEN-DESK | CHKDSK first, then metadata share; leads FAT16 clusters, CH376, WINUDF | 3-4 h |
| IE4 broke disk driver on webcam image | OPEN-BED | Reproduce in a VM; no result recorded | 3-5 h |
| Creative WebCam II on LPT | OPEN-OWNER | Camera hardware; measure transfer mode | owner, 2-3 h |
| Iomega Jaz 2 GB on T130B | OPEN-DESK | Add to 5160_tuned_config.md (no 'Jaz' hit there; facts in captures/2026-10-21_scsicache) | 0.3 h |
| Bench noise | OPEN-CARD | mem_to_mem bimodal with idle M8FINE; next: one bench with per-test idle line | 2-3 h |
| Locked RAM | OPEN-BED | Count swings ~130 KB, no DD leak; unneeded loads listed; Deb386 lead; unloading them on the card needs a config edit | 3-4 h |
| Bed parity round 2 | OPEN-BED | Memory cache-hit cost, Mach8 busy time; I/O pricing retired 12-02 (unpriced exe) | 6-10 h |
| #57 Mach8 levers to other drivers | OPEN-DESK | Gated 'after DirectDraw'; plan cross_driver_levers_2026_11_01.md | 4-6 h |
| Timer (T2, T3) | OPEN-CARD | MinTimeSlice DOS box/serial, cost per tick; lordofmice TimerRes lead | 4-6 h |
| X39 Hung before the taskbar | OPEN-OWNER | Capture only on recurrence (BOOTLOG.PRV); boots 548/549 clean | event-driven |
| #57 Background I/O cost (#59) | OPEN-OWNER | IDLECOST runs, agent-free so owner's (agent takes up to half the CPU) | 2 h, owner |
| #57 BIOS at F0000 in the L1 (#59) | OPEN-OWNER | CTCHIP change + agent-free IDLECOST on the card | 2 h, owner |
| X28 DOS agent | OPEN-CARD | C4 live tail, stray connection, Esc (0.20.1 on card 74c11c30); XMS leftover | 4-6 h |

## Counts

- DONE: 1
- ANSWERED: 0
- DUPLICATE: 9
- SUPERSEDED: 0
- OPEN-BED: 29
- OPEN-CARD: 10
- OPEN-OWNER: 14
- OPEN-DESK: 11
