# WDATXT-FASST in 86Box: pre-submission gates, 2026-12-29

Evidence only: no source changed, nothing diagnosed. Emulator only, on `vm_wg_*` copies. No floppy data check was made.

## Exes

| Use | Path | Built | Commit |
|---|---|---|---|
| Branch `wdatxt-fasst` | `86box_wdatxt/build_clean/src/86Box.exe` | 2026-12-29 22:48:46 | `8721843b5` (commit 22:44:48), no modified files |
| Base, `version/next` | `86box_wdbase/build/src/86Box.exe` | 2026-12-29 22:50:47 | `845726024`, detached worktree made for this |

Both: Release, `QT=ON`, `USE_QT6=OFF`, `DEV_BRANCH=OFF`, `AUTOMATION=ON`, no log defines, MINGW64, Ninja `-j 8`.
Every branch run used the exe above. `86box_basegate` was not used: it has `AUTOMATION=OFF` and `-Werror`.
No warning from `scsi.c`, `scsi_wd33c93.c` or `scsi_wdatxt.c` (all three recompiled at this HEAD).

## Results

| Gate | What | Result |
|---|---|---|
| G1 | Debug left on, six files | Pass. One hit: `pclog_ex` inside `wdatxt_log()`. No forced define, no `#if 0/1` |
| G5 | Comments | Listed verbatim in [g5_comments.txt](g5_comments.txt). Not judged |
| G8 | Diff | 6 files, 544 insertions, 5 deletions against `845726024` |
| G9 | Exe newer than HEAD | Pass |
| G3 | Settings window | Pass |
| G4 | Starts DOS from the card | Pass |
| G2 | Absent means unchanged | Pass |
| G11 | ET4000AX, GD5428, stock 386 | Pass, to DOS |
| G11 | Maynard (shares `scsi_wd33c93.c`) | Pass, past self-test to DOS |
| G11 | PC-98 `pc9801_55` | Not run: no ROMs (below) |

## G3: Settings window

Bed `vm_wg_g3`: `asus386`, no SCSI card, no hard disk. Driven by UI Automation; buttons were pressed by posting
messages to the element found, because opening a dialog from inside an automation call left it unreadable.

| Step | Seen |
|---|---|
| Storage controllers, SCSI, Controller 1 | `[ISA] Western Digital WDATXT-FASST` listed ([list](g3_list.png), [chosen](g3_card.png)) |
| Configure | 340H, IRQ 5, DMA 3, C800H, Enable BIOS ticked ([shot](g3_configure.png)) |
| Changed to IRQ 3, DMA 1 | ([shot](g3_configure_changed.png)) |
| Hard disks, Add existing, SCSI | Channel `0:00 (WDATXT-FASST)` ([shot](g3_disk.png), [list](g3_disklist.png)) |
| OK, Save | [86box.cfg](g3_86box_after.cfg): `scsicard_1 = wdatxt`, `irq = 3`, `transfer = 1`, the disk. Unchanged defaults are not written |
| After the reset | DOS starts from the card's disk ([shot](g3_boot.png)) |
| BIOS file removed (`vm_wg_norom`) | Card not in the list, the other cards are ([shot](g3_list_norom.png)) |

Not looked at: Media menu and status bar.

## G4

`vm_wg_g4`, copy of `vm_wdatxt` (DMA 3, IRQ 5): DOS 6.22 starts from the card's disk, ends `BOOT TEST FINISHED`
([shot](g4_boot.png), [config](g4_86box.cfg), [log](g4_86box.log)).

## G2 and G11: base against branch, no WDATXT in any machine

Screen text is identical in every pair. The 86Box logs differ only in creation time, automation port and token
(and paths). Pictures are identical, or differ in 18 pixels at the text cursor (G2, GD5428, 386).

| Pair | Machine | Reached | Files |
|---|---|---|---|
| G2 | `asus386`, VGA, Trantor T130B with a SCSI disk, DOS floppy | `A:\>` | [base](g2_base.png), [branch](g2_pr.png), [cfg](g2_86box.cfg) |
| Maynard | same, with `maynard_wd33c93` | `A:\>` | [base](may_base.png), [branch](may_pr.png), [cfg](may_86box.cfg) |
| G11 | `ami495` 486, ET4000AX, XT-IDE AT | Windows 95 DOS prompt | [base](g11_et4000_base.png), [branch](g11_et4000_pr.png), [cfg](g11_et4000_86box.cfg) |
| G11 | `ami495` 486, GD5428 ISA | same | [base](g11_gd5428_base.png), [branch](g11_gd5428_pr.png), [cfg](g11_gd5428_86box.cfg) |
| G11 | `asus386`, VGA, XT-CF | same | [base](g11_386_base.png), [branch](g11_386_pr.png), [cfg](g11_386_86box.cfg) |

Logs: `<pair>_base_86box.log`, `<pair>_pr_86box.log`. No device logging is on, so a log would not show a claimed
port or IRQ. The Maynard runs have no driver: they exercise card start-up only, not the changed transfer code.

## Not run

- PC-98: neither a PC-98 machine ROM nor `roms/scsi/nec/pc9801_55l` or `_55u` is in `roms/`. Nothing downloaded.
- Windows desktop on the G11 machines (disks have `BootGUI=0`, as on 12-28).
- G6, G7 (no fetch of current upstream), G10 (owner's hands-on check).

## Left behind

`vm_wg_*` beds (the 2 GB G11 disk copies removed) and the worktree `86box_wdbase`.

## Last run, on the version to submit

`c48343237` changes comments only (a port comment, and the header file's opening comment). `build_clean` was rebuilt from those files
at 23:07:34, seconds before they were committed. On that exe: DOS starts from the card's disk in all four transfer modes with a matching
1.8 MB copy, and the 1993 DOS drivers pass `ASPITST` and a matching 1.8 MB copy.

G5: comments read; the port comment was the one found wrong. Still to do: G10, the owner's hands-on check, and G7 on the day.
