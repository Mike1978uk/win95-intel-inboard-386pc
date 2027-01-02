# Install

Files you can put on a machine. Each folder's README says what was tested, on what and when. Not everything
was: `havedisk-sbpro/` was installed in 86Box only, and `LPT_INBOARD.VXD`, `QIC117_INBOARD.VXD` and the fix in
`post-install-fixes/scsiport_xt_dma/` are untested.

It was written for, and tested on, an IBM 5160 (PC/XT) with an Intel Inboard 386/PC running
Windows 95. Several pieces should work on any Windows 95 machine with the same card; each README
says what was and was not tested.

**Tried one of these? Tell us how it went**, working or not: [open an issue](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/new) naming the file, your machine and CPU, the card and its settings, your Windows or DOS version, and what happened. Every report on a machine other than ours is a test we could not run.

## SCSI cards

One page per group of cards, each with the Windows 95 and the DOS driver, install steps, limits and versions. All in [zips](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/scsi-drivers-2026-12-28) too.
The DOS drivers are ASPI: for CD-ROM drives and other devices the card's BIOS does not run.

| Card | Page | Windows 95 driver | DOS driver | Status |
|---|---|---|---|---|
| **Trantor T130B** | [`t130b/`](t130b/), DOS details in [`t130b_aspi/`](t130b_aspi/) | [`T130X.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) | [`T130ASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/T130ASPI.SYS), 8088 or better | Shipped; both run on a real T130B, ours |
| **Rancho RT1000B, Longshine LCS-6821N, Corel LS2000** | [`n53c400/`](n53c400/) | [`N53CX.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.MPD) | [`N53CASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CASPI.SYS), 8088 or better | Preview; tested in 86Box only |
| **Future Domain TMC-840, 841, 850, 880, 881; Seagate ST01, ST02** | [`tmc850_st01/`](tmc850_st01/) | [`TMCX.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCX.MPD) | [`TMCASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCASPI.SYS), 8088 or better | Preview; both run on a real TMC-850 (Simon's); the TMC-840 and ST01 tested in 86Box only |
| **Western Digital WDATXT-FASST, CE-Infosys 3Plus, Maynard 16-bit** | [`wd33c93/`](wd33c93/) | [`WD33X.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.MPD) | [`WD33ASPI.SYS`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33ASPI.SYS), 8088 or better; the 3Plus and Maynard need a 286 | Preview; DOS driver run on a real WDATXT-FASST; the rest 86Box only |

## Other disks and drives

| What it does | Folder | Status |
|---|---|---|
| **XT-IDE 32-bit disk driver** - the 8-bit XT-IDE / XT-CF card as a fast protected-mode disk (`XTIDEMP.MPD`) | [`xtide_mpd/`](xtide_mpd/) | Shipped; runs the 5160's `C:` drive |
| **LS-120 SuperDisk on the parallel port** - the vendor's driver, set up to install cleanly | [`ls120_vendor/`](ls120_vendor/) | Shipped |
| **SCSI cache settings reader** - lists each SCSI device's read and write cache (`SCSICACH.EXE`, Windows 95) | [`scsicache/`](scsicache/) | Tool |

## BlueSCSI: network, USB, printing and sound

| What it does | Folder | Status |
|---|---|---|
| **Network over SCSI, with a Wi-Fi tray icon** - a BlueSCSI with Wi-Fi as a DaynaPORT network adapter on the T130B, and a taskbar icon showing the Wi-Fi network and signal, with scan and join, sound device, Bluetooth headset and BlueSCSI updates (`DAYNANET.VXD`, `T130X.MPD`, `DNTRAY.EXE`) | [`daynaport/`](daynaport/) | Shipped; tested on the 5160 |
| **USB cards as drives** - a USB card reader on the BlueSCSI gives each card a drive letter, read and write, up to 256 GB (`USBDRV.VXD`) | [`usbcards/`](usbcards/) | Preview; tested on the 5160; firmware in `daynaport/` |
| **Print to the BlueSCSI** - Windows 95 print ports for a network printer and for the USB dock's printer (`BSMON.DLL`) | [`bsmon/`](bsmon/) | Preview; tested on the 5160; firmware in `daynaport/` |
| **Sound through a USB dock, Windows 95** - a second wave-out device (`DOCKSND.DRV`, `DOCKSND.VXD`) | [`docksnd/`](docksnd/) | Preview; tested on the 5160; firmware in `daynaport/` |
| **Printer and serial port on the USB dock, for DOS** - LPT2 and COM2 through a BlueSCSI's USB dock (`DOCKDOS.COM`) | [`dockdos/`](dockdos/) | Tool |
| **BlueSCSI Toolbox for Windows 95 and DOS** - SD card files, firmware update, restart, and the BlueSCSI's internet clock as an RTC for PCs without one (`TBGET.EXE`, `TBGETD.EXE`) | [`tbget/`](tbget/) | Tool |

## Video

| What it does | Folder | Status |
|---|---|---|
| **Mach8 display driver** - ATI Graphics Ultra at 800x600, 256 and 65,536 colours, with DirectDraw and Direct3D (`M8DISP.DRV`) | [`mach8/`](mach8/) | Preview; runs on the 5160 |
| **Painted Desktop** - patterned wallpaper with your colours and text, 38 KB of memory without text (256 colours); any graphics card (`PAINTDSK.EXE`) | [`paintdesk/`](paintdesk/) | Preview; tested on the 5160 |

## Sound and keyboard

| What it does | Folder | Status |
|---|---|---|
| **DirectSound for the Sound Blaster Pro** - plays DirectSound straight to the card instead of through Windows' emulation (`SBDS.VXD`) | [`directsound/`](directsound/) | Shipped; tested on the 5160 |
| **Sound Blaster Pro installer** - installs the SB Pro with the XT-safe sound driver (Have Disk). The tested route is to copy the fixed file from `post-install-fixes/` | [`havedisk-sbpro/`](havedisk-sbpro/) | Installed and played in 86Box; not on a real machine |
| **GlidePoint keypad** - the numeric keypad of the ALPS GlidePoint Keypad (`GPKEY.VXD`) | [`gpkey/`](gpkey/) | Shipped; tested on the 5160 |

## Windows 95 on an XT or an Inboard 386/PC

| What it does | Folder | Status |
|---|---|---|
| **Fixes to Windows' own files** - keyboard, interrupts, DMA, sound, floppy, tape, printer port | [`post-install-fixes/`](post-install-fixes/), listed in [`FIXES.md`](../FIXES.md) | Shipped; XT-class machines |
| **Spare shadow RAM for Windows** - the Inboard's unused ROM-shadow RAM given to Windows (`SHADRAM.VXD`) | [`shadram/`](shadram/) | Shipped; Inboard 386/PC only |
| **CPU cache and double clock from `CONFIG.SYS`** - for an IBM Blue Lightning upgrade CPU on an Inboard (`BLCPU.SYS`) | [`blcpu/`](blcpu/) | Shipped; Inboard 386/PC with a Blue Lightning only |
| **Faster memory refresh** - refreshes memory about 3.5 times less often than IBM's setting, freeing the bus (`REFR64.COM`) | [`refresh/`](refresh/) | Tool |

## Demos

| What it does | Folder |
|---|---|
| **3D and DirectX demos for the Mach8** - the DirectXT demo and cube and triangle tests from DOS; Direct3D and DirectDraw tests under Windows, with what each shows and how to start and stop it | [`demos/`](demos/) |

## Tools for DOS and Windows 95

| What it does | Folder |
|---|---|
| **SCSI BIOS and driver test** - does a DOS SCSI driver get in the way of its card's own BIOS? Reads only (`TICKTEST.EXE`, DOS) | [`ticktest/`](ticktest/) |
| **Stuck DOS session rescue** - ends a DOS session stopped at `Abort, Retry, Fail?` or at a prompt, hidden or not, without a power-off (`DOSEND.EXE`, `DOSEND.VXD`, Windows 95) | [`dosend/`](dosend/) |
| **Remote control agent for DOS** - run programs and copy files on the machine over the network (`V9XAGNT.EXE`) | [`dos-agent/`](dos-agent/) |
| **Internet clock sync** - sets the Windows clock from an SNTP server and stores it in a battery clock (`TIMESYNC.EXE`, Windows 95) | [`timesync/`](timesync/) |
| **Serial port tester** - opens a COM port, sends a line and reports every read, with an optional throughput burst (`COMTEST.EXE`, Windows 95) | [`comtest/`](comtest/) |

## Firmware

| What it does | Where |
|---|---|
| **BlueSCSI v2 firmware with our patches** - network, printing, USB dock, Bluetooth headset, firmware update from the PC ([what it does](../features/bluescsi.md)) | Ready to flash: [`daynaport/`](daynaport/). Patches and notes: [`../bluescsi/`](../bluescsi/) |

## Retired

Drivers that worked and were replaced, and why: [`retired/`](retired/).

---

## Template for a folder here

Every folder's README follows this order, so a reader always finds the same thing in the same place.
Plain-English name first; file names in brackets after it.

```
# <Plain-English name> (<FILE.EXT>)

**Status:** Shipped | Tested on <machine>, <date> | md5 of each file below

<What it does for the user, two or three sentences. No internal names.>

## Requirements
## Install
## Remove
## Files
| File | Size | md5 |
## Compared with the vendor's driver
<Drivers only: what each does and does not do, and when to stay with the vendor's.>
## How it was tested
<What was tested, on what. What was NOT tested.>
## Source and history
Source folder, issue link, write-up link.
```
