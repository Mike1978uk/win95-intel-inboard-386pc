# USB cards as drives in Windows 95 (`USBDRV.VXD`)

A USB card reader on the BlueSCSI's USB port appears in Windows 95 as a drive with its own letter. Windows 95 itself has no USB support here,
and the PC needs none: the BlueSCSI reads the card and the driver passes files over the SCSI cable.

**Made by:** Ours. Idea and design: the project's owner.
**Status:** Preview. Tested on one IBM 5160 with an Intel Inboard 386/PC, a T130B SCSI card and a BlueSCSI v2 (Pico 2 W), with two readers on a USB dock:
[reading](../../docs/captures/2026-12-29_usb_drive/README.md), [writing](../../docs/captures/2026-12-29_usb_write/README.md).

| | |
|---|---|
| Cards read on the 5160 | 16 MB to 256 GB; FAT12, FAT16, FAT32, exFAT |
| Written on the 5160 | one 2 GB exFAT card. FAT16 and FAT32 writes were tested on a PC only |
| Refused | NTFS and Linux cards |
| Speed on the 5160 | about 150 KB/s each way |
| At once | up to four cards in up to three readers |

**Keep a copy of anything you care about.** Writing is new.

## Install

1. Install the network over SCSI from [`daynaport/`](../daynaport/), firmware and tray icon included: one set, from the same day.
2. Copy `USBDRV.VXD` to `C:\WINDOWS\SYSTEM` and restart.

The tray icon does the rest. A card gets the first free letter when it goes in, also when it was in before Windows started. Pull it when the copy
is done, or choose Eject in the tray menu first.

## Good to know

- Windows 95 shows at most 2 GB as the size and free space of a large card; the tray shows the real size.
- Files over 4 GB are listed and do not open. Names with characters outside plain English are not shown as they are.
- Deleted files do not go to the Recycle Bin.
- Explorer takes long over a card with very many folders.
- ScanDisk and Defrag do not work on it, as on any network drive.
- Not tested on the 5160: a card pulled during a write, a locked card, a full card, a plain USB stick, plain DOS.

## Remove

Delete `C:\WINDOWS\SYSTEM\USBDRV.VXD` and restart.

## Files

| File | What it is | md5 |
|---|---|---|
| `USBDRV.VXD` | the driver | `90f3214e0c35be0e61698710eebf37cd` |
| `UWTEST.EXE` | writes and checks random files in a folder of its own: `UWTEST N: 1 40`; speed: `UWTEST N: speed C:\FILE` | `8422add2e3ade27e975fa582207cdc71` |
| `UDTEST.EXE` | `UDTEST slots` lists the cards | `9a30b79c787d83e7a6cf073b31b5da9d` |

Source: [`drivers/usbdrive/`](../../drivers/usbdrive/).
