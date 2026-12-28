# Serial port tester for Windows 95 (`COMTEST.EXE`)

**Status:** Tested on an IBM 5160, Windows 95, on the USB dock's serial port, 2026-12-13. md5 below.

Opens a COM port, sends one line, then reads for a set time and reports every read: bytes, timing and the
port's error flags. Written to test the dock's COM2 (`DOCKCOM.VXD`), it works on any Win32 COM port.

## Requirements

Windows 95 or later, any 386. A second machine or terminal on the other end of the cable to answer.

## Use

```
COMTEST [port] [seconds] [send] [baud]
```

- `port` default `COM2`; `seconds` to read, default 20; `baud` default 115200, 8N1.
- `send` > 0: after the line, send that many bytes of a-z pattern and report totals only (a throughput test).
- Output goes to the console and to `C:\WINDOWS\TEMP\COMTEST.TXT`, so it can be run detached.

## Remove

Delete the file.

## Files

| File | Size | md5 |
|---|---|---|
| `COMTEST.EXE` | 5120 | `c2fd2edd42c1dba6dee270e7a8df1692` |

Source: `drivers/daynaport/comtest.c` (mingw32, no C library). The build command is not recorded.

## How it was tested

On the 5160 under Windows 95 against `DOCKCOM.VXD` on COM2, the PC's COM2 answering through a null-modem cable,
2026-12-13 (`docs/captures/2026-12-13_dockcom_card/`): lines each way, 512-byte to 16 KB bursts, the 50 ms to 5 s poll
back-off. The `baud` argument reached the port (`SetCommState 57600`); rates below 115200 are untested on the dock (the far end stayed at 115200).
Not tested on a standard COM port (`SERIAL.VXD`).
