# BlueSCSI print port for Windows 95 (`BSMON.DLL`)

**Status:** Tested on the project's IBM 5160, Windows 95, Trantor T130B, 2026-12-10: one text page from
WordPad reached the Epson ET-2850.

A port monitor that adds a `BLUESCSI:` printer port. Each job is collected in a temporary file, then sent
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
BSMINST -remove               unregister the monitor (delete the printer first)
```

The installer writes its result to `C:\BSMINST.TXT`; the monitor logs each job to `C:\BSMON.TXT`.
The BlueSCSI's adapter and SCSI ID default to `1 5`; change them with DWORD values `Adapter` and `Target`
under `HKLM\System\CurrentControlSet\Control\Print\Monitors\BlueSCSI Port`.

## Limits

- The job counts as printed once it is on the SD card; a printer fault shows only in the card's `log.txt`
  (`FAILED.PCL`/`FAILED.PWG`), not in the print dialog.
- No bidirectional status; `ReadPort` is not supported.

Build: see the header of [`BSMON.C`](BSMON.C) and [`BSMINST.C`](BSMINST.C) (Open Watcom).
