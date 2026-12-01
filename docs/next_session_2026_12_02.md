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
