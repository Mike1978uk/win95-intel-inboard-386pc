# BlueSCSI Toolbox from Windows 95 and DOS (`TBGET.EXE`, `TBGETD.EXE`)

**Latest:** `TBGET.EXE` version 2, 2026-12-31; `TBGETD.EXE` version 2, 2026-12-31

**Status:** Tested on the project's IBM 5160, Trantor T130B. On 2026-12-31 version 2 of both listed the SD card and copied
files from it and to it, each compared with the original. `TBGET.EXE` also did `-del`, `-flash` and `-reboot`; `TBGETD.EXE` version 2 has not done those.

| File | For | md5 |
|---|---|---|
| `TBGET.EXE` | Windows 95 | `c7312ca5c95d0ebe68eee6c2a522e8f8` |
| `TBGETD.EXE` | DOS, 8088 or later, with an ASPI driver | `6fe8c493d8ba8c38785049f36b759e04` |

Talks to a BlueSCSI v2 through Windows 95's 32-bit ASPI layer (`WNASPI32.DLL`), or a DOS ASPI driver: copies files to and from
its SD card, restarts it, and reads its internet clock. The DOS Toolbox client finds no device from an
MS-DOS Prompt on this machine; `TBGET.EXE` runs under Windows, `TBGETD.EXE` in DOS without Windows. Source: [`tools/tbget/TBGET.C`](../../tools/tbget/TBGET.C).

## Versions

| File | Version | Date | Size | md5 | Change |
|---|---|---|---|---|---|
| `TBGET.EXE` | 2 | 2026-12-31 | 38,912 | `c7312ca5c95d0ebe68eee6c2a522e8f8` | Waits for a slow reply instead of giving up after 5 seconds, which most likely caused a blue screen in `APIX` ([record](../../docs/captures/2026-12-31_apix_crash/README.md)). A copy that stops early returns exit code 1 |
| `TBGET.EXE` | 1 | 2026-12-24 | 38,912 | not kept here | First with `-flash` |
| `TBGETD.EXE` | 2 | 2026-12-31 | 22,932 | `6fe8c493d8ba8c38785049f36b759e04` | Waits for a slow reply, as `TBGET.EXE` does |
| `TBGETD.EXE` | 1 | 2026-12-24 | 22,524 | `1d23624d12fc988c08a8281d6e581291` | First with `-flash` |

If `TBGET` says it is still waiting, leave it: do not end it or close its window.

## Requirements

- Windows 95 with `WNASPI32.DLL` in `SYSTEM` and a SCSI card driver that ASPI sees.
- DOS: the SCSI card's ASPI driver in `CONFIG.SYS` (`T130ASPI.SYS` here).
- BlueSCSI with `EnableToolbox = 1` in `bluescsi.ini`.
- `-reboot`, `-del` and `-time` need this project's firmware patches 0003, 0012 and 0019
  ([`bluescsi/firmware/`](../../bluescsi/firmware/)), `-flash` needs 0088. Stock firmware answers list, get and put only.

## Install

Copy `TBGET.EXE` to the Windows 95 machine (the examples use `C:\`), or `TBGETD.EXE` for DOS.

## Remove

Delete the file and `C:\TBGET.TXT`. If you added the `BSTIME` value (below), delete it. (Not tested.)

## Use

`ha` is the ASPI host adapter number, `t` the BlueSCSI's SCSI ID (`1 5` on our machine).

```
TBGET ha t                    list the SD card's shared folder
TBGET ha t index file         copy entry `index` to `file`
TBGET ha t -put file name     send `file` to the SD card as `name`
TBGET ha t -flash file        send new firmware; the BlueSCSI checks it and refuses a wrong or damaged file
TBGET ha t -reboot            restart the BlueSCSI; it flashes a BlueSCSI_*.bin found on the SD card
TBGET ha t -del name          delete `name` (-delf closes it first if it is a mounted image)
TBGET ha t -time              print the BlueSCSI's internet time
TBGET ha t -settime           the same, then set the Windows clock from it
```

`TBGETD` takes the same words except `-time` and `-settime`; the adapter is `0` on our machine. After `-flash`, use
`-reboot`. If the network runs through the BlueSCSI, restart the PC afterwards in DOS. Sending 1 MB took 11 s in Windows
(`T130X.MPD` of 2026-12-24) and 50 s in DOS ([results](../../docs/captures/2026-12-24_dock_sound_4k/README.md)).

`-time` and `-settime` wait up to two minutes for the BlueSCSI to fetch the time after power-up. To set
the clock at every boot on a PC with no battery clock, add the string value `BSTIME` =
`C:\TBGET.EXE 1 5 -settime` under `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Run`.

Output also goes to `C:\TBGET.TXT`. Exit code 0 on success.

Guide to the clock and the proxy: [`docs/bluescsi_extras_guide.md`](../../docs/bluescsi_extras_guide.md).
