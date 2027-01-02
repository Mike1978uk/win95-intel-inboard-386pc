# SCSI drivers for the Trantor T130B card (`T130X.MPD`, `T130ASPI.SYS`)

**Latest:** Windows driver **version 11**, 2027-01-02; DOS driver **version 6**, 2027-01-02 ([versions](#versions)).
**Please update if you use an older DOS version:** it can, rarely, read a byte short and not say so ([details](../../docs/captures/2026-12-31_lost_byte/README.md)).

**Status:** Shipped. Both run on a real T130B, in an IBM 5160 with an Intel Inboard 386/PC, where the Windows driver is in daily use.

**Download:** [everything in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/T130B.ZIP), or single files below.

**Another card?** [Rancho RT1000B, Longshine LCS-6821N, Corel LS2000](../n53c400/README.md) · [Future Domain TMC-840 to 881, Seagate ST01/ST02](../tmc850_st01/README.md) · [Western Digital WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit](../wd33c93/README.md)

An 8-bit ISA SCSI card with NCR's 53C400 chip, sold by Trantor and later Adaptec, with one Windows 95 driver and one DOS driver. Cards that have the same chip in a
window of memory, the Rancho RT1000B, Longshine LCS-6821N and Corel LS2000, have [drivers of their own](../n53c400/README.md).

| | Windows 95 | DOS |
|---|---|---|
| Files | [`T130X.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD), [`T130X.INF`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) | [`T130ASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/T130ASPI.SYS), test: [`ASPITST.COM`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/ASPITST.COM) |
| Runs on | 386 or better | 8088 or better |
| What it runs | disks, CD-ROM drives and other SCSI devices, in 32-bit mode | CD-ROM drives and other devices, for programs that use ASPI. Disks stay with the card's BIOS |
| Interrupt | IRQ 3 | none used |
| Card's ports | 340h, 240h, 350h or 250h | 340h, or the one given with `/P:` |

A [BlueSCSI](../../features/bluescsi.md) on this card also gives the PC [a network adapter](../daynaport/README.md), [USB cards as drives](../usbcards/README.md),
[printing](../bsmon/README.md) and [sound](../docksnd/README.md).

## Requirements

- A Trantor or Adaptec T130B. For Windows, its jumper on IRQ 3 and that interrupt free (COM2 uses it on most PCs).
- On a PC that loads a driver of its own in `CONFIG.SYS` (an Intel Inboard, for example), that driver's name must be in `IOS.INI`
  ([how to](../../docs/ios_safelist_howto.md)). Without it Windows refuses every 32-bit disk driver.

**Have a backup.** We have run it on one card, ours.

## Install

**Windows 95**

1. Copy `T130X.MPD` and `T130X.INF` to a folder or floppy.
2. Control Panel, Add New Hardware, No, SCSI controllers, Have Disk, that folder.
3. Restart. Device Manager shows the card without a mark, and its disks are in My Computer.

**DOS**

1. Copy `T130ASPI.SYS` to `C:\`.
2. In `CONFIG.SYS`: `DEVICE=C:\T130ASPI.SYS`, or `DEVICE=C:\T130ASPI.SYS /P:350` for a card at 350h.
3. Restart. It says where it found the card. `ASPITST` lists the devices and tests reading; it writes nothing.

Load it only for starts that stay in DOS: Windows 95 would run its SCSI disks through it ([details](../t130b_aspi/README.md#windows-95)).

## Remove

Windows: Device Manager, the card, Remove, restart. DOS: take the line out of `CONFIG.SYS`.

## How it was tested

On the real card, every byte compared:

- Windows 95: large reads 403-417 KB/s from a BlueSCSI disk ([test](../../docs/captures/2026-12-23_t130x_large_requests/README.md)). Zip, Jaz, magneto-optical and CD reads were right too.
- Latest versions: DOS, [400 rounds of 32 KB written and read back, all right, 18 short reads caught](../../docs/captures/2026-12-31_lost_byte/README.md); Windows, 12 MB read, all right.
- Versions 8 and 3: [BlueSCSI disk written and read without a wrong byte, all seven devices answer, DOS network over the same card](../../docs/captures/2026-12-31_t130b_drivers/README.md).
- DOS: [all seven devices and all five discs of a CD changer answer](../../docs/captures/2026-12-28_dos_visit/README.md). It also runs on an 8088 XT in 86Box.

**Not tested:** any other T130B, a real 8088, writing CDs, tape drives.

**In 86Box:** the DOS driver works from version 3, on an 8088 XT and an Inboard 386 ([test](../../docs/captures/2026-12-31_t130b_drivers/README.md)). Version 2 fails there. Our changes to the T130B model are merged into 86Box's next version
([#10841](https://github.com/86Box/86Box/pull/10841), 2027-01-01); Windows 95 with this driver and with Trantor's was tested with them.

## Compared with the vendor's driver

| | Ours | Trantor / Adaptec |
|---|---|---|
| Windows 95 | `T130X.MPD` | [`T130.MPD`](../../drivers/trantor_t130b/README.md) |
| Replies shorter than asked | exact | the end of the reply is old data; a BlueSCSI network adapter does not work |
| Drives that let go of the bus while they seek | yes, on IRQ 3 | not looked at |
| DOS | `T130ASPI.SYS`, about 3 KB resident | `MA13B.SYS` |
| Several devices behind one SCSI ID | yes | the first only |
| Replies shorter than asked, in DOS | exact | hangs |

Stay with Adaptec's Windows driver if you only have disks and it works for you: it has years of real use behind it, and it can run without an interrupt, which ours cannot.

## Files

| File | Size | md5 |
|---|---|---|
| `T130X.MPD` | 15,872 | `0663fffd55094c6d197f2d8f97900905` |
| `T130X.INF` | 1,351 | `cf28606dc1b670a81a4a0e2b99c029b3` |
| `T130ASPI.SYS` | 4,182 | `3b29da64baedf6ef5e5968bcd0750d8f` |
| `ASPITST.COM` | 9,482 | `9ca1d8b25c5738fecc7d861971fc5772` |

## Versions

| Windows driver, `T130X.MPD` | Size | md5 starts | What changed |
|---|---|---|---|
| **11, 2027-01-02 (latest)** | 15,872 | `0663fffd` | Windows shows its version: right-click the file, Properties, Version. Otherwise as version 10 ([test](../../docs/captures/2027-01-02_driver_versions/README.md)) |
| 10, 2027-01-02 | 14,848 | `399ab310` | A write with too little data no longer spoils the next sector ([test](../../docs/captures/2027-01-02_short_write/README.md)); SCSI carries on after a bus reset during network use |
| 9, 2026-12-31 | 14,336 | `c5143a99` | 32 bits at a time where the card allows it; a disk read that loses a byte is done again |
| 8, 2026-12-31 | 13,312 | `b74328df` | Block transfers no longer stop early in standard 86Box; fewer card resets while writing |
| 7, 2026-12-28 | 13,312 | `81ac0137` | Devices that open with a long SCSI message work |
| 6, 2026-12-28 | 13,312 | `7dfab616` | Long disk requests give the network a turn |
| 5, 2026-12-24 | 11,776 | `37be00c4` | Files to a BlueSCSI go in blocks: 1 MB in 11 s, was 98 s |
| 4, 2026-12-23 | 11,776 | `dff6a738` | 64 KB disk requests: large reads about 44% faster |
| 3, 2026-12-21 | 11,776 | `e201082a` | A Zip waits on the interrupt while it seeks |
| 2, 2026-12-17 | 10,240 | `cd1e2d1a` | Sound for a USB dock goes in blocks |
| 1, 2026-12-05 | 10,240 | `e7a789fd` | First version here |

| DOS driver, `T130ASPI.SYS` | Size | md5 starts | What changed |
|---|---|---|---|
| **6, 2027-01-02 (latest)** | 4,182 | `3b29da64` | With the card's own BIOS in use, a program that runs from the timer could hang the PC; now it is told "busy" ([test](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md)). Drives that ignore the attention signal find their LUN; the driver shows its version when it starts |
| 5, 2027-01-02 | 4,031 | `9ae5631a` | A write with too little data no longer spoils the next sector ([test](../../docs/captures/2027-01-02_short_write/README.md)) |
| 4, 2026-12-31 | 4,016 | `8d6dc092` | A disk read that loses a byte is done again; 32 bits at a time on a 386 or later: reads 445 to 581 KB/s, writes 434 to 559 |
| 3, 2026-12-31 | 3,470 | `d8301ab9` | Works in standard 86Box; a drive that holds the bus after a reset is let go |
| 2, 2026-12-28 | 3,396 | `ef773b4b` | Devices that open with a long SCSI message work |
| 1, 2026-12-11 | 3,350 | `b166b203` | First version |

## Source and thanks

Windows: [`drivers/t130b_mpd/`](../../drivers/t130b_mpd/README.md). DOS: [`drivers/t130b_aspi/`](../../drivers/t130b_aspi/README.md); more on it in [its own page](../t130b_aspi/README.md).
Written with the help of an LLM, Claude Code. MIT licence, like the rest of our own work.
