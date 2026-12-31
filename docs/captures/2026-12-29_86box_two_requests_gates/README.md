# Gates for the two 86Box branches, 2026-12-29

A = `86box_pr_t130b` (ncr53c400-t130b), B = `86box_pr_mach8` (mach8-graphics-ultra), base = 7ab894126 (`86box_basegate`, new worktree). `ninja` in A and B: no work to do. Every bed was a copy, started with `tools/bed_launch.ps1`. Nothing on the real 5160. No source changed.

## Branch A (T130B)

| Test | Bed copied from | Base | Branch | Evidence |
|---|---|---|---|---|
| A3 DOS, Trantor drivers: 1 MB write, 1 MB read, CD file | vm_extmsg_new (disk: vm_extmsg_w) | not run | PASS, all md5 same | A3_dos_trantor_A.png |
| A4 t130b, own BIOS, AT 386 | asus386 (nvr: vm_tmcg_at) | PASS | PASS | A4_t130b_*.png |
| A4 lcs6821n, AT 386 | same | PASS | PASS | A4_lcs6821n_*.png |
| A4 rt1000b, AT 386 | same | FAIL: hangs at "Starting MS-DOS", 2 of 2 | PASS, 2 of 2 | A4_rt1000b_*.png |
| A4 ls2000, AT 386, disk at ID 0 | same | "Missing operating system" | same | A4_ls2000_*_id0.png |
| A4 t130, AT 386 | same | no drive C: | no drive C: | A4_t130_*.png |
| A5 no SCSI card, DOS boot (vga, et4000ax) | asus386 | boots | boots | vga_*.png, et4000ax_*.png |

PASS in A4 = 1 MB copy on the card disk, floppy->card, card->floppy (64 KB) and a floppy-only control all compare equal on the host.

A4 notes:
- t130: 86Box has no BIOS for this card (ROM_T130 has no rom_init), so DOS without a driver cannot see its disk. The test did not apply: **not proven**.
- ls2000: its BIOS found nothing at ID 2 (both). With the disk at ID 0 it reads the first sector (both). The set-up was at fault. No file copy tested.
- rt1000b base: second hang seen in the coordinator's bed `vm_diag_ls_rt`.
- ibmxt86 8088, t130b: same on base and branch: hangs, T130B own BIOS (coordinator's beds `vm_diag_base`, `vm_diag_A`; my 1 MB copy stalled the same way on both).

A4 first attempts on the Inboard XT bed (`vm_extmsg_new` copy), kept as seen. Its floppy failed with "Not ready writing drive A":

| Run | 1 MB copy | floppy->card | card->floppy |
|---|---|---|---|
| lcs6821n A | same | **DIFF or absent** | DIFF or absent |
| lcs6821n base | same | same | drive A error |
| rt1000b A | same | same | drive A error |

The byte offsets of that DIFF were not recorded, and the 3x repeat was not run.

## Branch B (Mach8)

| Test | Bed copied from | Base | Branch | Evidence |
|---|---|---|---|---|
| B1 M8DTEST tileprobe (POLY_MODE) vs card (RA.TXT) | DOS probe bed, ami495 | differs from card | PASS, all 18 lines match | B1_M8PROBE_*.TXT |
| B1 M8SSV4 (c6ee) vs card | same | 119 bytes differ | **FAIL**: 117 bytes differ | B_M8SSV4_mach8_vga_isa_*.BIN |
| B1 VBLANK | - | not run | not run | M8A2 and M8REGS give the same output on both, so they do not show the change |
| B3 Mach32 probes | same, gfxcard changed | - | same as base except M8SSV4; M8CMPA missing on B | B_M8SSV4_mach32_isa_*.BIN |
| B3 8514/ULTRA add-on probes | same | M8SRC4E missing | same as base except M8SSV4, M8STAT (timing samples) | B_M8SSV4_8514ultra_*.BIN |
| B3 IBM 8514/A probes | same | stalls at "Starting MS-DOS", 0 outputs | stalls, 5 outputs: no result | B3_8514a_*_stall.png |

**Corrected 12-31: the fix is right. `M8SSV4` ran straight after `M8A2`, which left a line slope set; on its own all 36 cases match ([why](../2026-12-31_mach8_strokes/README.md)).** As seen then:

M8SSV4: with LINEDRAW_OPT 08h all 18 cases match the card on base and B. With 00h, base differs in 13 cases and B in all 17 non-empty cases. The draft's "All 36 cases now match the card" does **not** hold on this branch. The planned second run of M8SSV4 alone was cut off: not rerun.

Source question: **yes**, the third fix (`case 0xc6ee` in `mach_accel_out_fifo`, `vid_ati_mach8.c`) has no card-type test, so it reaches Mach32 and the 8514/ULTRA add-on. The other two fixes are limited to `ATI_GRAPHICS_ULTRA`. M8SSV4 output changes on Mach32 and the add-on too.

## Gates

| Gate | A | B |
|---|---|---|
| G1 no debug left on (diff grep) | PASS | PASS |
| G2 absent means unchanged | PASS, DOS boot only | not run |
| G4 working device | PASS (A3, A4; t130 not proven) | partly: see B1 |
| G7 builds | PASS on 7ab894126, no `warning:` lines; current master not tried | same |
| G9 exe newer than last commit | PASS | PASS |
| G11 DOS boot, vga and et4000ax, stock 386, base and branch | PASS | PASS |

G11 used configs written for this run, not untouched ones, and only DOS.

## Not run

- A1 (vendor T130.MPD) and A2 (T130X.MPD, new setting off and on) Windows 95 tests: time.
- A3 base arm; CD-ROM beyond the one file.
- B1 VBLANK, B2 Windows 95 800x600 screenshot, B3 graphics pictures (only DOS end screens compared): time.
- G11 Cirrus GD5428: time.
- A4 on the Inboard XT: t130b card-to-card and lcs6821n 3x repeats: dropped for time.
- G3 (Qt Settings by hand), G5, G6, G8: not done. G10 is the owner's.

## Run notes

- One bed was closed by the owner by hand about 22:33; no run of mine ended unexpectedly in that window.
- `keyboard_xt` raised "Unsupported Hardware"; fixed to `keyboard_pc_xt`, earlier results from that bed discarded.
- CGA `snow_enabled = 0` was asked for later runs on the 8088 bed; no such run followed.
