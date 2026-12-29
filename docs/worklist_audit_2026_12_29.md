Applied to the work list on 12-29, with the owner's decisions of the same day.

# Work list audit, 2026-12-29

Read-only check of the 100 open items in [worklist.md](worklist.md), taken from the working tree (it has uncommitted edits to five lines).
Checked against worklist_done.md, git log, the linked docs and captures, dist/, the source and the GitHub issues. Nothing was run on the card or a bed.

Each item is in one class. PART DONE says where the remaining work happens. DESK, BED and CARD are where the **next** step happens; some need a later step elsewhere.
The "#" column is the item's position in worklist.md, counted from the top.

## Totals

| Class | Items |
|---|---|
| DONE | 1 |
| DUPLICATE or SUBSET | 3 |
| PART DONE | 25 |
| DESK | 4 |
| BED | 26 |
| CARD | 24 |
| OWNER | 6 |
| OTHERS | 5 |
| STALE | 6 |
| **All** | **100** |

Shorter list if the suggestions are taken: 1 done and 3 merged now (96 left). Moving 66 to the watch list and closing the 6 stale items would give 89.

## DONE (1)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 59 | #50 DOS networking | Both named next steps have run: mTCP DHCP and NetDrive on the DaynaPORT (docs/captures/2026-12-13_netdrive_card/README.md); stock MicroWeb on the card 12-21 in the MWEB boot entry, a DOS browser (worklist item "light browser", docs/next_session_2026_12_21.md line 26). The "-l to Brutman" note is in item 57. | Move to worklist_done.md. |

## DUPLICATE or SUBSET (3)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 75 | #50 TLS on the BlueSCSI | No step left of its own: firmware is on the card with no 5160 client and is kept as the fallback for the browser item (76). | Merge into 76, carrying: credit @andrew-hoffman; jcs BlueSCSI-v2#464 opcode 0x1D; rebased C:\bs\src tls464, 311 KB static + 211 KB heap; TLS52.hda at ID 5 LUN 2; no client; fallback only; docs/bluescsi_tls_review_2026_12_06.md. |
| 77 | #50 BlueSCSI tray app | Switches, link icon, dock dot, headset, output choice and pairing are built (dntray.c, firmware 0075). What is left is covered by 78 (headset, sound) and 80 (parallel-port mode). | Merge, carrying: owner's weight rule; "menu shows only what is attached"; still owed: one tray join with a typed key and the bars with Wi-Fi not connected (docs/captures/2026-12-20_wifi_join/README.md) to 63. |
| 79 | #50 Wi-Fi window in the tray | Scan, connect, pause/resume, status and Start menu entry exist as a menu. The window itself falls under 80's Network tab. | Merge into 80, carrying: one window with signal and lock, list fills after a scan, left click opens it. |

## PART DONE (25)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 1 | #49 Driver order | Glyph cache (29419f9a, built as a string cache), bitmap cache and FIFO slot counting (a517d007; "queue writes" closed in worklist_done.md) are in. Two-colour brushes use the pattern registers (screen.c). Left (bed): device bitmaps, colour brushes, engine polygon fill, colour compare in ordinary Windows drawing (no RC_DEVBITS in the source). | Cut the finished parts and the "D1, D2, D4, D8c, D9 in backlog" sentence (that backlog no longer exists). |
| 25 | X20 Paging in the 8 bpp Lock path | Two-page shadow done (X48, worklist_done.md). VCACHE 128/256 is already on the card (docs/captures/2026-12-01_pg640_bed). Left (bed): hash only locked rows. | Cut to "hash only locked rows". |
| 26 | X7 3D stage 2 at 8 bpp | Wireframe outline exists in m8dos (5a97d35a); raycaster columns measured (7ee0ab1b) but no raycaster. Left (bed): raycaster. | Cut wireframe; decide if the raycaster is still wanted. |
| 29 | X23 Fable leftovers | F2 4 and F3 4 done on the card 12-03. Left (bed): F3 5 probe (still D3D scene, Alt+Enter). | Cut to the F3 5 probe. |
| 35 | Mach32 card: Graphics Ultra+ | The named bed step is DONE: ATI INSTALL.EXE run and atim32.drv reaches a desktop at 640x480x8, 800x600x8 and x16 (docs/captures/2026-12-28_mach32_bed). Left: M8DDB and the DirectX driver set in the bed; run the rebuilt M32DAY1 in the bed (docs/mach32_fitting_day.md); then the card when fitted. Bus mouse: owner. | Replace the "Next, in the bed" sentence; it is out of date. |
| 42 | Bring our 86Box fork up to date | Being done now: 86box_next, branch inboard-next, is on top of 12-29 upstream and built (86Box.exe, 12-29 12:00) with uncommitted T130B and DaynaPORT changes. Left (bed): commit, boot the beds, T130X test. | Update the item when the work lands. |
| 54 | #50 BlueSCSI (own T130B miniport) | Miniport, IRQ 3, disconnect, block reads and NDIS done. Left: bed repro of a fault in Trantor's T130.MPD, which we no longer run. | Owner: close, moving the fault note to bluescsi/T130MPD.md (already there). |
| 56 | BlueSCSI RAM tightening | "next: flash and test" is out of date: lean2 is on the card since 12-29 inside stick7 (docs/bluescsi_ram_plan.md); network, disk and sound ran on it. Left: print, serial and browser checks on the card; the ~160 KB goal. | Cut the history (it is in the plan doc). |
| 57 | #50 BlueSCSI upstream offers | LUN patch split out and draft written (b64dfd5c, bluescsi/firmware/upstream/PR_DRAFT.md). Left: rebase on current main, run that version on the 5160, owner approves the text. | Keep; add "DP.COM -l" to the Brutman note (from item 59). |
| 58 | #50 Receive filter | 0071/0072 on the card and Wi-Fi idle measured. Left: PiSCSI ideas (lease change, stale frames, "more data") and IPX only if wanted. | Cut the finished measurements. |
| 62 | #50 DaynaPORT throughput | Counters and the wired send fault done (122-127 KB/s, 12-11). Left (card, unattended): more frames per READ, compression. | Cut the finished history. |
| 66 | Windows restart around a Toolbox restart | The named fix exists: flashing from DOS (closed 12-24); the tray update passed 12-23. Left: a fault seen now and then (12-21 hang). | Move to docs/watch_list.md. |
| 67 | #50 Parallel devices through the Pico | The first check is answered: the PA075 and PAEPR090 parallel chip is USS720, which has a register mode (docs/dock_hubs_2026_12_14.md, docs/dock_chips_research_2026_12_18.md). Left: firmware for register mode, then Zip/LS-120 on the card. | Replace the "First check" sentence. |
| 69 | #50 What can run at once | Write-up done (docs/bluescsi_what_runs_together.md). The item's counts are old: the doc now has 8 together, 17 alone, 1 not tried. Left (card, unattended): Wi-Fi with dock sound. | Cut to the Wi-Fi + sound run. |
| 70 | #50 USB sticks and card readers | Cards are read on the 5160 (8141d373, docs/captures/2026-12-29_usb_cards). Left: file requests in firmware and the network-drive driver (drivers/usbdrive, in progress), tray Eject. | Cut "one route for every size" detail; it is in docs/usb_storage_plan.md. |
| 73 | #50 Files to and from the 5160 | NetDrive file copy proven 12-13. Left (card, unattended): timing, network LUN, disk images from the network. | Cut the NetDrive result. |
| 76 | #50 Light browser | Phases 0-4, proxy, TLS and stock MicroWeb on the card all done. Left: MicroWeb+ (and IE) on screen (owner), JPEG to GIF, TLS 1.3, Windows front end. | Cut to those lines; the history is in the browser docs. |
| 78 | #50 Bluetooth and sound controls in the tray | Off until turned on, search, pair, Forget, "Select sound device", fall-back and Bluetooth off are built and published (12-22 to 12-27). Left: the "best sound or both" choice, unload the VxDs when off, not-found/not-connected states. | Cut the finished parts. The 12-15 "shown unavailable with no dock" is overridden by the 12-20 "only what is attached" rule. |
| 80 | #50 Control Panel and device modes | The DOS side for printer and serial is done (DOCKDOS, dist/dockdos). Left: BLUESCSI.CPL, device modes, the plain DOS boot entry. | Cut the DOS TSR text and "a USB stick ... removable LUN" (owner chose a network drive, 12-29). |
| 81 | #57 xtide_mpd | Write waits halved (published) and the read-rate gap measured (docs/captures/2026-12-21_xtide_read_cost). Left (bed): retry and reset, media-change counter, real sense, wedged-drive recovery, review finding 1. | Cut the first and last sentences. |
| 83 | CF card upkeep | Defrag answered for the system disk (0.1%). Left (card, unattended): does the card take ERASE SECTORS, do writes stall. Zip/Jaz/MO defrag untested. | Cut the defrag sentence. |
| 90 | #50 Bluetooth on the BlueSCSI | Headset playback with and without the dock done. Left: real stereo material with no Wi-Fi set (owner's ears), then gamepad, tethering, mic. | Cut the headset history. |
| 92 | Game sound without a sound card | Jemm and EMM386 bed trials done (docs/captures/2026-12-28_jemm_bed); the CPU driver it needed is published (dist/blcpu). Left: can the Pico run an AdLib synth beside disk and network. | Cut the Jemm text and "It needs the CPU driver above". |
| 94 | Bed parity round 2 | I/O pricing retired 12-02 (docs/next_session_2026_12_03.md). Left (bed): memory cache-hit cost and Mach8 busy time. | Cut the I/O pricing sentence. |
| 97 | #57 Mach8 levers to other drivers | Audit written (docs/cross_driver_levers_2026_11_01.md); 64 KB requests published for XT-IDE and T130X; waits audit 12-20. Left: the levers in that audit not yet applied, "after DirectDraw". | Owner: close into issue #57, or name the next lever. |

## DESK (4)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 13 | #60 AVI playback | Next: pick the player and make test clips (desk), then decode cost in the bed or on the card. tools/aviinfo exists. | Keep. |
| 20 | L3 Desk leftovers | Six EEPROM words (from INSTALL/C-INFO disassembly), ROM mode-table bytes, B0/B1/B4/B5/BF per mode (docs/l3_desk_leftovers.md). 72DDh from protected mode is a card probe. | Keep, or close with the leftovers listed in the doc. |
| 30 | X24 BRender .BDD driver | First step: read the export table in the BRender MIT trees against mcga.bdd. | Keep (owner, 12-29). |
| 64 | Printing to any wireless printer | Firmware: ask the printer for its settings; test on a simulated printer. Other makes later. | Keep. |

## BED (26)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 5 | #58 DirectDraw/3D engine | Umbrella: whole card for 3D (L6), Direct3D approximations (X10), describe-at-Unlock (X17), DirectXT showcase steps 3-4 (X36). The Have Disk sentence (X25) repeats the X19 entry in docs/watch_list.md, and no Mach8 INF exists in the tree for the owner to check. | Cut the X25 sentence; note that X36 step 3 is the same work as X40 (item 9). |
| 6 | X2-X3 16 bpp leftovers | DirectDraw off-screen surfaces at 16 bpp; icons and text in spare rows. Both still design work. | Keep. |
| 9 | #58 DirectXT under DOS | HX runs a Win32 program (8e8acf3); title list, desktop store port and own game not made. | Keep. |
| 10 | X14 Test titles | fswindow done 12-02; Foxbear parked by the owner. Left: switcher, memtime, Shockwave Assault, Red Alert, Fury3, WarCraft II, Hellbender, WinBench 96. Some need game discs from the owner. | Cut fswindow and the Foxbear paragraph to one line. |
| 11 | Explorer scrolling is slow | Next step is named: a cheaper change check for short rows (docs/captures/2026-12-24_explorer_profile). Two ideas tried and dropped. | Cut the dropped trials from the item; they are in the capture. |
| 12 | #47 FastDoom | VGA-half whole-frame pushes, then sound settings. Not started (issue #47). | Keep in Later. |
| 14 | A3 Model fixes | Items 6-9 done 12-02/03. Left: the 8514/A crawl trace and gating M8CONF tests (bed). The GDI-stroke difference needs two card runs, and strokes are switched off with no gain (docs/captures/2026-12-03_strokes_card8). | Drop the stroke sub-part (owner agrees) and the item becomes bed only. |
| 15 | XOR-fill tuning of the 16 bpp box split | The 1.59x did not carry to the card (0.99x, no loss): docs/captures/2026-12-01_fb16_split/README.md. | Owner may close it as "tried, no gain on the card". |
| 22 | D8c Parity with ATIM8 modes | 256 colours built (9bd77c2). Left: 16 colours at 800x600 and 1024x768. | Keep in Later. |
| 23 | P1-S Spread every learning (S1-S8) | docs/review_2026_12_01_plan_status.md: S1a/S1d, S6b/c, S8a still to do. Audit at the desk, then bed. | Name the four leftovers in the item. |
| 24 | X11 Burst-shaped sends | Feeder stop and flip feed done 11-12 (docs/next_session_2026_11_12.md). Left: FIFO-wait trim and burst shape of Flip. | Keep in Later. |
| 27 | X16 Showcase on existing 3D software | Own-8514/A titles first. The DOS 3D API part is the same work as X24. | Cut "then a DOS 3D API (Creative CGL first)"; X24 already says it. |
| 31 | X34 P6 in the Windows driver | A (16 bpp fills on pattern registers) and C (aperiodic D3D dither) not recorded done. The desktop fine-dither helper uses the same R2 pattern but is not A or C. | Keep. |
| 32 | X35 16 bpp polish | (b) grid order, (c) palette, (d) gradients; the owner judges the look. | Keep. |
| 33 | X43 Computed surfaces for own scenes | Not started; only useful with X36/X40. | Fold into the X40 line if the owner agrees. |
| 34 | Painted desktop for any card | Works in the bed. Next: keep a copy in video memory (3.8 s repaint), then the 5160 and another maker's driver. | Keep. |
| 36 | DirectXT on both cards | Not started; emulated Mach32 first. | Keep (owner, 12-29). |
| 41 | Fractal texture demo | Not started. | Keep. |
| 45 | X46 Own texture for each game texture | Counter first (texels against pixels), then the load-time version. | Keep. |
| 49 | SB Pro fixes, untested parts | Install dist/havedisk-sbpro/ in a bed and play sounds other than start-up. | Good quick bed job. |
| 50 | USER.EXE fault at 0004:4E8E | Seen once in the bed 12-29 (docs/captures/2026-12-29_tmcx_install_names). Next: repeat with and without our display driver. | Keep. |
| 51 | Why Microsoft's driver reads faster | ST01 in 86Box: 846-979 against 1,022-1,033 KB/s (dist/tmc850_st01/README.md). Time our lost-byte check. | Good quick bed job. |
| 52 | Tape drives | Add a SCSI tape drive to the emulator (desk code), then back up and restore in the bed. | Keep. |
| 60 | #50 DOS access to the SCSI drives | Not started: TSCSI.SYS on T130ASPI.SYS in a bed first; LUNs above 0 need the card. | Keep. |
| 82 | #18 Floppy DMA above 1 MB | Build the disk-change bed (86Box, Monster Floppy, patched driver). | Keep; owner asked for a bed session. |
| 95 | Locked RAM | Find the ~135 KB swing (Deb386), then measure again. | Keep. |

## CARD (24)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 2 | X45 columns: CLOCK_SEL /2 | Owner at the monitor. Nothing run since 12-02. | Same card trip as the other graphics items; before the Mach32 goes in. |
| 3 | B2-B5 28800 and Mach8 bus settings | Owner present (a bad setting can hang the card). The desk part is done (docs/b1_28800_knobs.md); the probes listed there are not run. | Same card trip. |
| 4 | X50 + X51 VGA half page flips and scrolling | Not built. Bed build first, then the card with the owner watching. | Keep; build in the bed before the card trip. |
| 7 | X18 + X31 Lock read-back and GetDC rows | Owner present for M8EPOCH.EXE 30. X31 did not reproduce on 12-02 (4de0a69f). | Cut X31 to "check in the same run". |
| 8 | X30 FS3 through CUSTOM.GRA | Step 2 card run owed (docs/indy500_fs_renderer_2026_11_18.md); owner to look. | Same card trip. |
| 16 | X1 sub: Alt-Tab / DOS box from VGA mode | Not tried on the card. | Run on the graphics card trip. |
| 46 | #58 DirectSound | Stability A/B and stage 2 (store cost) are card measurements; stage 5's engine path is untested (bed). | Keep. |
| 47 | Music played by the BlueSCSI | Not started; firmware plus card. | Keep in Later. |
| 61 | #50 DAYNANET receive checks | Unattended: A/B against DAYNANET.OLD. | Run with 62 in one session. |
| 63 | #50 First Wi-Fi join reports a bad key | Needs cold starts, so the owner switches the machine off and on. | Cut to the 12-23 observation; history is in docs/captures/2026-12-20_wifi_join. |
| 65 | #50 Dock, what is left | COM2 burst retest on 0084+ (needs the far end of the serial cable), PS/2 behind the hub, DOS with no dock. | Keep. |
| 68 | #50 Sound through the dock's C-Media | DOCKWAV.COM from DOS, bus rate, then the cap. | Same trip as 91. |
| 71 | #50 Light agent; phone as keyboard | Not started. The doorbell it waited for is done (12-05). | Cut "After the doorbell bit". |
| 72 | #50 LRDP remote desktop | Not started. | Keep, or move to the ideas doc (owner). |
| 74 | #50 BlueSCSI management over the network | Not built; firmware plus card. | Overlaps 73 on disk-image upload and swap; say so in one of them. |
| 84 | #51 Filesystem | Unattended: one CHKDSK for cluster size, then count metadata share. Owner: keep. | Run CHKDSK with the next agent session. |
| 85 | 3Com patch: file sharing and long sessions | Never tried (FIXES.md). The DaynaPORT is now the daily card. | Owner may close it: FIXES.md already says untested. |
| 89 | #50 USB webcam on the BlueSCSI | Needs an isochronous USB host in firmware; research only since 12-07. | Keep in Later. |
| 91 | #50 Bluetooth headset from DOS alone | DOCKWAV.COM to a paired headset, then pairing from bluescsi.ini without an address. | Run with 68. |
| 93 | #50 Online video through the proxy | Not started. The LAN converter half can be written at the desk. | Keep in Later. |
| 96 | Timer | T2 DOS box and serial on the card; T3 can start by counting bus cycles per tick in the bed (docs/captures/2026-10-10_timer). | Keep. |
| 98 | #57 Background I/O cost | IDLECOST nolan/noext/tick not run. Agent off, so the owner starts them. | Keep, or owner closes: tick cost was measured another way on 10-10. |
| 99 | #57 BIOS at F0000 in the L1 | Not run; agent off, owner present (a CPU setting). | Run with 98. |
| 100 | X28 DOS agent | Live tail (C4), stray connection, Esc at the keyboard (owner), no XMS for DOS/32A. | Keep. |

## OWNER (6)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 28 | X21 Per-program display mode | Question: a launcher table, or a pop-up from the driver? | Ask; drop if neither is wanted. |
| 43 | Licences of what we publish | Question: what to do about BTstack's licence in the GPL-3 firmware, and "Windows 95 is not included" against the released disk image? (docs/published_parts_audit_2026_12_28.md) | Owner decides. |
| 44 | Published Windows image lacks the safe-list line | Pages carry the note (README.md line 56, features/windows95-on-xt.md line 19). Question: when is the next image published? It takes the line then. | Owner sets when; preparing the image is desk work. |
| 48 | S5 Demoscene end | "Later study"; only the timer tools are recorded (12-20). Question: keep as work, or move the note to the sound research doc? | Move to the doc and close. |
| 55 | T130X: IRQ 3 instead of polling | Zip part published 12-21. The rest is on hold (owner, 12-24). Question: lift the hold on CD-RW and scanner waits, or close with the Zip result? | Cut the Zip sentence. |
| 86 | WAIT86.COM on a real Setup | Harmless on the 5160 (docs/issue7_setup_stall_2026_09_26.md) but a proof needs Windows Setup to run there. Question: will you ever run Setup on the 5160 again? | If not, close as "proven in 86Box only". |

## OTHERS (5)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 37 | X13 Monster Truck Madness | Waits for the Mach32 to be fitted (owner, 12-29). | Keep on hold. |
| 38 | Simon's TMC-950 speed | Waits for Simon: Winstone 96 result and driver version. | Keep. |
| 39 | A real ST01 or ST02 | Waits for Disruptor's card test (about two weeks from 12-28). | Keep; could share one "real-card tests" item with 38 and 40, all names kept. |
| 40 | TMC-830 and TMC-820 | Next: ask Vortex286 to try a TMC-830. Nothing shows it has been asked; the owner sends it. | Owner sends the request. |
| 53 | Other people's cards | Waits for Simon's pictures of the AHA-1510A and Compaq card (docs/next_session_2026_12_28b.md section 4); then the owner picks. | Keep. |

## STALE (6)

| # | Item | Evidence or what remains | Suggested action |
|---|---|---|---|
| 17 | D6 VGA-half framebuffer driver | Recorded 10-16; no work since. Its purpose ("base for D5") moved into X50/X51. | Owner: drop, or move under Later with a next step. |
| 18 | A7 follow-up: IMSG176 DAC model | One line since 10-11; no reason or next step recorded. | Drop, or note it in the Mach8 model doc. |
| 19 | C4 Pick the winner for driver and demo | The renderers it was to choose between (C2, C3) were dropped on 12-02; no result or next step recorded. | Close as no longer meaningful. |
| 21 | D1 TXTBENCH extensions | No work since October; the text decisions it fed (D8) are closed. | Drop. |
| 87 | IE4 broke the disk driver (webcam image) | Only the one line; docs/backlog_triage_2026_12_02.md: "No repro found". The image is not on the Desktop under the name given in item 88. | Drop, or move to the watch list. |
| 88 | Creative WebCam II on LPT | Last recorded 11-21. OneDrive\Desktop\win95_webcam.img was not found. | Owner: drop, or name the image and put it with the camera hardware. |
