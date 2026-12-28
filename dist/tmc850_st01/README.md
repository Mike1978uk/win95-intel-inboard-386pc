# SCSI drivers for Future Domain TMC-850 and Seagate ST01/ST02 cards (`TMCX.MPD`, `TMCASPI.SYS`)

**Status:** Preview. DOS driver: works on a real TMC-850 card (Simon's IBM 5150, 2026-12-28, [results](../../docs/captures/2026-12-28_simon_tmcaspi/README.md)). Windows driver: 86Box only, both cards.
Neither has been tried on a real ST01 or ST02.

Two 8-bit SCSI cards of the 1980s and 90s, one Windows 95 driver and one DOS driver for both. The Windows driver runs disks, CD-ROM drives and other
SCSI devices in 32-bit mode. The DOS driver adds what the card's own BIOS does not run: CD-ROM drives and other devices, for programs that use ASPI.

| | Windows 95 | DOS |
|---|---|---|
| File | `TMCX.MPD`, `TMCX.INF` | `TMCASPI.SYS` |
| Runs on | 386 or better | 8088 or better |
| Cards | Future Domain TMC-840, 841, 850, 880, 881 (TMC-950 chip); Seagate ST01, ST02 | the same |

## Requirements

- The card's memory address, set by its jumpers, clear of other cards.
- Windows 95 only, on a PC that loads a driver of its own in `CONFIG.SYS` (an Intel Inboard, for example): that driver's name must be in `IOS.INI`
  ([how to](../../docs/ios_safelist_howto.md)). Without it Windows refuses every 32-bit disk driver.

**Have a backup.** Nobody has run the Windows driver on a real card yet; try it on a disk you can lose.
**No tape backups with it yet:** tape drives are not tested. A drive that keeps the bus longer than Windows allows is still reset.

**Downloaded `TMCX.MPD` on 2026-12-28 and it is 6,656 bytes?** Please take this one. The first version froze Windows while a slow drive worked.

## Install

**Windows 95**

1. Copy `TMCX.MPD` and `TMCX.INF` to a folder or floppy.
2. Control Panel, Add New Hardware, No, SCSI controllers, Have Disk, that folder; pick your card.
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

## Files

| File | Size | md5 |
|---|---|---|
| `TMCX.MPD` (Windows 95 driver) | 8,192 | `e0bef030a841d310523fb9cbc3713c4b` |
| `TMCX.INF` (Windows 95 install file) | 1,254 | `25c6a97c16bb34a0fd1c643c239e629a` |
| `TMCASPI.SYS` (DOS driver) | 3,018 | `e97e7e18da454ed2033ed0cc90367302` |
| `TMCTEST.EXE` (DOS test; reads unless you add `/WRITE`) | 15,256 | `ff312127cd073e216bfed4d826d703f2` |

## Compared with Microsoft's `FD8XX.MPD`

| | Ours | Microsoft's |
|---|---|---|
| Future Domain cards | yes | yes |
| Seagate ST01/ST02 | yes | no ([we adapted it](../../drivers/st01/README.md)) |
| Moves data | 32 bits at a time | 8 bits at a time |
| Speed in 86Box, ST01, 64 KB pieces (first version of ours) | writes 916-919 KB/s, reads 893-1010 | writes 751 KB/s, reads 1022-1033 |
| A drive that pauses inside a block | found, and the command done again slowly | not checked for, from what we read of it |
| Slow drives let go of the bus while they work | yes | yes |
| A slow drive that keeps the bus | Windows carries on; the card's other drives wait | the same |
| Interrupt | none needed | optional |

On Simon's real TMC-950 card, 32-bit reads took 9 % less time than 8-bit ones in our [DOS test](../../docs/future_domain_tmc950_2026_12_24.md). The driver itself
has not been timed on a card.

## How it was tested

In 86Box, Windows 95 on an XT with an Inboard 386/PC and a 2 GB disk, 2026-12-28 ([Windows tests](../../docs/captures/2026-12-28_tmcx/README.md),
[slow drives](../../docs/captures/2026-12-28_tmcx_slow_drives/README.md),
[DOS tests](../../docs/captures/2026-12-28_tmcaspi/README.md)):

- Both cards, both drivers: 1 MB written, read back in several ways, every byte compared, none wrong.
- Cards made to lose bytes on purpose: noticed, done again, none wrong. Much slower from then on, until the next start.
- Windows driver installed with Have Disk, and removed while running.
- A CD-ROM drive on the ST01 under Windows: a 4 MB file came off identical.
- A CD-ROM drive made to take 3 seconds over every read, with a disk on the same card at work: the longest freeze of Windows was 0.45 s. The first version
  froze it for 27.6 s.
- A drive that keeps the bus longer than Windows allows is reset, and the card works on afterwards.
- Drives that open with a long SCSI message, as some do: answered, every byte right.

**Not tested:** the Windows driver on a real card, either driver on a real ST01 or ST02; a tape or removable drive (none in the emulator); two of these cards in one PC; Windows 98; a DOS PC at 4.77 MHz.

## Source and history

Windows driver: [`drivers/tmc_mpd/`](../../drivers/tmc_mpd/). DOS driver: [`drivers/tmc_aspi/`](../../drivers/tmc_aspi/README.md). The chip:
[our notes](../../docs/future_domain_tmc950_2026_12_24.md), with @Vortex286 and @Disruptor on [VOGONS](https://www.vogons.org/viewtopic.php?p=1465088#p1465088).
Both cards are in 86Box's next version: [TMC-850M](https://github.com/86Box/86Box/pull/10604), [ST01](https://github.com/86Box/86Box/pull/10608).
MIT licence, like the rest of our own work.
