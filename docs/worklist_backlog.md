# Work list backlog

Open items not on `docs/worklist.md`, IDs kept. Search, do not load. An item moves to the work list
when it is next; the owner drops what has not moved in a month.

## Graphics (Mach8, VGA half, DirectDraw/3D, video model)

- [ ] **XOR-fill tuning of the 16 bpp box split (handoff, no ID)** - first design's 1.59x. -> docs/next_session_2026_12_02.md
- [ ] **X1 sub: Alt-Tab / DOS box from VGA mode on the card** - same doc.
- [ ] **A1 Chapter 9 coverage (desk), after the PR (owner, 10-11)** - ATI extended registers into `docs/mach8_card_coverage.md`.
- [ ] **A4 Appendices (desk), after the PR (owner, 10-11)** - EEPROM map, BIOS interface, CRT parameters, clocks, RAMDAC vs model.
- [ ] **A7 follow-up (inside done A7)** - INMOS IMSG176 DAC model.
- [ ] **B1 28800 knobs from static sources (desk)** - register/bits/trade table from the 10 registers where card and bed differ; VVESA, XFree86 `aticlock.c`, Ferraro ch. 19.
- [ ] **C1 Settle the facts (both halves)** - open: is the DAC shared; can the CPU use VGA memory while the Mach8 drives output (owner, 10-16); M8FLIP v2 clock index. -> docs/captures/2026-10-11_m8probes/
- [ ] **C4 Pick the winner for driver and demo**, TXTBENCH-style counts.
- [ ] **L3 Desk** - left: EEPROM byte map vs `docs/rom_and_eeprom_dumps.md`; ROM mode tables (B0/B1/B4/B5/BA/BB/BD/BF); ROM API arguments (72DDh). -> docs/mach8_levers.md
- [ ] **D1 TXTBENCH extensions** - bitmap, long fill, palette tests; count port writes.
- [ ] **D4 More than 256 colours (owner, 10-11)** - dithered fills (PATT_DATA), palette split per band, error diffusion for stills; RAMDAC is 6-bit.
- [ ] **D5 DirectDraw, Mach8 first (owner, 10-17)** - (a) Mach8 HAL ships (`m8dd32.c`/`dd16.c`); open (b) VGA-half back end (= X1/X12), registry choice, default Mach8 HAL. -> docs/mach8_directdraw_plan.md
- [ ] **D6 VGA-half framebuffer driver on VFLATD (owner, 10-16)** - 640x480/800x600 x 256 fallback, base for D5.
- [ ] **D9 New league (owner, 10-16)** - open: colour-compare transparency, bitmap cache LRU + room; styled pens, polyline off-grid, Pixel gets, ScanLR, StretchBlt, DibToDevice edges.
- [ ] **D8c Parity with ATIM8 modes (owner, 10-16)** - open: 16 colours at 800x600, 1024x768 (4-bit mode); 256 colours built `9bd77c2`. D8 regression list per build: `docs/mach8_driver_design.md`.
- [ ] **P1-S Spread every learning across the whole driver (S1-S8)** - a win is done when each place has it.
- [ ] **P1 Finish the DirectDraw lessons** - asm masks, asm hash, feeder; X19 gates any showcase.
- [ ] **P2 Three Windows titles playable, one Direct3D**
- [ ] **P3 Engine core factored out, DOS back end, Windows-vs-DOS number**
- [ ] **P5 Period API reads, then cleanest port**
- [ ] **P6 Distribution** - dist refresh, Have Disk INF, DOS kit, showcase write-up.
- [ ] **X7 3D stage 2: engine-drawn 3D at 8 bpp** - wireframe lines, raycaster columns not started; HAL `e05650a`. -> docs/mach8_3d_research.md
- [ ] **X9 Frame rates, RAM, paging** - order of work in `docs/mach8_frame_rate_plan.md`; card hang (boot 226) open. -> docs/captures/2026-11-06_v10/README.md
- [ ] **X11 Burst-shaped sends (11-12)** - left: FIFO-wait trim at stop points, burst shape of Flip. -> docs/next_session_2026_11_12.md
- [ ] **X13 Monster Truck Madness on our D3D HAL (parked 11-13, owner)** - Locks the whole back buffer before triangles; open: lockscan black screen, stall before first Flip. -> docs/next_session_2026_11_13.md
- [ ] **X16 Showcase on existing 3D software (owner, 11-14)** - own-8514/A-mode titles, then a DOS 3D API (Creative CGL first) on the Mach8. -> docs/showcase_3d_candidates_2026_11_14.md
- [ ] **X21 Per-program display mode (owner, 11-17)** - launcher table or driver pop-up; depth change needs restart on Win95 retail; 8 bpp from 16 bpp already switches (`32bfaac`).
- [ ] **X23 Fable leftovers** - F2 4 (join count), F3 4 (teardown owner check), F3 5 (`m8dd_mode_changed` from `m8_switch_in`); F4 dropped 12-02 (no Fable time). -> docs/fable_review_f2.md, docs/fable_review_f3.md
- [ ] **X24 BRender `.BDD` as X16 lead (parked 11-20, owner)** - read export table in BRender MIT trees vs `mcga.bdd`; then Creative CGL. -> docs/x16_dos3d_api_sourcing_2026_11_17.md
- [ ] **X34 P6 in the Windows driver (owner, 11-19: A + C)** - A: 16 bpp fills on pattern registers reproducing `fb16.c` 4x4 Bayer; C: aperiodic P6 dither for D3D shading, never copied.
- [ ] **X35 16 bpp polish (owner, 11-19)** - (b) less grid-like 4x4 order; (c) palette retuned to desktop colours; (d) gradients.
- [ ] **X43 Computed surfaces for own scenes** - floor/sky from position, pentagrid as fills; for X36, X40.
- [ ] **X46 Own texture for each game texture (owner, 12-01)** - at load build few-colour large-block version, runs via `m8_bg_next`; per program in `M8D3D.INI`; counter first.
- [ ] **Mach8: queue writes per call** - fill `55d5624`, replay `1a18626`, joins `ffe9df0`, spans `3768ba1`; copy and lines open.
- [ ] **X20 Paging in the 8 bpp Lock path** - hash only locked rows; shrink shadow to two pages (= X48); VCACHE 128/256 moves cliff ~512 KB. -> docs/captures/2026-12-01_pg640_bed/, docs/mach8_frame_rate_plan.md

## Sound

- [ ] **S4 Mix on the 486 into one stream** (FastDoom's approach).
- [ ] **S5 Demoscene end** - cycle-exact speaker/DAC tricks, later study.
- [ ] **dxdiag Music tab fault, card only (owner, 11-24)** - USER.EXE `0004:4E8E` on slider drag; no repro in bed. -> docs/next_session_2026_11_25.md

## Storage and peripherals

- [ ] **IE4 install broke the disk driver on the webcam image** - reproduce in a VM.
- [ ] **Creative WebCam II on LPT** - image `OneDrive\Desktop\win95_webcam.img`; measure camera transfer mode (nibble ~2 fps est., EPP ~8-9).
- [ ] **Iomega Jaz 2 GB on the T130B** - add to `docs/5160_tuned_config.md`.

## System (memory, timing, beds, benches)

- [ ] **X39 Hung before the taskbar** (*local*, to backlog 12-02: capture, do not force) - when it next hangs, read BOOTLOG.PRV: complete = shell/StartUp stage (M8FINE). Boots 548/549 clean, logs identical.
- [ ] **#57 Background I/O cost (from #59)** - IDLECOST nolan, noext, tick, three runs each against the 11-06 base. -> docs/captures/2026-11-06_noagent/
- [ ] **#57 BIOS at F0000 in the L1 (from #59)** - CTCHIP 1001h:1 = &10000011 (back up CPUSET.BAT), IDLECOST f0cache vs base, timed DIR /S.
