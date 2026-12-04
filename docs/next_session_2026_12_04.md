# Next session (written 2026-12-03)

**Standing:** prescribed tasks (commits/pushes, research, write-ups, bed chores) go to cheaper agents —
Haiku commits, Sonnet researches. See `CLAUDE.md` "Models and agents".

## Start here (owner, 12-03): two streams

1. **Priority: finish the BlueSCSI / T130B driver (#61, #50)** - branch `t130b-miniport`, card already on T130X.MPD.
   In order: Toolbox rerun + SD image mount through T130X; stage 2 (IRQ 3 handler, then disconnect/reselection,
   fork model of a disconnecting target first); firmware: hold DaynaPORT READ, pad packets to 128, several per
   READ; measure against the 3C509B (table in `docs/t130b_miniport_plan.md`); NDIS driver and a DOS packet
   route (own T130B ASPI manager); then pull the 3C509B (plan doc, "Network drivers").
2. **USB storage via SCSI** - owner is getting a powered hub (and printing an enclosure): Pico native port in USB host
   mode, a stick as another LUN of ID 5 (`cloud/bluescsi/DESIGN.md` s4). Test once the hub arrives; Sonnet agent
   checks prior art before anything public calls it a first. Firmware updates: SD file or BOOTSEL.
3. **In tandem: graphics on the bed** (`vm_5160_now`), worklist graphics section, while the card does the SCSI work.

Plan: `docs/worklist.md` (graphics section + #50 lines).

## Done 12-04 (00:00-00:20): stage 2 steps a and b (#61)

- Toolbox through T130X on the card: list, get, 1,300- and 33-byte put/read-back all exact (`54e30528`).
- a: card interrupt reaches IRQ 3, gated by 53C400 control bit 4 (`docs/captures/2026-12-03_irq3_card/`).
- b: fork model disconnects and reselects (`bb94084a6` on `auto-irq9`, T130B option `disconnect = 1`); RESELTST
  completes a disconnected READ on the bed with IRQ 3. BlueSCSI never disconnects (measured) - firmware step d.
  `docs/captures/2026-12-04_reselect/`.
- **Next: step c, coded from the design in `docs/t130b_miniport_plan.md` ("Stage 2 step c").** Bed `vm_5160_dbg` left
  running on the fork build with `disconnect = 1` (cfg backup `86box.cfg.pre_disc`); that exe carries temporary
  RESELDBG log lines - rebuild once the bed is closed (source already clean).
- DOS network route: Brutman's DP.COM (4 KB, ASPI only) read from source - LUN 0 only, first ASPI adapter, 1,524-byte
  reads, unpadded writes, BlueSCSI fw v2026.04.27+ (`docs/t130b_miniport_plan.md` "Network drivers";
  sources `docs/resources_and_sources.md`). Our LUN option goes back to him as a PR once it works on the card.
  Check our hosted-LUNs firmware's base version.
- Owner: the Targus dock works on Windows 7; owner to install its CD drivers there and report hardware IDs.
- Loose ends: committed `scsi_device.c` ends with one extra blank line (fix in the next fork commit touching it);
  `prbirq.exe`/`reseltst.exe` tracked lowercase, siblings uppercase.

## Done 12-03, later: T130B miniport (#61, branch `t130b-miniport`)

- **DaynaPORT junk explained and fixed.** The 53C400 passes a 128-byte block to the host only when full; a short
  read leaves its last block behind and the buffer port re-serves the previous block, which T130.MPD copies into
  the caller's buffer. Measured on the card: `docs/captures/2026-12-03_c400_card/`.
- **Fork model** (`scsi_ncr53c400.c`, `617f42704` on `auto-irq9`) now does the same; bed = card line for line.
- **`drivers/t130b_mpd/` T130X.MPD stage 1** (C, gcc -mrtd + DDK LINK; README there). Bed and card: short reads
  exact, writes exact, **DaynaPORT ARP answered in 28.8 ms**; empty poll ~12 ms (was ~139).
  `docs/captures/2026-12-03_t130x_card/`, plan `docs/t130b_miniport_plan.md`.
- **Card is on T130X.MPD now** (`SCSIAdapter\0001`); `C:\T130X_OFF.REG` + reboot restores T130.MPD.
- No Trantor source published anywhere (NT DDKs: binaries + T13B.DBG only, `references/scsi_53c400/ddk_trantor/`).

**Next for #61 (owner: "get rid of polling"):** stage 2 - IRQ 3 interrupt handler, IDENTIFY with disconnect,
Select Enable + reselection; the fork model needs a disconnecting target first. Then BlueSCSI firmware holds a
DaynaPORT READ until a packet arrives. Then a Win95 NDIS driver over it (#50). Also owed: rerun the BlueSCSI Toolbox on the card through T130X (its replies are short reads, the junk case) and mount an SD image from it. Open: bed MODE SELECT target
status FC. Bed `vm_5160_dbg` carries an extra test disk at ID 6 (`c400test.img`; config backup
`86box.cfg.pre_c400`). Every iteration commits to `t130b-miniport` via Haiku, README/plan linked to #61.

## Done 12-03 (unattended, card + desk)

- **X4 closed.** Card odd-x flat copies still sent: M8FINE had refined the desktop, and the destination's
  edges cut refined 32-px pieces, so `m8_fb16_edge_fine` refused the copy (the bed runs no M8FINE). Now
  the engine copies and only the two cut edge pieces go out: 6,912-7,680 pixels (was 19,392-26,880).
  Same for solid fills (`m8_fb16_solid`): 7,680 pixels for a 200x120 fill (was ~26,880). FB16CHK 0 both runs.
  `docs/captures/2026-12-02_x4_bed/README.md`.
- **GDI short strokes switched off** (`M8_GDI_STROKES 0`, m8hw.c). Card at 8 bpp against a pre-strokes
  control: `lines` pixels differ, lines/lines_hv/rubber_band/rectangle 0.95-0.97x. The bed drew the same
  pixels, so card and model disagree on EXT_SHORT_STROKE as the GDI path drives it; which pixels is
  unmeasured (now under A3). `docs/captures/2026-12-03_strokes_card8/`.
- **R1 closed:** the card refreshes at 72-73 Hz (EEPROM, 10-12), so M8VBT BLOCKEND 72.0 Hz is right; the
  "ends early" premise assumed 56 Hz. Open question moved to X53: the 11-19 vsync-on 28.4 fps fits ~57 Hz.
- **D3 closed, X5 closed** (X5: merging 32-px spans costs more bus than an emit's set-up).
- **A3:** M8A2 bed = card except SUBSYS_STAT bit 0 (latch timing); items (6)-(9) were already done.
- **Retro batch** `docs/retro_2026_12_03_batch.md` (Sonnet); carry-overs as X52, X53; stale docs corrected
  (frame-budget ones wait on X53).

## State

- **Card:** `M8EDGE.DRV` (X4 + solid edges + strokes off) at 800x600x16, booted and benched (`card_edge1`).
  16 bpp settings backup `C:\V9XREMOTE\BPP16.REG`; `C:\BPP.REG` switches to 8 bpp. `C:\M8X4.EXE` has the
  fill case. Two 16 bpp benches of the X4 code (`card_x4e1`, `card_edge1`): pixels same in 36 both.
- **Bed:** not started this session.

## Next, in order

1. X52 open parts (scanline fills over fine pieces, flat-source copies, send widening) - bed, then one card run.
2. X53: one vsync-on run with M8VBT in the same boot (card).
3. X2/X3 are design items (S9b): decide with the owner whether to start them.
4. Card trips needing the owner: X18/X31, X19, X30, X45 CLOCK_SEL /2, X50, X51, B2-B5.
