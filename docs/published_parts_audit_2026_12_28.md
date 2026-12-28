# Published parts audit, 2026-12-28

Scope: the 27 folders under `dist/` (22 parts and 5 subfolders), and the downloads linked from `README.md`,
`dist/README.md`, `features/*.md` and the `dist` READMEs. Tree at `a14044a8`, same as `origin/master` as last fetched.
The last column of the fault table says what was done later on 12-28. No download was fetched from GitHub; release assets were not opened.

**Checks that passed**

- Every md5 and SHA-256 that a `dist` page gives for a `dist` file matches the file, with one exception (fault 9).
  `dist/daynaport` and `dist/dos-agent` use `SHA256.TXT`; all 16 entries match.
- 921 links checked: every one that points into the repo resolves to a tracked file or folder that is on
  `origin/master`, anchors included. External links were not checked.
- `dist/ls120_vendor/SD120PPD.MPD` and the stock md5 it quotes match the files in `drivers/imation_ls120/`.

## Faults, most serious first

| # | Where | Fault | Line to fix | Result |
|---|---|---|---|---|
| 1 | `dist/daynaport/` firmware (`.bin`, `.uf2`) | GPL-3 BlueSCSI firmware published with no GPL-3 text anywhere in the repo, and no notices for the libraries built into it (TinyUSB, lwIP, BearSSL, SdFat, BTstack, the Pico SDK and its Wi-Fi driver and chip firmware). BTstack has its own licence terms; not assessed here | `README.md` of the folder: no licence or source line. It should name GPL-3, `bluescsi/firmware/` and upstream `14cf3498`, and ship the texts | Fixed; restricting licence terms (BTstack, cyw43 driver) reported |
| 2 | same, corresponding source | Patches 0001-0095, the upstream commit and the merge of [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464) (`22c061d2`) are recorded. Not recorded: the Pico SDK version, the CMake options (USB host, cold code in flash), and one ordered list of the TinyUSB patches; `tools/bluescsi/fw_build.ps1` builds an already configured folder. Whether the published image rebuilds from the repo was not tried | `bluescsi/firmware/README.md` lines 8-15 (apply order) and 35-43 (TinyUSB, told as history) | Fixed; a rebuild was not tried |
| 3 | `dist/demos/` `M8SHOW`, `M8CUBE32`, `M8DTEST` | The DOS/32A extender is bound into each (`tools/dos3d/BUILD.BAT` line 2). No credit or licence text; its licence, as far as I know, asks for an acknowledgement | `dist/demos/README.md` line 12, "The DOS extender is built into each program" | Fixed |
| 4 | `dist/mach8/`, `dist/demos/` | Declared GPL-3.0-or-later with no GPL text. The MIT notice of the driver frame (`drivers/mach8_display/src/LICENSE-MIT.txt`) does not travel with the binary | `dist/mach8/README.md` lines 61-62; `dist/demos/README.md` line 69 | Fixed |
| 5 | same two, source | Some published binaries have no exact source: `M8DD32.DLL` (stated, not reproducible); `M8SHOW`, `M8DTEST`, `M8DDB` are "older builds than the sources in the repo", with no commit given | `dist/mach8/README.md` lines 57-59; `dist/demos/README.md` lines 65-66 | Reported |
| 6 | `LICENSE` | The third-party list omits BlueSCSI and our patches to it (GPL-3), the Mach8 driver (GPL-3, MIT frame), V9x (BSD), DOS/4GW, DOS/32A, CTCHIP34, SMWCLOCK and ATI's Windows 3.x files. As written, `tools/` and the rest of our work read as MIT | `LICENSE`, "Third-party material" | Fixed |
| 7 | `LICENSE` against `README.md` | `LICENSE` says Windows 95 is not included; `README.md` line 30 and `features/windows95-on-xt.md` line 79 link a release with a disk image of an installed Windows 95 (contents not opened) | `LICENSE`, "Windows 95 itself / Not included" | Owner |
| 8 | `dist/post-install-fixes/scsiport_xt_dma/` | Removal relies on a file that exists only on the owner's card | `README.md` lines 35-36, "The stock file is kept on the card at `C:\SCSIPORT.ORG`" | Fixed; cabinet name not known |
| 9 | `dist/havedisk-sbpro/` | Wrong md5 for the CRLF checkout of the INF: converting the file gives `bcc7dd28db71ad59644f11f6823e29ab` (the LF md5 is right) | `README.md` line 70, `1519173b780a97b2b3f5d49981752979` | Fixed |
| 10 | `features/bluescsi.md` | Lists as planned what is published (firmware `replug7`) | line 181, "A dock that survives unplugging, published." | Fixed |
| 11 | `docs/bluescsi_extras_guide.md` (linked from the pages) | Old patch range for the published firmware | line 117, "patches 0001-0093" (now 0001-0095) | Fixed |
| 12 | `dist/refresh/` | Changes DRAM refresh and never says which machines it is for (XT class, tried only with the Inboard) | `README.md` line 6 onwards: no Requirements | Fixed |
| 13 | `features/system-fixes.md` | Says checksums are in `FIXES.md`; none for `VKD_CUSTOM_INT09FIX_v2.VXD`, `KEYBOARD_INBOARD.DRV`, `LPT_INBOARD.VXD`, `QIC117_INBOARD.VXD`, `IVT68FIX.COM`, `WAIT86.COM` there or elsewhere. Also none for the two `T130-XT*.INF` and the three `MACHW3*` files | line 9, "Checksums and the byte-level detail of every patch: [FIXES.md]" | Fixed |
| 14 | `dist/post-install-fixes/` | No md5 for `ELNK3_NOMCAST.VXD`, `HSFLOP_XTDMA.PDR`, `HSFLOP_stock.PDR`, `LPT_INBOARD.VXD`, `QIC117_INBOARD.VXD`; nor in `ctchip34/` for `CTCHIP34.EXE`, `IBM486.CFG`, `CPUCHK.COM`. "Microsoft's files" also covers 3Com's `ELNK3` | `README.md` lines 11-13, 18; `ctchip34/README.md` lines 31-35 | Fixed |
| 15 | `dist/README.md` | Says every folder is byte-identical to what was tested; `havedisk-sbpro` was never installed, `LPT`/`QIC117` and the SCSIPORT fix are untested | lines 3-4 | Fixed |
| 16 | `dist/daynaport/` removal | Leaves the tray behind: no step for `C:\DAYNA\DNTRAY.EXE` or its `Run` value | `README.md` lines 57-64 | Fixed; not tested |
| 17 | `dist/mach8/` removal | Leaves `M8FINE.EXE` in StartUp and `M8FINE.VXD` | `README.md` lines 36-40 | Fixed; not tested |
| 18 | `dist/demos/`, `dist/tbget/` | No Install or Remove section | - | Fixed; removal not tested |
| 19 | No build script | `bsmon` (commands in the C headers), `comtest` (none written down; `drivers/daynaport/build.ps1` does not build it), `refresh`, `scsicache`, `M8DDB`/`M8D3DF` (commands in headers) | the folder READMEs' source lines | Fixed; no command recorded for `comtest`, `refresh` |
| 20 | `dist/dos-agent/` | `DOS4GW.EXE` (Tenberry) and the Watt-32 code inside `V9XAGNT.EXE` are credited, with no licence text. Source is upstream, not in this repo | `README.md` lines 53-63 | Fixed; DOS/4GW licence text not found |
| 21 | `dist/daynaport/` | "about two minutes" to send firmware; 1 MB measured at 11 s on 12-24 | `README.md` line 48 | Fixed |

## Per part

"Page" means: says what it is for, how to install and remove it, and its status.

| Folder | md5 | Source and build | Third party inside | Page |
|---|---|---|---|---|
| `bsmon` | OK | in `drivers/bsmon`; no script (19) | Open Watcom runtime | OK |
| `comtest` | OK | `drivers/daynaport/comtest.c`; no script (19) | none seen | OK |
| `daynaport` | OK (SHA-256) | drivers: OK, `drivers/daynaport`, `drivers/t130b_mpd`; firmware: 2 | BlueSCSI v2 and its libraries (1) | 16, 21 |
| `demos` | OK | `tools/dos3d`, `tools/m8d3dtest`, `tools/m8ddbench`; 5, 19 | DOS/32A (3), Open Watcom runtime | 18 |
| `directsound` | OK | OK, `drivers/sbds/build.ps1` | none seen | OK |
| `dockdos` | OK | OK | none (stated) | OK |
| `docksnd` | OK | OK, `drivers/docksnd` | none seen | OK; no "Made by" line |
| `dos-agent` | OK (SHA-256) | upstream release v0.20.1 | V9x (BSD, text present), DOS/4GW, Watt-32 (20) | OK |
| `dosend` | OK | OK, `drivers/dosend/build.ps1` | none seen | OK; tested in 86Box only, stated |
| `gpkey` | OK | OK | none seen | OK |
| `havedisk-sbpro` | 9 | INF generated from Microsoft's | Microsoft (below) | OK; status "Untested" |
| `ls120_vendor` | OK; none for the INF | patch script in `drivers/imation_ls120` | Imation (below), stated | OK |
| `mach8` | OK; none for the `.REG` files | `drivers/mach8_display`; 5 | MIT frame (4) | 17 |
| `post-install-fixes` | 14 | patch scripts in `vxd-patches/`, `drivers/3c509b/`, `scripts/` | Microsoft, 3Com (below) | install covers sound only; the rest is on `features/system-fixes.md` |
| `post-install-fixes/ctchip34` | 14 | `CPUCHK.ASM` present | CTCHIP34, `IBM486.CFG` (source credited, no licence stated) | OK |
| `post-install-fixes/scripts` | - | are the source | none seen | no page of its own |
| `post-install-fixes/scsiport_xt_dma` | OK | the four byte changes are described | Microsoft | 8 |
| `refresh` | OK | `tools/refresh/*.ASM`; no script (19) | none | 12 |
| `retired` | - | - | - | OK |
| `retired/ls120_mpd` | OK for the miniport; none for `LS120STB.MPD`, `.INF` | `drivers/imation_ls120_mpd` | none seen | OK; "do not install" |
| `retired/swapcomp` | OK | `drivers/swapcomp/build.ps1` | none seen | OK; "do not install" |
| `scsicache` | OK | `tools/scsicache`; no script (19) | Open Watcom runtime | OK |
| `shadram` | OK | OK, `drivers/shadowram` | none seen | OK |
| `t130b_aspi` | OK | OK, `drivers/t130b_aspi/build.ps1` | none seen | OK |
| `tbget` | OK | OK, `tools/tbget/build.ps1` | Open Watcom runtime | 18 |
| `timesync` | OK | OK, `tools/timesync/build.ps1` | none (no C runtime) | OK |
| `xtide_mpd` | OK | OK, `drivers/xtide_mpd/build.ps1` | DDK import library (in `LICENSE`) | OK |

"None seen" rests on the READMEs, source headers and a search for copyright lines, not on reading the binaries.

## Microsoft and vendor binaries redistributed

Listed plainly; no legal view.

| Owner | Files |
|---|---|
| Microsoft, unchanged | `dist/havedisk-sbpro/MSSBLST.DRV`, `MSOPL.DRV`; `dist/post-install-fixes/MSSBLST_stock.VXD`, `HSFLOP_stock.PDR`; `vxd-patches/sound/MSSBLST_stock.VXD` |
| Microsoft, patched or rebuilt | `MSSBLST.VXD` (havedisk), `SBPRO-XT.INF`; `MSSBLST_INBOARD.VXD` and `.DRV`, `HSFLOP_XTDMA.PDR`, `LPT_INBOARD.VXD`, `QIC117_INBOARD.VXD`, `scsiport_xt_dma/SCSIPORT.PDR`; in `vxd-patches/`: `VMM32_buffered.VXD` (the whole combined file), `VDMAD_INBOARD_FIXED.VXD`, `VPICD_INBOARD_BUF.VXD`, `osr1/KEYBOARD_INBOARD.DRV`, the sound, floppy and DMA copies; `custom_vkd/build/VKD_CUSTOM_INT09FIX_v2.VXD` |
| Intel | `vxd-patches/osr1/INBRDPC_selftest_skip.SYS` |
| 3Com | `dist/post-install-fixes/ELNK3_NOMCAST.VXD` |
| Imation / Shuttle | `dist/ls120_vendor/SD120PPD.MPD` (one byte changed), `120PPD95.INF` |
| Adaptec / Trantor | `drivers/trantor_t130b/T130.MPD` |
| ATI | `mach8_w31_display/MACHW3.DRV`, `MACHW3.3GR`, `MACHW3V.386` |
| Tenberry | `dist/dos-agent/DOS4GW.EXE` |
| CTCHIP34's author | `dist/post-install-fixes/ctchip34/CTCHIP34.EXE`, `IBM486.CFG` |
| Release assets, not opened | the emulator zip (86Box build, GPL-2.0, with ROMs); the disk image (Windows 95) |

## Not checked

Release asset contents and whether the emulator zip's source matches; rebuilding any binary; external links; the
licences of libraries inside the firmware beyond their names.
