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

## Open

- A firmware-side print loop (or the USS720's bulk FIFO) instead of three SCSI commands per byte.
- Windows ports: COM2 and LPT2 drivers on these commands; receive and status changes through the
  DaynaPORT READ's doorbell, so nothing polls.
- A 512-byte Toolbox put stalled once mid-block (`scsi_accel_rp2040_finishRead timeout`, 15 bytes short);
  the same signature once at boot. Intermittent, predates the dock code.
