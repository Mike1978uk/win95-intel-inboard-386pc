# Plan status audit, 2026-12-01

Plans read: `docs/playable_3d_plan.md` (last edited 11-17, `48460e9`), `docs/worklist.md` (last edited
11-26, `bb25856`). Evidence: handoffs `next_session_2026_11_18` to `2026_12_01`, `git log` since 11-17.
Nothing was edited. Hashes are from `git log`; "H" = handoff file `next_session_2026_<date>.md`.

Name clash: the plan's P6 (distribution) and the 11-19 handoffs' "P6" (dither lever, L6) are different things.

## 1. Playable 3D plan: stale rows

| ID | Written | Evidence | Suggested status |
|---|---|---|---|
| P1.1 | doing, 3.37 fps, asm left | flip2d reached 4.33 fps same day (H 11-18); no asm mask commit since | done 4.33 fps (3768ba1); asm mask build not built, dropped or todo |
| P1.2 | doing, hash/extent left | hash and spans landed (312e5aa, 3768ba1); fused pass is P1.10 | done 11-17 (312e5aa); remainder is P1.10 |
| P1.4 | todo | H 11-19: Foxbear restart BSOD 0D at 0117:5B0A "X19 family"; H 11-25: BSOD 0D at 0337:235x on SBDS restart. No fix commit, no 5/5 run | todo, gate stands; add: 2 more BSODs seen on bed (11-18 Foxbear, 11-24 restart), cause not isolated |
| P1.6 | todo | 50bef7c bed flips both pages; 86Box #8994/#8995 raised 52c5b4d, merged (64f5f72) | done 11-18 (50bef7c), upstream merged (64f5f72) |
| P1.13 | "Spread: see P1-S" | S2d done, S1/S6a status in P1-S; twist 6.73 fps | done 11-17 (da650a3); spread tracked in P1-S |
| P2.1 | todo | P1.13 donuts reaches title (da650a3); SBDS now gives DirectSound (dxdiag passes, H 11-25) | doing: reaches title; sound path exists; no play run since |
| P2.2 | todo | H 11-21/22: Doom 95 plays full screen on card at 320x200, ~11 fps, `-nosound`; H 11-26 + `captures/2026-11-26_sbds_card`: with sound, 2 runs, 2 underruns, 320x200 good, 640x480 too slow | doing: 320x200 plays with sound on card (96e99b9, 55d37f3..); 640x480 ~1.5 fps, paging (H 11-28) |
| P2.6b | todo | H 11-19: Foxbear on bed and `vm_5160_fox`, crawls (paging, DDraw emulation loop); 17 MB test staged | doing: runs but crawls on 5 MB; 17 MB bed test staged, result not recorded |
| P2.9 | todo (cheap) | 95cc1e8: dashboard off, runs a row 124 -> 17; back buffer still Locked whole | done 11-18 (95cc1e8): runs 17 a row, still Locks 480 rows; card number not taken |
| P3.2 | todo | m8dos card layer `92c1ee2`, 16-bit build `456010b`, M8CUBE32 `77ce61f` | done 11-18 (92c1ee2, 456010b); card cube 56.9 fps (fda6127) |
| P3.3 | todo | M8SHOW 36.8 fps, 5,315 writes/frame levers off (X36 row, `captures/2026-11-20_m8show_card`); M8DX33 bench 50.57-54.35 fps | partly done: DOS fps numbers exist for M8CUBE32/M8SHOW; flat/Gouraud triangles/s not stated |
| P3.4 | todo | X36 step 2 done (D14a, H 11-23); step 3 (same scene in Direct3D) not run | todo: Windows side of the compare not built; DOS side = M8SHOW |
| P5.6 | todo - reading | e94fe3a "PowerVR SGL reading for the DOS 3D layer" | doing: SGL read 11-19; S3D, CIF, Speedy3D, MSI not read |
| P6.1 | todo - still `32bfaac` | 3c20277 refreshed `dist/mach8` to `e3544f3` build (11-22); H 11-24: M8CW (`253b949`) not shipped, owner go-ahead needed | todo - `dist/mach8` is `e3544f3`; card now runs M8CW build |
| P1-S S1 | rest todo | 253b949, a2f862c, ae028b9 land; no S1a/S1d work recorded | no change, but S1b/S1a lines predate 11-17 evening |
| P1-S S6 | S6b, S6c todo | S6 counters exist in registry (b17c4da, 73a0168); H 11-23 T3a: twist paging is start-up only (~4/s steady) | S6a done; add: page-ins counted per run in `HKLM\Software\M8DD` (b17c4da) |
| P1-S S8 | S8a todo | M8FEED adaptive budget raised 11-25 as "retro item 1"; not built | todo; link to H 11-27 item 3 |
| Order, line 1 | "P1.1-P1.3 first, P1.4 alongside" | work since 11-18 went to #10, DOS agent, L6/m8dos, X33, X37, D14a, SBDS, Doom | rewrite Order to the 12-01 handoff: Doom 640x480 paging first |
| Tracker footer | none | plan unedited since 11-17; 214 commits since | add a "last updated" line to the Tracker |

## 2. Worklist: stale items

Section P (lines 345-357): all seven boxes `[ ]`, text is the 11-17 state.

| ID | Written | Evidence | Suggested status |
|---|---|---|---|
| X "Now (2026-11-17)" list | six items, 11-18 order | tasks 1-3, 6 done (X18/X17/X20 measured, X22 merged); task 4 (X19) and 5 (X21) open | replace with the 12-01 next list or mark the block "11-17, superseded" |
| X1 sub-item "Delta flip" | `[ ]` | e3544f3 "VGA half palette, delta flip" 11-21; card mx_flip 13.4 -> 45 fps (H 11-22) | done 11-21 (e3544f3) |
| X1 sub-item "Doom 95 on the card -timedemo" | `[ ]` | Doom 95 played on card (H 11-22, ~11 fps `-nosound`); timedemo route dropped, agent-driven timedemo faults Doom (H 11-28) | done by hand 11-21; timedemo dropped, owner counters instead (b17c4da) |
| X1 sub-item "Alt-Tab / DOS box from VGA mode" | `[ ]` | not in any handoff | open, untouched |
| X14 | steps 2-7 left; "card runs wait for X19" | Doom 95 (step 3) run on bed and card 11-18..11-26; Foxbear bed 11-18; donuts reaches title | step 3 doing (see P2.2); step 2, 4-7 untouched |
| X19 | open, "3/3 clean when pre-set" | two more BSODs recorded (see P1.4); card now at 800x600x16 and VGA-half mode switches run on the card many times (X1) without that BSOD | open; add the two new BSODs; note VGA-half switch path has not reproduced it |
| X20 | "not yet measured: paging during a Direct3D demo" | measured 11-18: twist 23-24 in/10-11 out a second vs 1.6/1.1 idle (H 11-19); 11-23 T3a: start-up only, ~4/s steady; Doom 640x480 4.5-17.6 page-ins per Lock (H 11-28) | doing: twist measured twice, Doom 640x480 is the open case; S7b not built |
| X22 | `[x]`, text "owner decides" | #8995 merged (64f5f72) | done, upstream merged (64f5f72) |
| X26 | "benches and Doom 95 sound still to run" | card bench 11-26 (8211307): 21 hashes equal, mixer costs no frame time; Doom 95 sound on card, 2 underruns | sound benches done 11-26 (8211307); D14a done (H 11-23); stability A/B still open |
| X27 | open, bed draws no polygon fill | no commit since 2a702cf (11-19) | open, untouched since 11-19; bed/card parity rule says it is work |
| X28 | open | V9x DOS agent released upstream in 0.20.0 (874a0f7), 0.20.1 passed on the card (74c11c3, H 12-01) | mostly done: DOS agent shipped; C4/C5 status in `dos_agent_capability_plan_2026_11_18.md` to check |
| X29 | first step "HX's DPMI host on the 5160" | 8e8acf3 "HX runs a Win32 program on the 5160"; C3 compare 8f9f3b4 | doing: HX runs on card; Windows-vs-DOS compare started (8f9f3b4); title list not made |
| X32 | open | 6e5637c publishes "Esc while connected" (11-19); 0.20.1 card test passed | check: exit key probably done, missing-file refusal not recorded |
| X34 | open | d2e0a4d, be62dab (fine R2 dither for still screen, X35); A (pattern-register fills) and C not recorded | A and C open; the still-screen dither shipped under X35 |
| X35 | open, "Done 11-20" in text | text already carries 11-20 result | fine; (c) palette retune, (d) gradients untouched |
| X36 | steps 1-2 done in text | step 2 (D14a profile) done H 11-23; step 3 (Direct3D scene) not built | doing: steps 1-2 done, 3-4 open |
| X37 | "first card run owed" | b58bedd, ec3048f, H 11-21: card runs `M8BG.DRV`, FB16CHK 0 differ | done 11-21 (b58bedd); desktop feel judged by owner |
| X39 | open | H 11-21 lists it as "if it hangs again"; no recurrence recorded | open, parked on recurrence; #55 same family (11-19 H) |
| X41 | open | H 11-28 and 12-01 list it under "also" | open; first step (Doom page-ins with/without wallpaper) not run |
| S6 (SBDS) | stages (1) census, (3) done on bed | (1) done 11-25, (3) 4766456..248c971, (4) 55d37f3, 825e198, (5) built c7c5c6d/a6ebfee, VGA-mode busy reverted fac0d15, engine path untested, (6) card bench 8211307 | stages 1, 3, 4 done; 5 built, engine-path untested; 6 done once on card 11-26; stage 2 (store cost) not done |
| S1-S2, S5 (sound) | `[ ]` | S1 measured 11-23 T4 (waveOut ~6 %, DirectSound ~22 %); S2 done by SBDS design (no IRQs per buffer, 20 ms tick); S3 ADPCM does not fit (stated in S6) | S1 done 11-23, S2 done 11-25 (248c971), S3 dropped |
| H "queue writes per call" | "copy, spans, lines next" | spans done 3768ba1 (11-17) | spans done; copy, lines open |
| H "WINDISK ideas", "CH376" etc. | open | no handoff touched them | untouched (see section 3) |
| H "BlueSCSI hot-swap" | open | 42a44e4 TLS offload idea; reply to Andrew posted (H 12-01) | idea doc written 11-30; hot-swap item untouched |

## 3. Open in both docs, no handoff touch since 11-17 (candidates for "outstanding from earlier planning")

Plan item first, worklist link in brackets.

- P1.10 (X17.2): fused asm row pass, hash + extents + spans, no stores in the loop.
- P1.11 (X7): whole faces as engine polygons, cmd 5.
- P1.12: split the ~0.05 s untimed part of Flip.
- P1.3: feeder overlaps the send with the program's next frame (X11 feeder; M8FEED adaptive budget is the nearest, raised 11-25).
- P1.5 (X21): per-program display mode launcher; only the 320x200 -> VGA half rule exists (X1).
- P1-S S3: never rewrite what is right, in D3D clears and 16 bpp held clears.
- P1-S S5: read each row once (8 bpp flush, 16 bpp scan, Lock hashes).
- P1-S S7: audit locked allocations; S7b free the 635 KB 8 bpp shadow after DirectDraw (X20).
- P1-S S9 (X17.4): static art kept on the card; design only.
- P2.3 Red Alert, P2.4 Warcraft II, P2.5 Hover!, P2.6 Fury3, P2.7 own D3D flat demo (X14 steps 4-7, X40).
- P3.1: factor the platform-free core out of `m8d3d.c`.
- P3.5, P3.6 (X17.4): M8 3D API front end; shape/glyph cache for HUDs.
- P4.1, P4.2, P4.3 (X40): playable DOS flight demo, Wolf3D raycaster, restunts hook; P4.5 static art from the start; P4.4 combined showcase.
- P5.1 VBE/AF, P5.2 Glide 2, P5.3 BRender (X24, parked 11-20), P5.4 8514/A AI, P5.5 CGL (X16): reads not done past the 11-17 ranking.
- P6.2 Have Disk INF, P6.3 `M8D3D.INI` documentation, P6.4 DOS kit, P6.5 showcase write-up (X25).
- X2, X3, X4, X5: 16 bpp card surfaces, GDI caches, exact-colour copies, fewer row set-ups.
- X8: DOS timing, VGA-memory writes vs PIX_TRANS (partly answered by 11-06 probes, `captures/2026-11-06_probes`).
- X10: Direct3D D1-D12 playable approximations (`mach8_frame_rate_plan.md`).
- X12: VGA-half memory path for whole-frame pushes (video, FastDoom #47); X1 delta flip is related.
- X13: MTM on our HAL (parked 11-13, re-parked 11-17).
- X15: own DOS 3D renderer; X30 step 3 drawing `CUSTOM.GRA`; card run of `M8DTST16` still owed (H 11-19).
- X23: Fable leftovers (a)-(c), Opus work (H 11-19 says no Fable time).
- X31: flip2d GetDC text not sent in the bed (11-18).
- X38: desktop store port to DirectXT.
- H: Mach8 levers to other drivers; upstream timing fixes; CH376 FAT; XT-IDE review leftovers; WINDISK ideas (#52).

## 4. Counts

- Plan rows stale: 17 (section 1, excluding the two "no change" lines).
- Worklist items stale: 24 (section 2, incl. section P and the "Now" block).
- Items open in both and untouched: 40-odd lines in section 3.

## 5. Five most consequential

1. P1.4 / X19: still the gate for any showcase; two new BSODs (11-18, 11-24) were not added.
2. P2.2: Doom 95 plays at 320x200 with sound on the card; plan says todo, so the Order list points at the wrong next step.
3. P6.1 / X25: `dist/mach8` is `e3544f3`, plan says `32bfaac`; card runs a newer build.
4. S6 and X26: SBDS stages 1-6 and the card bench are recorded in handoffs, not in the worklist or plan.
5. P1.6 / X22: merged upstream (64f5f72), plan still says todo.

## 6. Not checked

- `docs/captures` READMEs were read only where named; commit-hash claims for X28 C4/C5 and X32 were not opened.
