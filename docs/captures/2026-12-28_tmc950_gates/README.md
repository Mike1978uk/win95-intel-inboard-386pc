# Future Domain TMC-850M: upstream gates, 2026-12-28

Evidence only; nothing was changed in source and nothing diagnosed. Beds are 86Box copies (`vm_tmcg_*`);
the real machine was not touched. Emulated speed is not evidence.

## Exes

| Use | Path | Built | Commit |
|---|---|---|---|
| Branch `tmc950-pr` | `86box_tmcpr/build/src/86Box.exe` | 2026-12-27 18:05:05 | `8c1211a7f` (commit 18:04:24 +0000), tree clean |
| Merge-base with upstream `origin/master` | `86box_mastr0/build_tmcbase/src/86Box.exe` | 2026-12-28 11:45:45 | `0c28b1649` |

The base exe was built today in `86box_mastr0` (clean, detached) in a new folder `build_tmcbase`, Release, `QT=ON`,
`USE_QT6=OFF`. That worktree was at `3b7727a1e`; it is left at `0c28b1649`. Its old `build/` is untouched.
Neither exe has `AUTOMATION=ON`, so no keys could be typed; screens are window grabs. Task 1 and 2 grabs are cropped
at the right and bottom by Windows display scaling; the Task 3 DOS grabs are whole.

## Task 1: start from the card's own BIOS - passed; not with IBM's 1986 XT BIOS

**An AT-class PC (`asus386`, 1991 AMI BIOS) starts from the card's disk:** a boot sector that prints its drive number shows
`STARTED FROM THE CARD'S DISK, drive 80` ([frames](t1_at_starts_from_card_disk.png), [config](t1_at_86box.cfg)).

**An XT starts from it too when its own BIOS looks for a hard disk:** Simon's PC has the Super PC BIOS v2.5, and Windows 95 starts from the card in our
copy of it ([bed](../../simon_5150_bed.md), 12-27).

With IBM's 1986 XT BIOS nothing asks for the disk, so attempt 4 below is expected, not a fault of the model. Read from the two ROMs:
the 1986 XT BIOS start-up call (interrupt 19h, F000:E6F2) reads drive 0 only, then goes to BASIC; the v8.5 card BIOS takes
over interrupt 13h (at 09EC) and never writes the interrupt 19h vector (no reference to 0064h or 0066h). Simon's v8.2 may
differ; we have no copy.

If `TMC850M.BIN` is missing, 86Box leaves the card out without a message.

Bed `vm_tmcg_bios`: Inboard 5160, Mach8, card at DE00 with `boot = 1`, one 31.5 MB SCSI disk, no XT-CF, no network.
Branch exe. Configs: [with floppy](t1_86box_with_floppy.cfg), [disk start](t1_86box_disk_boot.cfg), [log](t1_86box.log).

| Run | What | Saw |
|---|---|---|
| BIOS | No floppy, empty unpartitioned disk | BIOS v8.5 banner, lists `ID 0 86Box 86B_HD00 Firmware Rev. 3.50` ([shot](t1_banner_disk_listing.png)). Then ROM BASIC ([shot](t1_run1_no_floppy_basic.png)): expected, nothing to start from |
| Attempt 1 | MS-DOS 5 floppy, 1.44 MB, `35_2hd` | ROM BASIC, floppy not started ([shot](t1_attempt1_1440k_floppy_basic.png)). 1986 XT BIOS bed with no floppy BIOS |
| Attempt 2 | Same files on a 360 KB floppy, `525_2dd` | DOS starts. INT 13h AH=8 for drive 80h: CX=1E20, DX=3F01 (31 cylinders, 64 heads, 32 sectors, one drive) ([shot](t1_attempt2_geometry.png)) |
| Attempt 3 | `FDISK /MBR`, `FORMAT C: /S` | Format complete, system transferred; `IO.SYS`, `MSDOS.SYS`, `COMMAND.COM` on C: ([shot](t1_attempt3_formatted.png), [output](t1_format_output.txt)) |
| Attempt 4 | No floppy | **BIOS lists the disk, then ROM BASIC. DOS does not start from the card's disk** ([shot](t1_attempt4_disk_boot_basic.png)) |

The partition table (one active type-04 partition from sector 32, matching 64/32) was written from the host, not by
`FDISK`. Read back after attempt 4: MBR code present, `55AA`, boot sector `MSDOS5.0` FAT16 with 32 sectors, 64 heads,
32 hidden, drive 80h. Cause not looked for. Not tried: a different card address, XT-CF also fitted, another machine.

## Task 2: G2, absent means unchanged (Inboard machine)

Beds `vm_tmcg_g2_base` and `vm_tmcg_g2_pr`: copies of `vm_tmcpr` with the card, its section and its SCSI disk removed;
`menudefault=OFFLINE` set in the copied `CONFIG.SYS`. [Config](t2_86box.cfg), same for both (only `uuid` differs).

| Result | Base | Branch |
|---|---|---|
| Windows 95 desktop reached | Yes ([shot](t2_base_desktop.png)) | Yes ([shot](t2_branch_desktop.png)), same pixels |
| 86Box log ([base](t2_base_86box.log), [branch](t2_branch_86box.log)) | 21 lines | 21 lines |

Differences in the 86Box logs: creation time, exe / ROM / asset paths, bed name. Both have
`SLiRP: Forwarded TCP port 9869` and one `[0117:0000B929] Illegal instruction 00008B55 (FF)`.
The guest `BOOTLOG.TXT` files differ only in timestamps and two internal values on the `elnk3.vxd` "File not found" lines.
Neither exe has device logging on, so the 86Box log would not show a claimed port or IRQ.

## Task 3: G11, machines without the card

Each disk is a fresh copy of `vm_bpck/dos.img`. It holds Windows 95 with `BootGUI=0` in `MSDOS.SYS`, so it stops at DOS.
**Windows was not started on any of these six runs.** `TMCG GUEST UP` is printed by `C:\AUTOEXEC.BAT`, which I replaced in
the copies (`@echo off`, `echo TMCG GUEST UP`, `ver`); it shows DOS started, nothing more.

| Bed, card | DOS reached, base | DOS reached, branch | Windows desktop reached |
|---|---|---|---|
| `vm_tmcg_g11_et4000`: ami495 486, ET4000AX | Yes ([shot](t3_et4000_base_dos.png)) | Yes ([shot](t3_et4000_branch_dos.png)) | Not attempted |
| `vm_tmcg_g11_gd5428`: ami495 486, Cirrus GD5428 ISA | Yes ([shot](t3_gd5428_base_dos.png)) | Yes ([shot](t3_gd5428_branch_dos.png)) | Not attempted |
| `vm_tmcg_g11_386`: asus386, IBM VGA, XT-CF | Yes ([shot](t3_386_base_dos.png)) | Yes ([shot](t3_386_branch_dos.png)) | Not attempted |

Base and branch pictures are identical (status bars excluded) and the 86Box logs match apart from time and paths.
The 386 bed has an added XTIDE card for its disk, so it is not strictly "default devices".

Bed set-up attempts before those runs, all on the branch exe, none an emulator crash:

| What | Stopped at | Change |
|---|---|---|
| No CMOS file | AMI "CMOS battery state low", F1 ([shot](t3_et4000_blank_cmos_f1.png)) | Copied `vm_clean_epat`'s `ami495.nvr` |
| That file is blank | "CMOS system options not set" | `ami495.nvr` from `vm_bpck`, its 4 MB, `xtide_at`, no floppy; 386: `asus386.nvr` from `vm_8514a_at`, its XT-CF, 4 MB |
| Disk from `vm_clean_epat` | Its LS-120 drivers: "Cannot locate ASPI Manager" | Lines commented out |
| Same copy, after hard stops | Startup menu, "File creation error" | Fresh disk from `vm_bpck` |
| `vm_bpck`'s own `AUTOEXEC.BAT` | BackPack CD driver, no drive in the bed | `AUTOEXEC.BAT` replaced |

No keys were sent to any bed. Windows was never running, or could not be given input, when 86Box was stopped.

## Task 4: G1 and G9

| Item | Result |
|---|---|
| G1 grep | One hit: `pclog_ex` inside the `tmc950_log()` helper (allowed). No forced log define, no `#if 0/1` |
| Files | `scsi_tmc950.c` +408, `scsi_tmc950.h` +6, `scsi/CMakeLists.txt` +1, `scsi.c` +2 |
| Comments in the new files | Listed verbatim with line numbers in [g1_g9_review.txt](g1_g9_review.txt). Not judged |
| G9 | Branch exe is newer than the branch head; no `tmc950` warnings in its `build.log` |

The `.h` file has no header comment.

## Task 5: the card's BIOS ROM

The model loads `roms/scsi/futuredomain/TMC850M.BIN` (8 KB; the device is unavailable without it, also with `boot = 0`).

| Image held | Size | Version string | Hashes |
|---|---|---|---|
| `roms/machines/pcxtbios_25/IMAGES/TMC850M.BIN` (also inside `pcxtbios25.zip`, and copied into the beds) | 8192 | `SCSI ROM BIOS for 9C50/950 v8.5`, `(C) 1993, 1994 FUTURE DOMAIN CORP` | md5 `d24ab2065e9f9d41171f7f83b1708658`, sha256 `7c4cc79969de9b038dfff39069ebe47ccace920e81d707c744f5fbc18c31d368` |

No v8.2 image found (searched unpacked files up to 200 KB outside `.git`, build folders and `86box_*`). Simon's BIOS is
8.2, 6,144 bytes, per the FDPROBE note; we hold no copy. Header `55 AA`, byte sum 0.

How [86Box/roms](https://github.com/86Box/roms) takes additions (README and PR template, read 2026-12-28):

- The code using the ROM must be in upstream 86Box first: open the 86Box PR, then the roms PR. It is not merged to
  its master until the code is.
- Descriptive commit messages, subject 50 characters or fewer; additions and removals in separate commits.
- PR template: description, link to the 86Box PR, no unrelated files.
- LICENSE: files stay their owners' property, kept for preservation.
- `scsi/` has no `futuredomain` folder yet.

## Not run

G3 (attach from Settings), G4 (working device; see the 12-27 capture for the earlier runs), G5 (comments listed, not
judged), G6, G7 (no fetch or rebuild on current master), G8, G10 (owner's hands-on check). Windows on the G11 machines.

## Repeated after the bus fix, 12-28

`86box_tmcpr/build/src/86Box.exe`, built 2026-12-28 13:28:23 from `8c1211a7f` plus the uncommitted change to
`scsi_tmc950.c` (the bus is granted when it becomes free). No difference in any result.

| Run | Bed | Seen |
|---|---|---|
| Card BIOS v8.5 lists the disk | `vm_tmcg_bios` | `ID 0 86Box 86B_HD00 Firmware Rev. 3.50` ([shot](r_banner.png)) |
| Attempt 2, 360 KB floppy | same | DOS starts; CX=1E20, DX=3F01 ([shot](r_attempt2.png)) |
| Attempt 3, `FDISK /MBR`, `FORMAT C: /S` | same | Format complete, system transferred, same sizes and file list; volume `FAT16`, 32 sectors, 64 heads ([shot](r_attempt3.png)) |
| AT start from the card's disk | `vm_tmcg_at` | `STARTED FROM THE CARD'S DISK, drive 80` ([frames](r_at_starts.png)) |
| Windows 95, `fd8xx.mpd`, `SGTEST D:\SGTEST.TMP 1` | `vm_tmcpr` | `PASS`, 0 wrong in all six passes ([output](r_sgtest.txt), [window](r_win_sgtest.png)). The kept file read from the host image: 1,048,576 bytes, 0 wrong dwords |

The DOS disk was made again as before: blank 31.5 MB image, the same partition entry written from the host.

**The Windows run was launched differently from 12-27.** This exe does not deliver IRQ 9 on the XT, so the bed's
network card and agent do not work: with the default menu entry Windows stopped at "3Com EtherLink III ... is not
working properly" ([shot](r_win_network_dialog.png)), before `SGTEST` ran. The second boot set
`menudefault=OFFLINE,2` in `CONFIG.SYS` (the image's own entry with networking off) and started `SGTEST` from
`WIN.INI` `run=` with a batch file, adding `keep`. Both disk images and the configs were restored afterwards.
