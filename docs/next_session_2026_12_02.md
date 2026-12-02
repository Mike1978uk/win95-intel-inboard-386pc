# Next session (written 2026-12-01, owner out; session limit near)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits, Sonnet researches. See `CLAUDE.md` "Models and agents".

Plan for the round: `docs/plan_2026_12_01.md`. Bed results: `captures/2026-12-01_bed_iobus/README.md`.

## Done 12-01

- Paging stand-in `M8DDB pg640`; bed realigned to the card's `SYSTEM.INI` (it still loaded SWAPCOMP/VFLATD,
  512/1024 cache). Card already had 128/256, SWAPCOMP out.
- Plan statuses corrected (`d22169b`); repo hygiene pass (`a278b37`, `caa5129`, `94226d1`, `966a18f`).
- 16 bpp box split: first design lost on the card (0.915, kept as a negative result `53cef1e`); redesign behind
  the fingerprints kept: card 1.018x, pixels equal, dstinvert 1.41x (`c174f85`). **Card runs `M8FP.DRV`.**
- Bed I/O priced as the 5160 (`86box_auto` `0e06740ab`, local): did not by itself make the bed track the card
  (6/36 tests within 1.5x). Remaining errors: CPU memory reads (no cache model) and instant Mach8 engine.
- Port census + SCSI command log (`IO_CENSUS=1`, 86box_auto, uncommitted `scsi_device.c` part), M8BENCH
  `census` labels, `tools/m8mem/M8MEM.EXE` (VMM counters).

## Findings for the 5160

1. **1.8 MB of 5 MB is locked** (M8MEM, card and bed agree). Largest RAM lever. Holders not identified.
2. **~5 MB paged in per 100 s M8BENCH on the card**; paging dominates bus time in heavy work.
3. **SCSI polling was a bed artefact:** the bed's five 86Box CD-ROMs had AutoInsertNotification=01; the card's
   real CDs (Yamaha, Nakamichi LUN 0-4) have 00 and IRQ 3 allocated. Windows polls an AIN-on CD with TUR +
   REQUEST SENSE about once a second; T130.MPD then polls the 5380 at 500 Hz (`RequestTimerCall` 0x7D0 us,
   HwTimer 0x10857) per command. Bed set to AIN=00 on 12-01 (`AIN_OFF_86B.REG`); its 60 s recount is in the
   bed README if it landed. Research: `docs/win95_media_polling_research_2026_12_01.md` (CDVSD via AIN).
4. Boot-time polling of 3DAh (3.5 M) and DMA port 0 (2.3 M): boot only.

## Owner's direction (12-01 close): real driver traction next session

Aim: visible progress on the driver, then move on to other issues and the BlueSCSI work (#50). Gains count even
when slow. A bed that tracks the card is the means: build and bench on the bed, card only to confirm.

Session shape (pick per the cost of each, say which need the card):
1. **Titles as tests:** DirectDraw, Direct3D and DirectX titles not yet run (`docs/test_titles_2026_11_13.md`,
   `docs/period_benchmarks_and_titles_2026_12_01.md`, P2 table in `playable_3d_plan.md`); each names what the
   driver lacks, fixed for the class.
2. **Our own demo:** M8SHOW / X36 scene through Direct3D on Windows (X36 step 3) and the DirectXT side (X29,
   X40): shows off the card and doubles as a repeatable bench.
3. **A system-wide bench:** WinBench 96 (`Downloads\Winstone_96.rar`, Graphics WinMark) or similar, to find
   areas beyond graphics to zone in on. Run unattended on the bed first.
4. **Bed alignment round 2** alongside (below, item 4), so more of this moves off the card.
5. RAM items (locked RAM, tiled wallpaper) stay on the list: paging is the largest cost measured.

## Next, in order (from 12-01's findings)

1. **Locked RAM:** list VxDs and resident drivers on the card (SYSTEM.INI, VMM32, BOOTLOG.TXT), price each,
   M8MEM before/after removing candidates on the bed (bed memory matches the card).
2. **X41 tiled wallpaper** (owner 12-01: worth it): DXTWALL.BMP is ~0.9 MB in GDI; a tile is tens of KB.
3. One-shadow mode (~300 KB locked during 8 bpp DirectDraw).
4. Bed alignment round 2: cache-hit memory cost in `inboard386.c`, then Mach8 engine busy time; check with
   M8BENCH vs `card_fp2`/`card_cwd1`.
5. XOR-fill tuning of the 16 bpp box split (the first design's 1.59x).
6. Bed SCSI chain differs from the card (bed: 5 CD + Zip; card: MO, CD-RW, changer, scanner): align.

## State

- Bed `vm_5160_dbg`: card SYSTEM.INI, M8FP.DRV selected, AIN=00 on the 86Box CDs, agent RunServices normal.
  Launch with `$env:IO_CENSUS='1'` for the census. Shut down cleanly at session end.
- 86box_auto: `0e06740ab` (I/O price + port census) committed locally; `src/scsi/scsi_device.c` SCSI log and the
  older `vid_ati_mach8.c` diagnostic uncommitted.
- Card: M8FP.DRV, idle at the desktop.

## 12-01 evening state (usage limit hit mid-task)

Pushed: `baf981a` standing agent rule; `4e3b64f` mode-set code to M8DD_TEXT (trace build fixed; NO RAM saved:
M8DD_TEXT is a fixed segment, correction in `captures/2026-12-01_text_seg/README.md`, uncommitted); `2465fa5`
pageable shadow lost; `6cf2376` SB Pro block fix (on card and bed, confirmed by ear); `755254a` bed stub ports;
`be84c65` demo_run; `a31c771` X41 design + tile tool.

Uncommitted, in the tree:
- **X41 painted background** (`fb16.c` m8_bg_*, `bglogo.h`, `tools/wallpaper/pentagrid.py`,
  `docs/captures/2026-12-01_x41/`): first bed try painted nothing (RGB 8,4,8 is stored as black) and cost 0.76x
  (scan on every flush). Fixed: magic RGB(33,65,33) = 2204h, one-pixel check first. Built
  (`scratchpad\bg2_rel`); the bed deploy failed at a `put` (exit 11) - not looked at. Bed has `[display]
  bgpaint=1`, desktop colour 33 65 33 set, `DXTWALL.BMP` renamed `.OFF`, SYSTEM.INI backup `SYSTEM.BGB`.
  Next: deploy M8BG2 on the bed, look, bench vs `lk_head1`, M8MEM, FB16CHK; then the card.
- **One-shadow** (`dd16.c`, `m8dd32.c`, opt-in `[ddraw] oneshadow=1`): bed A/B showed no gain, but engagement is
  NOT proven - add a trace of the shadow size first. Do not commit until then.
- The enable.c / text_seg README corrections above.

Findings: wallpaper costs ~2.3 MB on the card (card runs with none now); the bitmap differences after an 8 bpp
DirectDraw session are bed-only (card clean with a real round trip); card pg640 no heap, no wallpaper 0.97 fps.
Bed `vm_5160_dbg` running; ATI bed closed. Card on M8SEG, sound patch in, no wallpaper.

## 12-01 late - state at session end (supersedes the evening notes above where they differ)

**Standing:** prescribed tasks go to cheaper agents (Haiku commits, Sonnet write-ups); Opus diagnoses. Beds are
shut down at session end unless the owner asks otherwise.

### Done and pushed
- **X41 painted background** (`1bf7109`): the driver paints a pentagrid with the DirectXT lettering instead of a
  ~2.3 MB wallpaper bitmap. On: `[display] bgpaint=1` in `SYSTEM.INI`, desktop colour RGB 255 0 255. Card 1.039x
  vs M8SEG, pixels same 36/36; owner: looks as the preview, start-up sound clean.
- **dist/mach8** refreshed to the card build with install steps, `M8FINE.EXE`, `BGPAINT.REG` (`f53c39e`).
- Retrospective and technique 155 (`fa87938`, `44f27f5`); plan X45-X48, X42 Doom census, X44 audit, S7 sound fix
  recorded (`e386fd9` .. `2d75c8c`).
- **Card:** `m8x41.drv`, `bgpaint=1`, desktop magenta, original `SYSTEM.INI` kept as `C:\WINDOWS\SYSTEM.X41`.

### Lesson (technique 155)
The first bed picture of the background was right: the card's 256-colour dither was misread as a fault and the
magic colour changed twice. Read RAM before diagnosing a 16 bpp picture. Magenta, because the DIB Engine dithers
any colour it cannot hold exactly in 5-6-5.

### Measured on the bed tonight
- **One-shadow** frees locked RAM during 8 bpp DirectDraw: shadow 1,172,622 -> 745,781 bytes (hog 0),
  1,198,037 -> 862,255 (hog 512). pg640 fps 0.38 -> 0.32 and 0.11 -> 0.10, page-ins 167 -> 164 and 417 -> 410:
  no measurable change in 2-6 frames a run. Risk: both flip pages share RAM (a program that redraws only what
  changed shows wrong frames) and the second page's rows are lost to off-screen surfaces. Plan X48: per program,
  default off, on for Doom after an owner run on the card.
- **Doom census (X42):** in Doom 95's 320-wide 3D view the mean one-colour run is 2.6 pixels; runs are no lever
  there. Doom's 640x400 frame is exactly doubled both ways: that is X45.
- **X47:** after each DirectDraw run the bed takes a minute or more to bring back the icons and taskbar over the
  painted desktop: returning from DirectDraw empties the background store, so the whole pattern is computed and
  sent as pixels (~480 KB over the bus). Owner watched it after twist.

### Saved, untested: branch `wip-oneshadow-x45` (`11b04bb`, pushed)
One-shadow (`dd16.c`, `m8dd32.c`, `m8d3d.c`), census line (`M8CENSUS.C`), X45 doubled-row copy (`m8dd32.c`
`m8dd_dfr_flush`: a row equal to the row above is copied on the card after the fills; stat [116]), and
`M8DDB pg640d` (doubled frames). Master holds tested code only.

### Next session, in order
1. **X47 previews first** (owner: "keep the look and it costs less than now then it's all good"): two renders
   from `tools/wallpaper/pentagrid.py` - palette-exact shades with the gradient in steps; one shade a tile with
   the gradient in the edges. Owner picks. Then `m8_bg_paint_px` sends palette-exact runs as engine fills while
   painting; time the redraw after twist exits against 12-01.
2. Merge `wip-oneshadow-x45`; **X45** bed A/B with `M8DDB pg640d 0` (census "rows copied from the row above"
   > 0, fps up); then the card; then Doom 95 at 640x400 by the owner.
3. **X48** one-shadow per program.

### Beds
`vm_5160_dbg` shut down cleanly at session end (it ran `M8BG7`: X41 + one-shadow code, desktop magenta,
`bgpaint=1`). Its `C:\M8DDB.TXT`, `M8CENSUS.TXT`, `M8MEM.TXT` hold the `o2_*` runs; twist's census is
`%TEMP%\demo_run\bg_twist.census.txt` on the host.
