# Work list

[Done list](worklist_done.md) · [Issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues) · [Progress page](../features/progress.md)

One list, grouped by component; graphics first and worked first. In each section the items above
`### Later` are being worked or are next. One or two lines each, tied to a GitHub issue or marked *local*
once picked up. Done items move to `docs/worklist_done.md` in the commit that lands them. Detail lives in the linked doc, never here.
Mach8 changes follow `docs/mach8_driver_method.md`: bed for pixels, card for speed (`tools\m8_card_cycle.ps1`).
Retro: after each batch of releases, one whole-machine retro (Sonnet) carries every new technique to the other parts - do more with less.
Faults seen now and then, with nothing to do until they happen again: [watch list](watch_list.md).

## Running order (12-22)

Finish what is started before starting more (owner, 12-22). Items are grouped so that one flash, one restart or one
trip to the machine serves several. (O) needs the owner at the 5160.

1. **Tray and sound controls** - headset tested by ear 12-23 (docs/captures/2026-12-23_headset/README.md); the build that followed (firmware 0083-0088)
   is on the card and published. Left (O): signal words near and far.
2. **BlueSCSI firmware, same flashes** - dock and sound buffers held only while in use, then USB sticks and cards (owner, 12-27); the browser later fetches the file
   (owner, 12-22). -> docs/bluescsi_inplace_flash_acceptance.md
3. **SCSI driver T130X** - 64 KB requests published 12-23; waits of the CD-RW, scanner and Jaz (O for media).
4. **Network** - first-join and set-up-retry items that only need a cold start (O), receive checks, throughput.
5. **Browser** - simplifier in the firmware (0087); next MicroWeb+ with it on screen (O), JPEG to small GIF, then TLS 1.3.
6. **Graphics, one card trip** (O) - X45, B2-B5, X50/X51, X18/X31, X30; bed work (A3, X2/X3, #49) before it.
7. **System** - locked RAM, timer, #51, #18 bed.
8. **Before release** - measure the finished tray and drivers; assembly only where it shows a saving, drivers first (owner, 12-22).

## Graphics (Mach8, VGA half, DirectDraw/3D, video model)

### Mach8 / 8514 half

- [ ] **#49 Driver order** - device bitmaps, glyph cache (font + character), PATT_DATA brushes, polygon fill, colour compare, FIFO slot counting. D1, D2, D4, D8c, D9 in backlog. Glyph cache shipped `29419f9a`, slot counting in the fast paths `a517d007`; their WIP branches deleted 12-02.
- [ ] **X45 columns: CLOCK_SEL divide-by-2** *card trip* (#58) - no engine stretch on the Mach8 (guide, ATIM8, XFree86 read 12-02); try the pixel clock /2 on the 8514 side at 640x400, owner watching the monitor. Same trip: the X49 640x400 letterbox look (86Box ignores V_DISP 400).
- [ ] **B2-B5 28800 and Mach8 bus knobs** *card trip* (#43, owner: next session) - one probe per field, M8BUS then soak; combine winners with TEST.COM. -> docs/mach8_card_coverage.md

### VGA half

- [ ] **X50 + X51 VGA half: unchained (Mode X) page flips; start-address scrolling, both halves (owner, 12-02)** *card trip* - X50: X1 is mode 13h, one 64 KB page, each flip a copy (delta flip on the card); unchained 256 KB gives 3-4 pages at 320x200 and a flip is a start-address write. 11-02 ddraw Mode X died in SetPalette: build it in our HAL as X1 was. Demoscene method. X51: scroll by CRT_OFFSET (8514) or 0Ch/0Dh (VGA) instead of redrawing; first use a scrolling DirectDraw program. Owner at the monitor. Mid-frame splits by PIT mode 0 synced to vertical retrace (S5). -> docs/directdraw_modex_vga_half_2026_11_21.md Also the VGA-half back end of the DirectDraw plan (was D5): docs/mach8_directdraw_plan.md

### DirectDraw and Direct3D

- [ ] **#58 DirectDraw/3D engine** - L6 whole card for 3D (owner's primary focus 11-19), X10 D3D approximations, X17 describe-at-Unlock.; X36 DirectXT showcase: step 3 M8SHOW scene as Direct3D on Windows, step 4 DirectXT vs it. -> docs/l6_card_for_3d_2026_11_19.md Have Disk set-up file (X25): the owner checks it.
- [ ] **X2-X3 16 bpp, what is left** (#49) - X2 DirectDraw off-screen surfaces at 16 bpp (create16 takes primary + back only); X3 icons/text in spare rows (saved bits done). Both design items (S9b).
- [ ] **X18 + X31 flip2d Lock read-back and GetDC rows** *card trip* (#58) - 28 of 55 Locks read back. X31 not reproduced 12-02: bed flip2d counter advances (frame 92 -> 100), bed flips 8 bpp (model `26fd9ec4c`). `M8EPOCH.EXE 30`, owner present.
- [ ] **X30 FS3 via `CUSTOM.GRA`** *card trip* (#58) - step 2 card run owed. -> docs/indy500_fs_renderer_2026_11_18.md
- [ ] **#58 DirectXT under DOS** - X29 HX title list, X38 desktop store port, X40 own game.

### Video and titles (AVI, FastDoom, test titles)

- [ ] **X14 Test titles** (#58) - fswindow done 12-02 (fix b; card bench pixels same in 36, `card_x14b`); Foxbear PARKED 12-02 (owner, like MTM): hangs on its loading screen on the card, Lock-bound on the bed; back only when the cause is understood or the driver changes; switcher, memtime numbers, Foxbear, Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender; WinBench 96. -> docs/test_titles_2026_11_13.md, docs/captures/2026-11-15_x14_ddraw_bed/README.md

- [ ] **Explorer scrolling is slow (owner, 12-23)** *local* - 12-24: about 70% of a repeat page in `SYSTEM` is drawing (1.7 of 2.4 s), 0.45 s the list's own work. 5160: the driver takes 1.75 of 2.2-2.4 s, 0.85 s of it checking and sending ~70,000 pixels of a page that did not change. Pixels are only ~130 ms of that; ~270 small sends at ~2.5 ms each are the cost. Holding the blank fills was worse (bed). Most of it is checking text rows for changes (bed). One box per text line: no gain; no check: 4x the pixels. Both dropped. Next: a cheaper check for short rows. -> docs/captures/2026-12-24_explorer_profile/README.md

### Later (owner 12-20: after the drivers are finished)

- [ ] **#47 FastDoom** - X12 VGA-half whole-frame pushes; settings for SB sound.
- [ ] **#60 AVI playback** - VGA-half write ~1.15 us/B (X1 card); DirectDraw players can use X1's 320x200, GDI players draw via StretchDIBits on the 8514 half. Next: which player, decode cost. -> docs/video_playback_plan_2026_11_12.md

### Model (86Box) fixes

- [ ] **A3 Model fixes from A1/A2** - M8A2 bed (fork `1de1577b4`) = card in all but SUBSYS_STAT bit 0 (latch timing): fixed-pattern fill, FFh reads outside the scissors, blit wrap, monitor ID done (12-03). Open: GDI short strokes change M8BENCH `lines` on the card only, though M8SSV6/7 show them exact and race-free in DOS (`docs/captures/2026-12-03_strokes_card8/`): next an 8 bpp SCRGRAB diff; A6 8514/A crawl (`[M8P]` trace per 1x1 fill, `tools/a6_finish.sh`); gate Mach32 M8CONF tests 3-6/54 to Graphics Ultra. -> docs/captures/2026-10-11_m8probes/, docs/captures/2026-10-10_a6/

### Later

- [ ] **XOR-fill tuning of the 16 bpp box split (handoff, no ID)** - first design's 1.59x. -> docs/next_session_2026_12_02.md
- [ ] **X1 sub: Alt-Tab / DOS box from VGA mode on the card** - same doc.
- [ ] **D6 VGA-half framebuffer driver on VFLATD (owner, 10-16)** - 640x480/800x600 x 256 fallback, base for D5.
- [ ] **A7 follow-up (inside done A7)** - INMOS IMSG176 DAC model.
- [ ] **C4 Pick the winner for driver and demo**, TXTBENCH-style counts.
- [ ] **L3 Desk** - left: six EEPROM words with no ROM reader; ROM mode-table entry bytes; B0/B1/B4/B5/BF per mode (code-driven). Map, 72DDh contract, BA/BB/BD done. -> docs/l3_desk_leftovers.md
- [ ] **D1 TXTBENCH extensions** - bitmap, long fill, palette tests; count port writes.
- [ ] **D8c Parity with ATIM8 modes (owner, 10-16)** - open: 16 colours at 800x600, 1024x768 (4-bit mode); 256 colours built `9bd77c2`. D8 regression list per build: `docs/mach8_driver_design.md`.
- [ ] **P1-S Spread every learning across the whole driver (S1-S8)** - a win is done when each place has it.
- [ ] **X11 Burst-shaped sends (11-12)** - left: FIFO-wait trim at stop points, burst shape of Flip. -> docs/next_session_2026_11_12.md
- [ ] **X20 Paging in the 8 bpp Lock path** - hash only locked rows; shrink shadow to two pages (= X48); VCACHE 128/256 moves cliff ~512 KB. -> docs/captures/2026-12-01_pg640_bed/, docs/mach8_frame_rate_plan.md
- [ ] **X7 3D stage 2: engine-drawn 3D at 8 bpp** - wireframe lines, raycaster columns not started; HAL `e05650a`. -> docs/mach8_3d_research.md
- [ ] **X13 Monster Truck Madness on our D3D HAL (parked 11-13, owner)** - Locks the whole back buffer before triangles; open: lockscan black screen, stall before first Flip. -> docs/next_session_2026_11_13.md
- [ ] **X16 Showcase on existing 3D software (owner, 11-14)** - own-8514/A-mode titles, then a DOS 3D API (Creative CGL first) on the Mach8. -> docs/showcase_3d_candidates_2026_11_14.md
- [ ] **X21 Per-program display mode (owner, 11-17)** - launcher table or driver pop-up; depth change needs restart on Win95 retail; 8 bpp from 16 bpp already switches (`32bfaac`).
- [ ] **X23 Fable leftovers** - F2 4 and F3 4 on the card 12-03 (M8D3DF hal: 16 tests clean, lit counts = bed); left F3 5: `m8dd_mode_changed` rebuilds the HAL and calls SetInfo, more than the review assumed, so run its bed probe (still D3D scene, Alt+Enter) before any change. -> docs/fable_review_f2.md, docs/fable_review_f3.md
- [ ] **X24 BRender `.BDD` as X16 lead (parked 11-20, owner)** - read export table in BRender MIT trees vs `mcga.bdd`; then Creative CGL. -> docs/x16_dos3d_api_sourcing_2026_11_17.md
- [ ] **X34 P6 in the Windows driver (owner, 11-19: A + C)** - A: 16 bpp fills on pattern registers reproducing `fb16.c` 4x4 Bayer; C: aperiodic P6 dither for D3D shading, never copied.
- [ ] **X35 16 bpp polish (owner, 11-19)** - (b) less grid-like 4x4 order; (c) palette retuned to desktop colours; (d) gradients.
- [ ] **X43 Computed surfaces for own scenes** - floor/sky from position, pentagrid as fills; for X36, X40.
- [ ] **Painted desktop for any card (owner, 12-28)** *local* - a small program that paints our pattern and the owner's own text through ordinary Windows drawing, a strip at a time: tens of KB, not a 2.3 MB wallpaper. Works in the bed, 256 and 65,536 colours. Next: a full repaint takes 3.8 s there against a wallpaper's 0.4, so keep a copy in video memory (DirectDraw); then the 5160 and a non-ATI driver. -> drivers/paintdesk/README.md
- [ ] **Mach32 card: Graphics Ultra+ bought (owner, 12-26)** *local* - an upgrade; the Mach8 gets finished first, starting with items both cards share. Registers compared and a first-day DOS test ready (`tools/m32day1`). Own driver only if that test shows a gain over ATI's `atim32.drv`; it could also keep a whole painted desktop in the card's spare ~1.1 MB (2 MB shared by both halves; 800x600x16 takes 0.96). Next, in the bed: `atim32.drv` falls back to VGA; pick the Mach32 in Display Properties, then ATI's `INSTALL.EXE`. Bus mouse: owner undecided. -> docs/mach32_groundwork_2026_12_26.md
- [ ] **Simon's TMC-950: speed on the real card (owner, 12-24)** *local* - card in 86Box, DOS and Windows drivers published, both run on Simon's PC (12-28). Next: the Winstone 96 result and driver version, then the BlueSCSI network. -> docs/future_domain_tmc950_2026_12_24.md, docs/simon_5150_bed.md
- [ ] **A real ST01 or ST02 (Disruptor's request for mkarcher's card; owner, 12-28)** *local* - card in 86Box and drivers published, emulator only. Next: Disruptor's test on a real card, with and without 0 wait states. -> dist/tmc850_st01/README.md
- [ ] **TMC-830 and TMC-820 (rasz_pl's links, 12-29)** *local* - read against Vortex286's TMC-830 write-up, both our drivers should run one: same register addresses, and we never look at the card's memory. The TMC-820 should match the ST01. Neither tested. Next: ask Vortex286 to try a TMC-830. -> docs/future_domain_tmc950_2026_12_24.md
- [ ] **Fractal texture demo (owner, 12-28)** *local* - one texture grown at start-up from a few additions (midpoint displacement: cloud, stone), kept in card memory and tiled by the engine. For our own demos and the painted desktop; games bring their own textures. -> docs/mach8_frame_rate_plan.md Y10, Y20
- [ ] **Bring our 86Box fork up to date (owner, 12-28)** *local* - it last took in 86Box on 10-18, about 7,000 commits back. Everything offered so far is merged (12-29), so it can start. What only our fork has, to offer or drop on the way: the T130B's select interrupt and disconnects (`T130X.MPD` stops without them) and our DaynaPORT+ extras.
- [ ] **Coverage and feedback (owner, 12-27)** *local* - one known user of our Windows 95 besides the owner (Simon, 5150); 23 downloads of the two 08-24 images. YouTube coverage once the current set is stable, tested and upstream.
- [ ] **Licences of what we publish (owner decides, 12-28)** *local* - BTstack in the BlueSCSI firmware is free for personal use or, by Raspberry Pi's own licence, on a Pico 2 W; neither is GPL-3, which the firmware is. `LICENSE` says Windows 95 is not included, while the releases link a disk image of an installed one. -> docs/published_parts_audit_2026_12_28.md
- [ ] **Published Windows image lacks the `inbrdpc.sys` safe-list line (12-27)** *local* - every 32-bit disk driver is refused until it is added by hand. Noted beside the downloads on the front page and the Windows 95 page 12-27 (owner); and on the release page; left: the line itself in the next image. -> docs/ios_safelist_howto.md
- [ ] **X46 Own texture for each game texture (owner, 12-01)** - at load build few-colour large-block version, runs via `m8_bg_next`; per program in `M8D3D.INI`; counter first.

## Sound

- [ ] **#58 DirectSound** - X26 stability A/B; S6 stage 2 and 5. -> docs/sbds_mixer_plan.md

### Later

- [ ] **Music played by the BlueSCSI itself (owner, 12-27)** *local* - MP3 files on its SD card, then internet radio, to the headset or dock;
  the 5160 only sends play and stop. In Windows a Media Player device (an MCI driver), not a player of our own. MIDI turned into sound
  later. Real CDs stay on the drive's cable to the Sound Blaster (owner).
- [ ] **S5 Demoscene end** - cycle-exact speaker/DAC tricks, later study. PIT tools (12-20, DOS only, Windows owns the PIT): mode 2 = linear 0.84 us clock at the same tick rate; mode 0 one-shot = wake at a point in the frame (raster splits, palette bars as Area 5150) or when a timed Mach8 fill ends, instead of polling. -> docs/captures/2026-12-20_iochrdy/README.md
- [ ] **SB Pro fixes, untested parts** (*local*) - `MSSBLST.DRV` 250 ms block: sounds other than start-up; Have Disk package `dist/havedisk-sbpro/` never installed.
- [ ] **USER.EXE fault at `0004:4E8E` (owner, 11-24)** - dxdiag Music slider on the 5160; 12-29 also in the bed, once, in Add New Hardware on pressing S in the list. Next: repeat it in the bed with and without our display driver. -> docs/next_session_2026_11_25.md, docs/captures/2026-12-29_tmcx_install_names/README.md

## Storage and peripherals

### SCSI card and T130X driver
- [ ] **Why Microsoft's driver reads faster than ours (owner, 12-29)** *local* - ST01 in 86Box: reads 846-979 KB/s against 1,022-1,033, though our writes are faster. First suspect: our check for lost bytes; not measured. -> dist/tmc850_st01/README.md
- [ ] **Tape drives (owner, 12-29)** *local* - neither `TMCX.MPD` nor `T130X.MPD` has run one. Add a SCSI tape drive to the emulator, then back up and restore with both drivers, from Windows and DOS.
- [ ] **One page for the BIOSes of these SCSI cards (owner, 12-28)** *local* - which version supports what, md5, and a link to where it is kept (minuszerodegrees has 4.0I to 8.5 and ST02 3.2, 3.3); link, don't host. -> docs/future_domain_tmc950_2026_12_24.md
- [ ] **Other people's cards (owner, 12-27)** *local* - the way Simon's went: model the card in 86Box, check it against the owner's with a DOS probe, write the driver, publish it with a comparison to the vendor's. After the TMC-950; next card not chosen. Simon suggests the Adaptec 6260. -> docs/aic6260_8bit_2026_12_27.md

- [ ] **#50 BlueSCSI** - owner 12-03: own T130B miniport (#61, branch `t130b-miniport`, docs/t130b_miniport_plan.md) (53C400 block mode for every length, disconnect/reselect). Stage 2 (IRQ 3, disconnect/reselect) done 12-04, bed + card. Firmware 12-04: board cannot reselect (bluescsi/RESELECT_PINS.md); block-friendly reads + 64-packet queue + reboot command on the card. NDIS done (done list). Left: bed repro of the <128-byte data-out fault (`T130.MPD` wedges, static read in bluescsi/T130MPD.md). -> bluescsi/REMOTE_ACCESS.md

- [ ] **T130X: IRQ 3 instead of polling (owner, 12-21)** *local* - Zip (ID 3) held on IRQ 3, published 12-21. BlueSCSI and network stay polled (waits < 100 us). On hold (owner, 12-24): measure the CD-RW and scanner waits (`DNTEST t130w`), hold them too if they hold the bus. -> docs/captures/2026-12-21_t130x_waits/README.md

### BlueSCSI firmware

- [ ] **BlueSCSI RAM tightening (owner, 12-14)** *local* - get back ~160 KB for TLS, browser, Bluetooth. 12-20 (0073, `cold1`): upstream TLS-in-flash rule fixed for Windows builds (+5.5 KB, upstreamable), start-up and rare-command code kept in flash behind `BLUESCSI_COLD_IN_FLASH` (off upstream): heap 151 -> 174 KB, on the card with network and disk rates unchanged (docs/captures/2026-12-20_cold1/). 12-24 (0091, `mem1`, on the card): the print converter's 12 KB is taken only while it converts. Not pooled: dock sound, printer and serial, which do run together. 12-28: dock, sound and browser buffers held only while used, 50 KB less fixed RAM (`lean2`, built; next: flash and test). Fixed RAM printed at every build. -> docs/bluescsi_ram_plan.md
- [ ] **#50 BlueSCSI upstream offers (owner, 12-11)** - first the LUN patch alone (use: DaynaPORT and jcs's TLS behind the disk's ID), split against current `main`, owner approves the text; the dock (USB host) patches as a second offer once serial, printer and the second dock are done; then the note to Brutman. -> features/upstream.md

### Network (DaynaPORT, Wi-Fi, NDIS, DOS networking, throughput)

- [ ] **#50 Receive filter: the 5160 gets only traffic it asked for (12-04, 12-20; merged 12-20 with the multicast item)** *local* - 0071 (dock chips pass multicast only when Windows registers one) and 0072 (broadcasts only about the 5160) on the card: wired idle 11,794 -> 12,206 SPIN, jitter 4% -> 1.7%. Wi-Fi idle 12-23: ~12,230 SPIN, the same as the wire. Left: IPX: only Doom net play uses it here (IPXSETUP, PDIPX, DOOMIPX.DLL) and needs a second machine, so if wanted pass a broadcast type once the 5160 has sent that type; from PiSCSI: re-learn IP and gateway on lease change and on a wired/Wi-Fi switch, drop stale frames on enable, "more data" only with a frame queued; Wi-Fi chip multicast without ENABLE MULTICAST (0x0D) parked unless a symptom appears. -> docs/captures/2026-12-20_idle_cost/README.md, docs/piscsi_networking_comparison_2026_12_11.md
- [ ] **#50 DOS networking (owner, 12-06)** - own ASPI manager `T130ASPI.SYS` done 12-11: 5160 DHCP + ping with `DP.COM -l 1`, PASS on an 8088 bed, published `dist/t130b_aspi/`. Next: mTCP tools and a DOS browser; the `-l` option goes to Brutman after the BlueSCSI LUN offer (below). -> drivers/t130b_aspi/README.md
- [ ] **#50 DOS access to the SCSI drives (owner, 12-13)** - the DOS half of `T130X.MPD`: BlueSCSI disk, Zip, MO, CD changer in the DOS boot entries only (docs/dos_windows_driver_pairing.md). First: Trantor's `TSCSI.SYS` on `T130ASPI.SYS` (LUNs above 0?), then ASPIDISK/DUSE and an ASPI CD driver + MSCDEX; own driver only if all fail on the XT.
- [ ] **#50 DAYNANET receive checks (local, 12-06)** - on the card boot 635: 0 errors at idle, 1 in 4,907 frames over 1 MB copies; 5160 -> PC 88-99 KB/s vs 102-127 published, unexplained. Next: A/B against `DAYNANET.OLD`, split failed READs from garbled records. -> docs/captures/2026-12-06_rxchecks_card/README.md
- [ ] **#50 DaynaPORT throughput (owner, 12-11)** - measure first, in a FULL boot: status reads per 128-byte block, per-command cost, byte moves, 5160 processing (counters in T130X, one card run, download and upload). Counters 12-11: status reads negligible, per-command cost is the lever (download 1,120 commands/MB vs upload 693; docs/daynaport_t130x_counters_2026_12_11.md). Then in that order: wired send fault (5160 -> PC 62 KB/s wired vs 102-127 Wi-Fi), more frames per READ (the driver already batches both ways; reads average about 1.2), LZ4 in 8 KB batches (ratio test 12-11: go, mixed browsing 2.73:1 mean, 1.72x per batch; small old-web pages 1.41x). Goal: upload to the 3C509B's 166 KB/s. Wired fault found 12-11: a full 4-frame USB send queue dropped frames (21 of 537); fixed (`P2H21_txwait1`, on the card 12-11): wired upload 61-68 -> 122-127 KB/s. Graphics lessons apply: one status check per batch; the Pico packs (and compresses) the next batch while this one moves. -> docs/daynaport_compression_ratio_2026_12_11.md
- [ ] **#50 First Wi-Fi join after boot reports a bad key (local, 12-07)** - 7 of 8 BlueSCSI logs since 12-04: BADAUTH, then the retry with the same key joins. Risk: patch 0015 could tell the tray "Key refused" for a right key. Patch 0017 (12-07) waits 3 s and retries: the bad-key message is gone, but the retry ends "connection failed" and the normal reconnect then joins, so the tray could still see a failure. 12-11 logs: refused in 3 of 7 saved logs (two may be one start), with and without the USB dock enumerating alongside, so not USB load. Also seen with a hub during USB start-up (12-14, recovered by ~11 s; docs/dock_hubs_2026_12_14.md). 12-20: joined first time on two flash restarts (`join1`, `join2`); that morning's refusals were a wrong saved key, not this. 12-20 re-read (W6): every refusal in the 12-20 logs was the wrong saved key, and one "failure" came 3 s after a join (the leave-then-join that 0068 fixed); both right-key starts joined in ~5 s. 12-23: the cold start joined first time (5.5 s), but a flash restart later that day had the right key refused once before the wire took over, so it stays open. -> docs/captures/2026-12-20_wifi_join/

### Dock (USB dock ports, PA075, dock sound, parallel through the Pico)

- [ ] **Printing to any wireless printer (owner, 12-27)** *local* - ask the printer for its resolution, paper, format and address
  (now fixed at 360 dpi, A4, ipps, `/ipp/print`); test on a simulated printer, then other makes; set-up guide with a list of printers
  known to work; then offer the firmware part to BlueSCSI.
- [ ] **#50 Dock, what is left (owner)** - COM2: bursts over ~1 KB into the 5160 lost bytes; retest on firmware 0084 or later. PS/2 keyboard and mouse behind the dock's hub never enumerate; a PS/2 mouse there could free COM1. DOS programs with no dock should report an error, not hang (Windows passes). -> docs/dock_ports_dos_and_com2_plan.md, docs/dock_hubs_2026_12_14.md
- [ ] **Windows restart around a BlueSCSI Toolbox restart (local, 12-13)** - likely cause: the BlueSCSI's devices leave the SCSI bus under running Windows (owner, 12-13; 12-13 flash crawled the same way). Fix: flash from the DOS boot. 12-21: the sw3 flash's `TBGET -reboot` hung the 5160 (DOS box open, keyboard dead); the image flashed only at the power cycle (docs/captures/2026-12-21_sw3_flash/). -> docs/next_session_2026_12_14.md
- [ ] **#50 Parallel devices through the Pico (owner, 12-13)** - Zip, LS-120, webcam in EPP/ECP with the Pico doing the protocol. First check: the ACP45EUZ's PL2305 is printer class only (no register access; its EPP/ECP requests are unpublished, 12-18 research: docs/dock_chips_research_2026_12_18.md); read the PA075's parallel chip descriptors, else a USB-parallel adapter with a register mode, or the USB versions of the drives as LUNs. -> same doc
- [ ] **#50 Sound through the dock's C-Media (owner, 12-11)** - Windows 95 driver proven on the 5160 12-14 (`dist/docksnd/`). Next: run `DOCKWAV.COM` from DOS on the card; measure the bus rate, then raise the 22 KB/s cap. -> docs/dock_sound_plan.md
- [ ] **#50 What can run at once on the BlueSCSI (owner, 12-13)** - a write-up of USB and bus contention: which dock devices, network and TLS can run together, per machine class (XT less, AT with 16-bit SCSI more); it sets the limits of the tray/Control Panel selector (one dock device at a time, or everything with the limits written down). 8 pairs measured, 18 not (12-28). Next, unattended: Wi-Fi with dock sound. -> docs/bluescsi_what_runs_together.md

### Remote access and files

- [ ] **#50 USB sticks and card readers on the BlueSCSI (owner, 12-27)** - one route for every size: a network drive named after the card, letter comes and goes with it, Eject in the tray. The BlueSCSI does FAT16 and FAT32, so a 32 GB card is one drive. -> docs/usb_storage_plan.md
- [ ] **#50 Light 5160 agent over SCSI; phone as keyboard, mouse and gamepad (owner, 12-13)** - the Pico carries TCP and the protocol; a small 5160 service/TSR takes typed records: command prompt, shutdown/restart from any screen, key/mouse injection, macros. Done when the agent's CPU cost is measured below the V9x agent's. Phone as keyboard, mouse and gamepad: a page on the Pico, no app; feeds the injection. After the doorbell bit. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 LRDP, lightweight remote desktop (owner, 12-13)** - window structure (~1 KB, on change) drawn in a browser, clicks as control presses; screenshot on request, RLE over SCSI, Pico makes the JPEG. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 Files to and from the 5160 over the network (owner, 12-13)** - BlueSCSI disk reachable from the network, a network LUN from a PC image, mTCP NetDrive under DOS, raw images of SCSI media for archiving. NetDrive works on the card 12-13 over the DaynaPORT (DOSNET, `DPL.COM` 0x61): a file each way, md5 equal (docs/captures/2026-12-13_netdrive_card/); next: timing, then the network LUN. Disk images from the network (owner, 12-13): the Pico fetches a CD/floppy image from a LAN share or URL and swaps it in; streaming CD images later. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 BlueSCSI management over its own network address (owner, 12-11)** - status, log and restart straight from the PC over the Pico's own IP (Wi-Fi or wired), so a BlueSCSI that stops answering SCSI can still be read and restarted without the 5160 or a power cycle. A hung firmware cannot answer: pair it with the watchdog. Grows into the Pico's web page (owner, 12-13): firmware upload and flash from the PC's browser (A/B slot), disk-image upload and swap for the virtual CD/floppy. -> docs/restart_hangs_2026_12_11.md, docs/bluescsi_remote_ideas_2026_12_13.md

### Browser and video proxy

- [ ] **#50 TLS on the BlueSCSI (@andrew-hoffman, 11-30)** - the Pico does the TLS crypto (jcs, upstream [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464), opcode 0x1D); Win95 TCP over DAYNANET. Rebased onto `main` with #464 (`C:\bs\src` tls464), 311 KB static + 211 KB heap measured; on the card as TLS52.hda (ID 5 LUN 2), no 5160 client. Kept as the browser's fallback; the proxy (next item) is the main route. -> docs/bluescsi_tls_review_2026_12_06.md
- [ ] **#50 A light browser for Windows and DOS (owner, 12-06; DOS added 12-20)** - Weight rule (owner 12-20): only what is shown crosses the bus - the Pico fetches, decrypts, strips scripts and styles, lays out for the 5160's width, scales and dithers images to its palette, streams (174 KB heap), and keeps simplified pages, images and history on the SD card, so back/forward/reload cost the Pico, not the web or the 5160's disk; the 5160 reads a screen at a time. Our own browser on MicroWeb's core (owner 12-20; [jhhoward/MicroWeb](https://github.com/jhhoward/MicroWeb) 2.1, GPL-2.0, credited): 1 stock MicroWeb in DOS through the proxy (baseline), 2 the fork, named MicroWeb+ (owner 12-20, as our DaynaPORT additions), light, offered back upstream, 3 pages from the Pico over SCSI instead of mTCP (no TCP/IP on the 5160), 4 the Windows front end; same page records for both. Windows (was): the Pico as a simplifying HTTPS proxy (TLS 1.3 via mbedTLS, gzip, scripts stripped, JPEG to small GIF, cookies) sharing the 5160's IP; the 5160 browser is MicroWeb's core with our Win32 layer at 800x600, save-to-disk. Phase 0 done 12-07; phase 1 done 12-07 on the card: the 5160 pings the Pico at 172.31.86.1 (6 ms, lwIP), router unaffected; +24 KB RAM, +25 KB flash. Phases 2-3 done 12-07: http:// and https:// pages fetched through the Pico (BearSSL, bad certificates refused). 12-20: the 5160 fetched https://example.com through the Pico (`http://172.31.86.1:8080/https://example.com/`, 200, page intact; firmware `bc1`). 12-21 (0076, on the card): the proxy also takes a proxy-aware client's `GET https://`, for MicroWeb+ (`tools/rawget/`). 0077 (12-21, on the card): an unsized reply to an HTTP/1.1 client is passed on chunked, so MicroWeb sees its end (it waited for a length). 12-21: stock MicroWeb ran on the card (step 1 done, MWEB boot entry, CuteMouse); MicroWeb+ forked (step 2), 800x600 16 colours the default -> tools/microweb/README.md. Next: the same in IE on screen (owner). Phase 4, the simplifier, done 12-23 (0087). Released as one set with the firmware, DOS driver and Windows front end, not piecemeal (owner 12-21, docs/browser_design_2026_12_06.md#release-one-set-when-it-all-works-owner-2026-12-21). Owner 12-20: TLS 1.3 wanted (BearSSL stops at 1.2); compared 12-20: mbedTLS 3.6 (in the pico-sdk, Apache-2.0, RP2350 SHA-256 hook), wolfSSL the fallback; measure both on the chip (docs/tls13_library_choice_2026_12_20.md); XPModernNetwork [XPModernNetwork](https://github.com/r57zone/XPModernNetwork) (XP schannel.dll on wolfSSL, TLS 1.3; local CA re-signs certificates, errors mapped to the browser's own; XP only). -> docs/browser_phase0_2026_12_07.md

### Tray and Control Panel

- [ ] **#50 BlueSCSI tray app: every BlueSCSI switch in one place (owner, 12-07; tray items gathered here 12-20)** - Weight rule (owner 12-20): one small program, no timers, state read when the menu opens or the firmware reports a change, each feature loaded only while used; a feature switched off frees its RAM on the 5160 and the Pico. Menu shows only what is attached (owner 12-20): with no dock, just what the Pico does itself (Wi-Fi, headset); a dock or a USB adapter alone adds its own entries. Wired and Wi-Fi switches done 12-20 (firmware 0075 + DNTRAY, on the card, owner-tested): each independent, wired wins while it has link, Wi-Fi ticked = failover, unticked only by choice; wired item only with an adapter; scan and list hidden with Wi-Fi off. Done so far: one tray icon for every BlueSCSI feature (Wi-Fi, print, Bluetooth, camera), growing from the Wi-Fi window. Link icon done 12-10: socket on the wire, bars on Wi-Fi, baseline for none (firmware 0037 flag 0x80 in the Wi-Fi info reply, `dntray.c`). Dock dot and blue headset done 12-18, read only on change (docs/bluetooth_plan.md). Also (owner, 12-14): playback device (Sound Blaster or BlueSCSI dock, via the Sound Mapper preferred device), parallel-port mode (printer/EPP/ECP), Bluetooth headset pairing. Wi-Fi joins 12-19: dots, fast refusal, keys on the card only; the "key refused" message on a saved key seen and right 12-20 (owner). 12-20 firmware 0068 + DNTRAY (on the card): a tray join no longer undone by its own leave, bars empty until the link is up (owner: signal read on connect only, no new polling); owed: one tray join with the key, and the bars with Wi-Fi not connected. -> docs/bluescsi_secrets_file.md, docs/captures/2026-12-20_wifi_join/
- [ ] **#50 Bluetooth and sound controls in the tray (owner, 12-15)** - Bluetooth off until turned on, radio included (owner 12-20: never on at start-up unless the tray asked; the card set to `Bluetooth=0` 12-20); dock or headset, never both; search, pair, Forget; "BlueSCSI not found" and "Dock: not connected" states, checked on opening; printer, serial, sound and other USB shown unavailable with no dock; choice of best sound (network off) or both (owner, 12-17). Owner 12-20: one "Select sound device" choice (named so 12-23) in the tray - Sound Blaster (or any installed card), dock, headset - set as the Sound Mapper preferred device, with fall-back to the Sound Blaster when the headset or dock goes away; a device turned off in the tray costs nothing: `DOCKSND.VXD` and `DOCKCOM.VXD` are already dynamic (VXDLDR), so load on first open and unload on close or off, and the Pico frees that device's pool (docs/bluescsi_ram_plan.md, round 4). -> docs/bluetooth_plan.md
- [ ] **#50 Wi-Fi window in the tray (owner, 12-07)** - one window: networks with signal and lock, Connect, Scan (list fills itself when the scan ends), Pause/Resume, status line; left click opens it, Start menu entry too. A Control Panel applet later if still wanted.
- [ ] **#50 BlueSCSI Control Panel and device modes (owner, 12-11)** - the Pico does each device's protocol work, the 5160 sees only finished SCSI devices: a USB stick or a fast parallel device (Zip, LS-120) as a removable LUN that reports "no medium" when absent or not selected, so plugging and mode changes need no reboot. Modes in `bluescsi.ini` (e.g. parallel = printer or a device), set from one `BLUESCSI.CPL` (Network, Ports, Devices, Card tabs); DNTRAY becomes its tray view. DOS sees the same: LUNs through ASPI, printer and serial through a TSR on INT 17h/14h (programs that write port registers directly cannot be served); loaded only from the DOS boot-menu sections, including a new plain-prompt entry (network up - 3Com now, DaynaPORT DOS driver when it works - and the dock, no agent, keyboard the owner's; `DOSNET` stays for the agent), never on the way into Windows (a real-mode T130B driver forces compatibility mode), and the TSR refuses to stay when Windows starts (INT 2Fh 1605h). After LPT2 and COM2. -> docs/dock_serial_parallel_2026_12_11.md

### Disks and floppy

- [ ] **#57 xtide_mpd (was #52)** - Write waits halved 12-21 (published): write rate 299 -> 314 KB/s (docs/captures/2026-12-21_xtide_w35/). WINDISK ideas: retry + soft reset, media-change counter, real sense; X4(E) wedged-drive recovery; review finding 1. Ceiling (12-20, corrected timer): word I/O 1.916 us/B = ~510 KB/s per sector on the bus; measure the driver's read rate against it - the gap is driver overhead.
- [ ] **#18 Floppy DMA above 1 MB** - repro bed never built; owner 12-20: a bed session later.
- [ ] **CF card upkeep (owner, 12-28)** *local* - defrag: little expected, joining requests over 36.7 MB gained 0.1% (docs/bus_optimisation_plan.md, A1). Trim: does the card take CFA ERASE SECTORS (IDENTIFY), and do writes ever stall. Zip, Jaz and MO have heads: defrag may help there.
- [ ] **#51 Filesystem** - CHKDSK, then metadata share counted in xtide_mpd; leads FAT16 clusters, CH376 file-level, WINUDF. Owner 12-20: keep (FAT32 or alternatives; CH376 leads in docs/resources_and_sources.md, dfmcwhir repos).

### Later

- [ ] **DMA patches without a test** (*local*) - `SCSIPORT.PDR` (no DMA SCSI card here), `LPT_INBOARD.VXD` (ECP), `QIC117_INBOARD.VXD` (no tape on the floppy controller); `ELNK3_NOMCAST.VXD` file sharing and long sessions. -> FIXES.md
- [ ] **WAIT86.COM on a real Setup** (*local*) - proven in 86Box only.
- [ ] **IE4 install broke the disk driver on the webcam image** - reproduce in a VM.
- [ ] **Creative WebCam II on LPT** - image `OneDrive\Desktop\win95_webcam.img`; measure camera transfer mode (nibble ~2 fps est., EPP ~8-9).
- [ ] **#50 USB webcam on the BlueSCSI (owner, 12-07)** - Sonix 0C45:64AB enumerates on the card (0023): 320x240 raw/MJPEG, iso up to 956 B/ms. Needs an isochronous USB host on RP2350 (lead: circuitpython PR #11450). -> docs/video_via_pico_research_2026_12_07.md
- [ ] **#50 Bluetooth on the BlueSCSI (owner, 12-06/12-07)** - headset plays Win95 sound with the dock (12-15) and without it, sharing the radio with Wi-Fi (12-17, 0.9 s lost of 105 s upstairs). Next: real stereo material, no Wi-Fi configured; then gamepad, tethering, mic. -> docs/bluetooth_plan.md
- [ ] **#50 Bluetooth headset from DOS alone (owner, 12-28)** - for a PC with a BlueSCSI and no dock or Windows. First run `DOCKWAV.COM` on the card to a headset already paired; then pairing from `bluescsi.ini` with no address needed. -> docs/dos_windows_driver_pairing.md
- [ ] **Game sound without a sound card (owner, 12-28)** *local* - after the BlueSCSI memory work. Jemm 5.87 loads and runs in the bed, before or in place of HIMEM (12-28, docs/captures/2026-12-28_jemm_bed/); on the 5160 exclude C000-DFFF. Windows' own EMM386 traps the AdLib port as well, and Windows starts with it, which it did not with Jemm (2 tries): use EMM386. It needs the CPU driver above. Next: can the Pico run an AdLib synth and a headset beside disk and network. Then Windows games on `DOCKSND.DRV`, a Windows MIDI driver, AdLib in DOS games; Sound Blaster effects decided after those. -> docs/resources_and_sources.md, "Game sound through the BlueSCSI"
- [ ] **#50 Online video through the proxy (owner, 12-07)** - Invidious-style pages to browse, a LAN converter (yt-dlp, ffmpeg) to Video 1/Cinepak; ProtoWeb's WarpStream as the no-helper option. EyeTV W ruled out as USB (lead is power only; Wi-Fi). -> docs/video_via_pico_research_2026_12_07.md

## System (memory, timing, beds, benches)

- [ ] **Bed parity round 2** (*local*) - I/O pricing inflates timed polls (bed boot 3.5 min vs card 40 s; unpriced exe for build work); memory cache-hit cost; Mach8 engine busy time. Source: ronnyroy111/inboard386 PAL/PROM equations.
- [ ] **Locked RAM** (*local*) - bed 12-03: the four unneeded loads out saved 13 KB, inside the ~135 KB swing between readings (88 KB expected), so not shown; MTRR also needs its registry entry removed or boot stops. Next: find the swing (Deb386), then measure. -> docs/captures/2026-12-03_locked_ram_bed/README.md
- [ ] **Timer** (*local*) - T2 DOS box and serial at MinTimeSlice; T3 cost per tick; lead: lordofmice TimerRes.
- [ ] **#57 Mach8 levers to other drivers** - after DirectDraw. -> docs/cross_driver_levers_2026_11_01.md

### Later

- [ ] **#57 Background I/O cost (from #59)** - IDLECOST nolan, noext, tick, three runs each against the 11-06 base. -> docs/captures/2026-11-06_noagent/
- [ ] **#57 BIOS at F0000 in the L1 (from #59)** - CTCHIP 1001h:1 = &10000011 (back up CPUSET.BAT), IDLECOST f0cache vs base, timed DIR /S.

## Tools

- [ ] **X28 DOS agent** (*local*) - C4 live tail, stray connection, Esc at the keyboard; leaves no XMS for DOS/32A programs (12-02: M8SHOW `fatal 4003`, .COM probes fine).
