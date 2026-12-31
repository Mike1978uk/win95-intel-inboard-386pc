# Print to the BlueSCSI (`BSMON.DLL`)

**Status:** Tested on an IBM 5160 with an Intel Inboard 386/PC, Windows 95, Trantor T130B, 2026-12-10 to
2026-12-31. md5 of each file below.

A Windows 95 print monitor that adds two printer ports through a BlueSCSI on the SCSI card:

- `BLUESCSI:` sends each job to a network printer. The BlueSCSI converts HP DeskJet 500C output and prints
  it over IPP. If the printer has moved to a new address the BlueSCSI finds it, and a page that cannot be
  printed brings one message (2026-12-27).
- `DOCK:` sends each job to a printer on the parallel port of the USB dock attached to the BlueSCSI. Any
  Windows printer driver works.

Windows only. It needs no DOS driver and loads nothing in `CONFIG.SYS`.

## Requirements

- `WNASPI32.DLL` in `SYSTEM` and a SCSI card driver ASPI sees (the T130B with our driver).
- A BlueSCSI with `EnableToolbox = 1` and firmware with the print patches (0032-0034 for `BLUESCSI:`, 0041 for
  `DOCK:`, 0059-0060 for the ACP45EUZ dock's printer port). The firmware in [`../daynaport/`](../daynaport/) has them all.
- For `BLUESCSI:`, the HP DeskJet 500C driver installed: the board converts DeskJet 500C PCL only.
- For `DOCK:`, a USB dock with a USS720 parallel port, or a USB printer-class port (Prolific PL2305 in the
  Targus ACP45EUZ).

## Install

Copy `BSMON.DLL` and `BSMINST.EXE` to one folder, then:

```
BSMINST                       copy BSMON.DLL to SYSTEM and register the monitor (no restart)
BSMINST -printer "name"       add printer "name" on BLUESCSI: with the DeskJet 500C driver
BSMINST -printer "name" DOCK: "driver"
                              add printer "name" on DOCK: with an installed driver
BSMINST -driver "model" X.DRV register a Win95 UNIDRV minidriver copied from the Win95 CD into this folder
```

The installer writes `C:\BSMINST.TXT`; the monitor logs each job to `C:\BSMON.TXT`. The BlueSCSI is
adapter 1, ID 5 by default: change with DWORD values `Adapter` and `Target` under
`HKLM\System\CurrentControlSet\Control\Print\Monitors\BlueSCSI Port`; `DOCK:` uses LUN `DockLun` (default 1).

## The network printer

Tested with one printer, an Epson ET-2850. The page is sent as PWG raster at 360 dpi, A4, over IPPS to `/ipp/print`, so a printer
that wants another resolution or paper will refuse it. In `bluescsi.ini`:

```
[Print]
Printer = 192.168.1.50      its address, tried first
Printer = ET-2850           or part of its name
```

With no `Printer` line the only printer on the network is used. An address where nothing takes the page is looked up again; that needs
firmware patch 0093. With older firmware `BSMON.DLL` may be unable to tell how a page ended, and says so only in its log.

## Remove

Delete the printers, then `BSMINST -remove`.

## Files

| File | Size | md5 |
|---|---|---|
| `BSMON.DLL` | 36,352 | `2c052b9b171403435bc2e5b85c4ea330` |
| `BSMINST.EXE` | 32,256 | `43b32e6461ec9808f0c6f5af98852519` |

## How it was tested

| Machine | Test | Result |
|---|---|---|
| IBM 5160, Inboard 386/PC, 2026-12-10 | WordPad text page on `BLUESCSI:` to an Epson ET-2850; colour test page | printed |
| same | printer off | failed job in under 100 s |
| same, 2026-12-27 | printer moved to a new address since it was set up | found and printed; Windows told 16 s after sending |
| same, 2026-12-27 | printer off | one message, 15 s after sending ([picture](../../docs/captures/2026-12-27_dock_tests/printer_off_message.png)) |
| same, 2026-12-31 | this `BSMON.DLL`: printer at a new address again; printer off | WordPad page printed, taken 14 s after sending; one message |
| same, 2026-12-11 | WordPad job on `DOCK:` through the Epson FX-80 driver to a Brother M-1009 | reached the printer; the printer's error lamp lit on the driver's opening codes (the printer, not the port) |
| same, 2026-12-17/18 | WordPad text page on `DOCK:` (Generic / Text Only) through a Targus ACP45EUZ to a Brother M-1109 | clean page, all 2,653 bytes; no paper: waits, resumes when loaded |
| same, 2026-12-17 | `DOCK:` job with the dock unplugged | one message, job dropped, no retry |
| same, 2026-12-24 (this build, asks the dock for room less often) | WordPad page of 40 numbered lines on `DOCK:` (Generic / Text Only) through the ACP45EUZ to a Brother dot matrix | all 2,688 bytes; 40 lines on paper, none missing |

Not tested: other printers; other SCSI cards; stock BlueSCSI firmware; long jobs.

Limits: a `BLUESCSI:` job counts as printed once the printer has taken the page; a jam after that is not seen.
There is no bidirectional status.

## Source and history

Source and build notes: [`drivers/bsmon/`](../../drivers/bsmon/README.md). Build commands, from the source headers
(Open Watcom):

```
wcc386 -bt=nt -bd -os -s BSMON.C
wlink @BSMON.LNK
wcl386 -bt=nt -l=nt -os -s -fe=BSMINST.EXE BSMINST.C winspool.lib
```
 Dock route:
[`docs/dock_serial_parallel_2026_12_11.md`](../../docs/dock_serial_parallel_2026_12_11.md). Write-up:
[BlueSCSI](../../features/bluescsi.md).
