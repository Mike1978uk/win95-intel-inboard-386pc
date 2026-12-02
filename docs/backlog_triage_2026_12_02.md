# Backlog triage, 2026-12-02

Proposal only. `docs/worklist_backlog.md` is unchanged. Titles match the backlog lines.

Summary: 92 items. CLOSE-DONE 2, CLOSE-SUPERSEDED 0, DROP 0, MERGE 40, KEEP 50. OWNER flag on 8 rows (listed last, also counted in their category).

Checked against `docs/worklist.md`, `docs/worklist_done.md`, `docs/next_session_2026_12_03.md` and `git log -400`. No item had evidence of being superseded or dead enough to drop. The owner parked X13 and X24 on purpose, so they stay and are flagged.

The backlog section "Full text of items on the work list (12-02)" is a copy of live items and accounts for most merges.

## CLOSE-DONE (2)

| Item | Evidence |
|---|---|
| X45 Doubled-row copy (Doom 640x400) | Merged `eb77548`; `docs/worklist.md` "Closed 12-02" and `docs/next_session_2026_12_03.md`. The backlog text ("untested, merge") is out of date. |
| X48 One-shadow per program (owner, 12-01) | Done 12-02, `3a9992d5`; live "Closed 12-02" has the card result, rowcheck 0 differed. |

## CLOSE-SUPERSEDED (0)

None.

## DROP (0)

None.

## MERGE (40)

| Item | Merge into |
|---|---|
| X29 DirectXT, DirectX under DOS via HX | live "#58 DirectXT under DOS" |
| X40 Own playable flat-shaded 3D game | live "#58 DirectXT under DOS" |
| X15 Own DOS 3D renderer | X40, so the same live line |
| P4 First playable DOS demos | X40 / X15 (flat-shaded flight, raycaster) |
| X38 Port the desktop store to DirectXT under DOS | live "#58 DirectXT under DOS" |
| X32 DOS agent | live "X28 DOS agent" (Esc at the keyboard is on both; Esc build `6e5637c1`) |
| X28 DOS network agent (full-text copy) | live "X28 DOS agent" |
| L4 Card sitting (M) | live "D3 3D probes": the EXT_SHORT_STROKE re-probe is named there |
| A8 Siblings of #8289 | live "#49 Mach8 upstream" |
| A10 Host-side harness for the 8514 family | live "#49 Mach8 upstream" |
| L6 Whole card for 3D | live "#58 DirectDraw/3D engine" |
| X10 Direct3D playable approximations | live "#58 DirectDraw/3D engine" |
| X17 8 bpp Lock programs: describe at Unlock | live "#58 DirectDraw/3D engine" |
| S6 SBDS mixes - the aim for DirectSound | live "#58 DirectSound" |
| X26 Own DirectX stability and DirectSound (#58) | live "#58 DirectSound" |
| X12 VGA-half memory path for whole-frame pushes | live "#47 FastDoom" |
| D2 Glyph cache in the driver (#49) | live "#49 Driver order"; glyph cache shipped `29419f9a`, slot counting `a517d007` |
| Driver order (owner, 10-20) | live "#49 Driver order" |
| X4 (E) XT-CF wedged-drive recovery | live "#52 xtide_mpd" (names X4(E)) |
| WINDISK ideas for xtide_mpd | live "#52 xtide_mpd" |
| XT-IDE review leftovers (Fable 11-13) | live "#52 xtide_mpd" (review finding 1) |
| BlueSCSI hot-swap | live "#50 BlueSCSI" |
| CH376 file-level FAT access (#51) | live "#51 Filesystem" |
| Apply the Mach8 levers to the other drivers | live "#57 Mach8 levers to other drivers" |
| Locked RAM (handoff, no ID) | live "Locked RAM" |
| Bed alignment round 2 (handoff, no ID) | live "Bed parity round 2" |
| X14 Test titles | live "X14 Test titles" |
| X36 DirectXT showcase | live "X36 DirectXT showcase" |
| X18 flip2d Lock read-back | live "X18 + X31" |
| X31 flip2d GetDC text never sent | live "X18 + X31" |
| X19 DirectDraw blue screen | live "X19 DirectDraw blue screen" |
| X30 FS3 on the 8514 side via CUSTOM.GRA | live "X30 FS3 via CUSTOM.GRA" |
| X39 Windows hung before the taskbar, 2 of 3 boots | backlog "X39 Hung before the taskbar" (same item, older text) |
| B2 One probe per 28800 field | live "B2-B5 28800 and Mach8 bus knobs" |
| B3 Mach8 knobs under load | live "B2-B5" |
| B4 Inboard write-through cache over A0000 | live "B2-B5" |
| B5 Combine the winners | live "B2-B5" |
| X25 Publish the Mach8 driver package | live "#58 Distribution" |
| T2 (B) DOS box and serial at the chosen MinTimeSlice | live "Timer" |
| T3 (B) Cost per tick | live "Timer" |

## KEEP (50)

| Item | Reason |
|---|---|
| X39 Hung before the taskbar | Capture on the next hang; not on the live list (`eed009cc`). |
| XOR-fill tuning of the 16 bpp box split | Handoff item, not on the live list. |
| X1 sub: Alt-Tab / DOS box from VGA mode on the card | Not covered; X1 closed 12-02 left two sub-items. |
| A1 Chapter 9 coverage (desk), after the PR | Owner sequenced it after the PR; not on the live list by name. |
| A4 Appendices (desk), after the PR | Same. |
| A7 follow-up (inside done A7) | INMOS IMSG176 DAC model; the done file says it stays open, no commit found. |
| B1 28800 knobs from static sources | Desk work; live list has B2-B5 only. |
| C1 Settle the facts (both halves) | DAC sharing and CPU access to VGA memory still open. |
| C4 Pick the winner for driver and demo | No later work found. |
| L3 Desk | EEPROM byte map, ROM mode tables, ROM API arguments still unread. |
| D1 TXTBENCH extensions | Live #49 line says "D1 ... in backlog". |
| D4 More than 256 colours | Owner request 10-11; no commit. |
| D5 DirectDraw, Mach8 first | Part (a) shipped; (b) VGA-half back end open. |
| D6 VGA-half framebuffer driver on VFLATD | Only the 320x200 GDI case landed (`86108ec2`); the 640x480/800x600 fallback is open. |
| D9 New league | Open list in the item; string cache done. |
| D8c Parity with ATIM8 modes | 256 colours built `9bd77c28`; 16 colours at 800x600 and 1024x768 open. |
| S4 Mix on the 486 into one stream | No later work found. |
| S5 Demoscene end | Study item. |
| P1-S Spread every learning across the whole driver | Standing practice; rows in `docs/playable_3d_plan.md`. |
| P1 Finish the DirectDraw lessons | Gated by X19. |
| P2 Three Windows titles playable, one Direct3D | `docs/playable_3d_plan.md` rows still todo. |
| P3 Engine core factored out, DOS back end, Windows-vs-DOS number | Not done. |
| P5 Period API reads, then cleanest port | Plan rows P5.3 and P5.5 are todo. |
| P6 Distribution | Dist refresh, Have Disk INF, DOS kit; X25 is the live part. |
| X2 Card surfaces at 16 bpp | May be partly shipped (`b58beddb`, `d2e0a4d3`); owner to confirm before closing. |
| X3 GDI caches in spare card rows at 16 bpp | Same doubt as X2. |
| X4 Exact-colour copies at any offset | Same doubt as X2. |
| X5 Fewer row set-ups per send | Same doubt as X2. |
| X7 3D stage 2: engine-drawn 3D at 8 bpp | Lines and raycaster columns not started. |
| X9 Frame rates, RAM, paging | Order of work in the frame-rate plan; card hang overlaps X19. |
| X11 Burst-shaped sends (11-12) | Two left-over points named in the item. |
| X13 Monster Truck Madness on our D3D HAL | Parked by owner; `docs/playable_3d_plan.md` P2.8 calls it a long shot. |
| X16 Showcase on existing 3D software | Not on the live list. |
| X21 Per-program display mode | The 8 bpp switch shipped (`32bfaac5`); launcher table did not. |
| X23 Fable leftovers | F2 4, F3 4-5, F4 open. |
| X24 BRender .BDD as X16 lead | Parked by owner. |
| X34 P6 in the Windows driver | No commit found. |
| X35 16 bpp polish | (a) dropped under X41; (b)-(d) remain. |
| X43 Computed surfaces for own scenes | Not started. |
| X46 Own texture for each game texture | Owner 12-01; X42 closed with "rest under X46". |
| Mach8: queue writes per call | Fill, replay, joins, spans done; copy and lines open. |
| Upstream timing and correctness fixes to 86Box | Waits on driver work. |
| B6 Custom card ROM (idea) | Needs an EPROM programmer. |
| IE4 install broke the disk driver on the webcam image | No repro found in `docs/`. |
| Creative WebCam II on LPT | Preview and LPT limit noted (`08a08792`); transfer mode unmeasured. |
| Iomega Jaz 2 GB on the T130B | `docs/5160_tuned_config.md` has no Jaz entry. |
| dxdiag Music tab fault, card only | Noted in `3e2efea5`; no repro in bed. |
| #57 Background I/O cost (from #59) | IDLECOST tool exists (`e67c3210`); the three runs per variant are not recorded. |
| #57 BIOS at F0000 in the L1 (from #59) | Not recorded as run. |
| X20 Paging in the 8 bpp Lock path | X48 half done; "hash only locked rows" and VCACHE remain. |

## OWNER (flagged, also counted above)

| Item | Why the owner decides |
|---|---|
| B6 Custom card ROM (idea) | Hardware purchase: EPROM programmer. |
| Upstream timing and correctness fixes to 86Box | Upstream contact and PRs are the owner's to write and post. |
| X13 Monster Truck Madness on our D3D HAL | Owner parked it; drop or keep is his call. |
| X24 BRender .BDD as X16 lead | Owner parked it. |
| X23 Fable leftovers | F4 needs owner OK; Fable only when he has time. |
| XT-IDE review leftovers (Fable 11-13) | Finding 1: run DEBUG `i 30c` or drop `-SkipDrvHd`; owner decides. |
| A1 / A4 desk items | Owner sequenced them after the PR. |
| X2 / X3 / X4 / X5 | Owner confirms whether the 16 bpp work already covers them. |
