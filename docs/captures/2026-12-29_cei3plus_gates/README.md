# CE-Infosys 3Plus in 86Box: pre-submission gates, 2026-12-29

Evidence only: no source changed, nothing diagnosed. Emulator only, on `vm_cg_*` copies. No floppy data check was made.
The user name in file paths is replaced with `user`.

## Exes

| Use | Path | Built | Commit |
|---|---|---|---|
| Branch `cei-3plus` | `86box_cei/build_clean/src/86Box.exe` | 2026-12-29 23:37:30, 96,134,930 bytes | `dfcc766d2` (commit 23:36:53) |
| Base | `86box_ceibase/build_clean/src/86Box.exe` | 2026-12-29 23:40, 96,103,090 bytes | `cb958f6f3`, detached worktree made for this |

Both: Release, `QT=ON`, `USE_QT6=OFF`, `DEV_BRANCH=OFF`, `AUTOMATION=ON`, MINGW64, Ninja `-j 12`. No `warning:` line in
either build log.

## Results

| Gate | What | Result |
|---|---|---|
| G1 | Debug left on, four files | Pass. One hit: `pclog_ex` inside `cei3plus_log()`. No forced define, no `#if 0/1` |
| G2 | Absent means unchanged | Pass |
| G3 | Settings window, `asus386` and `ibmxt86` | Pass. See the note on IRQ choices |
| G4 | Starts DOS from the card; full install | Pass |
| G5 | Comments | Listed verbatim in [g5_comments.txt](g5_comments.txt). Not judged |
| G8 | Diff against `cb958f6f3` | 4 files, 544 insertions, 0 deletions |
| G9 | Exe newer than HEAD | Pass |
| G11 | ET4000AX, GD5428, stock 386 | Pass, to the Windows 95 DOS prompt |
| Sister cards | Maynard, WDATXT (share `scsi_wd33c93.c`) | Pass |
| G6, G7, G10 | Claims, current upstream, owner's hands-on check | Not run |

## G9

`git status` and `git diff` show the four source files unmodified. Their last write was 23:30:17, before the commit; the exe
was linked at 23:37:30, after it. Every branch run used this exe.

## G3: Settings window

Beds with no SCSI card and no hard disk. Driven by UI Automation and posted clicks.

| Step | `asus386` | `ibmxt86` |
|---|---|---|
| Card listed | yes ([list](g3_list.png)) | yes, with the other 8-bit cards ([list](g3_list_xt.png)) |
| Configure as opened | 320H, IRQ 5, C800H, BIOS on ([shot](g3_configure.png)) | same values offered |
| Choices | 320/330/340/350H; IRQ 5/10/11/15; C800 to E000; Enable BIOS | the same |
| Changed and saved | 350H, IRQ 15, D800H, BIOS off ([shot](g3_configure_changed.png), [cfg](g3_86box_after.cfg)) | 330H, IRQ 10, CC00H, BIOS off ([shot](g3_configure_xt.png), [cfg](g3_86box_after_xt.cfg)) |
| BIOS file removed | not listed; other cards are ([list](g3_list_norom.png)) | not listed ([list](g3_list_norom_xt.png), [text](g3_list_norom.txt)) |

**Note:** on `ibmxt86` the dialog offers and saves IRQ 10, 11 and 15. The code comments say an 8-bit slot lacks them and
raises no interrupt for them.

Not looked at: Media menu, status bar, running a saved non-default setting.

## G4

- Copy of `vm_cei_a` (330H, IRQ 10, CC00H): the card BIOS finds the disk, DOS starts from it, two 600 KB copies match, ends
  `BOOT TEST FINISHED` ([shot](g4_boot.png), [config](g4_86box.cfg), [compare](g4_wd_compare.txt)). Old copies of the two
  target files were deleted first.
- Copy of `vm_cei`, blank disk, install from floppy (`FDISK /MBR`, `FORMAT /S`, copies): ends `INSTALL FINISHED`; copies and
  system files match ([shot](g4_install.png), [compare](g4_install_compare.txt), [config](g4_install_86box.cfg)).
- The same disk then started from C: with no floppy image, to the DOS date prompt ([shot](g4_install_from_c.png)).

## Base against branch, no 3Plus in any machine

Screen text is identical in every pair. The 86Box logs differ only in creation time, paths, automation port and token.
Pictures are identical, or differ in 18 pixels at the text cursor (G2 and the three G11 pairs).

| Pair | Machine | Reached | Files |
|---|---|---|---|
| G2 | `asus386`, VGA, Trantor T130B with a SCSI disk, DOS floppy | `A:\>` | [base](g2_base.png), [branch](g2_pr.png), [cfg](g2_86box.cfg) |
| Maynard | same, with `maynard_wd33c93` | `A:\>` | [base](may_base.png), [branch](may_pr.png), [cfg](may_86box.cfg) |
| WDATXT | `asus386`, starts DOS from its SCSI disk; files match between base and branch | `BOOT TEST FINISHED` | [base](wd_base.png), [branch](wd_pr.png), [cfg](wd_86box.cfg), [compare](g4_wd_compare.txt) |
| G11 | `ami495` 486, ET4000AX, XT-IDE AT | Windows 95 DOS prompt | [base](g11_et4000_base.png), [branch](g11_et4000_pr.png), [cfg](g11_et4000_86box.cfg) |
| G11 | `ami495` 486, GD5428 ISA | same | [base](g11_gd5428_base.png), [branch](g11_gd5428_pr.png), [cfg](g11_gd5428_86box.cfg) |
| G11 | `asus386`, VGA, XT-CF | same | [base](g11_386_base.png), [branch](g11_386_pr.png), [cfg](g11_386_86box.cfg) |

G11 disk: a copy of `vm_clean_epat/ls120win.img` with `CONFIG.SYS` and `AUTOEXEC.BAT` cut down to `HIMEM.SYS` and a marker.

Logs: `*_86box.log`. No device logging is on, so a log would not show a claimed port or IRQ. The Maynard runs have no
driver: they exercise card start-up only.

## Not run

- Windows desktop on the G11 machines.
- G6, G7 (current upstream not fetched), G10 (owner's hands-on check).
- PC-98 `pc9801_55` (also uses `scsi_wd33c93.c`): not asked for here; no ROMs were found for it in the WDATXT run.

## Left behind

`vm_cg_*` beds (the G11 disk copies removed) and the worktree `86box_ceibase`.
