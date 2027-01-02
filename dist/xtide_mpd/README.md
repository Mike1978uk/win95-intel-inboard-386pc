# XT-IDE and XT-CF disk driver for Windows 95 (`XTIDEMP.MPD`)

**Latest:** **version 10**, 2027-01-02. Works with XT-IDE cards in their default "Hi-Speed" setting ([versions](#versions)).
**Made by:** Ours.
**Download:** [everything in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/xtide-driver/XTIDE.ZIP), or the files below. It worked, or it did not?
[Tell us](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues).
**Status:** Shipped. Runs the real 5160's `C:` drive; this build since 2027-01-02. XT-IDE cards have been tried in 86Box only.

The XT-IDE and Lo-tech XT-CF are 8-bit disk cards for IBM PC/XT-class machines. Windows 95 has no
driver for them, so it falls back to the old BIOS for every disk access, in slow "MS-DOS
compatibility mode". This driver lets Windows drive the card itself, in 32-bit protected mode,
like a disk on any later PC.

It waits for the card at the times measured on the real machine instead of polling it constantly,
so the bus stays free for everything else while the card works. Windows can ask for up to 64 KB
in one request, not 4 KB.

## Install

1. On an Intel Inboard 386/PC only: first list `inbrdpc.sys` under `[SafeList]` in `C:\WINDOWS\IOS.INI`
   (see Requirements below).
2. Control Panel, Add New Hardware. Decline the automatic search.
3. Choose SCSI controllers, then Have Disk, and point it at this folder (`XTIDEMP.MPD` and `XTIDEMP.INF`
   together).
4. Restart.
5. Check: Device Manager should list no disk in "MS-DOS compatibility mode".

## Remove

1. Remove the controller in Device Manager.
2. Restart. Windows goes back to the BIOS.

## Requirements

- Windows 95 and a **Lo-tech XT-CF** or an **XT-IDE**, Rev 1 to 4. Rev 2, 3 and 4 work in both settings,
  "Hi-Speed" (the default) and "Compatibility" (`XTIDE rev1` in the XTIDE Universal BIOS). The driver finds out which.
- **Downloaded before 2027-01-02?** Replace it on an XT-IDE in "Hi-Speed": with that one Windows stops while starting
  ([why](../../docs/captures/2027-01-02_xtide_hispeed/README.md)).
- On an Intel Inboard 386/PC only: `inbrdpc.sys` must be listed under `[SafeList]` in
  `C:\WINDOWS\IOS.INI` first, or Windows refuses every driver of this kind
  ([#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17)).

## Files

| File | Size | md5 |
|---|---|---|
| `XTIDEMP.MPD` | 11,776 | `317b64814a22b97bdb2cbd8ce45c8a48` |
| `XTIDEMP.INF` | | `527fd586915ca6db241d4dc15bf5e1ba` |

Byte-identical to the copy on the 5160 (boot 855, 2027-01-02).

## Versions

| Date | Size | md5 | What changed | Tested on |
|---|---|---|---|---|
| **Version 10**, 2027-01-02 (latest) | 11,776 | `317b6481` | Windows shows its version: right-click the file, Properties, Version. Otherwise the same ([test](../../docs/captures/2027-01-02_driver_versions/README.md)) | 5160 with a Lo-tech XT-CF; XT-IDE "Compatibility" in 86Box |
| 2027-01-02 | 10,752 | `d8e73ff5` | XT-IDE cards in "Hi-Speed" | 5160 with a Lo-tech XT-CF; all three card types in 86Box |
| 2026-12-31 | 9,728 | `5fb86f81` | refused commands get a proper SCSI error | 5160 |
| 2026-12-21 | | `de0af89a` | requests up to 64 KB | 5160 |

## How it was tested

On the real 5160 with a Lo-tech XT-CF at port 300h: boots to the desktop, copies byte-identical,
shuts down cleanly. This build: the same speed as the one before (64 KB reads 499 and 504 KB/s, before 500), no wrong byte,
same drives and devices ([results](../../docs/captures/2027-01-02_xtide_hispeed/README.md)). The build before it: a command the driver refuses now gets a proper SCSI error, 4 of 4,
where the answer could be lost before ([capture](../../docs/captures/2026-12-31_apix_crash/README.md)); 1 MB read back
byte-exact in six patterns. And before that: 4.5 MB of system files and a 2 MB written file read back
byte-exact; 64 KB file reads 394 -> 457 KB/s
([capture](../../docs/captures/2026-12-21_xtide_read_cost/README.md)). The two XT-IDE settings were tested in emulation only
([#24](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24)).

**Not tested:** any physical XT-IDE card other than this one XT-CF. If you have one on a Windows 95
machine, please report the result, working or not, on
[#21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21).

## Source and history

Source and the full history of each revision: [`drivers/xtide_mpd/`](../../drivers/xtide_mpd/) and
[`FIXES.md`](../../FIXES.md). The earlier port-driver attempt is under [`../retired/`](../retired/).
Register maps of the three card types: [`docs/xtide_register_maps.md`](../../docs/xtide_register_maps.md).
