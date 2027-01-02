# SCSI cards, SuperDisk and CD-ROM drives on an XT

The other storage on the real 5160: a Trantor T130B SCSI card with a chain of devices, our own driver for that card, a parallel-port LS-120 SuperDisk, and a parallel-port CD-ROM modelled in 86Box. The boot disk is covered separately in [xtide-driver.md](xtide-driver.md).

Last checked against the work: 2027-01-02

**Status:** Shipped for the T130B (our own `T130X.MPD`, or Adaptec's `T130.MPD`) and the LS-120, on one IBM 5160 with an Inboard 386/PC. The Future Domain drivers are a preview, run on one real TMC-850;
the Western Digital group's DOS driver, version 1, has run on one real WDATXT-FASST. Its version 2 and Windows driver, the Rancho group and the parallel-port CD-ROM have run in the emulator only.

## The SCSI cards we drive

Each page has the Windows 95 and the DOS driver, install steps, limits, versions and a comparison with the maker's own.

| Card | Chip | Page | Zip | DOS driver runs on | Tested on |
|---|---|---|---|---|---|
| Trantor T130B | NCR 53C400, through ports | [T130B](../dist/t130b/README.md) | [T130B.ZIP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/T130B.ZIP) | 8088 | a real card |
| Rancho RT1000B, Longshine LCS-6821N, Corel LS2000 | NCR 53C400, in memory | [Rancho group](../dist/n53c400/README.md) | [N53C400.ZIP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/N53C400.ZIP) | 8088 | 86Box |
| Future Domain TMC-840, 841, 850, 880, 881; Seagate ST01, ST02 | TMC-950 and its relatives | [Future Domain and Seagate](../dist/tmc850_st01/README.md) | [TMC850.ZIP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/TMC850.ZIP) | 8088 | a real TMC-850; TMC-840 and ST01 in 86Box |
| Western Digital WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit | WD33C93 | [Western Digital group](../dist/wd33c93/README.md) | [WD33C93.ZIP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/WD33C93.ZIP) | 8088; the 3Plus and Maynard need a 286 | a real WDATXT-FASST (DOS); the rest 86Box |

Every Windows 95 driver needs a 386 or better. Since 2027-01-02 none of them spoils the next sector when a program sends too little data
([test](../docs/captures/2027-01-02_short_write/README.md)); the T130B's are the only ones with that fix run on a real card so far, the Windows one.

## Download and install

The zips are in the table above. Or file by file:

| File | Made by | What it is | How to install |
|---|---|---|---|
| [T130X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) · [T130X.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) | Ours | Our own interrupt-driven T130B SCSI driver (shipped) | Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart. Card on IRQ 3. Replaces Trantor's driver below; use one or the other |
| [T130.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/drivers/trantor_t130b/T130.MPD) · [T130-XT-IRQ3.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/drivers/trantor_t130b/T130-XT-IRQ3.INF) · [T130-XT.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/drivers/trantor_t130b/T130-XT.INF) | Adaptec's driver, unchanged; install files edited by us | Adaptec's own T130B driver with install files for an XT | Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart. Use `T130-XT-IRQ3.INF` with the card jumpered to IRQ 3, or `T130-XT.INF` if no IRQ is free (slower, polled). Put only one of the two INFs beside `T130.MPD` |
| [SD120PPD.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/SD120PPD.MPD) · [120PPD95.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/120PPD95.INF) | Imation's driver, one byte patched by us so it probes only the master drive; install file edited by us | Imation's LS-120 SuperDisk driver for the parallel port, set up for an XT | Change `PORT=0x378` in the INF if your port differs. Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart, choosing *Imation SuperDisk Drive - Parallel Port* |
| [T130ASPI.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/T130ASPI.SYS) · [ASPITST.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/ASPITST.COM) | Ours | DOS SCSI driver (ASPI) for the T130B; runs on an 8088, under 4 KB resident | `DEVICE=C:\T130ASPI.SYS` in a DOS-only boot entry; never in a boot that starts Windows 95 ([README](../dist/t130b_aspi/README.md)) |
| [TMCX.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCX.MPD) · [TMCX.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCX.INF) | Ours | Windows 95 driver for Future Domain TMC-840, 841, 850, 880, 881 and Seagate ST01, ST02 SCSI cards (preview: runs on one real TMC-850) | Control Panel, Add New Hardware, **No**, SCSI controllers, Have Disk; pick your card; restart ([README](../dist/tmc850_st01/README.md)) |
| [TMCASPI.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCASPI.SYS) · [TMCTEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCTEST.EXE) | Ours | DOS SCSI driver (ASPI) for the same cards (preview: runs on one real TMC-850) | `DEVICE=C:\TMCASPI.SYS` in a DOS-only boot entry ([README](../dist/tmc850_st01/README.md)) |
| [WD33X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.MPD) · [WD33X.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.INF) | Ours | Windows 95 driver for WDATXT-FASST, CE-Infosys 3Plus and Maynard 16-bit SCSI cards (preview; emulator only) | [Steps](../dist/wd33c93/README.md#install) |
| [WD33ASPI.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33ASPI.SYS) · [WD33TEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33TEST.EXE) | Ours | DOS SCSI driver (ASPI) for the same three cards (preview; version 1 ran on a real WDATXT-FASST, version 2 in the emulator only) | `DEVICE=C:\WD33ASPI.SYS` in `CONFIG.SYS` |
| [N53CX.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.MPD) · [N53CX.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.INF) | Ours | Windows 95 driver for Rancho RT1000B, Longshine LCS-6821N and Corel LS2000 SCSI cards (emulator only) | [Steps](../dist/n53c400/README.md#install) |
| [N53CASPI.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CASPI.SYS) · [N53CTEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CTEST.EXE) | Ours | DOS SCSI driver (ASPI) for the same three cards, on an 8088 or better (emulator only) | `DEVICE=C:\N53CASPI.SYS` in `CONFIG.SYS` |
| [SCSICACH.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/scsicache/SCSICACH.EXE) | Ours | Lists each SCSI device's read and write cache settings; changes nothing | Run it; it writes `C:\SCSICACH.TXT` |

md5 as downloaded (LF), and in a Windows checkout (CRLF):
`T130-XT-IRQ3.INF` `0b4e1f6f098992e0009a42910c8a7365`, `c052cbf41d81151676da52d8a5afc6c6`;
`T130-XT.INF` `a16b79247f31fedeef3c9f344875394f`, `d025f8b20ab2d446ab820ad8e89cdcdf`.

Detail: [`dist/daynaport/README.md`](../dist/daynaport/README.md), [`drivers/trantor_t130b/README.md`](../drivers/trantor_t130b/README.md), [`dist/ls120_vendor/README.md`](../dist/ls120_vendor/README.md).

## The problem

An XT has an 8-bit bus, one interrupt controller with every line taken, and DMA that reaches only the first megabyte. Windows 95's own storage drivers assume none of that. A storage driver that reads fine but moves bytes wrongly is worse than one that fails, so each piece below was checked by reading data back, not by it installing.

## What we built

| Piece | What it does | Status |
|---|---|---|
| Trantor T130B SCSI card (`drivers/trantor_t130b/`) | Adaptec's own Windows 95 driver (`T130.MPD`), unaltered, with an install file edited for this machine: polling (no interrupt line free), then a variant that uses IRQ 3 | Shipped; real machine |
| Own T130B driver (`T130X.MPD`, `drivers/t130b_mpd/`) | Replaces Trantor's driver so the BlueSCSI network adapter works; uses IRQ 3, but BlueSCSI disk and network waits under 100 us are still polled. A Zip at ID 3 waits on IRQ 3 while it seeks: 13 % more CPU for programs during Zip use ([capture](../docs/captures/2026-12-21_t130x_waits/README.md)). Disk requests of 64 KB since 2026-12-23: large reads 285 -> 410 KB/s ([capture](../docs/captures/2026-12-23_t130x_large_requests/README.md)) | Shipped; real machine |
| LS-120 SuperDisk on the parallel port (`dist/ls120_vendor/`) | The vendor's own driver, with its probe switches set in the install file | Shipped; real machine |
| Parallel-port LS-120 in 86Box | Emulator model of the drive and its parallel-port bridge, merged upstream (86Box PR #8010) | Merged 2026-09-21 |
| MicroSolutions BackPack CD-ROM (`drivers/microsolutions_backpack/`) | Parallel-port CD-ROM drive; reverse-engineered from its DOS driver and modelled in 86Box (PR #8012) | Emulator only; merged |
| XT-IDE CD-ROM DOS driver (`drivers/xtide_cdrom/`) | An ATAPI CD-ROM driver for DOS over an XT-IDE card; kept as reference code | Reference, not ours |
| SCSI cache reader (`SCSICACH.EXE`, `dist/scsicache/`) | Lists each SCSI device's read and write cache settings | Shipped |

### Trantor T130B ([#19](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/19), [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42))

The T130B is an 8-bit ISA SCSI card with no DMA, so the machine's DMA limits cannot affect it ([README](../drivers/trantor_t130b/README.md)). On the real machine, 2026-09-06, Windows 95 drove the whole SCSI chain in protected mode, with the real-mode SCSI drivers removed from `CONFIG.SYS`. All six devices enumerated; media transfers were not tested in that run. The chain on the real machine then:

| ID | Device |
|---|---|
| 0 | Fujitsu magneto-optical drive |
| 1 | Yamaha CD-RW |
| 2 | Nakamichi CD changer |
| 3 | Zip 100 |
| 4 | HP DAT tape |
| 5 | BlueSCSI (see [bluescsi.md](bluescsi.md)); an Iomega Jaz was seen here on 2026-10-21, before the BlueSCSI |
| 6 | UMAX scanner |

(IDs from [the T130B README](../drivers/trantor_t130b/README.md) and [`docs/5160_tuned_config.md`](../docs/5160_tuned_config.md); the Yamaha's ID is from the owner, 2026-12-07; the Jaz's current ID is not recorded. The BlueSCSI was added after the 2026-09-06 run.)

**An interrupt for the card.** Every interrupt line on the XT's single interrupt controller was in use. The 3Com network card ran at "IRQ 9", which on this bus is IRQ 2; a patch to Windows' interrupt handler delivers it, which freed IRQ 3 for the T130B. A 1 MB copy to the Zip took 14.3 s on IRQ 3 against 18.9 s polled ([#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42), 2026-09-27).

### Our own T130B driver (`T130X.MPD`, [#61](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61))

Trantor's driver reads a block the SCSI chip never finished, so short replies arrive as stale bytes; disks never showed it because sectors fill whole blocks. Every network packet from the BlueSCSI was lost. Plan and history: [`docs/t130b_miniport_plan.md`](../docs/t130b_miniport_plan.md).

What `T130X.MPD` does: block transfers only where the length is certain (since 2026-12-17 also the USB dock's sound and printer data, since 2026-12-24 files sent to the BlueSCSI: 1 MB in 11 s, was 98 s, [capture](../docs/captures/2026-12-24_dock_sound_4k/README.md)), byte transfers otherwise; interrupts on IRQ 3 and reselection (a target reconnecting when it has data) for long waits; BlueSCSI and network waits under 100 us are still polled.

- On the real machine, 2026-12-03: short reads exact, writes of 1, 3 and 8 sectors read back exact, first clean network frame answered in 28.8 ms; an empty network poll took about 12 ms where Trantor's driver took about 139 ms ([capture](../docs/captures/2026-12-03_t130x_card/README.md)).
- Frame reads of about 2.9 KB: 10.7-14 ms in block mode against 170-208 ms by byte transfers; about 190 KB/s against about 16 KB/s ([capture](../docs/captures/2026-12-04_blk2_card/README.md)).
- Interrupt and reselection path: tested in 86Box with a target that disconnects. On the real machine the BlueSCSI never disconnects, so that path behaved as before ([captures](../docs/captures/2026-12-04_t130x_stage2_card/)).

Since then, on the real machine: the MO disconnects and reselects ([capture](../docs/captures/2026-12-21_t130x_waits/README.md)), and Zip, Jaz, MO and CD reads on 64 KB requests had all bytes right ([done list](../docs/worklist_done.md)). Since 2026-12-28 it reads SCSI messages longer than one byte whole; on the real machine every device is there as before, and the BlueSCSI and Jaz read and write with no wrong byte ([tests](../docs/captures/2026-12-28_t130b_long_message/README.md)). Not tested: long soak; the other drives with that build.

### DOS SCSI driver for the T130B (`T130ASPI.SYS`)

Trantor's DOS driver (`MA13B.SYS`) serves disks well but sees only LUN 0, and hangs on a reply shorter than asked, which the DaynaPORT sends. `T130ASPI.SYS` is a replacement in 8086 assembly, under 4 KB resident. It reaches every LUN behind one SCSI ID, ends short replies cleanly, and stands aside while Windows 95 runs, so a DOS program left resident cannot drive the card under Windows' own driver.

- On the real machine, 2026-12-11: its test program passed on LUN 0 and LUN 1 of the BlueSCSI; the packet driver on LUN 1 got a DHCP lease at the first attempt and 4 of 4 pings to the router, about 54 ms.
- On an 8088 PC/XT at 4.77 MHz in 86Box, same day: the test program passed on LUN 0 and LUN 1.
- Version 4, on the real machine, 2026-12-31: 32 bits at a time on a 386 or later, 581 KB/s read and 559 written; a read that loses a byte is noticed and done again ([record](../docs/captures/2026-12-31_lost_byte/README.md)).

Not tested: a real 8088 machine, DOS programs other than the packet driver and the test program. [README](../dist/t130b_aspi/README.md).

### Future Domain TMC-840, TMC-850 and Seagate ST01 cards

Two 8-bit cards other people use: Simon's TMC-850 and the ST01 that @Disruptor asked about for mkarcher. Both are now in 86Box's next version ([upstream list](upstream.md#86box)). The TMC-840, 841, 880 and 881 have the ST01's chip with two signals swapped; our drivers notice by themselves, tested on a TMC-840 we modelled ([tests](../docs/captures/2026-12-28_tmc840_86box/README.md)), not on a real one.

- DOS: `TMCASPI.SYS`, one driver for all of them, for CD-ROM drives and other devices the card's BIOS does not run ([README](../drivers/tmc_aspi/README.md)).
- Windows 95: `TMCX.MPD`, our own driver for all of them ([README](../drivers/tmc_mpd/README.md)). In 86Box, on the ST01, it writes 1178-1519 KB/s against 751 for Microsoft's driver, and reads 1274-1328 against 1022-1033 ([tests](../docs/captures/2026-12-29_tmcx_read_speed/README.md)).
- Microsoft's driver is the other choice: Windows 95 has it for the TMC-850, and `ST01MAKE.EXE` makes an ST01 one from the reader's own Windows 95 ([README](../drivers/st01/README.md)).

The DOS driver runs on Simon's real TMC-850: every byte right, reads very roughly 582-716 KB/s, writes 245 (the test program of the day timed too coarsely; corrected 12-31) ([results](../docs/captures/2026-12-28_simon_tmcaspi/README.md)). The Windows driver runs on the same card, version 4 since 12-31; its disk speed there is not measured yet.

### Western Digital WDATXT-FASST, CE-Infosys 3Plus and Maynard cards

Three cards with the WD33C93 chip, one DOS and one Windows 95 driver. Vortex286 ran the DOS driver on real cards on 2027-01-01: it works on the WDATXT-FASST; on the 3Plus no drive was found
([results](../docs/captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)). A drive that ignores the attention signal gives the same in 86Box, and version 2 handles it ([record](../docs/captures/2027-01-01_wd33c93_no_attention/README.md)). Not yet tried on the real 3Plus.

### LS-120 SuperDisk ([#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22))

The vendor's Windows 95 driver probes ports that alias onto the interrupt controller on an XT bus, and the keyboard dies. The fix is to move the driver's switches into the install file so they apply before anyone has to type them ([README](../dist/ls120_vendor/README.md)). One patched byte skips an empty second-device probe: driver start-up went from about 49 s to about 6 s (113 ticks against 891-897).

On the real machine: the drive enumerates, 3.4 MB read back byte-identical by a different driver, 36,735,152 bytes verified at 75-99 KiB/s with the optional `/fe` switch. Not tested: boot with the drive unpowered, the negotiated transfer mode on the Windows path, other drives or bridges.

The 86Box model that came out of it: the parallel-port bridge, the SuperDisk drive type, and later fixes so the vendor drivers run on it ([86Box #8010](https://github.com/86Box/86Box/pull/8010), merged 2026-09-21; follow-ups [#8078](https://github.com/86Box/86Box/pull/8078) and [#8099](https://github.com/86Box/86Box/pull/8099), listed in the [README](../docs/archive/README_2026_12_06.md)).

### BackPack CD-ROM ([#37](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/37))

Two people asked for a second parallel-port bridge: @andrew-hoffman and @JoshRodd. The drive's DOS driver (23,591 instructions) was disassembled and the bridge modelled in 86Box ([#8012](https://github.com/86Box/86Box/pull/8012), merged 2026-09-21; a regression it caused was fixed in #8078). Nothing here ships for the real machine ([notes](../drivers/microsolutions_backpack/README.md)).

### XT-IDE CD-ROM driver and SCSI cache reader

`drivers/xtide_cdrom/` is a DOS CD-ROM driver for ATAPI drives on an XT-IDE card, by @OBattler (86Box's developer) from lpproj's generic driver, contributed by @andrew-hoffman. It was the only working code for the card's data latch that we found, and the reference for the disk driver. Two builds exist and only `xtidecd(1).sys` is correct ([README](../drivers/xtide_cdrom/README.md)). Not tested by us on the real machine.

`SCSICACH.EXE` reads each device's cache page through Windows 95's ASPI layer and never changes a setting ([README](../dist/scsicache/README.md)); example output from the real machine: [`docs/captures/2026-10-21_scsicache/`](../docs/captures/2026-10-21_scsicache/README.md).

## Results

Numbers are quoted above beside each piece, each with its source.

## Try it

- T130B, our drivers: [`dist/t130b/`](../dist/t130b/README.md). Adaptec's own, with our install files: [`drivers/trantor_t130b/`](../drivers/trantor_t130b/README.md).
- LS-120: [`dist/ls120_vendor/`](../dist/ls120_vendor/README.md).
- TMC-850 and Seagate ST01: [`dist/tmc850_st01/`](../dist/tmc850_st01/README.md); source [`drivers/tmc_mpd/`](../drivers/tmc_mpd/README.md) (Windows 95), [`drivers/tmc_aspi/`](../drivers/tmc_aspi/README.md) (DOS); Microsoft's driver for the ST01, [`drivers/st01/`](../drivers/st01/README.md).
- WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit: [`dist/wd33c93/`](../dist/wd33c93/README.md); source [`drivers/wd33_mpd/`](../drivers/wd33_mpd/README.md) (Windows 95), [`drivers/wd33_aspi/`](../drivers/wd33_aspi/README.md) (DOS).
- Rancho RT1000B, Longshine LCS-6821N, Corel LS2000: [`dist/n53c400/`](../dist/n53c400/README.md); source [`drivers/t130b_mpd/`](../drivers/t130b_mpd/README.md) (Windows 95), [`drivers/t130b_aspi/`](../drivers/t130b_aspi/README.md) (DOS), shared with the T130B.
- SCSI cache reader: [`dist/scsicache/`](../dist/scsicache/README.md).

## How it was done

- Run a known-good driver as a control before debugging your own: Adaptec's T130B driver was the control for the XT-IDE miniport ([costing](../docs/scsi_miniport_costing.md)).
- Measure the real SCSI chip on the real machine with small probe programs, and fix the emulator's model until it matches line for line ([plan](../docs/t130b_miniport_plan.md)).
- Read data back with a different driver or on the host, so a symmetric error cannot cancel itself.

## Not done yet / not tested

- CD-RW writing and a long soak under `T130X.MPD`.
- The CD-RW has gone missing on some starts after heavy disk load with trial builds; a power cycle brought it back ([work list](../docs/worklist.md)).
- Any SCSI card other than the T130B under `T130X.MPD`.
- BackPack on the real machine under Windows; the XT-IDE CD-ROM driver on the real machine.

## Links

- Issues: [#19](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/19), [#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22), [#37](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/37), [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42), [#61](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61)
- Related pages: [xtide-driver.md](xtide-driver.md), [bluescsi.md](bluescsi.md), [retired.md](retired.md)
