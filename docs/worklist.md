# Work list

[Done list](worklist_done.md) · [Issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues) · [Progress page](../features/progress.md)

One list, grouped by component; graphics first and worked first. In each section the items above
`### Later` are being worked or are next. One or two lines each, tied to a GitHub issue or marked *local*
once picked up. Done items move to `docs/worklist_done.md` in the commit that lands them. Detail lives in the linked doc, never here.
Mach8 changes follow `docs/mach8_driver_method.md`: bed for pixels, card for speed (`tools\m8_card_cycle.ps1`).
Retro: after each batch of releases, one whole-machine retro (Sonnet) carries every new technique to the other parts - do more with less.
Faults seen now and then, with nothing to do until they happen again: [watch list](watch_list.md).

## Running order (12-29)

1. **USB cards** - Explorer's wait, then a pull during a write.
2. **Painted desktop** - look at it with the owner.
3. **Unattended 5160 runs** - Wi-Fi with dock sound, DaynaPORT frames per READ.
4. **One graphics trip** with the owner, before the Mach32 goes in - X45, B2-B5, X50/X51, X18/X31, X30.
5. **Browser** on screen (owner).
6. **Before release** - licences, the next image with the safe-list line.

## Graphics (Mach8, VGA half, DirectDraw/3D, video model)

### Mach8 / 8514 half

- [ ] **Blue screen after a colour-depth change** *card trip* (#58) - `0E at 0137:BFF9A07C` when the next full-screen program starts; before the Mach32 goes in. -> docs/directdraw_raise_bsod_2026_11_15.md
- [ ] **`M8DD32.DLL` from committed source** *card trip* - the published one cannot be rebuilt; build, test, publish before the Mach32 goes in. -> dist/mach8/README.md
- [ ] **#49 Driver order** *bed* - left: device bitmaps, colour brushes, engine polygon fill, colour compare in ordinary Windows drawing. -> docs/mach8_driver_design.md
- [ ] **X45 columns: CLOCK_SEL divide-by-2** *card trip* (#58) - no engine stretch on the Mach8 (guide, ATIM8, XFree86 read 12-02); try the pixel clock /2 on the 8514 side at 640x400, owner watching the monitor. Same trip: the X49 640x400 letterbox look (86Box ignores V_DISP 400).
- [ ] **B2-B5 28800 and Mach8 bus knobs** *card trip* (#43, owner: next session) - one probe per field, M8BUS then soak; combine winners with TEST.COM. -> docs/mach8_card_coverage.md

### VGA half

- [ ] **X50 + X51 VGA half: unchained (Mode X) page flips; start-address scrolling, both halves (owner, 12-02)** *card trip* - X50: X1 is mode 13h, one 64 KB page, each flip a copy (delta flip on the card); unchained 256 KB gives 3-4 pages at 320x200 and a flip is a start-address write. 11-02 ddraw Mode X died in SetPalette: build it in our HAL as X1 was. Demoscene method. X51: scroll by CRT_OFFSET (8514) or 0Ch/0Dh (VGA) instead of redrawing; first use a scrolling DirectDraw program. Owner at the monitor. Mid-frame splits by PIT mode 0 synced to vertical retrace (S5). -> docs/directdraw_modex_vga_half_2026_11_21.md Also the VGA-half back end of the DirectDraw plan (was D5): docs/mach8_directdraw_plan.md

### DirectDraw and Direct3D

- [ ] **#58 DirectDraw/3D engine** - L6 whole card for 3D (owner's primary focus 11-19), X10 D3D approximations, X17 describe-at-Unlock, X36 DirectXT showcase steps 3-4 (step 3 is the same work as X40). -> docs/l6_card_for_3d_2026_11_19.md
- [ ] **X2-X3 16 bpp, what is left** (#49) - X2 DirectDraw off-screen surfaces at 16 bpp (create16 takes primary + back only); X3 icons/text in spare rows (saved bits done). Both design items (S9b).
- [ ] **X18 + X31 flip2d Lock read-back and GetDC rows** *card trip* (#58) - 28 of 55 Locks read back; `M8EPOCH.EXE 30`, owner present; check X31 in the same run. -> docs/captures/2026-11-15_x14_ddraw_bed/README.md
- [ ] **X30 FS3 via `CUSTOM.GRA`** *card trip* (#58) - step 2 card run owed. -> docs/indy500_fs_renderer_2026_11_18.md
- [ ] **#58 DirectXT under DOS** - titles to try first: DirectX SDK flip2d, memtime, ddex1-3 (docs/hx_title_list_2026_12_29.md); X38 desktop store port, X40 own game.

### Video and titles (AVI, FastDoom, test titles)

- [ ] **X14 Test titles** (#58) - switcher, memtime, Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender, WinBench 96; some need discs from the owner. Foxbear parked (owner). -> docs/test_titles_2026_11_13.md

- [ ] **Explorer scrolling is slow (owner, 12-23)** *local* - sending small pieces of an unchanged page is the cost (5160). Next: a cheaper change check for short rows. -> docs/captures/2026-12-24_explorer_profile/README.md

### Later (owner 12-20: after the drivers are finished)

- [ ] **#47 FastDoom** - X12 VGA-half whole-frame pushes; settings for SB sound.
- [ ] **#60 AVI playback** - VGA-half write ~1.15 us/B (X1 card); DirectDraw players can use X1's 320x200, GDI players draw via StretchDIBits on the 8514 half. Next: which player, decode cost. -> docs/video_playback_plan_2026_11_12.md

### Model (86Box) fixes

- [ ] **A3 Model fixes from A1/A2** - the model keeps two palettes and pixel masks where the card has one chip (~20 lines, docs/mach8_dac_2026_12_29.md); M8A2 bed (fork `1de1577b4`) = card in all but SUBSYS_STAT bit 0 (latch timing): fixed-pattern fill, FFh reads outside the scissors, blit wrap, monitor ID done (12-03). Open: A6 8514/A crawl (`[M8P]` trace per 1x1 fill, `tools/a6_finish.sh`); gate Mach32 M8CONF tests 3-6/54 to Graphics Ultra. -> docs/captures/2026-10-11_m8probes/, docs/captures/2026-10-10_a6/

### Later

- [ ] **X1 sub: Alt-Tab / DOS box from VGA mode on the card** - docs/next_session_2026_12_02.md
- [ ] **D6 VGA-half framebuffer driver on VFLATD (owner, 10-16)** - 640x480/800x600 x 256 fallback, base for D5.
- [ ] **D8c Parity with ATIM8 modes (owner, 10-16)** - open: 16 colours at 800x600, 1024x768 (4-bit mode); 256 colours built `9bd77c2`. D8 regression list per build: `docs/mach8_driver_design.md`.
- [ ] **P1-S Spread every learning across the whole driver (S1-S8)** - a win is done when each place has it.
- [ ] **X11 Burst-shaped sends (11-12)** - left: FIFO-wait trim at stop points, burst shape of Flip. -> docs/next_session_2026_11_12.md
- [ ] **X20 Paging in the 8 bpp Lock path** - hash only locked rows. -> docs/captures/2026-12-01_pg640_bed/README.md, docs/mach8_frame_rate_plan.md
- [ ] **X16 Showcase on existing 3D software (owner, 11-14)** - own-8514/A-mode titles. -> docs/showcase_3d_candidates_2026_11_14.md
- [ ] **X21 Per-program display mode (owner, 11-17)** - launcher table or driver pop-up; depth change needs restart on Win95 retail; 8 bpp from 16 bpp already switches (`32bfaac`).
- [ ] **X23 Fable leftovers** - F3 5: run its bed probe (still D3D scene, Alt+Enter) before changing `m8dd_mode_changed`. -> docs/fable_review_f3.md
- [ ] **X34 P6 in the Windows driver (owner, 11-19: A + C)** - A: 16 bpp fills on pattern registers reproducing `fb16.c` 4x4 Bayer; C: aperiodic P6 dither for D3D shading, never copied.
- [ ] **X35 16 bpp polish (owner, 11-19)** - (b) less grid-like 4x4 order; (c) palette retuned to desktop colours; (d) gradients.
- [ ] **Mach32 card: Graphics Ultra+ bought (owner, 12-26)** *local* - `atim32.drv` reaches a desktop in the bed (docs/captures/2026-12-28_mach32_bed/). Next in the bed: M8DDB and the DirectX driver set, then `M32DAY1`; then the card. Own driver later; bus mouse undecided. -> docs/mach32_groundwork_2026_12_26.md
- [ ] **DirectXT on both cards (owner, 12-29)** *local* - one code base for Mach8 and Mach32: put mode set, palette and colour-key copies behind one card layer (the Mach32 has no source compare), and carry the Mach8 lessons over. Every place that differs is listed, with the order of work. Bed first, on the emulated Mach32. Includes X43: computed surfaces for our own scenes (floor and sky from position, pentagrid as fills). -> docs/mach32_card_layer_2026_12_29.md
- [ ] **X13 Monster Truck Madness (on hold until the Mach32 is in, owner 12-29)** - the Mach32 may run it. On the Mach8: locks the whole back buffer before triangles; lockscan black screen, stall before first Flip. -> docs/next_session_2026_11_13.md
- [ ] **Simon's TMC-950: speed on the real card (owner, 12-24)** *local* - card in 86Box, DOS and Windows drivers published, both run on Simon's PC (12-28). Winstone 96 in parts: 0.40 graphics, 0.35 business; the full run stopped in the database test (12-29), cause unknown. Next: what the stop showed, driver version, then the BlueSCSI network. -> docs/future_domain_tmc950_2026_12_24.md, docs/simon_5150_bed.md
- [ ] **A real ST01 or ST02 (Disruptor's request for mkarcher's card; owner, 12-28)** *local* - card in 86Box and drivers published, emulator only. Next: Disruptor's test on a real card, with and without 0 wait states. -> dist/tmc850_st01/README.md
- [ ] **TMC-830 and TMC-820 (rasz_pl's links, 12-29)** *local* - read against Vortex286's TMC-830 write-up, both our drivers should run one: same register addresses, and we never look at the card's memory. The TMC-820 should match the ST01. Neither tested. Next: ask Vortex286 to try a TMC-830. -> docs/future_domain_tmc950_2026_12_24.md
- [ ] **Painted desktop: small faults** *local* - subtitle unreadable in the preview, a second copy can be opened, Clouds repeats at 16 colours; Western Digital and most of Oak untested. -> docs/captures/2026-12-29_painted_desktop/other_cards.md
- [ ] **Painted desktop: text without a big bitmap** *local* - our Mach8 driver paints pattern and lettering with no bitmap; let it take the pattern, colours and text chosen in `PAINTDSK.EXE`, Mach32 to follow. -> dist/paintdesk/README.md
- [ ] **Fractal texture demo (owner, 12-28)** *local* - one texture grown at start-up from a few additions (midpoint displacement: cloud, stone), kept in card memory and tiled by the engine. For our own demos and the painted desktop; games bring their own textures. -> docs/mach8_frame_rate_plan.md Y10, Y20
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

## Storage and peripherals

### SCSI card and T130X driver
- [ ] **Version numbers on every driver (owner, 12-29)** *local* - `TMCX.MPD` and `TMCASPI.SYS` have a Versions table; give the other `dist/` pages one, and put the number inside each driver at its next build (Windows Properties, DOS start-up line). -> .claude/skills/repo-hygiene/SKILL.md section 11
- [ ] **WD33C93 drivers, DOS and Windows 95 (Vortex286, owner, 12-30)** *local* - version 1 out, 86Box only. Next: Vortex286's real WDATXT-FASST, faster reads with an allowance, removal, DaynaPORT. -> dist/wd33c93/README.md
- [ ] **BlueSCSI features on every card we drive (owner, 12-30)** *local* - network adapter, dock and the rest on the TMC and WD33C93 cards, as on the T130B; the list goes with any offer to BlueSCSI.
- [ ] **Rancho RT1000B, Longshine LCS-6821N, Corel LS2000 drivers, DOS and Windows 95 (owner, 12-30)** *local* - version 2 out (12-31), 86Box only. Next: a real card, removal, tapes, a SCSI disk in Windows with the card's own BIOS on. -> dist/n53c400/README.md, docs/captures/2026-12-30_n53c_drivers/README.md
- [ ] **Trantor T130 with our T130B drivers (12-30)** *local* - its manual says I/O ports at one of four addresses, like the T130B; 86Box models it in memory. Look for a tester, then tell 86Box. -> docs/research_53c400_memory_cards_2026_12_30.md
- [ ] **Look for replies and testers (owner, 12-30)** *local* - each session: `python tools/watch_downloads.py`, then the pages. `WD33X.MPD` reported to Microsoft as a false alarm 12-31: tell Vortex286 their answer. -> docs/replies_to_check.md
- [ ] **All our SCSI drivers side by side (owner, 12-30)** *local* - one table of cards and what each can do, each driver at the best its card allows; then a skill for the next one. Next cards: -> docs/research_isa_scsi_cards_2026_12_30.md
- [ ] **A byte lost while reading the BlueSCSI through the T130B (12-31)** *local* - always `01` after `FA`, about 1 read in 100 of a pattern full of them, 16-bit too. Drivers notice and read again. Cause found: the BlueSCSI's ACK handshake; test firmware `ack1` loses none in 400 rounds (18 before). Next: explain the 5160's stall while `ack1` ran, then the smaller change `ack2`, then keep one. -> docs/captures/2026-12-31_lost_byte/README.md
- [ ] **32-bit transfers in our SCSI drivers** *local* - T130B: Windows and DOS drivers built and running on the 5160 and published (12-31). Future Domain DOS driver done, version 5, 86Box only (12-31). WD33C93: nothing to gain. Rancho group done, version 2 both, 86Box only (12-31). Left: offer 86Box the T130B's `+6`/`+7`. -> docs/wide_transfers_scsi_2026_12_31.md
- [ ] **Published drivers: missing fixes, and one run each in standard 86Box (12-31 retro)** *local* - list drivers that share code with a newer one and what each lacks; T130X version 8 under Windows included. Test beds: clear old logs, check SCSI IDs first. -> docs/retrospective_2026_12_31.md
- [ ] **Two more 86Box requests: T130B and Mach8 (owner, 12-29)** *local* - Mach8: the third fix does not match the card with LINEDRAW_OPT 00h; find why. T130B: Windows 95 and the remaining gates; then offer 86Box's storage page a link to ours (features/storage-drivers.md). -> docs/draft_86box_two_prs_2026_12_29.md
- [ ] **T130B BIOS on a plain 8088 XT (12-29)** *local* - in 86Box it hangs at the first write to the SCSI disk, with and without our change. -> docs/captures/2026-12-29_inboard_bed_floppy/
- [ ] **Tape drives (owner, 12-29)** *local* - neither `TMCX.MPD` nor `T130X.MPD` has run one. Add a SCSI tape drive to the emulator, then back up and restore with both drivers, from Windows and DOS.
- [ ] **Other people's cards (owner, 12-27)** *local* - the way Simon's went: model the card in 86Box, check it against the owner's with a DOS probe, write the driver, publish it with a comparison to the vendor's. After the TMC-950; next card not chosen. Simon suggests the Adaptec 6260. -> docs/aic6260_8bit_2026_12_27.md


- [ ] **T130X: IRQ 3 instead of polling (owner, 12-21)** *local* - on hold (owner, 12-24): measure CD-RW and scanner waits (`DNTEST t130w`), hold them too if they hold the bus. -> docs/captures/2026-12-21_t130x_waits/README.md

### BlueSCSI firmware

- [ ] **Blue screen in `APIX` (12-31)** *local* - our tools let go of a slow command; `TBGET.EXE` fixed. Left: run `BSMON.DLL`, `TBGETD.EXE` and the small tools, publish; reproduce it; what made the reply slow. -> docs/captures/2026-12-31_apix_crash/README.md
- [ ] **Windows froze during a BlueSCSI file list (12-29)** *local* - mouse and keyboard dead, BlueSCSI still running; the firmware now logs commands that never end. Read its log if it happens again. -> docs/captures/2026-12-29_usb_drive/
- [ ] **SD card write timed out once (12-29)** *local* - the BlueSCSI retries failed SD reads, not writes; the disk image is on that card. A plain retry is unsafe (during a disk write the buffer may already hold newer data): retry only when no transfer is streaming; offer it upstream.
- [ ] **BlueSCSI RAM tightening (owner, 12-14)** *local* - goal ~160 KB back; `lean2` is on the 5160. Left: check print, serial and browser on it. -> docs/bluescsi_ram_plan.md
- [ ] **#50 BlueSCSI upstream offers (owner, 12-11)** - (also: `DP.COM -l` LUN option to Brutman after the LUN offer) first the LUN patch alone (use: DaynaPORT and jcs's TLS behind the disk's ID), split against current `main`, owner approves the text; the dock (USB host) patches as a second offer once serial, printer and the second dock are done; then the note to Brutman. -> features/upstream.md

### Network (DaynaPORT, Wi-Fi, NDIS, DOS networking, throughput)

- [ ] **#50 Receive filter (12-04, 12-20)** *local* - left: PiSCSI ideas (lease change, stale frames, "more data"), IPX only if wanted. -> docs/piscsi_networking_comparison_2026_12_11.md, docs/captures/2026-12-20_idle_cost/README.md
- [ ] **#50 DOS access to the SCSI drives (owner, 12-13)** - the DOS half of `T130X.MPD`: BlueSCSI disk, Zip, MO, CD changer in the DOS boot entries only (docs/dos_windows_driver_pairing.md). First: Trantor's `TSCSI.SYS` on `T130ASPI.SYS` (LUNs above 0?), then ASPIDISK/DUSE and an ASPI CD driver + MSCDEX; own driver only if all fail on the XT.
- [ ] **#50 DAYNANET receive checks (local, 12-06)** - on the card boot 635: 0 errors at idle, 1 in 4,907 frames over 1 MB copies; 5160 -> PC 88-99 KB/s vs 102-127 published, unexplained. Next: A/B against `DAYNANET.OLD`, split failed READs from garbled records. -> docs/captures/2026-12-06_rxchecks_card/README.md
- [ ] **#50 BlueSCSI features on any SCSI card (owner, 12-29)** - the network driver already goes through Windows, not the T130B; prove network, then sound, printing and USB cards, on the TMC-850, TMC-840 and ST01 in 86Box, then on a real one. Bring the T130B shortcuts (doorbell, block mode) to `TMCX.MPD`; same for DOS with `TMCASPI.SYS`. -> features/bluescsi.md
- [ ] **#50 DaynaPORT throughput (owner, 12-11)** - left, unattended on the 5160: more frames per READ, then compression; goal upload 166 KB/s. -> docs/daynaport_t130x_counters_2026_12_11.md, docs/daynaport_compression_ratio_2026_12_11.md
- [ ] **#50 First Wi-Fi join after boot reports a bad key (local, 12-07)** - 12-23: cold start joined first time; a flash restart later refused the right key once. Needs cold starts. -> docs/captures/2026-12-20_wifi_join/README.md

### Dock (USB dock ports, PA075, dock sound, parallel through the Pico)

- [ ] **USB devices to try on the dock (owner, 12-29)** *local* - a wired gamepad and a dongle one (HID, to the 5160 as joystick or keys; drivers/gpkey shows key injection), then a USB sound card straight in the BlueSCSI, no dock.
- [ ] **Printing to any wireless printer (owner, 12-27)** *local* - ask the printer for its resolution, paper, format and address
  (now fixed at 360 dpi, A4, ipps, `/ipp/print`); test on a simulated printer, then other makes; set-up guide with a list of printers
  known to work; then offer the firmware part to BlueSCSI.
- [ ] **#50 Dock, what is left (owner)** - COM2: bursts over ~1 KB into the 5160 lost bytes; retest on firmware 0084 or later. PS/2 keyboard and mouse behind the dock's hub never enumerate; a PS/2 mouse there could free COM1. DOS programs with no dock should report an error, not hang (Windows passes). -> docs/dock_ports_dos_and_com2_plan.md, docs/dock_hubs_2026_12_14.md
- [ ] **#50 Parallel devices through the Pico (owner, 12-13)** - PA075 and PAEPR090 (USS720) have a register mode. Next: firmware for it, then Zip and LS-120 on the 5160. -> docs/dock_chips_research_2026_12_18.md
- [ ] **#50 Sound through the dock's C-Media (owner, 12-11)** - Windows 95 driver proven on the 5160 12-14 (`dist/docksnd/`). Next: run `DOCKWAV.COM` from DOS on the card; measure the bus rate, then raise the 22 KB/s cap. -> docs/dock_sound_plan.md
- [ ] **#50 What can run at once on the BlueSCSI (owner, 12-13)** - next, unattended: Wi-Fi with dock sound. -> docs/bluescsi_what_runs_together.md

### Remote access and files

- [ ] **DOS sessions left stuck by the remote tool (owner, 12-29)** *local* - our PC tool crashed on a one-byte piece of output and cut the session off; fixed, and it now refuses `DIR` and `TYPE`. Left: prove in a bed that a cut connection sticks a session, make the agent let it finish, offer both upstream. -> docs/captures/2026-12-29_stuck_dos_session/README.md
- [ ] **#50 USB sticks and card readers on the BlueSCSI (owner, 12-27)** - read and write from DOS windows and Explorer (12-29, docs/captures/2026-12-29_usb_write/), published in dist/usbcards/. The 256 GB card works too (12-30, docs/captures/2026-12-30_usb_256gb_card/). Next: a pull during a write, FAT cards, card to card copies, `LASTDRIVE`, DOS driver. -> docs/usb_storage_plan.md
- [ ] **#50 Light 5160 agent over SCSI; phone as keyboard, mouse and gamepad (owner, 12-13)** - done when its CPU cost is measured below the V9x agent's; the phone's page on the Pico feeds it. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 LRDP, lightweight remote desktop (owner, 12-13)** - window structure (~1 KB, on change) drawn in a browser, clicks as control presses; screenshot on request, RLE over SCSI, Pico makes the JPEG. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 Files to and from the 5160 over the network (owner, 12-13)** - left, unattended: NetDrive timing, network LUN, CD and floppy images fetched by the Pico, raw media images. -> docs/bluescsi_remote_ideas_2026_12_13.md
- [ ] **#50 BlueSCSI management over its own network address (owner, 12-11)** - status, log and restart straight from the PC over the Pico's own IP (Wi-Fi or wired), so a BlueSCSI that stops answering SCSI can still be read and restarted without the 5160 or a power cycle. A hung firmware cannot answer: pair it with the watchdog. Grows into the Pico's web page (owner, 12-13): firmware upload and flash from the PC's browser (A/B slot), disk-image upload and swap for the virtual CD/floppy. -> docs/restart_hangs_2026_12_11.md, docs/bluescsi_remote_ideas_2026_12_13.md

### Browser and video proxy

- [ ] **#50 A light browser for Windows and DOS (owner, 12-06)** - left: MicroWeb+ and IE on screen (owner), JPEG to GIF, TLS 1.3, pages over SCSI, Windows front end; one release set. TLS crypto device is the fallback (@andrew-hoffman). -> docs/browser_design_2026_12_06.md

### Tray and Control Panel

- [ ] **#50 Bluetooth and sound controls in the tray (owner, 12-15)** - left: "best sound or both", unload VxDs when off, not-found and not-connected states, one Wi-Fi join with a typed key, bars when not connected. -> docs/bluetooth_plan.md
- [ ] **#50 BlueSCSI Control Panel and device modes (owner, 12-11)** - left: `BLUESCSI.CPL` (Network window, Ports, Devices, Card), device modes without reboot, a plain DOS boot entry. -> docs/dock_serial_parallel_2026_12_11.md

### Disks and floppy

- [ ] **#57 xtide_mpd (was #52)** *bed* - retry and soft reset, media-change counter, real sense, wedged-drive recovery (X4(E)), review finding 1. **Speed (owner, 12-31):** the driver is at about 90% of what the bus allows; SET MULTIPLE is no use here (the CF takes one sector per block). What is left is outside the driver: opening files in big folders (50-80 ms in `SYSTEM`); try often-used files first, on a bed. -> docs/captures/2026-12-31_xtide_speed/README.md -> docs/captures/2026-12-21_xtide_read_cost/README.md
- [ ] **#18 Floppy DMA above 1 MB** - repro bed never built; owner 12-20: a bed session later.
- [ ] **Defrag of Zip, Jaz and MO disks (owner, 12-28)** *local* - they have moving heads, so it may help; CF does not need it. -> docs/captures/2026-12-29_cf_writes/README.md
- [ ] **#51 Filesystem** - CHKDSK, then metadata share counted in xtide_mpd; leads FAT16 clusters, CH376 file-level, WINUDF. Owner 12-20: keep (FAT32 or alternatives; CH376 leads in docs/resources_and_sources.md, dfmcwhir repos).

### Later

- [ ] **#50 USB webcam on the BlueSCSI (owner, 12-07)** - Sonix 0C45:64AB enumerates. Sending isochronous data works (dock sound); receiving at a webcam's rate does not exist yet. -> docs/video_via_pico_research_2026_12_07.md
- [ ] **#50 Bluetooth on the BlueSCSI (owner, 12-06)** - next: real stereo material with no Wi-Fi set (owner's ears); then gamepad, tethering, mic. -> docs/bluetooth_plan.md
- [ ] **#50 Bluetooth headset from DOS alone (owner, 12-28)** - for a PC with a BlueSCSI and no dock or Windows. First run `DOCKWAV.COM` on the card to a headset already paired; then pairing from `bluescsi.ini` with no address needed. -> docs/dos_windows_driver_pairing.md
- [ ] **Game sound without a sound card (owner, 12-28)** *local* - next: can the Pico run an AdLib synth and a headset beside disk and network; use EMM386 for the port traps. -> docs/resources_and_sources.md, docs/captures/2026-12-28_jemm_bed/README.md
- [ ] **#50 Online video through the proxy (owner, 12-07)** - Invidious-style pages to browse, a LAN converter (yt-dlp, ffmpeg) to Video 1/Cinepak; ProtoWeb's WarpStream as the no-helper option. EyeTV W ruled out as USB (lead is power only; Wi-Fi). -> docs/video_via_pico_research_2026_12_07.md

## System (memory, timing, beds, benches)

- [ ] **Bed parity round 2** (*local*) - memory cache-hit cost; Mach8 engine busy time. Source: ronnyroy111/inboard386 PAL/PROM equations. -> docs/next_session_2026_12_03.md
- [ ] **Locked RAM** (*local*) - bed 12-03: the four unneeded loads out saved 13 KB, inside the ~135 KB swing between readings (88 KB expected), so not shown; MTRR also needs its registry entry removed or boot stops. Next: find the swing (Deb386), then measure. -> docs/captures/2026-12-03_locked_ram_bed/README.md
- [ ] **Timer** (*local*) - T2 DOS box and serial at MinTimeSlice; T3 cost per tick; lead: lordofmice TimerRes.
- [ ] **#57 Mach8 levers to other drivers** - after DirectDraw. -> docs/cross_driver_levers_2026_11_01.md

### Later

- [ ] **#57 Background I/O cost (from #59)** - IDLECOST nolan, noext, tick, three runs each against the 11-06 base. -> docs/captures/2026-11-06_noagent/
- [ ] **#57 BIOS at F0000 in the L1 (from #59)** - CTCHIP 1001h:1 = &10000011 (back up CPUSET.BAT), IDLECOST f0cache vs base, timed DIR /S.

## Tools

- [ ] **From the 12-29 retro** *local* - dock serial and status replies as blocked reads; a pretend BlueSCSI for bed tests of sound and tray; PC tests for the page converter. -> docs/retrospective_2026_12_29.md
- [ ] **X28 DOS agent** (*local*) - C4 live tail, stray connection, Esc at the keyboard; leaves no XMS for DOS/32A programs (12-02: M8SHOW `fatal 4003`, .COM probes fine).
