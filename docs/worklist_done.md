# Done list

[Work list](worklist.md) · [Issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues) · [Progress page](../features/progress.md)

Done items moved out of the work list, newest first; search, do not load.

Source: `git show 6f92739:docs/worklist.md` (44 `[x]` entries, including the "Done 10-10" section). Full text of each is there.

- [x] **The blue screen on restart, `0D at 033F:...`** (done 01-02) - our Mach8 driver used a closed screen; fixed, on the 5160, published. -> docs/captures/2027-01-02_mach8_after_disable/README.md

- [x] **V9x agent closing the hidden DOS session at a restart** (answered 01-02) - not needed: the crash was our display driver. Kept on a local branch. -> docs/captures/2027-01-02_spare_dos_session/README.md

- [x] **The same write fix in the Rancho, Longshine, Corel, Future Domain and Seagate drivers** (done 01-02) - published; 86Box only. -> docs/captures/2027-01-02_short_write/README.md

- [x] **Tray program closes itself when there is no BlueSCSI (owner)** (done 01-02) - no icon, no memory used; in 86Box without one, on the 5160 with one.

- [x] **T130B drivers: a write with too little data spoiled the next sector** (done 01-02) - Windows and DOS, published; also SCSI carrying on after a bus reset. On the 5160. -> docs/captures/2027-01-02_short_write/README.md

- [x] **Nero off the 5160 (owner)** (done 01-02) - uninstalled; its leftovers, 77 registry keys, removed; shorter start-up menu. Copy kept on the PC.

- [x] **P1-S and #57 "apply it everywhere" reminders** - dropped 01-02 (owner): the retro after each batch does this and is a rule.

- [x] **X21 A screen mode per program** - dropped 01-02 (owner): excessive.

- [x] **X34, X35 16-bit colour polish** - closed 01-02: the finer dither tool `M8FINE.EXE` covers still areas. Not built: a palette retuned to desktop colours, smoother gradients, the finer dither in 3D. -> dist/mach8/README.md

- [x] **#57 Small system speed-ups** - moved 01-02 (owner) to the retro rule at the top of the work list.

- [x] **D6 Windows on the card's VGA half** - dropped 01-02 (owner): the Mach8 driver works, no fallback needed.

- [x] **WD33C93 drivers, DOS and Windows 95** (01-02) - three cards, version 2 published; the DOS one has run on a real WDATXT-FASST. Tester for the 3Plus: [replies](replies_to_check.md). -> dist/wd33c93/README.md

- [x] **Rancho, Longshine and Corel drivers, DOS and Windows 95** (01-02) - version 2 published, 86Box only. Not tried: a real card, removal, tapes, a SCSI disk in Windows with the card's own BIOS on. -> dist/n53c400/README.md

- [x] **Simon's TMC-950, and the other Future Domain and Seagate cards** (01-02) - in 86Box, drivers published and running on Simon's PC. Left with testers: a real ST01/ST02, a TMC-830. -> dist/tmc850_st01/README.md

- [x] **USB cards in Windows 95, read and write** (01-02) - 16 MB to 256 GB, about 150 KB/s each way, published. The last tests are on the work list. -> dist/usbcards/README.md

- [x] **Is defragmenting worth it?** (01-02) - no for the CF card: 0.1 %. Zip, Jaz and MO not measured; not worth a job of its own. -> docs/captures/2026-12-29_cf_writes/README.md

- [x] **32-bit transfers in our SCSI drivers** (01-01) - T130B on the 5160; Future Domain and Rancho groups in 86Box; the T130B's `+6`/`+7` are in 86Box too. -> docs/wide_transfers_scsi_2026_12_31.md

- [x] **Two more 86Box requests: T130B and Mach8** (01-01) - both merged: [#10841](https://github.com/86Box/86Box/pull/10841), [#10842](https://github.com/86Box/86Box/pull/10842). -> docs/captures/2026-12-31_86box_two_requests/README.md

- [x] **Blue screen after a colour-depth change** (12-31, #58) - our driver freed other programs' memory handles; fixed, published, 11 round trips on the 5160 without one. -> docs/captures/2026-12-31_mach8_selectors/README.md

- [x] **`M8DD32.DLL` from committed source** (12-31) - it can be rebuilt: only the link time differs (3 bytes). -> dist/mach8/README.md

- [x] **A byte lost while reading the BlueSCSI through the T130B** (12-31) - the BlueSCSI took a flicker on ACK for its release; it now checks twice (patch 0102, build `files11`): 0 of 400 rounds, 18 before, same speed. -> docs/captures/2026-12-31_lost_byte/README.md

- [x] **T130B drivers: the fixes from the Rancho drivers** (12-31) - DOS version 3 and Windows version 8 out; DOS works in stock 86Box, 8088 and Inboard; 5160 disk, network and Windows right, same speed. -> docs/captures/2026-12-31_t130b_drivers/README.md

- [x] **One SCSI page** (12-31, owner) - every card on features/storage-drivers.md, one kind of page per card. The link offer to 86Box moved to the requests item. -> features/storage-drivers.md

- [x] **CEI 3Plus in 86Box (Vortex286, owner; 12-30)** - merged: [#10686](https://github.com/86Box/86Box/pull/10686), BIOS [roms #741](https://github.com/86Box/roms/pull/741). -> docs/captures/2026-12-29_cei3plus_86box/README.md

- [x] **CF card upkeep** (12-29) - no write stalls (longest 0.23 s of 768), defrag gains 0.1%, erasing free space not worth building. -> docs/captures/2026-12-29_cf_writes/README.md

- [x] **Retro over 12-24 to 12-29, and a "what is new" page** (12-29) -> docs/retrospective_2026_12_29.md, features/whats_new.md

- [x] **SB Pro Have Disk package and the 250 ms block in the bed** (12-29) - installs both ways, sounds play through, removes; the package now carries the stutter fix. Not on a real machine. -> docs/captures/2026-12-29_sbpro_havedisk/README.md

- [x] **Painted desktop for any card** (12-29, owner's idea) - 14 patterns, colours, text, preview; 75 KB and 0.5 s a repaint on the 5160 without text; also Mach32, Tseng, Trident and VGA in 86Box. Published. -> dist/paintdesk/README.md

- [x] **Bring our 86Box fork up to date** (12-29) - `86box_next` gives the same Mach8 and Mach32 pictures as the old one; beds use it from now on. -> docs/captures/2026-12-29_fork_next/README.md

- [x] **Why Microsoft's driver reads faster than ours, ST01** (12-29) - ours waited for the last 16 bytes of a block, now the last 4: 1307-1328 KB/s against 1022-1033 in 86Box. -> docs/captures/2026-12-29_tmcx_read_speed/

- [x] **X7 3D stage 2: raycaster** (12-29, owner) - rolled into "DirectXT on both cards", optional. -> docs/mach32_card_layer_2026_12_29.md

- [x] **D1 TXTBENCH extensions** (12-29, owner) - rolled into "DirectXT on both cards", optional. -> docs/mach32_card_layer_2026_12_29.md

- [x] **C4 Pick the winner for driver and demo** (12-29, owner) - rolled into "DirectXT on both cards", optional. -> docs/mach32_card_layer_2026_12_29.md

- [x] **A3 part: GDI short strokes** (12-29, owner) - rolled into "DirectXT on both cards", optional. -> docs/mach32_card_layer_2026_12_29.md

- [x] **XOR-fill tuning of the 16 bpp box split** (closed 12-29) - tried, no gain on the 5160. -> docs/captures/2026-12-01_fb16_split/README.md

- [x] **Creative WebCam II on LPT** (dropped 12-29, owner) - USB webcams are the route now.

- [x] **3Com network patch: file sharing and long sessions** (closed 12-29, owner) - never tried. -> FIXES.md

- [x] **WAIT86.COM on a real Setup** (closed 12-29, owner) - it has run on the owner's 5160 for a long time.

- [x] **#50 BlueSCSI: own T130B miniport** (closed 12-29, owner) - the rest was a fault in Trantor's driver, which we no longer use. -> bluescsi/T130MPD.md

- [x] **IE4 install broke the disk driver** (dropped 12-29, owner) - we make our own browser; owner suspects the compressed file cache running then, not proven.

- [x] **One page for the BIOSes of these SCSI cards (owner, 12-28; closed 12-29)** - versions, limits, md5 and links. -> dist/tmc850_st01/BIOS.md

- [x] **WDATXT-FASST in 86Box (Vortex286, owner; 12-29)** - merged: [#10682](https://github.com/86Box/86Box/pull/10682), BIOS [roms #740](https://github.com/86Box/roms/pull/740). -> docs/captures/2026-12-29_wdatxt_86box/README.md
- [x] **TMC-840 family in 86Box (owner, 12-28; closed 12-29)** - merged: [#10626](https://github.com/86Box/86Box/pull/10626), BIOS [roms #736](https://github.com/86Box/roms/pull/736). -> docs/captures/2026-12-28_tmc840_86box/README.md

- [x] **DaynaPORT in 86Box (owner, 12-28; closed 12-29)** - merged: [#10619](https://github.com/86Box/86Box/pull/10619). The fix for 86Box's own builds too: [#10625](https://github.com/86Box/86Box/pull/10625).

- [x] **#50 The dock comes back after unplugging (owner, 12-27; closed 12-29)** - seven pulls of seven on `replug7`, published 12-28. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **#50 One run with the dock unplugged (owner, 12-15; closed 12-29)** - Windows passes 12-28; the DOS half moved to "Dock, what is left". -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **#50 Targus ACP45EUZ drivers (owner, 12-14; closed 12-29)** - network, sound, serial and parallel work and come back after unplugging. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **Mach8: queue writes per call (closed 12-29)** - fill, replay, joins, spans, copies, solid and styled lines all queued.

- [x] **Our DOS and Windows 95 drivers for the TMC-840/841/850/880/881 and ST01/ST02 (owner, 12-28; closed 12-29)** - published with each card named in the install list; run on Simon's real card. -> dist/tmc850_st01/README.md

- [x] **TMC-850M and Seagate ST01 in 86Box (owner, 12-24 and 12-28; closed 12-28)** - merged: [#10604](https://github.com/86Box/86Box/pull/10604), [#10608](https://github.com/86Box/86Box/pull/10608), ROMs [#734](https://github.com/86Box/roms/pull/734), [#735](https://github.com/86Box/roms/pull/735). -> docs/captures/2026-12-28_st01_bed/README.md

- [x] **T130B drivers read long SCSI messages (12-28; closed 12-28)** - DOS and Windows, both passed on the 5160 and published. -> docs/captures/2026-12-28_t130b_long_message/README.md

- [x] **Set the CPU from a small `CONFIG.SYS` driver (owner, 12-28; closed 12-28)** - `BLCPU.SYS`; Windows and DOS entries both right on the 5160; published `dist/blcpu/`. -> docs/captures/2026-12-28_dos_visit/README.md

- [x] **Offer the XT network card fix to 86Box (closed 12-28)** - merged the same day: [#10603](https://github.com/86Box/86Box/pull/10603). -> docs/captures/2026-12-28_86box_master_checks/irq_checks.md

- [x] **T130X: let the network in during long disk reads (12-24; closed 12-28)** - splits only for the BlueSCSI's ID; every drive passes, Jaz included; published `dist/daynaport/`. -> docs/captures/2026-12-28_t130x_network_first/README.md

- [x] **#50 Tray: no Volume menu, Bluetooth off when another output is chosen (owner, 12-27; closed 12-27)** - passes on the 5160; published `dist/daynaport/`. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **#50 Windows' volume control for dock and headset (owner, 12-27; closed 12-27)** - sliders and mutes pass on both, by ear; published `dist/docksnd/`. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **#50 Print status back to Windows (owner, 12-06; closed 12-27)** - `BSMON.DLL` holds the job until the BlueSCSI reports it; a failed page brings one message. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **#50 Printer found by name, failures shown (owner, 12-27; closed 12-27)** - firmware 0093 (`find1`) finds a printer that moved; `BSMON.DLL` waits for the result: page printed, printer off = one message. -> docs/captures/2026-12-27_dock_tests/README.md

- [x] **Dock sound starves while a page prints (12-17; closed 12-24)** *local* - a busy printer held the USB channel it shares with sound 91 % of the time; firmware 0090 (`mem1`) holds it 4 ms in 104: 8 -> 96.5 % of sound packets, page as fast, all 40 lines printed (owner). Not listened to; rare use (owner). -> docs/captures/2026-12-24_print_with_sound/README.md

- [x] **Zip, Jaz and MO on the 64 KB requests (12-23; closed 12-24)** *local* - all bytes right; 64 KB reads 370-417 KB/s against 154-257 at 4 KB. Older driver not compared. -> docs/captures/2026-12-24_dock_sound_4k/README.md

- [x] **Dock sound in 4 KB pieces (owner, 12-23; closed 12-24)** *local* - firmware 0089 and `DOCKSND`: 34 -> 13 commands a second, about 9,150 -> 9,980 free loop passes while playing (12,050 at rest). -> docs/captures/2026-12-24_dock_sound_4k/README.md

- [x] **Flashing the BlueSCSI from DOS (owner, 12-14; closed 12-24)** *local* - `TBGETD -flash`, checked by the BlueSCSI; 1 MB in 50 s in DOS, 11 s in Windows (was 98) with the new `T130X.MPD`. -> docs/captures/2026-12-24_dock_sound_4k/README.md

- [x] **T130X request size (#57; closed 12-23)** - 64 KB disk requests (`-SpcSg`, `35a60ebf`): 5160 large reads 285 -> 410 KB/s, CD reads 185 -> 228-279, all bytes right; published `dist/daynaport/`. -> docs/captures/2026-12-23_t130x_large_requests/README.md

- [x] **X54 Full-screen capture at 16 bpp (closed 12-23)** *local* - the remote agent sends screenshots in strips, no file: 4.5-7.6 s on the 5160, was 17 s plus a 12 s download (and past the agent's limit); pixels identical. Agent `strips-780210c`, branch `screenshot-strips` of the `Mike1978uk/V9x-Remote-Agent` fork; needs that branch's `scripts/v9xctl.ps1`.

- [x] **Dock sound and printer data in block mode, fewer status reads (owner, 12-17; closed 12-23)** *local* - `DOCKSND.VXD` asks for room once per 2 KB played, not ~48 times a second: 73 -> 32 commands/s, free CPU during sound 40 % -> 75 % of idle. -> docs/captures/2026-12-23_dock_sound_cost/README.md

- [x] **SIV tests for red-ray (closed 12-23)** *local* - V5.88 ran on the 5160 without a crash; the owner sent the reply with both logs and offered no further runs for now. -> docs/captures/2026-12-10_siv/README.md

- [x] **Network security review (owner, 12-23; closed 12-23)** *local* - advice and rules for new features written down; the remote agent stays open to the local network (owner), a password or local-network limit noted as ideas. -> docs/network_security.md

- [x] **"Update BlueSCSI" in the tray (owner, 12-14; closed 12-23)** - pick a file, see both versions, send, restart, new build confirmed; the BlueSCSI flashes only a file that arrived whole and is for its board (firmware 0088). Left open: a DOS command. -> docs/bluescsi_inplace_flash_acceptance.md

- [x] **Pages cut down for MicroWeb on the BlueSCSI (12-23; closed 12-23)** *local* - firmware 0087: Wikipedia 344 -> 73 KB, BBC News 1,141 -> 99 KB, GitHub 261 -> 23 KB on the 5160. On screen in MicroWeb+: with the browser item. -> docs/captures/2026-12-23_page_simplifier/README.md

- [x] **Gaps in dock sound (12-23; closed 12-23)** *local* - not the network or USB: starting a program on the 5160 stops it handing over sound for longer than was queued. 32 KB on the BlueSCSI (firmware 0083) and a last buffer returned only once heard: 2.3-3.3 s of gaps -> none; pause stops at once. -> docs/captures/2026-12-23_dock_sound_cost/README.md

- [x] **Dock sound chip unmuted when it starts (CM108; closed 12-23)** *local* - firmware 0080, accepted by the chip on the card. Its volume is left alone: the BlueSCSI scales the sound.

- [x] **BlueSCSI SD guards (owner, 12-14; closed 12-23)** - firmware 0081: logs and disk images refused for delete, mounted images and logs for overwrite, a missing `bluescsi.ini` restored from a backup kept at start-up. Tested on a PC with scratch files, not on the card.

- [x] **Hub start-up diagnostics removed (owner, 12-14; closed 12-23)** *local* - firmware 0082; it also resets a dock whose hub has cut off a started device's port (seen once 12-23, the reset has not run yet).

- [x] **A1 + A4 Mach8 guide against the model (desk, closed 12-22)** - Chapter 9's extended registers (20 not listed before) and the appendices compared with the 86Box model and our driver; not measured. The model accepts 8x8 mono patterns and a scan-line read (CEEEh) the guide gives to the Mach32 only, so the bed can pass what the card fails. -> docs/mach8_card_coverage.md, docs/mach8_appendices_2026_12_22.md

- [x] **XT-IDE request size (#57; closed 12-21)** - SCSIPORT held every request to 4 KB without BufferAccessScsiPortControlled; `-SpcSg` lifts it. Card 12-21 (code 068c72b2): requests to 128+ sectors, 64 KB file reads 394 -> 457 KB/s, 64-sector read 86.5 -> 80.3 ms, 4.5 MB read and 2 MB written byte-exact; published `dist/xtide_mpd/`. -> docs/captures/2026-12-21_xtide_read_cost/README.md

- [x] **X52 Fine pieces cut by draws, from the 12-03 retro (closed 12-20)** *local* - solid fills resend only cut edge pieces (card 12-03: 7,680 pixels for a 200x120 fill, was ~26,880; FB16CHK 0); scanline fills likewise (`6b2cbb43`); flat-source copies and per-run row widening on the card 12-03 (`card_x521`: pixels same in 36, FB16CHK 0); FIXED on the bed 12-20 (`fb16.c`: in the BEGINNSCAN bracket the records' box is marked; polygon 13,708 px, ellipse 14,944, FB16CHK 0, bench pixels same 36/36); card 12-20 `card_x601` vs `card_x59_1`: pixels same in all tests, geomean 0.976. Was: bed 12-20: polygon and ellipse fills at 16 bpp never reach the screen (22,978 px differ; GDI's BEGINNSCAN/ENDNSCAN bracket takes the general path, whose limit reads `OS_POLYSCANLINE` records as points - likely, not proven); next: prove `m8_fb16_depth` on those calls, build the limit from the records, check on the card. -> docs/captures/2026-12-20_x52_poly_bed/, -> docs/captures/2026-12-03_x52_card/, -> docs/retro_2026_12_03_batch.md

- [x] **Card disk tidy (owner, 12-20; closed 12-20)** - removed the flash staging copies (99 MB), Nova and WebCam CDs, SIV beta 10, MTM and its trial, GOODTIME.MPG (owner holds copies): C: free 240 MB -> 1,086 MB. -> docs/card_disk_tidy_2026_12_20.md

- [x] **#41 Pace spinning drivers** - T130.MPD 500 Hz poll per command: `push 7D0h` (2,000 us) before `push 10857h` (HwTimer) at file offsets 0x8B4 and 0x970, dwords at 0x8B6/0x972 (12-02); test a longer interval on the bed with an AIN-on CD, latency vs bus time. 12-20: the card loads our `T130X.MPD` (IRQ 3), not `T130.MPD`, so this part goes with #61 (T130.MPD stays only for users without T130X). Left: HSFLOP, ELNK3. Closed 12-20 (owner): our drivers replaced T130.MPD, the floppy completes by interrupt, 3Com is the fallback.
- [x] **#61 Tighten T130X** (owner, 12-04) - done on the card 12-04: fewer port accesses per byte, inline I/O, block mode for flagged DaynaPORT READs (firmware 0004); empty READ 5.44 -> 4.06 ms, 8.2 KB. Frames: two-frame READ ~13 ms block vs ~175 ms PIO (~190 vs ~16 KB/s). Next: footprint. -> docs/captures/2026-12-04_blk2_card/ Closed 12-20 (owner): T130X.MPD runs daily on the card, published in dist/daynaport/.
- [x] **M8FINE woken by the driver, no polling (owner, 12-20; closed 12-20)** - `M8FINE.VXD` sets M8FINE's event when the driver draws a refinable piece after a finished pass; idle: no call in 88 s, SPIN 12,316 vs 12,206 polling; bench geomean 1.010, pixels same; published `dist/mach8/` (`M8X59`). Picture compare on/off still to show the owner. -> docs/captures/2026-12-20_m8fine_wake/README.md
- [x] **Bench noise (local; closed 12-20)** - the second cause was M8FINE: `mem_to_mem` and `cursor_move` leave the screen still, so the driver let it refine during them (`mem_to_mem` 68/64/247, `cursor_move` 271-349 with it; 237-270 and 1,210-1,285 without). The driver now counts every blit, output, pixel call and pointer move as activity: `card_x54` 273/267 and 1,163/1,222 with M8FINE running, pixels same in 36; published `dist/mach8/`. -> docs/captures/2026-12-20_bench_noise/README.md
- [x] **#50 Windows shutdown faults since the dock sound driver (owner, 12-14; closed 12-20)** - the blue screen after sound was clean with the new driver 12-15, 12-17, 12-18; the "please wait" case with no sound played: restart over the agent 12-20 (boot 711 -> 712), back in about 2.5 min with the dock drivers loaded. Capture if it recurs. -> docs/next_session_2026_12_15c.md
- [x] **BlueSCSI halts on a USB data-sequence error (12-14; closed 12-20)** - TinyUSB `hcd_rp2040.c` panicked 0.4 s after the AX88772 attached. Guards (`guard2`): the error fails that one transfer and is logged; endpoint and slot faults refused or cleared. On the card 12-20: two data-sequence errors and three busy buffers taken back in one start, the card carried on (disk, network, serial, sound up). -> docs/captures/2026-12-20_wifi_join/bslog_1220.log
- [x] **Settings and secrets kept from the host (owner, 12-19; closed 12-19)** - firmware 0066-0067 (`set3`) and DNTRAY on the card: the Toolbox no longer serves `bluescsi.ini`; the 5160 reads it with secrets as `[set]` and sets switches from a fixed list (`DNTEST dock ini`, `set`); a key from the tray is kept only once the link has held 10 s, a wrong one is refused at once and the working network kept; the tray keeps no keys and marks networks green/amber/red. Owner: all worked. -> docs/bluescsi_secrets_file.md
- [x] **Dock chips not started after a BlueSCSI restart (12-18; closed 12-19)** - with the dock left powered only its network chip started. Firmware 0065 resets the dock from the host side when a full-speed hub port holds a device that never started: on the 12-19 `set1` flash it found hub 11 port 2 (0101), reset once, all four chips up 4 s later, no second reset. -> docs/captures/2026-12-18_dock_back/set1_dock_reset.log

- [x] **Headset called while the dock plays (12-18; closed 12-18)** - with the headset off it was called every 25 s during dock sound and held the radio while Wi-Fi rejoined (14 s). Firmware 0063 (`dock1`): called only while the dock's sound chip is not up; Wi-Fi rejoin 3 s. -> docs/captures/2026-12-18_dock_back/README.md

- [x] **Sound and print with nothing attached (12-17; closed 12-18)** - no dock: one print error, job dropped; sound finishes. Dock back in: volume (100/25/5 %), a clean page, dock pulled and replugged during a sound (resumed in ~5 s), restart after sound. `BSMON.DLL`, `DOCKSND.DRV/.VXD` published in `dist/bsmon/`, `dist/docksnd/`. -> docs/captures/2026-12-18_dock_back/README.md

- [x] **#50 Network drivers: Win95 NDIS + DOS packet driver (owner, 12-03; closed 12-13)** - NDIS 3.0 miniport `DAYNANET.VXD` over T130X in two layers (SCSI command layer, NDIS on top; TLS later reuses the first, owner 12-04) shipped in `dist/daynaport/`; DOS: own T130B ASPI manager `T130ASPI.SYS` with Brutman's `DP.COM` (5160 DHCP + ping, 8088 bed PASS) shipped 12-11 in `dist/t130b_aspi/`. The 3C509B stays as the management fallback (done above). -> docs/t130b_miniport_plan.md, drivers/t130b_aspi/README.md
- [x] **#50 Targus dock ports (owner, 12-03/12-05; closed 12-13)** - ADM8515 Ethernet as a second DaynaPORT back end (12-10: 96/62 KB/s on TinyUSB 0.21, Wi-Fi 88-99); serial and printer from the 5160 (DNTEST, 12-11); Windows printing via BSMON `DOCK:` (12-11); DOS LPT2 + COM2 through `DOCKDOS.COM` (12-13, published `dist/dockdos/`); Windows COM2 through `DOCKCOM.VXD` both ways (12-13). Enumeration 12-07: Cypress hub 04B4:6560, ADM8515 07A6:8515 on port 2. -> docs/captures/2026-12-13_dockdos_com2_card/, docs/captures/2026-12-13_dockcom_card/, docs/adm8515_boot_hang_2026_12_08.md, bluescsi/DESIGN.md s4
- [x] **#50 3Com as a management fallback (12-11)** - 3C509B at .62 with no gateway beside the DaynaPORT at .71 (keeps the gateway): both work under Windows, six identical 256 KB copies; firmware flashes go over the 3Com (`card_flash.ps1 -AgentHost`). -> dist/daynaport/README.md (Keeping another network card)
- [x] **#50 Card's own traffic over the wire, print send timeout (12-10)** - `proxy_poll()` (and with it lwIP's timers) was skipped while the dock had link: no ARP, no IPP, no timeout. Firmware 0036; printed over the dock, and with the printer off the job failed in under 100 s (lwIP -13). -> docs/captures/2026-12-10_bsmon_print/README.md
- [x] **BlueSCSI internet clock and RTC for the host (owner, 12-07)** - firmware 0019: the Pico learns the network from the 5160's DHCP or traffic (gateway by its own ARP), fetches SNTP at boot and daily; Toolbox DDh "TIME" returns it, `TBGET -time`/`-settime`. Set 25 s after boot; matched the host to the second. -> bluescsi/firmware/README.md
- [x] **Internet clock sync, TIMESYNC (owner, 12-07)** - SNTP at startup, then `SMWCLOCK C` stores it in the SmartWatch (works from a DOS box); first run moved the clock 28.0 s, later runs under 0.1 s. Battery-clock command is an option for other machines. -> dist/timesync/README.md
- [x] **#50 Wi-Fi keep-alive and tray (12-07)** - firmware 0013-0015 (rejoin while powered, report the join outcome), TLS image as ID 5 LUN 2 (0011), SD delete (0012); tray messages after join/pause/resume, no Exit, one copy only, Start menu entry. Owner passed all four tray checks on boot 642. -> bluescsi/firmware/README.md
- [x] **#50 Pad DaynaPORT WRITEs to whole blocks (12-05)** - firmware 0008 takes the pad, DAYNANET pads when `1C 7F` reports it; 0 PIO bytes out, PC -> 5160 89-100 KB/s. -> docs/captures/2026-12-05_blockwrite_card/
- [x] **#50 DaynaPORT speed vs the 3C509B (12-05)** - block-mode and batched sends; 1 MB 5160 -> PC 117-121 KB/s (3C509B 166), PC -> 5160 85-90 (3C509B 36). -> docs/captures/2026-12-05_blockwrite_card/
- [x] **A3 (6)-(9) M8A2 = card (12-02)** - pattern fill, reads outside scissors, blit wrap already fixed; SUBSYS_STAT VBLANK latch fixed (fork `mach8:` commit); A6 set unchanged. -> docs/captures/2026-10-10_a6/a3_m8a2_vblankack2/
- [x] **Backlog triage (12-02)** - 92 -> 48: 23 merged and the full-text sections moved to `docs/worklist_detail.md`; X45, X48 done; B6 and X23 F4 dropped. -> docs/backlog_triage_2026_12_02.md
- [x] **B6 Custom card ROM** - dropped 12-02 (owner): staying on the stock ROM keeps every gain open to anyone with a stock card.
- [x] **X27 bed polygon fill drew nothing (12-02)** - direct linedraw read POLY_MODE as a fill toggle; model fixed, tileprobe = card. -> docs/captures/2026-12-02_x27_bed/
- [x] **PR gate (owner, 10-10)** - PR covers the Mach8 accelerator only; VGA half is own-use work.
- [x] **XTWLAT on the card (10-10)** - ~3 ms to DRQ, ~110 ms commit, 1.1 ms per 16 KB boundary. `docs/captures/2026-10-10_xtlat/`
- [x] **RSOAK2 warm (10-10)** - XMS + conventional clean at 64; `REFR64` re-applied.
- [x] **RSOAK2 clean boot, no COMrade (10-11)** - `docs/5160_tuned_config.md`
- [x] **Read and format one floppy at divisor 64 (10-11)**
- [x] **M8STAT run 10-10** - LINE_SYNC live; ZWS.SCR staged on the card.
- [x] **ZWS on the card (10-10)** - AB wait-state bits change nothing (negative). `docs/captures/2026-10-10_zws/`
- [x] **A0 One emulator build (10-10)** - `3e6c49449`..`fb6142612`.
- [x] **A2 Close chapter 8's unmeasured rows (10-11)** - M8A2/M8PF/M8REGS/M8STAT; leftovers listed in the source entry.
- [x] **A5 Windows 95 capture into M8CONF (10-12)** - `docs/captures/2026-10-12_a5_win95/`; feeding M8CONF was still to do.
- [x] **A6 Regression on other cards** - `27e57fcfe`, `89942be5e`; `docs/captures/2026-10-10_a6/` (`head_mach32_r3`, `head_8514a_r3`).
- [x] **A7 Merged 10-11: 86Box PR #8289** - merge `3a0efe82b`, `942e2de86`. Follow-up (INMOS IMSG176 DAC model) kept open in worklist.md.
- [x] **A7b Merged 10-12: 86Box PR #8294** - default EEPROM at 60 Hz.
- [x] **A11 Merged 10-15: 86Box PR #8339** - merge `0ea018811`; `docs/mach8_ultra_drv_cursor_2026_10_15.md`
- [x] **A12 Merged 10-16: 86Box PR #8351** - merge `c43f3e2d0`, fork `3b23c04b2`; `docs/mach8_cmd4_axes_2026_10_16.md`
- [x] **A13 Merged 10-18: 86Box PR #8394** - merge `0f7cf1381`, fork `6ca622ca1`; `docs/mach8_data_available_2026_10_18.md`
- [x] **A9 M8VGA second bed pass (10-12)** - `docs/captures/2026-10-12_m8vga/`
- [x] **L1 Port census of ATI's software (10-16)** - `tools/ati_port_census.py`
- [x] **L2 VVESA.COM disassembly (10-16)** - `docs/mach8_levers.md`
- [x] **L4c Output switch cost (10-16)** - >1 s blank (M8FLIP4); `docs/mach8_levers.md`
- [x] **L5 Lever decisions folded (10-16)** - `docs/mach8_driver_design.md`
- [x] **D0 Our FRAMEBUF build loads in Windows 95 (10-16)** - `drivers/mach8_display/bed/OWFB.REG`
- [x] **S1 Measure what audio costs the bus (11-23)** - `captures/2026-11-23_t4_sound/`
- [x] **S2 Fewer IRQs (11-25)** - SBDS design, `248c971`.
- [x] **S7 Start-up sound stutter (owner, 12-01)** - `6cf2376`, FIXES.md.
- [x] **X1 sub: Doom 95 on the card (11-21)** - `b17c4da`, `next_session_2026_11_28.md`.
- [x] **X1 sub: Delta flip (11-21)** - `e3544f3`, `next_session_2026_11_22.md`.
- [x] **X6 3D stage 1: software Direct3D at 16 bpp** - `e05650a`, `3a72c7d`, `ffe9df0`.
- [x] **X22 Model: apply `CRT_OFFSET` at the next frame** - 86Box#8995 `d4f9a0432`, `8709bb957`; companion #8994.
- [x] **X33 5160 benches ~8 % slower: BKGD_MIX = LEAVE (11-20)** - `f22304a`; `docs/next_session_2026_11_20.md`, `docs/captures/2026-11-20_x33_cold_card/`.
- [x] **X37 Desktop background on the card at 16 bpp (11-21)** - `b58bedd`, `next_session_2026_11_21.md`.
- [x] **X41 Tiled wallpaper, done as a painted background (12-01)** - `1bf7109`; `docs/x41_painted_background_2026_12_01.md`.
- [x] **X44 Colour keys exact in 5-6-5 (12-01)** - audited, no defect.
- [x] **X47 Desktop redraw after DirectDraw - DROPPED (owner, 12-02)** - `6f92739`.
- [x] **T1 TIMERRES at MinTimeSlice default vs 54 (10-10/11)** - `docs/5160_tuned_config.md`
- [x] **T1b MinTimeSlice=30 gives PIT 32768** - VTD rounding rule holds.
- [x] **R1 Windows does not touch PIT channel 1** - divisor 64 survives.
- [x] **R4 `REFR64` in the card's AUTOEXEC.BAT (10-10)** - backup `AUTOEXEC.B10`.
- [x] **X3 (E) Measured-wait driver** - `a67fefc4`; `docs/xtcf_measured_wait.md`.
- [x] **ATI.VXD port-trapping lead (10-12)** - `docs/ati_vxd_traps.md`
- [x] **Done 10-10: Colour compare fixed; command FIFO 16 deep; refresh gain + cold soak**
- [x] **Done 10-10: Tick source (MinTimeSlice); XT-CF read waits; XTWLAT proven safe in the bed**
- [x] **swapcomp hang (11-22) - RETIRED by owner** - `docs/next_session_2026_11_22.md`; SWAPCOMP stays out.
- [x] **swapcomp CPU items (Fable Part 2, 6-7) - dropped with SWAPCOMP** - items 4-5 `27291f2`, `07e1d81`; dist `3d7d3a5`.

## Closed 12-02 (worklist review)

- [x] **Reboot clean (F8, command prompt), load COMrade once** - closed 12-02 (owner): stale (10-10 sitting)
- [x] **C2 Two renderers, alternate frames** - dropped 12-02 (owner): not viable 10-16
- [x] **C3 Split screen by raster switch** - dropped 12-02 (owner): not viable 10-16
- [x] **D7 Own "VFLATD" RAM shadow for the Mach8** - dropped 12-02 (owner): superseded by counted read-back
- [x] **D8 First Mach8 build** - closed 12-02 (owner): card 1.045x ATIM8 `ddf69f9`
- [x] **S3 Card as decoder (Creative ADPCM)** - dropped 12-02 (owner): ADPCM does not fit (S6)
- [x] **X8 DOS timing: VGA writes vs PIX_TRANS on the 5160** - closed 12-02 (owner): VGA ~1.07 vs PIX_TRANS 3.82 us/B, docs/captures/2026-11-06_probes/README.md
- [x] **X42 Magnified textures as runs (owner, 12-01)** - closed 12-02 (owner): measured, no lever; rest under X46
- [x] **X1 Mode X on the VGA half** - closed 12-02 (owner): proven 11-21, docs/directdraw_modex_vga_half_2026_11_21.md; two sub-items in the backlog
- [x] **X35(a) Aperiodic background** - dropped 12-02 (owner): covered by X41 painted background `1bf7109`
- [x] **X47 Background redraw after DirectDraw** - dropped 12-02 (owner), `6f92739`
- [x] **Card probes ready from A2 (10-10 sitting)** - closed 12-02: stale, A2 closed 10-11.
- [x] **X48 One-shadow per program (12-02)** - `[NAME.EXE] oneshadow` in `C:\M8D3D.INI`; card pg640d 0.79 -> 1.24 fps, page-ins 480 -> 170. Card read-back (`[diag] rowcheck=1`, boot 549): 2,160 rows copied, 2,160 read back, 0 differed.
- [x] **X45 Doubled-row copy (12-02)** - merged `eb77548`: card pg640d 0.92 -> 1.15-1.21 fps, pixels same; card read-back under one-shadow 2,160 rows, 0 differed. Whether Doom 95's 640x400 is doubled rows: under X49.
- [x] **X49 Doom 95 (12-02)** - 640x400x8 listed (`8f5132f`); 320x200 on the VGA half: bed full screen, card with sound, speed as before (owner). Letterbox look moved to the X45 card trip. -> docs/directdraw_modex_vga_half_2026_11_21.md
- [x] **X1 sub: GDI on the VGA primary (12-02)** - 320x200 screen is a DIB Engine frame buffer at A0000 (`86108ec`); probe 5000/5000 on bed and card (was 0), Mode X hashes unchanged, card bench pixels same in 36 (`card_x1g1`). -> docs/directdraw_modex_vga_half_2026_11_21.md
- [x] **R1 Retro 12-02 actions (12-03)** - WaitForVerticalBlank from the latch is right: the card refreshes at 72-73 Hz (EEPROM, `next_session_2026_10_12.md`), M8VBT BLOCKEND 72.0 Hz is one blank a call; the 11 ms calls are timeslice jitter, not early ends. GDI strokes: card 8 bpp run left with D3. -> docs/retro_2026_12_02_card_findings.md
- [x] **X5 Merge runs across rows (12-03)** - no gain: changed spans are 32-px pieces, so a merge sends >= 32 extra pixels a row (~122 us at 3.8 us a pixel) against ~40-60 us for a separate emit's set-up. Curve segments were done earlier.
- [x] **X4 Flat-colour copies at any offset (12-03)** - engine copy, cut fine edge pieces resent: card odd-offset copies 6,912-7,680 pixels (was 19,392-26,880), FB16CHK 0, bench pixels same in 36. -> docs/captures/2026-12-02_x4_bed/README.md
- [x] **D3 3D probes (12-03)** - triangle cost (L6 census), strokes (M8SSV4/5: one write per two vectors, M8SHOW HUD -93 writes a frame), column blits engine-bound ~0.6 us a pixel (M8COLS). GDI strokes on the card at 8 bpp: lines pixels differ, 0.95-0.97x, so switched off. -> docs/captures/2026-12-03_strokes_card8/
- [x] **X53 Card frame budget (12-03)** - both right: Windows 800x600 runs 72-73 Hz; the 11-19 28.4 fps vsync-on was M8DTEST under DOS at 640x480 on shadow set 1 (`tools/dos3d/m8dos.c:1838`), two refreshes at ~57 Hz, so the 17.6 ms m8dos target stands.
- [x] **C1 Settle the facts (12-03, desk)** - one shared DAC (11-06 probes, `docs/mach8_vga_half_findings_2026_11_06.md:264`); the CPU writes VGA memory while the 8514 owns the screen (X1, `docs/directdraw_modex_vga_half_2026_11_21.md` section 4). M8FLIP v2 clock index goes with the X45 CLOCK_SEL trip.
- [x] **S4 Mix on the 486 into one stream** (FastDoom's approach). (12-03 triage) - done: SBDS mixes DirectSound channels itself (`804d5884`, `55d37f3e`, card bench `8211307c`); FastDoom's own sound stays under #47. -> docs/worklist_triage_2026_12_03.md
- [x] **#49 Mach8 upstream** (12-03 triage) - merged into A3 and the Later A-items (A1, A4; A8/A10 in worklist_detail.md). -> docs/worklist_triage_2026_12_03.md
- [x] **D4 More than 256 colours (owner, 10-11)** (12-03 triage) - merged into X34 (dithered fills on pattern registers; palette split and error diffusion with it). -> docs/worklist_triage_2026_12_03.md
- [x] **D9 New league (owner, 10-16)** (12-03 triage) - merged into #49 Driver order (colour compare, bitmap cache). -> docs/worklist_triage_2026_12_03.md
- [x] **P1 Finish the DirectDraw lessons** (12-03 triage) - merged: P1.1/P1.2 done (`3768ba1`, `312e5aa`); asm masks = X17, the gate = X19. -> docs/worklist_triage_2026_12_03.md
- [x] **P2 Three Windows titles playable, one Direct3D** (12-03 triage) - merged into X14 and X10. -> docs/worklist_triage_2026_12_03.md
- [x] **P3 Engine core factored out, DOS back end, Windows-vs-DOS number** (12-03 triage) - merged: P3.2 done (`92c1ee2`, `456010b`); the rest is X36 steps 3-4. -> docs/worklist_triage_2026_12_03.md
- [x] **P5 Period API reads, then cleanest port** (12-03 triage) - merged into X16/X24 (reading `docs/p5_api_reading_2026_11_17.md`, SGL `e94fe3a`). -> docs/worklist_triage_2026_12_03.md
- [x] **P6 Distribution** (12-03 triage) - merged into #58 Distribution. -> docs/worklist_triage_2026_12_03.md
- [x] **X9 Frame rates, RAM, paging** (12-03 triage) - merged: order of work is `docs/mach8_frame_rate_plan.md` (X10 D1-D12); card hang under X19. -> docs/worklist_triage_2026_12_03.md
- [x] B1 28800 knobs from static sources (12-03) - register table A0-BF with sources and card values; no source gives cycle counts; seven probes left under B2-B5. -> docs/b1_28800_knobs.md
- [x] Iomega Jaz 2 GB on the T130B (12-03) - entry in docs/5160_tuned_config.md (was ID 5, now BlueSCSI's; current ID unknown).
- [x] #50 BlueSCSI firmware update from the 5160 (12-04) - TBGET -put to the SD root, then TBGET -reboot (firmware 0003); proved twice on the card. -> bluescsi/REMOTE_ACCESS.md
- [x] **GlidePoint keypad driver (owner, 12-04, local)** - keypad is a DTR-clocked shift register read on CTS/DSR; protocol and key map measured on the 5160; GPKEY.VXD (keypad only, touchpad stays with MSMOUSE) works on the card 12-04, all 17 keys. -> docs/glidepoint_keypad.md
- [x] **#50 Compare PiSCSI's wired and Wi-Fi networking** (owner 12-10, done 12-11) - bridge or proxy ARP, separate IPs, no link-change handling; lessons in the work list. -> docs/piscsi_networking_comparison_2026_12_11.md
- [x] **#50 Print to the Epson ET-2850 through the Pico** (owner 12-06, done 12-10) - Win95 prints with no prompt on port `BLUESCSI:` (`BSMON.DLL`, DeskJet 500C driver), over Wi-Fi and the wire; printer off gives `FAILED.PWG` in under 100 s. -> docs/captures/2026-12-10_bsmon_print/README.md
- [x] **#50 Tray link icon** (owner 12-07, done 12-10) - socket on the wire, bars on Wi-Fi (firmware 0037, `dntray.c`).
- [x] **#50 USB serial cable (CH340)** - dropped by the owner 12-14: not needed, serial tested other ways; `DockSerialLoop = 0`.
- [x] **#50 Windows sound on a Bluetooth headset** (owner 12-06, done 12-15) - 100 s heard clean through the Pico's own radio, dock attached. -> docs/bluetooth_plan.md
- [x] **#50 Card lost when the headset connects** (owner 12-14, done 12-15) - the hang was our dock printer driver looping on a bad USB reply, now bounded; the radio runs on core 1 (firmware 0056). -> docs/bluetooth_plan.md
- [x] **#50 Dock sound driver stalls part-way** (done 12-15) - a wake-up lost when it fired early; 100 s plays to the end, published in `dist/docksnd/`. -> docs/next_session_2026_12_15c.md
- [x] **XT-IDE driver: timer asked for twice?** (12-24, done 12-26) - no: `SCSIPORT.PDR` clears its "timer pending" flag (0x1006AA) before it calls the driver (0x1006CD), and no new request starts while a write is open. No change needed.
- [x] **Dock set-up lost at power-up, dock pulled and put back** (12-18, done 12-28) - a damaged device description lost the printer port, now read again; a silent dock is reset; the BlueSCSI no longer dies at its fifth USB restart (0094, 0095). Seven pulls of seven; a start without the dock passes. -> docs/captures/2026-12-27_dock_tests/README.md
- [x] **End a stuck DOS session without a power-off** (owner 12-28, done 12-28) - `DOSEND` types F or EXIT into the session, hidden or not; three at once ended in 17 s in the bed. A forced close never works and is left out. -> dist/dosend/README.md
- [x] **X24 BRender `.BDD` driver** (dropped 12-29, owner) - a driver for both cards can be written, but BRender draws in main memory and copies every frame: 64,000 bytes at 1.86 us = 119 ms, about 8 fps before any drawing. -> docs/brender_bdd_interface_2026_12_29.md
- [x] **L3 Mach8 desk leftovers** (done 12-29) - EEPROM words and mode-table bytes explained; words 0Bh and 0Ch have no reader anywhere and are not needed. -> docs/l3_desk_leftovers.md
- [x] **A7 INMOS IMSG176 DAC model** (done 12-29) - a separate model would change nothing visible; the one real difference moved to A3. -> docs/mach8_dac_2026_12_29.md
- [x] **#50 DOS networking** (owner 12-06, done 12-21) - `T130ASPI.SYS`, mTCP DHCP and NetDrive over the DaynaPORT, and MicroWeb from the DOS boot entry, all on the 5160. -> docs/captures/2026-12-13_netdrive_card/README.md
- [x] **#50 TLS on the BlueSCSI (@andrew-hoffman, 11-30)** - the Pico does the TLS crypto (jcs, upstream [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464), opcode 0x1D); Win95 TCP over DAYNANET. Rebased onto `main` with #464 (`C:\bs\src` tls464), 311 KB static + 211 KB heap measured; on the card as TLS52.hda (ID 5 LUN 2), no 5160 client. Kept as the browser's fallback; the proxy (next item) is the main route. -> docs/bluescsi_tls_review_2026_12_06.md (merged 12-29, owner, into: light browser)
- [x] **#50 BlueSCSI tray app: every BlueSCSI switch in one place (owner, 12-07; tray items gathered here 12-20)** - Weight rule (owner 12-20): one small program, no timers, state read when the menu opens or the firmware reports a change, each feature loaded only while used; a feature switched off frees its RAM on the 5160 and the Pico. Menu shows only what is attached (owner 12-20): with no dock, just what the Pico does itself (Wi-Fi, headset); a dock or a USB adapter alone adds its own entries. Wired and Wi-Fi switches done 12-20 (firmware 0075 + DNTRAY, on the card, owner-tested): each independent, wired wins while it has link, Wi-Fi ticked = failover, unticked only by choice; wired item only with an adapter; scan and list hidden with Wi-Fi off. Done so far: one tray icon for every BlueSCSI feature (Wi-Fi, print, Bluetooth, camera), growing from the Wi-Fi window. Link icon done 12-10: socket on the wire, bars on Wi-Fi, baseline for none (firmware 0037 flag 0x80 in the Wi-Fi info reply, `dntray.c`). Dock dot and blue headset done 12-18, read only on change (docs/bluetooth_plan.md). Also (owner, 12-14): playback device (Sound Blaster or BlueSCSI dock, via the Sound Mapper preferred device), parallel-port mode (printer/EPP/ECP), Bluetooth headset pairing. Wi-Fi joins 12-19: dots, fast refusal, keys on the card only; the "key refused" message on a saved key seen and right 12-20 (owner). 12-20 firmware 0068 + DNTRAY (on the card): a tray join no longer undone by its own leave, bars empty until the link is up (owner: signal read on connect only, no new polling); owed: one tray join with the key, and the bars with Wi-Fi not connected. -> docs/bluescsi_secrets_file.md, docs/captures/2026-12-20_wifi_join/ (merged 12-29, owner, into: tray sound controls and Control Panel; the switches, link icon, dock dot and headset are built)
- [x] **#50 Wi-Fi window in the tray (owner, 12-07)** - one window: networks with signal and lock, Connect, Scan (list fills itself when the scan ends), Pause/Resume, status line; left click opens it, Start menu entry too. A Control Panel applet later if still wanted. (merged 12-29, owner, into: Control Panel; scan, connect and pause exist as a menu)
- [x] **A command our XT-IDE driver refuses may get no answer** (done 12-31) - it answers with a proper SCSI error; two starts of the 5160, published. -> docs/captures/2026-12-31_apix_crash/README.md
- [x] **Our published drivers, checked side by side** (done 01-02) - missing fixes in, all eight SCSI drivers run in standard 86Box, a version number on every one and on the XT-IDE driver; two of them proved on the 5160. -> docs/captures/2027-01-02_dos_drivers_shared_card/README.md, docs/captures/2027-01-02_driver_versions/README.md
