# Published drivers side by side (2027-01-02)

Read from source, `dist/` and git. Nothing built or run. Differences are listed, not judged.
**Since then (01-02):** table 1 has the newer builds. The missing fixes are in, each driver ran in standard 86Box, and each carries its version: [DOS](captures/2027-01-02_dos_drivers_shared_card/README.md), [Windows](captures/2027-01-02_driver_versions/README.md). Line numbers below are of the older sources.
Start points: [retrospective 12-31](retrospective_2026_12_31.md), [SCSI card research](research_isa_scsi_cards_2026_12_30.md),
[DOS and Windows pairs](dos_windows_driver_pairing.md).

## 1. Storage and network drivers in `dist/`

"In file" is a version the binary or its source carries (PE resource, or the VxD's declared version).
"Page" is the number its `dist/` README gives. "Date" is the last git change to the published file.

### SCSI

| File (`dist/`) | Card | OS | Source (`drivers/`) | md5 | In file | Page | Date |
|---|---|---|---|---|---|---|---|
| `daynaport/T130X.MPD` | Trantor T130B | Windows | `t130b_mpd` | `0663fffd55094c6d197f2d8f97900905` | 11 | 11 | 01-02 |
| `t130b_aspi/T130ASPI.SYS` | Trantor T130B | DOS | `t130b_aspi` | `3b29da64baedf6ef5e5968bcd0750d8f` | 6 | 6 | 01-02 |
| `n53c400/N53CX.MPD` | RT1000B, LCS-6821N, LS2000 | Windows | `t130b_mpd` (`-Mem`) | `f8fce8514362659e5c6f153a2e5d7522` | 4 | 4 | 01-02 |
| `n53c400/N53CASPI.SYS` | same | DOS | `t130b_aspi` (`MEMIO`) | `38e46c3b4e38ea6f3641da2a6a5310f2` | 4 | 4 | 01-02 |
| `tmc850_st01/TMCX.MPD` | TMC-840/850/880, ST01/ST02 | Windows | `tmc_mpd` | `f18e924b44f31027407091918de6ca25` | 6 | 6 | 01-02 |
| `tmc850_st01/TMCASPI.SYS` | same | DOS | `tmc_aspi` | `37df9d655d51b91ff68131c863a2b64d` | 7 | 7 | 01-02 |
| `wd33c93/WD33X.MPD` | WDATXT-FASST, 3Plus, Maynard | Windows | `wd33_mpd` | `5d3c66528f1648cd8e600194a7149b15` | 3 | 3 | 01-02 |
| `wd33c93/WD33ASPI.SYS` | same | DOS | `wd33_aspi` | `31786b1b94fb4dea2113591c1c9cbcda` | 4 | 4 | 01-02 |

### Other storage

| File (`dist/`) | Device | OS | Source | md5 | In file | Date |
|---|---|---|---|---|---|---|
| `xtide_mpd/XTIDEMP.MPD` | XT-IDE / XT-CF | Windows | `drivers/xtide_mpd` | `317b64814a22b97bdb2cbd8ce45c8a48` | 10 | 01-02 |
| `usbcards/USBDRV.VXD` | USB cards on a BlueSCSI | Windows | `drivers/usbdrive` | `90f3214e0c35be0e61698710eebf37cd` | 1.0 | 12-29 |
| `ls120_vendor/SD120PPD.MPD` | LS-120, parallel (vendor, patched) | Windows | `drivers/imation_ls120` | `4fafb2e9f0163635c5ffdea385988925` | 1.0.0.0 | 10-04 |
| `post-install-fixes/HSFLOP_XTDMA.PDR` | floppy (Microsoft, patched) | Windows | none; `vxd-patches/floppy` | `8e695d00c20c6e43084d91d8ed111c52` | 4.0.0.950 | 08-25 |
| `post-install-fixes/HSFLOP_stock.PDR` | floppy (unpatched copy) | Windows | none | `b792b2818b452d3ddf74ae5c3c40db36` | 4.0.0.950 | 08-25 |
| `post-install-fixes/scsiport_xt_dma/SCSIPORT.PDR` | SCSI port layer (patched) | Windows | none; `vxd-patches` | `3f85fa2b770c90bca40c1b33e2c3852c` | 4.0.0.950 | 09-19 |
| `post-install-fixes/QIC117_INBOARD.VXD` | floppy-port tape (patched) | Windows | none; `vxd-patches/dma` | `aef4cc4bfd8e796239639ca743d77134` | none | 08-24 |
| `retired/ls120_mpd/LS120MP.MPD` | LS-120 (retired) | Windows | `drivers/imation_ls120_mpd` | `d8154f1d6818fd467064605c7ff80a5b` | none | 12-06 |
| `retired/ls120_mpd/LS120STB.MPD` | LS-120 (retired) | Windows | `drivers/imation_ls120_mpd` | `e2d2b6f39c9bc52ccd1f741049eb5818` | none | 12-06 |

### Network

| File (`dist/`) | Device | OS | Source | md5 | In file | Date |
|---|---|---|---|---|---|---|
| `daynaport/DAYNANET.VXD` | BlueSCSI DaynaPORT | Windows | `drivers/daynaport` | `ba3de70fb3612a9b3ee972d6ca6786c4` | 3.10 | 12-06 |
| `daynaport/DAYNAIOS.VXD` | BlueSCSI, I/O helper | Windows | `drivers/daynaport` | `c3569ad569d36eb99163e802adb75362` | 1.1 | 12-18 |
| `post-install-fixes/ELNK3_NOMCAST.VXD` | 3C509B (patched) | Windows | `drivers/3c509b` | `73f85aeeb2a06e72b6a5aab605a8fa63` | none | 10-04 |

Left out: dock sound, serial and printer pieces, `LPT_INBOARD.VXD`, `BSMON.DLL`, and tools.

## 2. SCSI features

Files: **T** `drivers/t130b_mpd/src/t130x.c`; **TA** `drivers/t130b_aspi/T130ASPI.ASM`; **M** `drivers/tmc_mpd/src/tmcx.c`;
**MA** `drivers/tmc_aspi/TMCASPI.ASM`; **W** `drivers/wd33_mpd/src/wd33x.c`; **WA** `drivers/wd33_aspi/WD33ASPI.ASM`.
N53CX is T and N53CASPI is TA, built with the memory-window switch.

| Feature | T130X / N53CX | T130ASPI / N53CASPI | TMCX | TMCASPI | WD33X | WD33ASPI |
|---|---|---|---|---|---|---|
| Request size limit | 64 KB (T:26-28, 1912) | FFF0h bytes (TA:531-539) | 64 KB (M:805) | FFF0h (MA:414-422) | 64 KB (W:1008) | FFF0h (WA:559-567) |
| Disconnect / reselect | yes (T:801-802, 880-888, 1107-1148) | no (TA:13-14) | yes (M:436, 486-492, 562-604) | no (MA:18-19) | no (W:13, 514) | no (WA:20, 2018-2019) |
| SCSI bus parity checked | not found | not found | not found; generated only (M:316) | not found; generated only (MA:771) | not found | not found |
| Retry | disk read, 3 more (T:1035-1052) | disk read, 8 runs (TA:557-569) | slip: run again slowly (M:533-538) | slip: run again slowly (MA:1014-1033) | without ATN (W:689-693); fast to slow (W:702-707) | without ATN (WA:1609-1631); fast to slow (WA:1633-1652) |
| Lost-byte check and re-read | every disk READ(6)/(10) (T:657-674, 694) | every disk READ(6)/(10) (TA:619-673) | fast blocks; else Windows reads again | every disk READ(6)/(10), since version 6 | fast blocks; else Windows reads again | every disk READ(6)/(10), since version 3 |
| Long (extended) message | read whole, rejected (T:889-901) | read whole, rejected (TA:1643-1662) | read whole, rejected (M:493-505) | read whole, rejected (MA:1139-1167) | counted, rejected (W:506-521) | counted, rejected (WA:1982-2022) |
| Timeout method | loop count with 10 us stalls (T:324-343, 355-369); SCSIPORT timer for doorbell (T:1329) | PIT timer (TA:884-931, 1167-1220) | loop count with stalls (M:135-146, 162-175) | PIT timer (MA:564-623) | loop count with stalls (W:187-197, 649-675); some bare counts (W:181, 281) | PIT delay plus loop counts (WA:806-831, 1431-1459) |
| Network gets a turn | long disk requests cut (T:1185-1303); send passes a parked read (T:1422-1449) | not found | not found | not found | not found | not found |
| Polled or interrupt | T130X: IRQ 3 for reselect and doorbell (T:1718-1761). N53CX: timer (T:1365-1382, 1956-1958) | polled (TA:13-14) | polled, timer (M:608-613, 807) | polled (MA:18-19) | 3Plus interrupt (W:769-777); others timer (W:747-750) | polled; 3Plus line read at the PIC (WA:1487-1501) |
| 8088 | no: 386 build (`t130b_mpd/build.ps1`:57) | yes (TA:23; 32-bit only after CPU test, TA:1953-1976) | no: 386 build (`tmc_mpd/build.ps1`:15) | yes (MA:23; 386 moves gated, MA:940) | no: 386 build (`wd33_mpd/build.ps1`:15) | WDATXT yes; 3Plus, Maynard need a 286 (WA:23, 26) |

## 3. A fix or guard one driver has and a sibling lacks

| Has it | Commit | Lacks it | What differs |
|---|---|---|---|
| T:657-674, 1035-1052; TA:619-673 | `053165a4` | TMCX, TMCASPI, WD33X, WD33ASPI | Short disk read caught whatever the transfer mode. Siblings check only in fast mode. **Done 01-02** for DOS; not needed in Windows, which reads again itself ([test](captures/2027-01-02_lost_byte_check/README.md)). |
| W:607-616, 689-693; WA:1856-1867, 1609-1631 | `b17d096b` | T130 and TMC families | Drive that ignores ATN: selected again without it. |
| M:456-461; MA:1215-1219 | `c15066c0`, `5091cccd`; `841e8f22` | T130X/N53CX (T:821-826), T130ASPI/N53CASPI (TA:1736-1745) | Target asks for more data out than given: bus reset instead of sending filler. Also W:598-599, WA:1955-1960 (`cc8361bb`). |
| M:708, 714; W:837, 847 | `5091cccd`; `cc8361bb` | T130X (T:1763-1783) | `reset_bus` asks SCSIPORT for the next request if one was owed. T130X ships with bus hold (T:1675-1681, no `NextRequest` while held); its `reset_bus` has none. |
| TA:850-854 | `9c5811c0` (line blame) | TMCASPI (MA:523-541) | Device reset: drive keeps the bus, so the bus is reset. TMCASPI only releases its lines. |
| MA:214, 1252-1261; TA:1771-1781 (N53CASPI only); WA:359, 2048 | `841e8f22`; `9c5811c0`; `cc8361bb` | T130ASPI | ASPI calls refused while an INT 13h call is under way. |

## 4. To check

Published file older than, or not matching, what is in the tree:

| Published | Newer or different | Note |
|---|---|---|
| `dist/n53c400/N53CTEST.EXE`, 12-30 | `drivers/wd33_aspi/WD33TEST.C`, 01-01 (`b17d096b`) | Built from that file with `-dN53C` (`t130b_aspi/build.ps1`). A test tool. |
| `dist/blcpu/BLCHECK.COM`, 12-28 22:51 | `tools/blcpu/BLCHECK.ASM`, 12-28 23:06 (`9627e32d`) | Not a storage driver. |
| `dist/ls120_vendor/SD120PPD.MPD`, 10-04 21:52 | `drivers/imation_ls120/patch_sd120ppd_bsywait.py`, 10-04 22:37 (`79abb818`) | File matches the earlier `.masteronly` build; the later patch may be a trial. |

Seen on the way:

- `T130X.MPD` `c5143a99`: the ledger has it from a dirty tree (`632fff83`) with `-Waits -Hold=3 -SpcSg -Cut 16 -CutAlways`.
  `build.ps1` calls `-CutAlways` test only. Earlier releases used the same flags
  ([12-28 note](captures/2026-12-28_t130b_long_message/README.md)). `N53CX.MPD` has no `-Waits`, `-Hold` or `-CutAlways`.
- `drivers/t130b_mpd/README.md` still names md5 `81ac0137` (version 7).
- `XTIDEMP.MPD` `5fb86f81`, replaced on 01-02, is not in `drivers/xtide_mpd/build_ledger.tsv`.

## Not determined

- Whether published binaries equal a fresh build of today's source: nothing was built. Dates and md5s only.
- Source dates for Microsoft and vendor binaries we patch: there is no source, only patch scripts or patched copies.
- Any feature marked "not found" may exist in a form the search missed.
