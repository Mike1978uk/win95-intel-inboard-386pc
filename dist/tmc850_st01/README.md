# SCSI drivers for Future Domain TMC-840, 841, 850, 880, 881 and Seagate ST01, ST02 cards (`TMCX.MPD`, `TMCASPI.SYS`)

**Latest:** Windows driver **version 6**, 2027-01-02; DOS driver **version 7**, 2027-01-02 ([what changed](#versions)).

**Status:** Preview. Both drivers run on a real TMC-850 card, Simon's, 2026-12-28: DOS with every byte compared ([results](../../docs/captures/2026-12-28_simon_tmcaspi/README.md)),
Windows 95 with the Winstone 96 benchmark, version 4 included. All other tests were in 86Box; the latest version of each driver has run only there.
Neither has been tried on a real card of the other kinds.

| Card | Tested |
|---|---|
| Future Domain TMC-850, 850M and others with the TMC-950 chip | Real card (Simon's) and 86Box |
| Future Domain TMC-840 | 86Box, Windows 95 and DOS ([tests](../../docs/captures/2026-12-28_tmc840_86box/README.md)) |
| Future Domain TMC-841, 880, 881 | Not tested; by @Vortex286's account they work as the TMC-840 does |
| Future Domain TMC-830 | Not tested. It has the TMC-850's register addresses by [@Vortex286's account](https://forum.vcfed.org/index.php?threads/analyzing-future-domain-scsi-tmc-830.1258153/), so it should run; pick the TMC-850 family |
| Seagate ST01 | 86Box, Windows 95 and DOS |
| Seagate ST02 | Not tested; the ST01 with a floppy controller added |

8-bit SCSI cards of the 1980s and 90s, with one Windows 95 driver and one DOS driver for all of them. The Windows driver runs disks, CD-ROM drives and other
SCSI devices in 32-bit mode. The DOS driver adds what the card's own BIOS does not run: CD-ROM drives and other devices, for programs that use ASPI.

| | Windows 95 | DOS |
|---|---|---|
| File | `TMCX.MPD`, `TMCX.INF` | `TMCASPI.SYS` |
| Runs on | 386 or better | 8088 or better |
| Cards | Future Domain TMC-850 and others with the TMC-950 chip; TMC-840, 841, 880, 881; Seagate ST01, ST02 | the same |

**Download:** [everything in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/TMC850.ZIP), or single files below.

**Another card?** [Trantor T130B](../t130b/README.md) · [Rancho RT1000B, Longshine LCS-6821N, Corel LS2000](../n53c400/README.md) · [Western Digital WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit](../wd33c93/README.md)

## Requirements

- The card's memory address, set by its jumpers, clear of other cards.
- Which BIOS the card needs, and where to find it: [BIOS versions](BIOS.md).
- ROMs for these cards in 86Box: [`roms/`](../../roms/README.md#scsi-cards-we-added-to-86box).
- Windows 95 only, on a PC that loads a driver of its own in `CONFIG.SYS` (an Intel Inboard, for example): that driver's name must be in `IOS.INI`
  ([how to](../../docs/ios_safelist_howto.md)). Without it Windows refuses every 32-bit disk driver.

**Have a backup.** The Windows driver has run on one real card so far; try it on a disk you can lose.
**No tape backups with it yet:** tape drives are not tested. A drive that keeps the bus longer than Windows allows is still reset.

**Have an older copy?** Check its size and md5 under [Versions](#versions), and take the latest.

## Install

**Windows 95**

1. Copy `TMCX.MPD` and `TMCX.INF` to a folder or floppy.
2. Control Panel, Add New Hardware, No, SCSI controllers, Have Disk, that folder; pick your card from the list:
   Future Domain TMC-850 family, Future Domain TMC-840/841/880/881, or Seagate ST01/ST02. All three install the same driver.
3. Windows suggests a memory range. Leave it, unless another card uses it: the driver looks for the card itself. To match them later, use Device Manager,
   the card, Resources. An ST01 with a 16 KB BIOS (version 3.x) is 8 KB above its jumper setting: a card at C800 is `CA000-CBFFF`.
4. Restart. Device Manager shows the card without a mark, and its disks are in My Computer.

If Windows already runs the card with Microsoft's `FD8XX.MPD`, remove that entry in Device Manager first.

**DOS**

1. Copy `TMCASPI.SYS` to `C:\`.
2. In `CONFIG.SYS`: `DEVICE=C:\TMCASPI.SYS`. It finds the card itself; `/S:CA00` gives the address if it does not.
3. Restart. It names the card and its address. `TMCTEST 1` reads from the disk on ID 1 and writes nothing.

Load it only for starts that stay in DOS: Windows 95 would run its SCSI disks through it ([details](../../drivers/tmc_aspi/README.md)).

## Remove

Windows: Device Manager, the card, Remove, restart. DOS: take the line out of `CONFIG.SYS`.

## How it was tested

In 86Box, Windows 95 on an XT with an Inboard 386/PC and a 2 GB disk, 2026-12-28 ([Windows tests](../../docs/captures/2026-12-28_tmcx/README.md),
[slow drives](../../docs/captures/2026-12-28_tmcx_slow_drives/README.md),
[DOS tests](../../docs/captures/2026-12-28_tmcaspi/README.md)):

- Both cards, both drivers: 1 MB written, read back in several ways, every byte compared, none wrong.
- Cards made to lose bytes on purpose: noticed, done again, none wrong. Much slower from then on, until the next start. DOS version 6 checks the slow reads too ([test](../../docs/captures/2027-01-02_lost_byte_check/README.md)).
- Windows driver installed with Have Disk, and removed while running.
- A CD-ROM drive on the ST01 under Windows: a 4 MB file came off identical.
- A CD-ROM drive made to take 3 seconds over every read, with a disk on the same card at work: the longest freeze of Windows was 0.45 s. The first version
  froze it for 27.6 s.
- A drive that keeps the bus longer than Windows allows is reset, and the card works on afterwards.
- Drives that open with a long SCSI message, as some do: answered, every byte right.
- **On a real card:** Simon's TMC-950 card under Windows 95, 2026-12-28. Simon calls it fast, and Winstone 96 got past the point where it had stopped
  before. With version 4, 2026-12-31, its graphics test gave 0.41 against 0.40 with the version before. **Its database test stopped once** with the earlier
  version; Windows carried on. The cause is not known.
- The TMC-840, 841, 880 and 881 report two bus signals in each other's place. The drivers notice by themselves; tested in 86Box on a
  TMC-840 with its own BIOS ([tests](../../docs/captures/2026-12-28_tmc840_86box/README.md)), not on a real card. The first versions of 28 December find no drives on them.

**Disks over 1 GB in DOS:** the card's own BIOS runs them, not our driver. Seagate's BIOS 3.2 gives an error past 1 GB (read from its code); Future Domain's 8.5 can go further.
BIOS details: [notes from @Vortex286](../../docs/future_domain_tmc950_2026_12_24.md).

**Not tested:** either driver on a real ST01 or ST02, or on a real TMC-840, 841, 880 or 881; a tape or removable drive (none in the emulator); two of these cards in one PC; Windows 98; a DOS PC at 4.77 MHz.

## Compared with the vendor's driver

| | Ours | Microsoft's |
|---|---|---|
| Future Domain cards | yes | TMC-950 chip; the TMC-840 family not tried |
| Seagate ST01/ST02 | yes | no ([we adapted it](../../drivers/st01/README.md)) |
| Moves data | 32 bits at a time | 8 bits at a time |
| Speed in 86Box, ST01, 64 KB pieces | writes 1178-1519 KB/s, reads 1274-1328 ([12-29](../../docs/captures/2026-12-29_tmcx_read_speed/README.md)) | writes 751 KB/s, reads 1022-1033 |
| A drive that pauses inside a block | found, and the command done again slowly | not checked for, from what we read of it |
| Slow drives let go of the bus while they work | yes | yes |
| A slow drive that keeps the bus | Windows carries on; the card's other drives wait | the same |
| Interrupt | none needed | optional |

On Simon's real TMC-950 card, 32-bit reads took 9 % less time than 8-bit ones in our [DOS test](../../docs/future_domain_tmc950_2026_12_24.md). The driver itself
has not been timed on a card.

## Files

| File | Size | md5 |
|---|---|---|
| `TMCX.MPD` (Windows 95 driver) | 9,216 | `f18e924b44f31027407091918de6ca25` |
| `TMCX.INF` (Windows 95 install file) | 1,333 | `adc1edf1ed587c33aebbb6b857b0aa37` |
| `TMCASPI.SYS` (DOS driver) | 3,340 | `37df9d655d51b91ff68131c863a2b64d` |
| `TMCTEST.EXE` (DOS test; reads unless you add `/WRITE`) | 15,272 | `0b13aff26756b8236f49fa9e2645a7b8` |

## Versions

The links always give the latest. The DOS driver shows its number when it starts, from version 7; the Windows driver in its file properties, from version 6. Older ones: by md5, or by the date in the zip.

| Windows driver, `TMCX.MPD` | Size | md5 starts | What changed |
|---|---|---|---|
| **6, 2027-01-02 (latest)** | 9,216 | `f18e924b` | Windows shows its version: right-click the file, Properties, Version. Otherwise as version 5 ([test](../../docs/captures/2027-01-02_driver_versions/README.md)). 86Box only |
| 5, 2027-01-02 | 8,192 | `93c20103` | A write with too little data no longer spoils the next sector; same speed ([test](../../docs/captures/2027-01-02_short_write/README.md)). 86Box only |
| 4, 2026-12-29 | 8,192 | `8025e375` | Reads about 27% faster in 86Box: it no longer waits for each of the last 16 bytes of a block. Runs on Simon's real TMC-850 (12-31) |
| 3, 2026-12-28 23:06 | 8,192 | `9d12fae6` | Runs the TMC-840, 841, 880 and 881 too |
| 2, 2026-12-28 21:18 | 8,192 | `e0bef030` | Windows no longer freezes while a slow drive works |
| 1, 2026-12-28 19:49 | 6,656 | `e7770420` | First version. Do not use: it freezes Windows while a slow drive works |

| DOS driver, `TMCASPI.SYS` | Size | md5 starts | What changed |
|---|---|---|---|
| **7, 2027-01-02 (latest)** | 3,340 | `37df9d65` | A drive that keeps the bus after a device reset no longer takes every other drive away; a command sent longer than it needs to be is accepted; drives that ignore the attention signal find their LUN; the driver shows its version when it starts ([test](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md)). 86Box only |
| 6, 2027-01-02 | 3,296 | `660eb21f` | A disk read that loses bytes on the slow way is noticed and run again; before, the DOS driver could hand over shifted data. Same speed ([test](../../docs/captures/2027-01-02_lost_byte_check/README.md)). 86Box only |
| 5, 2026-12-31 | 3,138 | `a9f0054b` | Reads 32 bits at a time on a 386 or better; an 8088 or 286 works as before. 86Box only: 1990 KB/s against 1948 ([test](../../docs/captures/2026-12-31_wide_dos_cards/README.md)) |
| 4, 2026-12-29 | 3,086 | `527a2e9f` | Names the TMC-840 family when it starts |
| 3, 2026-12-28 23:06 | 3,053 | `1f014038` | Runs the TMC-840, 841, 880 and 881 too |
| 2, 2026-12-28 21:18 | 3,018 | `e97e7e18` | Answers drives that open with a long SCSI message in time |
| 1, 2026-12-28 19:49 | 3,008 | `97448eff` | First version here |

## Source and thanks

Windows driver: [`drivers/tmc_mpd/`](../../drivers/tmc_mpd/). DOS driver: [`drivers/tmc_aspi/`](../../drivers/tmc_aspi/README.md). The chip:
[our notes](../../docs/future_domain_tmc950_2026_12_24.md), with @Vortex286 and @Disruptor on [VOGONS](https://www.vogons.org/viewtopic.php?p=1465088#p1465088).
In 86Box's next version: [TMC-850M](https://github.com/86Box/86Box/pull/10604), [ST01](https://github.com/86Box/86Box/pull/10608), [TMC-840](https://github.com/86Box/86Box/pull/10626).
MIT licence, like the rest of our own work.
