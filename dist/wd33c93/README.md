# SCSI drivers for Western Digital WDATXT-FASST, CE-Infosys 3Plus and Maynard 16-bit cards (`WD33X.MPD`, `WD33ASPI.SYS`)

**Latest:** Windows driver **version 3**, 2027-01-02; DOS driver **version 4**, 2027-01-02 ([versions](#versions)).

**Status:** Preview. Version 1 of the DOS driver runs on a real **WDATXT-FASST** ([results](../../docs/captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md), Vortex286, 2027-01-01).
Versions 1 and 3 run on a real **3Plus** with a BlueSCSI v2 (Vortex286, 2027-01-02). The Maynard, and the Windows driver on any card, have run in 86Box only.

ISA SCSI cards built on Western Digital's WD33C93 chip, with one Windows 95 driver and one DOS driver for all three. The Windows driver runs disks, CD-ROM
drives and other SCSI devices in 32-bit mode. The DOS driver adds what the card's own BIOS does not run: CD-ROM drives and other devices, for programs that
use ASPI.

| | Windows 95 | DOS |
|---|---|---|
| Files | [`WD33X.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.MPD), [`WD33X.INF`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.INF) | [`WD33ASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33ASPI.SYS), test: [`WD33TEST.EXE`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33TEST.EXE) |
| Runs on | 386 or better | WDATXT-FASST: 8088 or better. The other two: 286 or better |
| Memory | | about 4 KB |

**Download:** [everything in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/WD33C93.ZIP), or single files below.

**BlueSCSI on a 3Plus:** put `PhaseChangeDelay=30` under `[SCSI]` in `bluescsi.ini`, or our driver does not find the drive. On the one card tried, 27 was the lowest value that worked;
if yours still fails, go up by 5 or 10, as [BlueSCSI advises for these chips](https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Compatibility). `EnableSCSI2=0` works too, but is slower. The WDATXT-FASST did not need it. [Vortex286's tests](../../docs/captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)

**Another card?** [Trantor T130B](../t130b/README.md) · [Rancho RT1000B, Longshine LCS-6821N, Corel LS2000](../n53c400/README.md) · [Future Domain TMC-840 to 881, Seagate ST01/ST02](../tmc850_st01/README.md)

**Windows Defender may warn.** On 2026-12-30 it called our `WD33X.MPD` "Trojan:Win32/Wacatac.B!ml" on one user's PC. The "!ml" marks a guess by machine
learning, not a known virus. Defender on our PC (definitions 1.469.40.0) finds nothing in it. Check the md5 under [Files](#files); built again from the source here,
`WD33X.MPD` comes out the same but for the 4 bytes of its build date and checksum.

## The cards

| | WDATXT-FASST | CE-Infosys 3Plus | Maynard 16-bit SCSI Adapter |
|---|---|---|---|
| Slot | 8-bit | 16-bit only | 16-bit |
| Ports the drivers look at | 340 (Windows: any of its 16 settings; DOS: others with `/A:`) | 320, 330, 340, 350 | 360, 370 |
| Interrupt | none used | Windows: the one its switches give. DOS: none | none used |
| How data moves, Windows | CPU, a byte at a time or in fast blocks, by its jumpers | card's own 64 KB memory | CPU, a byte at a time |
| How data moves, DOS | the same, or DMA, by its jumpers | card's own memory | CPU, or 16-bit DMA with `/D:` |
| BIOS used in the tests | 3.33 | 3.11 | none |

The best WDATXT-FASST setting for speed is "demand-driven" I/O on W1 (fast blocks).

## Requirements

- One of these cards, its ports clear of other cards. The 3Plus also needs a free interrupt in Windows.
- Windows 95 on a 386 or better. DOS on an 8088 or better for the WDATXT-FASST, a 286 for the other two.
- On a PC that loads a driver of its own in `CONFIG.SYS` (an Intel Inboard, for example), that driver's name must be in `IOS.INI`
  ([how to](../../docs/ios_safelist_howto.md)). Without it Windows refuses every 32-bit disk driver.

## Install

**Have a backup, and try it on a disk you can lose.**

**Windows 95**

1. Copy `WD33X.MPD` and `WD33X.INF` to a folder or floppy.
2. Control Panel, Add New Hardware, No, SCSI controllers, Have Disk, that folder; pick your card by name.
3. Check the ports it suggests against the card's jumpers, and for the 3Plus the interrupt. IRQ 5 is often a sound card's.
4. Restart. Device Manager shows the card without a mark.

**DOS**

1. Copy `WD33ASPI.SYS` to `C:\`.
2. In `CONFIG.SYS`: `DEVICE=C:\WD33ASPI.SYS`. It names the card, its port and how it moves data.
3. Restart. `WD33TEST 0` lists the devices, reads 512 KB from the disk on ID 0 two ways and compares them. It writes nothing.

| Switch | |
|---|---|
| `/A:340` | the card's port, when it is not found |
| `/P` | WDATXT-FASST and 3Plus: the CPU moves every byte, whatever the jumpers say. Slower on the WDATXT-FASST; try it if the usual way gives trouble |
| `/N` | never use the attention signal when selecting a drive. The driver finds out by itself which drives need this; try it if one is still not seen |
| `/D:5` | Maynard: DMA channel, 5 to 7 |

Load it only for starts that stay in DOS: Windows 95 would run its SCSI disks through it.
Use either this driver or the WDATXT-FASST's own `SSTBIO.SYS`, not both: together they can stop DOS. Version 2 says so at start-up and stays out of the way.
`WD33TEST 0 /WRITE` also writes to the last 256 KB of that disk, checks it, and puts back what was there.

## Remove

Windows: Device Manager, the card, Remove, restart. DOS: take the line out of `CONFIG.SYS`.

## If a drive is not seen

Run `WD33TEST 0` and send us all it prints. `nothing (11)` means no drive answers on that ID. Any other code comes with what the chip said (`chip 4A at 10`), which tells us why.

## Limits

- Disks started by the card's own BIOS keep that BIOS's limits, read from its code: WDATXT-FASST 3.33, 1 GB (1,024 cylinders of 64 heads and 32 sectors);
  3Plus 3.11, about 8 GB. DOS runs its disks through the BIOS, not through our driver.
- No synchronous transfers. Drives do not let go of the bus while they work, so the card runs one command at a time.
- The 3Plus DOS driver knows BIOS 3.11 only, and says so if it finds another.
- One card of these kinds in a PC.

## How it was tested

Every byte compared, none wrong ([all results](../../docs/captures/2026-12-30_wd33c93_drivers/README.md)). These are the emulator's speeds; a real card will differ.

| DOS, KB/s | Read | Write |
|---|---|---|
| WDATXT-FASST fast blocks, 386 | 1865 | 1965 |
| WDATXT-FASST fast blocks, 286 AT | 446 | 470 |
| WDATXT-FASST fast blocks, 8088 XT | 109 | 104 |
| WDATXT-FASST DMA 3, 386 | 316 | 316 |
| WDATXT-FASST DMA 3, 8088 XT | 304 | 304 |
| WDATXT-FASST a byte at a time, 386 | 636 | 783 |
| 3Plus, 386 | 608 | 613 |
| Maynard a byte at a time, 386 | 636 | 782 |

| Windows 95, 64 KB pieces, KB/s | Read | Write |
|---|---|---|
| WDATXT-FASST fast blocks, 486-class XT | 2723-2782 | 2023-2031 |
| WDATXT-FASST a byte at a time, same PC | 300-311 | 226 |
| 3Plus, 16 MHz 386 | 431-448 | 353 |
| Maynard, 16 MHz 386 | 199-207 | 196 |

- A drive made to pause every 300 bytes: noticed, done again slowly, no byte wrong, DOS and Windows.
- A CD-ROM on the WDATXT-FASST under Windows: two files identical to the disc.
- Drives that ignore the attention signal: found and read right, DOS on all three cards, Windows on the WDATXT-FASST and 3Plus.

**On a real WDATXT-FASST, DOS, version 1:** reads 213-221 KB/s, writes 218-237, much the same by DMA 3, a byte at a time and fast blocks.

**Not tested:** a real Maynard; the Windows driver on any real card; tapes and removable drives; a DOS CD-ROM driver on top; EMM386; removing the Windows driver; network adapters (DaynaPORT);
Windows 98.

## Compared with the vendor's driver

The WDATXT-FASST's own DOS driver (Columbia Data Products' SST, 1993), same emulated 386, KB/s:

| | Ours, read / write | SST, read / write |
|---|---|---|
| Fast blocks | 1865 / 1965 | 1852 / 1580 |
| A byte at a time | 636 / 783 | 646 / 610 |
| DMA 3 | 316 / 316 | 316 / 316 |
| Requests with room to spare (tapes, some CD-ROM programs), fast blocks | 635 read | 1834 read |
| Short and odd lengths | right | our test failed or hung, so it was timed without them |

SST's package also has disk, tape and CD-ROM programs, which ours has not. We know of no Windows 95 driver for these cards, and have not compared with
CE-Infosys's or Maynard's own.

## Files

| File | Size | md5 |
|---|---|---|
| `WD33X.MPD` | 10,240 | `5d3c66528f1648cd8e600194a7149b15` |
| `WD33X.INF` | 1,473 | `bcc4ac93421e079ae590333199eb4e6b` |
| `WD33ASPI.SYS` | 6,327 | `31786b1b94fb4dea2113591c1c9cbcda` |
| `WD33TEST.EXE` | 19,282 | `1fa0d09edabd9cc361e80499a3c54965` |

## Versions

| Driver | Version | Size | md5 starts | What changed | Tested |
|---|---|---|---|---|---|
| `WD33X.MPD` | **3, 2027-01-02 (latest)** | 10,240 | `5d3c6652` | Windows shows its version: right-click the file, Properties, Version. Otherwise as version 2 ([test](../../docs/captures/2027-01-02_driver_versions/README.md)) | 86Box |
| `WD33X.MPD` | 2, 2027-01-01 | 9,216 | `c98e0150` | Drives that ignore the attention signal work | 86Box |
| `WD33X.MPD` | 1, 2026-12-30 | 8,704 | `e1b6e9bd` | First version | 86Box |
| `WD33ASPI.SYS` | **4, 2027-01-02 (latest)** | 6,327 | `31786b1b` | The driver shows its version when it starts; otherwise as version 3 ([test](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md)) | 86Box, WDATXT-FASST |
| `WD33ASPI.SYS` | 3, 2027-01-02 | 6,315 | `68767617` | A disk read that loses bytes on the slow way is noticed and run again; before, the DOS driver could hand over shifted data. Same speed. `WD33TEST` also tries a write with too little data | A real 3Plus with a BlueSCSI v2; 86Box, [all three cards](../../docs/captures/2027-01-02_lost_byte_check/README.md) |
| `WD33ASPI.SYS` | 2, 2027-01-01 | 6,157 | `adf0c79c` | Drives that ignore the attention signal work; stays out when `SSTBIO.SYS` has the card; `/N`; `WD33TEST` shows what the chip said | 86Box |
| `WD33ASPI.SYS` | 1, 2026-12-30 | 5,480 | `40aab3a7` | First version | 86Box; a real WDATXT-FASST; a real 3Plus with a BlueSCSI v2 |

## Source and thanks

Questions and results: [the VOGONS thread](https://www.vogons.org/viewtopic.php?t=113611).

Windows: [`drivers/wd33_mpd/`](../../drivers/wd33_mpd/README.md). DOS: [`drivers/wd33_aspi/`](../../drivers/wd33_aspi/README.md).
@Vortex286 on [VOGONS](https://www.vogons.org/viewtopic.php?t=112093&start=100) traced the WDATXT-FASST and the 3Plus and shared the notes, the BIOS and the
vendor software these drivers rest on. The Maynard facts come from 86Box's model of it. [Our notes](../../docs/research_wd33c93_cards.md).
Written with the help of an LLM, Claude Code. MIT licence, like the rest of our own work.
