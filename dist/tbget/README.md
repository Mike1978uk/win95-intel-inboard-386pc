# BlueSCSI Toolbox from Windows 95 (`TBGET.EXE`)

**Status:** Tested on the project's IBM 5160, Windows 95, Trantor T130B, 2026-12-07 | md5 `83768da536c3ba3d60494a3c8323d8ca`

Talks to a BlueSCSI v2 through Windows 95's 32-bit ASPI layer (`WNASPI32.DLL`): copies files to and from
its SD card, restarts it, and reads its internet clock. The DOS Toolbox client finds no device from an
MS-DOS Prompt on this machine; this runs under Windows. Source: [`tools/tbget/TBGET.C`](../../tools/tbget/TBGET.C).

## Requirements

- Windows 95 with `WNASPI32.DLL` in `SYSTEM` and a SCSI card driver that ASPI sees.
- BlueSCSI with `EnableToolbox = 1` in `bluescsi.ini`.
- `-reboot`, `-del` and `-time` need this project's firmware patches 0003, 0012 and 0019
  ([`bluescsi/firmware/`](../../bluescsi/firmware/)). Stock firmware answers list, get and put only.

## Use

`ha` is the ASPI host adapter number, `t` the BlueSCSI's SCSI ID (`1 5` on our machine).

```
TBGET ha t                    list the SD card's shared folder
TBGET ha t index file         copy entry `index` to `file`
TBGET ha t -put file name     send `file` to the SD card as `name`
TBGET ha t -reboot            restart the BlueSCSI; it flashes a BlueSCSI_*.bin found on the SD card
TBGET ha t -del name          delete `name` (-delf closes it first if it is a mounted image)
TBGET ha t -time              print the BlueSCSI's internet time
TBGET ha t -settime           the same, then set the Windows clock from it
```

`-time` and `-settime` wait up to two minutes for the BlueSCSI to fetch the time after power-up. To set
the clock at every boot on a PC with no battery clock, add the string value `BSTIME` =
`C:\TBGET.EXE 1 5 -settime` under `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Run`.

Output also goes to `C:\TBGET.TXT`. Exit code 0 on success.

Guide to the clock and the proxy: [`docs/bluescsi_extras_guide.md`](../../docs/bluescsi_extras_guide.md).
