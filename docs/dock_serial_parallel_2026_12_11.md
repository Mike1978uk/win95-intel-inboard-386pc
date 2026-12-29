# Dock serial and parallel through the BlueSCSI, 2026-12-11

For #50 (dock plan, `bluescsi/DESIGN.md`). Firmware patch 0039 (`usb_dock.cpp`) and
`tinyusb-0.21-rp2-endpoint-pool.patch`; on the card as `C:\bs\P2H21_dock5` (recovery `P2H21_txwait1.uf2`).

## Route

Serial and parallel ride on the DaynaPORT LUN (ID 5 LUN 1) as vendor command 1Ch subcommands, not new LUNs:
Windows needs no new device nodes, and DAYNAIOS already carries them.

| CDB | Direction | Meaning |
|---|---|---|
| `1C 40` | in, 40 bytes | status: ports present, MSR/LSR/MCR/LCR, baud, queued bytes, parallel registers, counters |
| `1C 41` | out, 8 bytes | serial line: baud (LE), LCR, MCR (DTR bit 0, RTS bit 1, break bit 6), CTS flow |
| `1C 42` | out, up to 512 | serial bytes to send |
| `1C 43` | in | received serial bytes behind a 2-byte count |
| `1C 44` | out, 2 bytes | parallel register, value (0 data, 2 control, 6 ECR) |
| `1C 45` | in, 7 bytes | parallel registers as the USS720 returns them (status first, data at 4) |

Test client: `DNTEST dock [ser baud] [sw text] [sr] [pw reg hex] [pr] [ptest] [pp text]`.

## Results

- All four dock devices enumerate (ADM8515, C-Media, MCT U232, USS720) once TinyUSB's RP2 host endpoint
  pool is 32: every endpoint of every device took one of 16 entries, control endpoints included, and the dock
  needs 16 with the serial driver's endpoints open. Interrupt endpoints still use the hardware's 15 slots.
- USS720 refuses register requests until alternate setting 2 is selected (as Linux does).
- Parallel latch (PS/2 mode, nothing attached): 55, AA, 00, FF written and read back.
- Serial, 115200 8N1, PC COM2 -> UDS10 -> dock: PC to 5160 34 bytes exact; 5160 to PC 26 bytes exact; no overruns.
- Printer (Brother M-1009, dot matrix), hand-driven strobe from DNTEST (data, strobe, wait for BUSY): `TEST`
  printed, status `D8` before and after. A first, longer line stopped after its carriage return with ERROR
  asserted (status `50`) and printed nothing; the owner power-cycled the printer. Cause not found.

## Print queue (firmware `print2`)

`1C 46` hands the BlueSCSI up to 512 bytes of print data, taken whole or refused; the status (`1C 40`, now 52
bytes) reports data waiting, space free (4 KB queue), state and bytes printed. The firmware switches the USS720
to its FIFO mode (ECR 010) and sends 16 bytes at a time down bulk OUT 01, only once the FIFO reads empty, then
back to PS/2 mode: a printer that stops taking data holds only the queue, never the USB pipe the network
shares. `DNTEST dock pf file` sends a file.

- 1,380-byte text file printed whole on the Brother M-1009 in 46 s (the printer's own speed).
- Before `print2` the printer was in error after every dock power-up and took one line, then held BUSY with
  ERROR until restarted; the queue waited it out and resumed. `print2` pulses nInit (printer reset) when the
  port is set up; the next run printed without error.

## Open

- Windows ports: COM2 and LPT2 drivers on these commands; receive and status changes through the
  DaynaPORT READ's doorbell, so nothing polls.
- A 512-byte Toolbox put stalled once mid-block (`scsi_accel_rp2040_finishRead timeout`, 15 bytes short);
  the same signature once at boot. Intermittent, predates the dock code.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 BlueSCSI Control Panel and device modes (owner, 12-11)** - the Pico does each device's protocol work, the 5160 sees only finished SCSI devices: a USB stick or a fast parallel device (Zip, LS-120) as a removable LUN that reports "no medium" when absent or not selected, so plugging and mode changes need no reboot. Modes in `bluescsi.ini` (e.g. parallel = printer or a device), set from one `BLUESCSI.CPL` (Network, Ports, Devices, Card tabs); DNTRAY becomes its tray view. DOS sees the same: LUNs through ASPI, printer and serial through a TSR on INT 17h/14h (programs that write port registers directly cannot be served); loaded only from the DOS boot-menu sections, including a new plain-prompt entry (network up - 3Com now, DaynaPORT DOS driver when it works - and the dock, no agent, keyboard the owner's; `DOSNET` stays for the agent), never on the way into Windows (a real-mode T130B driver forces compatibility mode), and the TSR refuses to stay when Windows starts (INT 2Fh 1605h). After LPT2 and COM2. Network tab, from the Wi-Fi window (owner 12-07): one window with signal and lock, Connect, a list that fills when the scan ends, Pause/Resume, status line; left click on the tray icon opens it. Parallel-port mode (printer/EPP/ECP) goes here too. -> docs/dock_serial_parallel_2026_12_11.md
