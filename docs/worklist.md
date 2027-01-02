# Work list

[Done list](worklist_done.md) · [Issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues) · [Progress page](../features/progress.md)

The one list, sorted 2027-01-02: like things are one item, and every open GitHub issue is on it. One to three lines each, tied to an issue or marked *local*.
Detail lives in the linked doc. Codes in brackets are the old item names; their full text is in the [list before the merge](archive/worklist_before_merge_2027_01_02.md).
Done items move to `docs/worklist_done.md` in the commit that lands them, with any leftover as its own short item.
Mach8 changes follow `docs/mach8_driver_method.md`: bed for pixels, card for speed (`tools\m8_card_cycle.ps1`).
Retro, always: after each batch of releases, one whole-machine retro (Sonnet) carries every new technique to the other parts - do more with less.
BlueSCSI firmware review, with every retro (owner, 01-02): read our code for what can be smaller, faster or removed; record free memory, image size and speed before and after. First one: stage 4, before sound and video are added. -> docs/bluescsi_ram_plan.md
Ideas (owner, 01-02): an idea of the owner's is never dropped, or folded into another item, without the owner's yes, and it keeps its own name on this list.
No gain is too small (owner). Leads for the next retro: locked memory (measured 12-03, no clear gain), timer cost, background disk cost, BIOS in the processor's cache. -> docs/captures/2026-12-03_locked_ram_bed/README.md
Each session: [replies to look for](replies_to_check.md). Faults with nothing to do until they happen again: [watch list](watch_list.md).

## Running order (proposed 01-02)

One stage at a time, one job per session, each with a clear finish. A new idea gets a line on its item and waits for its stage.

1. **Steady:** dock sound with disk and network busy; XT-IDE error recovery.
2. **Publish:** published drivers side by side; licences; the dated release; offers to BlueSCSI.
3. **Drives:** DOS access to the SCSI drives; old drives to a modern PC; CD writing and the scanner; USB cards' last tests; #18; #51; 86Box SCSI follow-ups.
4. **BlueSCSI:** memory saving (makes room for stage 5); dock leftovers; tray and Control Panel; any wireless printer.
5. **Sound and video:** MP3 files; internet radio; the browser; WarpStream video.
6. **Graphics:** finish Mach8 drawing; the monitor trip; DirectSound; Mach32; 86Box video follow-ups.

The `### Later` items come after these, unless a stage needs one.

## Do first

- [ ] **A lighter V9x Remote Agent (owner, 01-02)** *local* - built and tried in 86Box 01-02: 112 KB instead of 625, one log open per line, a time limit for hung starts. On the 5160 since 01-02. Left: the pull request (owner approves the text). -> docs/captures/2027-01-02_lighter_v9x_agent/README.md
- [ ] **#50 Dock sound breaks up when disk and network are busy** - find out why the disk wins. Then: Wi-Fi with dock sound, `DOCKWAV.COM` from DOS, and the 22 KB/s cap. -> docs/bluescsi_what_runs_together.md, docs/dock_sound_plan.md
- [ ] **A skill for the next driver** *local* - the side by side check is done; write down what every new driver must have, so the next one starts with it. -> docs/published_drivers_side_by_side_2027_01_02.md, docs/retrospective_2026_12_31.md

## Keeping the 5160 steady

- [ ] **Faults to catch** *local* - Windows freezing while idle (12-29, 01-01; get its exact time); a blue screen in `APIX` (tools fixed 12-31, cause of the slow reply unknown); one SD card write that timed out; a right Wi-Fi key refused once. -> docs/captures/2027-01-01_idle_freeze/README.md, docs/captures/2026-12-31_apix_crash/README.md, docs/captures/2026-12-20_wifi_join/README.md

- [ ] **Other machines that run our Windows 95** *local* - three so far: this 5160, an IBM 5150 (#10), maniek86's homebrew M8SBC-486. maniek86 thanked and told of two faults in their disk BIOS, 01-02. Left: see if their 86Box board can be a test PC with 4 MB and no DMA. -> docs/resources_and_sources.md section 11

## Releases

- [ ] **Licences (owner decides)** *local* - Bluetooth library in the GPL-3 firmware; `LICENSE` says Windows 95 is not included while releases link images of it. -> docs/published_parts_audit_2026_12_28.md
- [ ] **New dated release (owner, 01-02)** *local* - newest is 2026-08-24. Renew from time to time, dated, with a page of what it includes; carries the `inbrdpc.sys` safe-list line. Standard 86Box now has the Inboard and IRQ 9. Goes with a fresh full image of the 5160 disk, kept private as it holds Windows 95 (owner, 01-02: image soon); the public part is a kit of our own files. Anything needing hardware a user lacks stays quiet. -> docs/ios_safelist_howto.md

## BlueSCSI

- [ ] **Memory saving (owner, 12-14)** *local* - goal ~160 KB back. Left: check print, serial and browser. -> docs/bluescsi_ram_plan.md
- [ ] **#50 Dock: what is left** - COM2 bursts over ~1 KB lost bytes (retest); PS/2 keyboard and mouse never appear; DOS programs with no dock should report an error; replies sent as blocks; Zip and LS-120 through the parallel adapters; gamepads and a USB sound card to try. -> docs/dock_ports_dos_and_com2_plan.md, docs/dock_chips_research_2026_12_18.md, docs/retrospective_2026_12_29.md
- [ ] **Printing to any wireless printer (owner, 12-27)** *local* - ask the printer for its resolution, paper, format and address; a simulated printer, then other makes; set-up guide; then offer the firmware part.
- [ ] **#50 Tray and Control Panel** - Bluetooth and sound choices, not-connected states; Wi-Fi join with a typed key; `BLUESCSI.CPL`; device modes with no restart; a plain DOS boot entry. -> docs/bluetooth_plan.md, docs/dock_serial_parallel_2026_12_11.md
- [ ] **#50 USB cards: last tests and DOS** - reading and writing cards in Windows is done and published. Left: pull a card during a write, write to a FAT card on the 5160, and a DOS driver. -> docs/usb_storage_plan.md
- [ ] **A pretend BlueSCSI and dock in 86Box (owner, 01-02)** *local* - comes before the card table below. One SCSI device that answers as our firmware does, short replies and the doorbell included, so it works behind every card 86Box has; sound and printing go to files, serial echoes back. It proves our drivers and the cards, not the firmware: that needs a second real card; the T130B is the only one here, so a volunteer's. The network half exists (`86box_next/src/network/net_daynaport.c`). Microchannel (Model 80, P75) parked by the owner.
- [ ] **3Plus driver without the BlueSCSI delay** *local* - the card's own BIOS needs none, ours does (Vortex286, 01-02); do as the BIOS does, DOS and Windows. -> docs/captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md
- [ ] **Our BlueSCSI features on the cards BlueSCSI lists: needed before we offer them (owner, 01-02)** *local* - the case we make: we modelled these cards, wrote drivers, and our firmware's features work on them as on the T130B. One table, card by feature: works, does not, not tried. Start by reading our firmware patches for anything that assumes the T130B (the doorbell selects the PC: the card must notice that, by interrupt or by a look on a timer; not checked on the WD33C93). Then in 86Box: TMC-850, ST01, Rancho; then with the drivers Windows has: Adaptec 1542, BusLogic 542B, the 1505/1522 family. Then real cards, from people who own one (ST02, DTC 3280; none here but the T130B). Driver work: "every SCSI card" below. First real-card fact (Vortex286, 01-02): our driver on the 3Plus needs `PhaseChangeDelay=27` or more on the BlueSCSI; the card's BIOS may not, so see whether our driver can do without. -> docs/research_isa_scsi_cards_2026_12_30.md, docs/captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md
- [ ] **#50 Offers to BlueSCSI** - the LUN patch alone first, then the dock patches, the lost-byte report (draft ready for the owner), then the note to Brutman. The feature patches wait for the card table above (owner, 01-02). Owner approves each text. -> features/upstream.md
- [ ] **#50 A light browser for Windows and DOS (owner, 12-06)** - left: MicroWeb+ and IE on screen (owner), JPEG to GIF, TLS 1.3, pages over SCSI, Windows front end, PC tests for the page converter; one release set. Video target: WarpStream (owner, 01-02), tried under "Video and USB webcam" first. -> docs/browser_design_2026_12_06.md

### Later

- [ ] **#50 Network speed** - more frames per READ, then compression, goal 166 KB/s upload; 1 bad frame in 4,907; receive filter leftovers. -> docs/daynaport_t130x_counters_2026_12_11.md, docs/captures/2026-12-06_rxchecks_card/README.md
- [ ] **#50 BlueSCSI features on every SCSI card (owner, 12-29, 01-02)** - goal: an owner of any card we have a driver for gets what the T130B has. The network already works on the Rancho, TMC-850M and ST01 in 86Box. Left, in order: the doorbell (no polling) in the TMC and WD33 drivers, or the cheapest substitute where the card cannot interrupt; the network turn during long reads; network on the WD33 cards; then sound, printing and USB cards, which need a real BlueSCSI. -> features/bluescsi.md, docs/captures/2026-12-29_daynanet_other_cards/README.md
- [ ] **#50 Remote control (owner, 12-11 to 12-13)** - one page on the BlueSCSI's own address, working while the 5160 is hung: status, log, restart, firmware, disk images; then a light agent over SCSI, phone as keyboard, mouse and gamepad, a light remote desktop. -> docs/bluescsi_remote_ideas_2026_12_13.md, docs/restart_hangs_2026_12_11.md
- [ ] **#50 Disks and files over the network (owner, 12-13)** - a disk image on a PC that the 5160 sees as a plain SCSI disk, no new driver; CD and floppy images fetched by the BlueSCSI and swapped in; its own disk reachable from the PC; NetDrive under DOS works, timing left. -> docs/bluescsi_remote_ideas_2026_12_13.md (1b, 5)
- [ ] **#50 Bluetooth** - stereo by ear with no Wi-Fi set; a headset from DOS alone, paired from `bluescsi.ini`; then gamepad, tethering, microphone. -> docs/bluetooth_plan.md, docs/dos_windows_driver_pairing.md
- [ ] **#50 Video and USB webcam (owner, 01-02)** - WarpStream is the target for video in the browser. No helper PC: only video already in a format the 5160 or Pico can handle; first time the decoding of one WarpStream clip (176x144) on the 5160 with a DOS FFmpeg, no build needed; then play it in TCPMP and Windows Media Player; if those are too slow, our own player (owner): plain Windows drawing so it works on any card, faster through DirectDraw, extras for the Mach8 and Mach32. Could the BlueSCSI do the sound (see the music item)? Webcam only if it has a low enough mode: the Sonix offers 320x240 at the BlueSCSI's USB speed, no smaller. -> docs/research_video_players_2027_01_02.md, docs/video_via_pico_research_2026_12_07.md, docs/video_on_the_5160.md
- [ ] **Music and game sound from the BlueSCSI (owner, 12-27)** *local* - order agreed 01-02: dock sound under load first, then MP3 files from the SD card through a Media Player device, internet radio, then sound for video. Does an MP3 decoder fit in its memory? MIDI files later; real CDs stay on the drive's cable to the Sound Blaster. Game sound with no sound card (owner, 12-28): can the Pico play AdLib music beside disk and network? -> docs/resources_and_sources.md

## SCSI cards and disks

- [ ] **#50 DOS access to the SCSI drives (owner, 12-13)** - BlueSCSI disk, Zip, MO and CD changer from DOS. First Trantor's `TSCSI.SYS` on our `T130ASPI.SYS`; our own only if that fails. -> docs/dos_windows_driver_pairing.md
- [ ] **Old drives to a modern PC: preservation and recovery (owner, 12-13; "killer use", 01-02)** *local* - read every sector of a disk through the 5160 into an image file: retries, a list of bad sectors, a checksum, never writes to the source. Zip, Jaz, MO and CD first; then LS-120, floppies, tape. Through ASPI, so it works with any SCSI card that has a driver. Where the image goes is the user's choice: a USB card on the BlueSCSI (large ones work, ~150 KB/s alone), the network (87-122 KB/s alone), the BlueSCSI's own SD card (owner, 01-02: quicker than USB?), or the hard disk first. Time all four, reading and writing together. An archiving mode (owner, 01-02): the source drive and the target get priority, everything else waits. First proof: one Zip and one MO image opened on the PC. Disks a PC cannot read (owner, 01-02): copy them raw anyway, say what they look like (Mac, Amiga, Unix, unknown), and put the image on a USB card, the SD card or a CD with a small text file: drive, sector size, what was recognised, bad sectors, checksum. Later: writing an image back. Search for earlier tools before any public claim. -> docs/bluescsi_remote_ideas_2026_12_13.md (1b)
- [ ] **Quiet mode, shared by archiving and CD writing (owner, 01-02)** *local* - one switch that hushes network, sound and other background work during a job and always puts them back, even if the job fails; whatever the job itself uses stays on. Both jobs then share one shape: read the source or gather the files into one image, then write that image to a CD, a card, the network or a disk. First measure how much quiet gains: one copy with and without. Goes with the archiving item above and the CD item below.
- [ ] **CD writing and the scanner (owner, 01-02)** *local* - both must work. First measure how long each holds the bus (`DNTEST t130w`) and release it as for the Zip; then our own small CD writer, simpler and lighter than Nero or GEAR, Windows and DOS: builds one image file on the hard disk first, then writes it at 1x (owner: many small files were the problem under GEAR), test write first. Nero is off the 5160 (01-02), copy kept on the PC. -> docs/captures/2026-12-21_t130x_waits/README.md
- [ ] **86Box: SCSI follow-ups** *local* - take upstream's T130B reset fix into `86box_next`; offer 86Box's storage page a link to ours. Low priority: the Trantor T128 (TC1995 said yes), and the T130B BIOS hanging on a plain 8088. -> docs/research_t128_2027_01_01.md, docs/captures/2026-12-29_inboard_bed_floppy/
- [ ] **#57 XT-IDE driver: error recovery** *bed* - the driver and its speed are done. Left: retry and reset, media-change counter, a stuck drive; then faster opening of files in big folders (often-used files first). -> docs/captures/2027-01-02_xtide_hispeed/README.md, docs/research_xtide_error_recovery_2027_01_02.md
- [ ] **#18 Floppy DMA above 1 MB** - fix shipped. Left: one bed session on @andrew-hoffman's report (Monster Floppy, disk change, trashed disk).
- [ ] **#51 Would another file system help?** - CHKDSK, then count the metadata share. Under about 10%, stop. Leads kept (owner, 12-20): FAT32, CH376.

### Later

- [ ] **More SCSI cards, if someone with one asks** *local* - Dawicontrol MACH 1 and 2 (parked by the owner), Adaptec 6260 (Simon). 86Box model, probe, DOS and Windows drivers together. -> docs/research_dawicontrol_2027_01_01.md, docs/aic6260_8bit_2026_12_27.md

## Sound

- [ ] **#58 DirectSound** - stability A/B (X26); later mixer stages. -> docs/sbds_mixer_plan.md

## Graphics

- [ ] **One trip at the monitor, before the Mach32 goes in** *card trip* (#58) - 640x400 columns and pixel clock (X45); Mach8 bus settings (B2-B5); page flips and scrolling on the VGA half (X50, X51; code first); read-back counts (X18, X31); Indy 500 full screen (X30); Alt-Tab out of a 320x200 game (X1). -> docs/mach8_card_coverage.md, docs/directdraw_modex_vga_half_2026_11_21.md, docs/indy500_fs_renderer_2026_11_18.md
- [ ] **#49 Finish Mach8 drawing** *bed* - device bitmaps, colour brushes, polygon fill, colour compare; DirectDraw surfaces at 16-bit colour (X2, X3); Explorer scrolling (a cheaper change check for short rows); shorter waits (X11); less work per Lock (X20). -> docs/mach8_driver_design.md, docs/captures/2026-12-24_explorer_profile/README.md, docs/mach8_frame_rate_plan.md
- [ ] **Mach32 (owner, 12-26)** *local* - bed tests with our tools, `M32DAY1`, then the card; one DirectXT code base for both cards; Monster Truck Madness may run on it (X13). -> docs/mach32_groundwork_2026_12_26.md, docs/mach32_card_layer_2026_12_29.md
- [ ] **86Box: video follow-ups** *bed* - offer the one-palette fix; the 8514/A crawl (A6); Mach32 tests 3-6 and 54. -> docs/mach8_dac_2026_12_29.md, docs/captures/2026-10-10_a6/

### Later

- [ ] **#58 3D engine and demos** - whole card for 3D (L6), D3D approximations (X10, X17), DirectXT under DOS and our own game (X38, X40), existing 3D software (X16), own textures (X46), fractal texture, one review leftover (X23). -> docs/l6_card_for_3d_2026_11_19.md, docs/showcase_3d_candidates_2026_11_14.md, docs/hx_title_list_2026_12_29.md
- [ ] **#47 #60 Games and video to try** - FastDoom with sound, AVI playback, and the test titles (X14; some need discs from the owner). -> docs/test_titles_2026_11_13.md, docs/video_playback_plan_2026_11_12.md
- [ ] **Painted desktop: leftovers** *local* - the program is done and published. Small faults: subtitle unreadable in the preview, a second copy can be opened, Clouds repeats at 16 colours. Idea: let our Mach8 driver paint the text with no big bitmap. -> docs/captures/2026-12-29_painted_desktop/other_cards.md

## Tools and beds

### Later

- [ ] **Emulator timing closer to the 5160** *local* - memory cache hits, Mach8 busy time. -> docs/next_session_2026_12_03.md
- [ ] **DOS agent** *local* - live tail, stray connection, Esc at the keyboard, no XMS left for DOS/32A programs (X28).
- [ ] **Tape drives (owner: low priority, 01-02)** *local* - our SCSI drivers have never run one. Only if the owner refits the HP DAT drive, for which reading old tapes would be a reason; then a model in the emulator first.
- [ ] **For fun: demo effects by exact timing (owner, 01-02)** *local* - graphics: split screens and colour bars part-way down the picture, as in Area 5150; sound: music from the PC speaker. DOS only (S5). -> docs/captures/2026-12-20_iochrdy/README.md

## Ideas to keep (owner's; no work planned yet)

- [ ] **A video call from the 5160 (11-05)** *local* - a small window each way, sending only the blocks that change. After WarpStream video and a webcam work. -> docs/video_on_the_5160.md
- [ ] **Our own Windows 95 driver in place of `INBRDPC.SYS` once Windows runs (08-03)** *local* - so Windows no longer leans on 1987 DOS code after start-up. `INBRDPC.SYS` stays for starting up.
- [ ] **Disk compression (09-10)** *local* - looked good on paper for this slow bus; parked because the usual kind needs a DOS driver in the disk path.

## Drop? (owner to decide)

- [ ] **16-colour modes at 800x600 and 1024x768** (D8c) - ATI's driver has them, ours does not.
