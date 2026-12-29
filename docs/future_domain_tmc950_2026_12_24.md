# Future Domain TMC-950: Simon's SCSI card, and what a Windows driver for it needs

Simon's IBM 5150 (Inboard 386/PC) loads `DCAM950.EXE` for his Future Domain card, so its chip is most likely a
TMC-950. Vortex (VOGONS, 2026-12-24): that chip is on the cards sold as TMC-850, and the Seagate ST01 is its close relative.

## The hardware

From `FD8XX.C` / `FD8XX.H`, NT 3.51 DDK, `DDK\SRC\STORAGE\MINIPORT\FD8XX`
([disc](https://archive.org/details/ntddk-351); Microsoft and Future Domain copyright: read for facts, no code taken).

| Item | Value |
|---|---|
| Access | memory, an 8 KB area. No DMA, no I/O ports |
| Control (write) and status (read) | base + 1C00h |
| SCSI data | base + 1E00h, a 512-byte window, one register |
| Interrupt | optional, 5 by default |

- **Handshake:** the card holds the bus until the drive is ready, but only for one memory refresh period. A drive slower
  than that puts the card a byte ahead ("dribbling drive"). The sample asks for the first 16 bytes of a block one at a
  time, and the last one.
- **Copying** is a byte at a time in the sample, and requests already go to 64 KB.

## Compared with our T130B driver

Same SCSI logic, different card: no FIFO blocks and no I/O ports. What could carry over is the driver frame, disconnect
handling, waits by interrupt, and wider moves (not known to work on this chip).

## What makes `fd8xx.mpd` start or not (read from the Windows 95 file, 2026-12-27)

Windows 95a `fd8xx.mpd`, 8,352 bytes, 1995-07-11, disassembled. Nothing run.

- **The BIOS plays no part in finding the card.** The test is on the card itself: 255 bytes of the data window (base + 1E00h) must
  read the same, then a changed value written there must read back the same at 254 of them. The bus has to be idle.
- **If Windows has given the card an address, only that address is tested.** Without one it tries C8000, CA000, CE000, DE000,
  E8000 and EA000. A wrong address stops it finding the card, but does not log "Init Failure" (tried 12-27).
- **Interrupt:** with an address but no interrupt set, the driver polls. `SCSI.INF` offers both (`FDC8BitIRQ`, `FDC8BitPoll`).
  Its interrupt list is 3, 4, 5, 10, 11, 12, 14, 15; a 5150 has only the first three.
- `SCSI.INF` also sets `DontLoadIfConflict`: a resource conflict may keep the driver from loading.
- **Host ID 7** unless Windows sets another, so a drive on ID 7 would clash.
- **Order of drives:** reversed when the first 64 bytes of the BIOS hold `IBM F1 BIOS`. The v8.5 BIOS in
  `roms/machines/pcxtbios_25/IMAGES/TMC850M.BIN` does.

**Simon's "Init Failure", reproduced 2026-12-27:** `inbrdpc.sys` missing from `[SafeList]` in `C:\WINDOWS\IOS.INI`. Windows then refuses every driver of this
kind ([how to](ios_safelist_howto.md)). One line added puts C: in 32-bit mode in a copy of their machine
([capture](captures/2026-12-27_simon_init_failure/README.md)). Our published image lacks the line. The earlier leads (address, interrupt, conflict) were
not the cause there: a wrong address still logs "Init Success". To be confirmed on Simon's PC.

## BIOS versions and jumpers (Vortex, VOGONS, 2026-12-27)

His knowledge, not checked here except where stated.

- Best BIOS: 8.2, though the error code at 40:74 is never updated. Later ones are an IBM rewrite and take the last KB of
  conventional memory. Support for BIOS before 8.0 may have been dropped at some point.
- Host ID by BIOS: to 5.0 none, no arbitration; 6.0-7.0 ID 6; 8.0 and 8.2 ID 7, with a fault finding devices above ID 4;
  8.4 and 8.5 ID 7, scanning in reverse and starting from ID 6.
- Card addresses C800, CA00, CE00, DE00; IRQ 5 or 3.
- Disk size, from the [TMC-850M User's Guide](https://minuszerodegrees.net/manuals/Future%20Domain/Future%20Domain%20TMC-850M%20-%20User's%20Guide.pdf), 6.1: the BIOS reads
  the drive's capacity and picks 17, 34 or 63 sectors and enough heads to stay under 1,024 cylinders, "to use the entire drive". It also has a zero wait state jumper.
  The disk-size part holds only for BIOS 6.0 and 7.0 (Vortex, 12-28; below).
- **ST01:** the 16 KB BIOS version shows the card twice. Set to C800 it is at C800 and CA00, both scanned, so it is found twice.

More from him, 2026-12-28 ([post](https://www.vogons.org/viewtopic.php?t=112093&start=100)):

- **RAM on the card:** ST01 128 bytes in a 512-byte window; TMC-950 256 in 1,024; TMC-830 1,024. BIOS to 8.2 needs 256.
- **TMC-830** runs with BIOS 8.2 and 8.5 and the Windows 98 driver, though Adaptec says support ended after 7.0.
- **TMC-840, 841:** the ST01's chip on a board made for the TMC-950, with MSG and C/D swapped. Only some versions of BIOS 5.0 support them:
  5.0B, 5.0C and 5.2D by Adaptec's list ([VCF](https://forum.vcfed.org/index.php?threads/future-domain-tmc-840-bios-image.35612/)). [The Retro Web](https://theretroweb.com/expansioncards/s/future-domain-tmc-841)
  has 5.0C, 8 KB, md5 `71d0bbb5c853d1b42e4105813c3a5dbc`. It runs on our 86Box model ([tests](captures/2026-12-28_tmc840_86box/README.md)). Jumpers: CA00 and IRQ 5 by default ([VCF](https://forum.vcfed.org/index.php?threads/future-domain-tmc-840-scsi-help.10057/)).
- **ST01 BIOS:** only 6-byte disk commands, so nothing above 1 GB. Checked in the 3.2 image: no 10-byte command, and an error past block 1FFFFFh.
- **Disk shapes:** BIOS 4.0 and 5.0 always 17 sectors (seen in the 5.0C code: 17, and heads to stay under 1,024 cylinders); 6.0 and 7.0 pick 17, 34 or 63; all go wrong above 127 heads.
  8.2: 63 heads x 32 sectors under 1 GB, 127 x 32 under 2 GB, 255 x 32 under 4 GB, else 255 x 63.
  8.4 and later: 63 x 32 under 1 GB, 127 x 63 under 4 GB, else 254 x 63. Later BIOSes reuse the shape found in the partition table.
- **Disks over 8 GB:** 8.x never checks for more than 1,023 cylinders, so its cylinder count is wrong there. Simon's disk is 36 GB.
- **8.4 and later:** LBA; one BIOS starts up to four cards; no "command posting" any more.

Still open:

- He does not know whether 16-bit or 32-bit moves work on the data window: still open.

## Seagate ST01 (Disruptor asked for mkarcher's card, VOGONS 2026-09-01; owner 2026-12-28)

One Linux driver runs both families ([seagate.c](https://github.com/torvalds/linux/blob/v2.6.12/drivers/scsi/seagate.c), read for facts):

| | TMC-8xx / 950 | ST01 / ST02 |
|---|---|---|
| Control and status | base + 1C00h | base + 1A00h |
| Data window | base + 1E00h | base + 1C00h |
| Host ID it uses | 6 | 7 |
| BIOS signature | several "FUTURE DOMAIN", "IBM F1" | "ST01 v1.7", "SCSI BIOS 2.00", "SEAGATE SCSI BIOS" |

- `fd8xx.mpd` uses the left column, so it cannot drive an ST01: that needs our driver, with the offset and host ID as settings.
- No DMA (Vortex, 12-24); Disruptor's post says there is.
- Research, 12-28: [seagate_st01_research_2026_12_28.md](seagate_st01_research_2026_12_28.md). Enough is known for the model and the driver; NetBSD and FreeBSD
  use 32-bit moves on its data window. The same driver would cover the TMC-840, 841, 880 and 881.
- mkarcher's PC is a turbo XT, which cannot run Windows 95: a DOS driver is what helps there.

## Order (owner agreed 2026-12-27)

1. Get Windows' own `fd8xx.mpd` to start on his machine: his Resources page and jumpers, asked for 12-27.
2. **Done 12-27:** the card is modelled in our 86Box fork. The v8.5 BIOS and `fd8xx.mpd` both find a disk on it and the data is right:
   [captures/2026-12-27_tmc950_bed](captures/2026-12-27_tmc950_bed/README.md). It may be worth offering to 86Box once checked against his card.
3. **Written 12-27, [`FDPROBE`](../tools/fdprobe/README.md), passes on the modelled card; to send to Simon.** One text file back, no disk writes: BIOS version, address, the driver's own card test, 8/16/32-bit moves on the
   data window with times, the interrupt.
4. Our driver, on that bed, then his machine. `fd8xx.mpd` moves all data a byte at a time (`rep movsb` through SCSIPORT), so the gain to be had is
   32-bit moves. His `FDPROBE` report gives both costs: write a driver only if they differ enough. The model shows whether a driver works, not how fast it is on his card.

## Decided 2026-12-27 (owner)

- 86Box gets the card after Simon's `FDPROBE` report, then Vortex is told. It goes without disconnects: those are our own addition and are not in
  86Box, so there is no stall there to fix. That version is on fork branch `tmc950-pr`: on 86Box master of 12-27, `fd8xx.mpd` and `SGTEST` 1 MB pass, no
  wrong bytes (run with our interrupt 9 change added for the test network card). Still to do: the BIOS image offered to 86Box's ROM collection, Settings
  and the owner's hands-on check, the other gates.
- Our own driver goes ahead, with what the T130B driver does, BlueSCSI network included.
- Simon's BIOS is **v8.2** (MSD, 2026-09-30).
- 32-bit moves: Linux's driver for this family has them as a build option (`FAST32`,
  [seagate.c](https://github.com/torvalds/linux/blob/v2.6.12/drivers/scsi/seagate.c)). It does not say which cards were tried.

## Simon's card, FDPROBE report (2026-12-27)

BIOS v8.2 (6,144 bytes, checksum right) at DE00; one disk at ID 1.

| us/byte | Byte | Word | Dword |
|---|---|---|---|
| The window alone | 1.415 | 1.171 | 1.073 |
| Reading the disk | 1.416 | 1.387 | 1.294 |

- Every byte right at all three widths, so 32-bit moves work on a real card: 9 % less time than bytes from the disk.
- The disk disconnects and its data is right after it. The interrupt test says nothing: request line 5 was already up before it (20 -> 20).
- Device Manager: DE000-DFFFF, interrupt 5, no conflicts. So the address was not the fault; the safe-list line is the lead. Sent to Simon 2026-12-27.
- Their Windows 3.11 driver (Future/CAM 1.01.01) finds the card but reports interrupt 00 and does not load.

The 1 KB of RAM and a run without our interrupt 9 change: done 12-27. A start from the card's BIOS works on an AT-class PC 12-28; on an XT it needs a system BIOS that looks for a hard disk, as Simon's Super PC BIOS does; IBM's 1986 one does not (docs/captures/2026-12-28_tmc950_gates/README.md). Left before 86Box: a machine without the
card unchanged, the BIOS image offered to the ROM collection, the owner's hands-on check.
