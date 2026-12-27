# Printer and serial port on the BlueSCSI USB dock, for DOS (`DOCKDOS.COM`)

**Status:** Tested on an IBM 5160 with an Intel Inboard 386/PC, 2026-12-13. md5 of the file below.

A DOS resident program that adds `LPT2` and `COM2` to a PC with no free ports, through a USB dock on the
BlueSCSI's USB host. `COPY file LPT2` prints on the dock's parallel printer; `COM2` is the dock's serial
port, reached through INT 14h. Resident size 3,568 bytes with both ports.

## Requirements

- BlueSCSI firmware with the dock patches, `print3` or later ([`../../bluescsi/`](../../bluescsi/)).
- A USB dock with a USS720 parallel port and/or an MCT U232 serial port, on the BlueSCSI's USB host.
- A DOS ASPI manager for the T130B: [`T130ASPI.SYS`](../t130b_aspi/) loaded first.
- An 8086 or later.
- **Not for a boot that starts Windows 95** (see Dual boot).

## Install

1. Copy `DOCKDOS.COM` to `C:\`.
2. Run it after `T130ASPI.SYS` is loaded, from `AUTOEXEC.BAT` of a DOS-only entry:
   ```
   DOCKDOS                  ; ID 5, LUN 1, COM2 at 9600 8N1
   DOCKDOS /B:115200        ; keep COM2 at 115200
   DOCKDOS /T:4 /L:2        ; other SCSI ID and LUN
   DOCKDOS /S               ; print the dock's status and exit
   ```
   `/T:n` SCSI ID 0-7 (default 5). `/L:n` LUN 0-7 of the dock (default 1). `/B:baud` COM2 speed, 300-115200.
   Without `/B` COM2 starts at 9600 and `MODE COM2` sets it; `INT 14h AH=0` can only ask for 110-9600, so
   `/B` pins the speed.
3. It reports `LPT2 -> dock printer port` and/or `COM2 -> dock serial port`. A second load is refused.

What it serves:

- **LPT2** (INT 17h, port 1). Bytes collect in a 512-byte buffer sent as one block when full, on a form
  feed, on INT 17h AH=1, or after about two timer ticks idle. The BIOS data area gets 278h.
- **COM2** (INT 14h, port 1). Sent bytes collect in a 256-byte buffer, sent when full, when the port is
  idle, or before a receive or status call. Received bytes are polled while a caller waits, up to the BIOS
  time-out. The BIOS data area gets 2F8h.
- Other printer and serial ports go to the BIOS.

Not served, by design: nothing answers at 278h or 2F8h. A program that writes printer or UART registers
directly gets no dock.

## Dual boot

Do not start Windows 95 with this loaded. One real-mode SCSI driver resident when Windows starts puts the
T130B and every device behind it in MS-DOS compatibility mode. Load the DOS pieces in a DOS-only entry of a
start-up menu, and none in the Windows entry:

```
[MENU]
MENUITEM=WIN,  Windows 95
MENUITEM=DOS,  DOS with the dock ports
MENUDEFAULT=WIN,5

[WIN]
; no DOS drivers

[DOS]
DEVICE=C:\T130ASPI.SYS
```

`AUTOEXEC.BAT` runs `DOCKDOS` only for the DOS entry:

```
@ECHO OFF
IF "%CONFIG%"=="DOS" C:\DOCKDOS.COM /B:115200
```

Leave the DOS entry by restarting, never by running `WIN`. The project's menu is an example:
[`tools/bootmenu/CONFIG.SYS`](../../tools/bootmenu/CONFIG.SYS).

If Windows starts anyway, `DOCKDOS` quits at load when Windows is already running. When loaded earlier it
sees Windows' start broadcast (INT 2Fh 1605h): LPT2 and COM2 pass to the BIOS, its buffer is dropped, one
line is printed, and the SCSI card is not touched until Windows exits (1606h). `T130ASPI.SYS` stands aside
the same way.

Windows counterparts:

- Printer: [`../bsmon/`](../bsmon/), the `DOCK:` print port.
- COM2 for Windows 95: `DOCKCOM.VXD`, source in [`drivers/daynaport/`](../../drivers/daynaport/); not yet in `dist/`.

## Remove

Delete the `DOCKDOS` line from `AUTOEXEC.BAT` and restart. There is no unload.

## Files

| File | Size | md5 |
|---|---|---|
| `DOCKDOS.COM` | 5,619 | `6705e712c3e61a119dbd090835c8b4f9` |

## How it was tested

IBM 5160, Inboard 386/PC, BlueSCSI firmware `print3`, DOS boot with `T130ASPI.SYS`, Targus PAEPR090 dock.

| Test | Result |
|---|---|
| `COPY` of a 1,603-byte text file to `LPT2` (Brother M-1009 on the dock) | All bytes reached the BlueSCSI; printed after the printer was power-cycled, nothing lost |
| Idle send, 45 bytes with no form feed | In the BlueSCSI queue before the next command |
| Short page to `LPT2`, printer out of paper | Status 63h (paper out); no wedge of the dock's USB queue |
| `COM2` send, `ECHO` of 62 bytes at 115200 | PC end received the 62 bytes exactly |
| `COM2` receive, `COPY COM2 file` from a PC sending one line | Line received, 0 overruns |
| `MODE COM2:96,N,8,1` with `/B:115200` | Speed stayed 115200 |
| Second load | Refused |

Not tested: terminal programs on INT 14h; programs that drive the UART or printer registers directly (not
served); other docks; a real 8088; Windows started with it resident (the guard is read from the source, not
run). The Brother M-1009 faults after going off line until power-cycled; this is the printer, not the port.

## Source and history

Source: [`drivers/dockdos/`](../../drivers/dockdos/). The project's own code; no third-party code in it.
Card results: [`docs/captures/2026-12-13_dockdos_card/`](../../docs/captures/2026-12-13_dockdos_card/README.md),
[`docs/captures/2026-12-13_dockdos_com2_card/`](../../docs/captures/2026-12-13_dockdos_com2_card/README.md).
Plan: [`docs/dock_ports_dos_and_com2_plan.md`](../../docs/dock_ports_dos_and_com2_plan.md). Pairing rule:
[`docs/dos_windows_driver_pairing.md`](../../docs/dos_windows_driver_pairing.md). Issue #50.
