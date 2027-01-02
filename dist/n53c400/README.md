# SCSI drivers for Rancho RT1000B, Longshine LCS-6821N and Corel LS2000 cards (`N53CX.MPD`, `N53CASPI.SYS`)

**Latest:** Windows driver **version 4**, 2027-01-02; DOS driver **version 4**, 2027-01-02 ([versions](#versions)).

**Status:** Preview, emulator only. Tested in 86Box with all three cards. **Neither driver has run on a real card yet.**

**Download:** [everything in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/N53C400.ZIP), or single files below.

**Another card?** [Trantor T130B](../t130b/README.md) · [Future Domain TMC-840 to 881, Seagate ST01/ST02](../tmc850_st01/README.md) · [Western Digital WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit](../wd33c93/README.md)

8-bit ISA SCSI cards built on NCR's 53C400 chip, with one Windows 95 driver and one DOS driver for all three. It is the chip of the
[Trantor T130B](../t130b/README.md), whose drivers these come from; the T130B is reached through ports, these cards through a 16 KB window of memory.
We found no Windows 95 driver from any of the three makers.

## In an XT (8088)

**These drivers let all three cards work in an 8088 XT.** With the makers' own software they do not, or not fully. All tried in 86Box, none on a real card yet:

| Card | With the maker's software on an 8088 | With ours |
|---|---|---|
| Rancho RT1000B | its DOS driver (1.00) does not load | `N53CASPI.SYS` works |
| Longshine LCS-6821N | its DOS driver (2.1) stops the PC as it loads: it is 286 code | `N53CASPI.SYS` works |
| Corel LS2000 | its BIOS (1.65) stops an IBM XT before DOS starts | works with a [patched BIOS](#a-corel-in-an-ibm-xt), and `N53CASPI.SYS` |

That gives an XT CD-ROM drives and other SCSI devices, about 250 KB/s in the emulator, and it starts DOS from a SCSI disk on the Rancho and the patched Corel.

| | Windows 95 | DOS |
|---|---|---|
| Files | [`N53CX.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.MPD), [`N53CX.INF`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.INF) | [`N53CASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CASPI.SYS), test: [`N53CTEST.EXE`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CTEST.EXE) |
| Runs on | 386 or better | 8088 or better |
| What it runs | disks, CD-ROM drives and other SCSI devices, in 32-bit mode | CD-ROM drives and other devices, for programs that use ASPI. Disks stay with the card's BIOS |
| Interrupt | none used, so any jumper setting will do | none used |
| Addresses it looks at | D800, C800, CC00, D000, D400, DC00, E000, E400 | the same, or the one given with `/S:` |

**Windows Defender may warn.** On 2026-12-30 it called a sister driver, `WD33X.MPD`, "Trojan:Win32/Wacatac.B!ml" on one user's PC. The "!ml" marks a guess by machine
learning, not a known virus. Defender on our PC (definitions 1.469.40.0) finds nothing in this folder. Check the md5 under [Files](#files); built again from the source here,
`WD33X.MPD` comes out the same but for the 4 bytes of its build date and checksum.

## The cards

| | Rancho RT1000B | Longshine LCS-6821N | Corel LS2000 |
|---|---|---|---|
| BIOS used in the tests | 8.10R | 1.04 | 1.65 |
| Largest disk its BIOS handles, [tried in 86Box](../../docs/captures/2026-12-30_n53c_drivers/bios_disk_limits.txt) | 2 GB | 500 MB works, 1 GB does not | 1 GB works, 2 GB does not |
| Starts DOS on an 8088 XT, in 86Box | yes, from its own disk | yes, from floppy; its own disk not proven | with the [patched BIOS](#a-corel-in-an-ibm-xt), from its own disk |

The size limits are the BIOS's, so they hold for DOS and for starting Windows. Windows itself reaches the disk through our driver.

**With an XT-IDE or CF card in the same PC**, the Rancho's and Longshine's BIOSes make the SCSI disk the first one, and the PC tries to start from it.

**On a real XT the Rancho's BIOS may behave differently:** the maker of a [replica card](https://github.com/roberto314/Rancho-RT1000-SCSI-8-Bit) reports that
neither version starts on an 8088 or V20. If you have the real card in an XT, please tell us.

**In 86Box itself** the Rancho stopped at "Starting MS-DOS" (2026-12-30) without corrections of ours. They are now merged into 86Box's next version
([#10841](https://github.com/86Box/86Box/pull/10841), 2027-01-01), tested there with the Rancho starting from its own BIOS. The Longshine and Corel worked before it, tested in DOS.

### A Corel in an IBM XT

The Corel's BIOS waits by watching the PC's clock, but an IBM XT has not started its clock yet when it calls the card, so it waits for ever. **The modified ROM adds XT support:**
it starts the clock first and is otherwise the same; 19 of its 8,192 bytes differ. In 86Box an 8088 XT then starts DOS from a disk on the Corel.

- [`LS2K165X.BIN`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/corel-xt/LS2K165X.BIN): the patched BIOS, ready to write to an 8 KB EPROM.
- [`CORELXT.EXE`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/corel-xt/CORELXT.EXE): makes the same file from a copy of your own ROM: `CORELXT old.bin new.bin`.

Keep the original ROM. The BIOS is Corel's work, version 1.65 of 1991; only the change is ours. Other versions have not been looked at. Without a ROM programmer: take the
ROM out, and `N53CASPI.SYS` still runs CD-ROM drives and other devices, but there are no hard disks in DOS.

## Requirements

- One of these cards. Its memory address, set by jumpers, clear of other cards. Any interrupt setting.
- Windows 95 on a 386 or better; DOS on an 8088 or better.
- On a PC that loads a driver of its own in `CONFIG.SYS` (an Intel Inboard, for example), that driver's name must be in `IOS.INI`
  ([how to](../../docs/ios_safelist_howto.md)). Without it Windows refuses every 32-bit disk driver.
- The Corel in an IBM XT needs the [patched BIOS](#a-corel-in-an-ibm-xt).

## Install

**Have a backup, and try it on a disk you can lose.** These have not run on a real card.

**Windows 95**

1. Copy `N53CX.MPD` and `N53CX.INF` to a folder or floppy.
2. Control Panel, Add New Hardware, No, SCSI controllers, Have Disk, that folder; pick your card by name.
3. Windows suggests a memory range. Leave it, unless another card uses it: the driver looks for the card itself.
4. Restart. Device Manager shows the card without a mark.

**DOS**

1. Copy `N53CASPI.SYS` to `C:\`.
2. In `CONFIG.SYS`: `DEVICE=C:\N53CASPI.SYS`. It names the card and its address. If it does not find the card, add the address: `/S:D800`.
3. Restart. `N53CTEST 0` lists the devices and tests reading on the disk on ID 0. It writes nothing.

With EMM386, keep it off the card's memory: `X=DC00-DFFF` on its line, for a card at DC00, the Rancho's factory setting. Windows 3.x in enhanced mode needs
`EMMEXCLUDE=DC00-DFFF` under `[386Enh]` in `SYSTEM.INI`.
Load the driver only for starts that stay in DOS: Windows 95 would run its SCSI disks through it.
`N53CTEST 0 /WRITE` also writes to the last 256 KB of that disk, checks it, and puts back what was there.

## Remove

Windows: Device Manager, the card, Remove, restart. DOS: take the line out of `CONFIG.SYS`.

## How it was tested

Every byte compared, none wrong ([all results](../../docs/captures/2026-12-30_n53c_drivers/README.md)). These are the emulator's speeds; a real card will be
slower. NCR's data sheet gives 1.2 MB/s for the chip in a 6 MHz AT.

| KB/s | Read | Write |
|---|---|---|
| DOS, 386, all three cards | 3621 | 3530 |
| DOS, 8088 XT, Rancho and Longshine | 219-254 | 246 |
| Windows 95, 486-class XT, 64 KB pieces | 2072-2089 | 1638 |
| For comparison: T130B, our DOS driver, same 386 | 1566 | not timed |

**BlueSCSI:** its [network adapter](../daynaport/README.md) works through `N53CX.MPD`: a 256 KB file each way came back identical, 40-45 KB/s in the emulator.
If Windows says only one instance is allowed, the adapter was set up on another SCSI card before: remove the old entry in Control Panel, Network, and restart.
The BlueSCSI's sound, printing and USB have not been tried on these cards.

**Not tested:** any real card; a SCSI disk in Windows with a card's own BIOS on (the disk runs used the same card without a BIOS; with the Rancho's and Longshine's on, only CD-ROM and network were tried, on an earlier build); tapes and
removable drives; a DOS CD-ROM driver on top; EMM386; removing the Windows driver; Windows 98.

## Compared with the vendor's driver

Run beside ours in 86Box ([output](../../docs/captures/2026-12-30_n53c_drivers/makers_drivers.txt)):

| | Ours | Rancho `RTASPI10.SYS` 1.00 | Longshine `ASPI51D.SYS` 2.1 |
|---|---|---|---|
| Card BIOS | any version tried, or none | 8.20 or later, says Rancho | not said |
| 386, reading | 3621 KB/s | 3770 KB/s | loads; did not finish our test in 90 s |
| 8088 | works | does not load | stops the PC |

On a 286 or better with BIOS 8.20, Rancho's driver is as good as ours for DOS and has years of real use behind it: stay with it if it works for you. Rancho also made drivers
for OS/2 2.0 and NetWare 3.11, and Longshine for NetWare. Corel's own DOS driver, `ASPILS_D.SYS`, is reported to run on an 8088; we have not tried it.
Rancho's and Longshine's packages and Corel's CD-ROM disk hold no Windows 95 driver for these cards.

The makers' packages also have disk, CD-ROM and tape programs, which ours has not.

## Files

| File | Size | md5 |
|---|---|---|
| `N53CX.MPD` | 13,824 | `f8fce8514362659e5c6f153a2e5d7522` |
| `N53CX.INF` | 1,090 | `e66b67ac9e8bda07a4b506195d080fa5` |
| `N53CASPI.SYS` | 4,458 | `38e46c3b4e38ea6f3641da2a6a5310f2` |
| `N53CTEST.EXE` | 19,282 | `342ac1b45ab1bd2de77a38953dbb80aa` |
| `corel-xt/LS2K165X.BIN` | 8,192 | `237762835cdf061c862e18972a6367cd` |
| `corel-xt/CORELXT.EXE` | 13,454 | `a16fcc92354289c54730c640313ae916` |

## Versions

| Driver | Version | Size | md5 starts | What changed | Tested |
|---|---|---|---|---|---|
| `N53CX.MPD` | **4, 2027-01-02 (latest)** | 13,824 | `f8fce851` | Windows shows its version: right-click the file, Properties, Version. Otherwise as version 3 ([test](../../docs/captures/2027-01-02_driver_versions/README.md)) | 86Box only |
| `N53CX.MPD` | 3, 2027-01-02 | 12,800 | `075fa127` | A write with too little data no longer spoils the next sector ([test](../../docs/captures/2027-01-02_short_write/README.md)) | 86Box only |
| `N53CX.MPD` | 2, 2026-12-31 | 12,800 | `d3735492` | Moves data 32 bits at a time. Notices if a byte is lost in a disk read and reads again, a fault seen on a real [T130B](../t130b/README.md), whose code this driver shares ([test](../../docs/captures/2026-12-31_wide_dos_cards/README.md)) | 86Box only |
| `N53CX.MPD` | 1, 2026-12-30 | 12,288 | `5340622a` | First | 86Box only |
| `N53CASPI.SYS` | **4, 2027-01-02 (latest)** | 4,458 | `38e46c3b` | Drives that ignore the attention signal find their LUN; the driver shows its version when it starts ([test](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md)) | 86Box only |
| `N53CASPI.SYS` | 3, 2027-01-02 | 4,417 | `a1c3ee4e` | The same write fix, same speed, on a 386 and an 8088 ([test](../../docs/captures/2027-01-02_short_write/README.md)) | 86Box only |
| `N53CASPI.SYS` | 2, 2026-12-31 | 4,402 | `c2383d32` | Moves data 32 bits at a time on a 386; an 8088 or 286 works as before. Notices if a byte is lost in a disk read and reads again, a fault seen on a real [T130B](../t130b/README.md), whose code this driver shares ([test](../../docs/captures/2026-12-31_wide_dos_cards/README.md)) | 86Box only |
| `N53CASPI.SYS` | 1, 2026-12-30 | 4,191 | `86a114d5` | First | 86Box only |

## Source and thanks

Corel patch: [`drivers/corel_xt/`](../../drivers/corel_xt/CORELXT.C). Windows: [`drivers/t130b_mpd/`](../../drivers/t130b_mpd/README.md), `build.ps1 -Mem -SpcSg -Cut 16`. DOS: [`drivers/t130b_aspi/`](../../drivers/t130b_aspi/README.md).
The register places come from NCR's 53C400 data sheet and Linux's `g_NCR5380.c`; the emulated cards are 86Box's.
Written with the help of an LLM, Claude Code. MIT licence, like the rest of our own work.
