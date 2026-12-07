# Internet clock sync (`TIMESYNC.EXE`)

**Status:** Tested on the project's IBM 5160, Windows 95, 2026-12-07 | md5 `454b8f4f76e8c8f03061353f8a7a2c2c`

Asks an SNTP server for the time, sets the Windows clock, then stores it in a battery clock so it
survives power-off. Windows 95 has no time sync of its own. It exits when done; nothing stays resident.
It matters because HTTPS sites check certificate dates, so a wrong clock breaks them.

## Requirements

- Windows 95 with Winsock (any network adapter).
- Optional: a battery clock with a DOS set command. The default is the SmartWatch (DS1315) utility
  `SMWCLOCK.COM` at `C:\CLOCK\SMWCLOCK.COM`.

## Install

1. Copy `TIMESYNC.EXE` anywhere, for example `C:\DAYNA`.
2. Run `TIMESYNC [server [command]]`.
   - `server` defaults to `pool.ntp.org`.
   - `command` stores the time in a battery clock and is run through `COMMAND.COM`. Default:
     `C:\CLOCK\SMWCLOCK.COM C`, used when that file exists. `-` means none.
   - Another clock card: `TIMESYNC pool.ntp.org C:\UTIL\SETCLOCK.EXE /W`, where the second part is your
     clock card's set command.
   - An AT-class PC keeps a CMOS clock that Windows sets itself, so use `-` there.
3. To run at startup, add the string value `TIMESYNC` = `C:\DAYNA\TIMESYNC.EXE` (or wherever it lives)
   under `HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows\CurrentVersion\Run`. At startup it keeps trying
   for two minutes while the network comes up.

The result goes in `TIMESYNC.TXT` beside the program:

```
pool.ntp.org: clock moved 28037 ms (round trip 30 ms); UTC now 2026-12-07 15:32:53
battery clock: C:\CLOCK\SMWCLOCK.COM C
```

## Remove

Delete `TIMESYNC.EXE`, `TIMESYNC.TXT` and the `Run` value.

## Files

| File | Size | md5 |
|---|---|---|
| `TIMESYNC.EXE` | 5,632 B | `454b8f4f76e8c8f03061353f8a7a2c2c` |

SHA-256: `9c554fab0d2a2e50aab3976bbca46b7f7dfc06840facdc356d8fc359cde586ca`. No C runtime.

## How it was tested

On the project's 5160, Windows 95, 2026-12-07. The first run moved the clock 28.0 s (round trip 30 ms,
6.5 s in total). A later run against `time.google.com` moved it 95 ms. The SmartWatch read back with
`SMWCLOCK S` matched within the 3-4 s it takes to run a remote command. `SMWCLOCK C` works from a
Windows 95 DOS box.

Not tested: other clock cards' commands; Windows 98; time zones other than the owner's (it sets UTC with
`SetSystemTime` and Windows applies the zone); servers other than `pool.ntp.org` and `time.google.com`.

## Source and history

Source: [`tools/timesync/`](../../tools/timesync/) (`timesync.c`, `build.ps1`, MSYS2 mingw32 gcc).
The SmartWatch utility `SMWCLOCK` is third-party, in [`references/ds1315_rtc/`](../../references/ds1315_rtc/)
([README](../../references/ds1315_rtc/README.TXT)); it is not copied here.
