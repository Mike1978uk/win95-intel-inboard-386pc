# BlueSCSI print port for Windows 95 (`BSMON.DLL`)

**Status:** Preview, tested on the project's IBM 5160, Windows 95, Trantor T130B, 2026-12-10 to 2026-12-27.
To install it, use [`dist/bsmon/`](../../dist/bsmon/README.md); this folder is the source.

A port monitor that adds two printer ports, `BLUESCSI:` (network printer) and `DOCK:` (printer on the USB dock).

`DOCK:` (tested 2026-12-11) streams each job to a printer on the USB dock's parallel port: the BlueSCSI
queues it (firmware patch 0041, command `1Ch 46h` on the DaynaPORT LUN) and feeds the printer through the
dock's USS720. Any Windows printer driver works. With no dock one message says so and the job is
dropped: print it again (2026-12-17 build; the spooler would retry every 5 s for ever). A printer that takes nothing for 20 s
brings a Retry/Cancel message: Retry carries on, Cancel drops the rest. A WordPad
job through the Epson FX-80 driver reached a Brother M-1009; the printer itself stopped with its error lamp
on the driver's opening codes, which is the printer, not the port.

`BLUESCSI:` is described below. Each job is collected in a temporary file, then sent
to the BlueSCSI's SD card as `PRINT.PCL` through Windows 95's 32-bit ASPI layer (`WNASPI32.DLL`), with the
Toolbox commands `TBGET -put` uses. The card's firmware (patch 0032) converts it and prints it over IPP. If
the card is still busy with an earlier job, the monitor waits up to 10 minutes.

## Requirements

- `WNASPI32.DLL` in `SYSTEM` and a SCSI card driver ASPI sees.
- BlueSCSI with `EnableToolbox = 1` and this project's firmware through 0034 ([`bluescsi/firmware/`](../../bluescsi/firmware/)).
- The HP DeskJet 500C driver installed: the card converts DeskJet 500C PCL only.

## Install

Copy `BSMON.DLL` and `BSMINST.EXE` to one folder, then:

```
BSMINST                       copy BSMON.DLL to SYSTEM and register the monitor (no restart)
BSMINST -printer "name"       add printer `name` on BLUESCSI: with the DeskJet 500C driver
BSMINST -printer "name" DOCK: "driver"
                              add printer `name` on DOCK: with an installed driver
BSMINST -driver "model" X.DRV register a Win95 UNIDRV minidriver copied from the Win95 CD into this
                              folder (e.g. "Epson FX-80" EPSON9.DRV, "Generic / Text Only" TTY.DRV)
BSMINST -remove               unregister the monitor (delete the printer first)
```

The installer writes its result to `C:\BSMINST.TXT`; the monitor logs each job to `C:\BSMON.TXT`.
The BlueSCSI's adapter and SCSI ID default to `1 5`; change them with DWORD values `Adapter` and `Target`
under `HKLM\System\CurrentControlSet\Control\Print\Monitors\BlueSCSI Port`; `DOCK:` uses LUN
`DockLun` (default 1, the DaynaPORT). The spooler keeps `BSMON.DLL` open: to replace it, copy the new one
in as `BSMON.NEW` and rename it through `WININIT.INI` at the next restart.

## Limits

- The job stays in the queue until the BlueSCSI has sent it or given up (5 minutes at most), read from the files it
  leaves: `PRINTED.PWG`, `FAILED.PCL` or `FAILED.PWG`. The printer having taken the page is not proof of paper: a jam after that is not seen.
- No bidirectional status; `ReadPort` is not supported.

Build: see the header of [`BSMON.C`](BSMON.C) and [`BSMINST.C`](BSMINST.C) (Open Watcom).
