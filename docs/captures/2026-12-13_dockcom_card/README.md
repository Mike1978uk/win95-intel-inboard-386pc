# DOCKCOM.VXD (Windows COM2 on the dock) on the card, 2026-12-13

Windows, boot entry LEAN, firmware `print3`, Targus PAEPR090 dock; UDS10 serial cable on the dock's serial port,
the PC end on the PC's COM2 (both COMrade bridges stopped). Driver `drivers/daynaport/DOCKCOM.ASM`, contract
`docs/dockcom_vcomm_contract.md`. Installed by `DOCKCOM.REG` (`Enum\Root\Ports\0001` with `PORTNAME=COM2`,
`Services\Class\Ports\0001` with `PortDriver=dockcom.vxd`) and a restart. Client `COMTEST.EXE COM2 <s>`
(`drivers/daynaport/comtest.c`), the PC answering from PowerShell.

## Results

- First run (`DAYNAIOS.VXD` v1, md5 21c5bea2...): open 1.2 s, `SetCommState` 115200 8N1, modem status B0h; the PC
  received the 39-byte line exactly; the PC's 35-byte reply read 2 s later; no comm errors; close 0 ms.
- Then the 5160 dropped off the network (no ping on .71 or .62); restarted by the owner. Cause: DAYNAIOS's
  close freed every idle slot of the LUN, so DOCKCOM's unload after the close took DAYNANET's slots with it. The
  DAYNAIOS self-test (DeviceIoControl 3) had the same fault.
- Fixed: close takes a slot count, as open does (API version 2); DOCKCOM closes only through version 2.
  New `DAYNAIOS.VXD` md5 33d4108b..., read back from the card.
- Two runs back to back on v2: both wrote 39 bytes the PC received exactly and read the PC's 32-byte reply in
  1-2 s; no comm errors; the driver unloaded and loaded again between runs; the agent (on the DaynaPORT) answered
  after each.

## Bulk, same day

- 5160 to PC, 16 KB: all 16,423 bytes arrived in 2.4 s (6.7 KB/s, 50 ms poll).
- PC to 5160, 16 KB in one burst: Windows froze (desktop, no mouse or keyboard); power cycle. BlueSCSI
  `lastlog.txt`: no SCSI error; the 5160's sends stop at the freeze, so the host stopped. The 3Com agent
  connected but did not answer. Not explained. Two faults found reading DOCKCOM's receive path, fixed: a short
  1C 43 reply was trusted (stale count could copy past the 512-byte buffer), and an unload while a command was
  out. New `DOCKCOM.VXD` md5 0c6b59d2...
- PC to 5160, 512 bytes, on the fix: no freeze, 512 bytes counted, but the content is wrong past byte ~330:
  bytes 331-343 (`tuvwxyzabcdef`) arrived as `fghijklmnopqr`, the stream then resumed in step; the count
  is right, so 13 bytes were replaced, not repeated. The firmware's ring (`usb_dock.cpp`
  `mct_xfer_cb`/`dock_serial_read`) reads clean. Next, to split firmware from DOCKCOM: the same 512-byte
  burst through `DOCKDOS.COM` in DOS (same firmware path, other 5160 driver); then 2 KB and 8 KB.

## The 512-byte fault is in the BlueSCSI

Same burst in DOS through `DOCKDOS.COM` (`D2B.BAT`, reader `D2RX.COM`; `D2BX_dos512.TXT`): 512 bytes counted,
25 wrong from byte 303. Windows: 13 wrong from byte 331. In both the wrong bytes equal the stream 64 bytes
earlier ('d' for 'r', 'f' for 't'): part of one 64-byte USB packet from the U232's interrupt-IN endpoint (82h,
64 bytes, behind the dock's hub) carries the previous packet's bytes at the same offsets. Two 5160 drivers fail
alike, so the BlueSCSI's USB host receive path (TinyUSB RP2 host, `usb_dock.cpp` `mct_xfer_cb` into `s_srx`)
is the place; short lines (one packet) were always right.

Leads in TinyUSB 0.21 (`src/portable/raspberrypi/rp2040/`): the U232's data endpoint is an interrupt IN on a
hardware interrupt-endpoint slot, completed in `handle_buf_status_isr` -> `rp2usb_xfer_continue(..., buf_id 0)`
-> `bufctrl_sync16` copying from DPRAM in the IRQ; `rp2040_usb.c` itself notes host transfers that "continue on
buf0 (stale)" under RP2040-E4 (E4 workaround off on RP2350). First firmware probe, counters only (no
per-transfer log): packet-length histogram and a count of packets whose first byte repeats the previous
packet's first byte; then a 64-byte burst vs 63.

## Firmware door1-door3 (BlueSCSI)

Builds are told apart by the log's "FW Version" line. Local copies `C:\bs\P2H21_door1/2/3.bin/.uf2`; recovery
`P2H21_print3.uf2`. Card runs door3 (Dec 13 18:44:33), `DAYNAIOS.VXD` v3 (md5 61ebedb9a614a7ecec5fa764a746cc21),
`DOCKCOM.VXD` with the doorbell (md5 998538f56967e61cf7c36fba95d4c109).

- door1 (18:11:56): the U232's data endpoint (82h, interrupt IN, 64 B, behind the dock's hub) read as bulk through
  EPX; a log line per serial burst; dock event flag; every log line timestamped. 512 B: 0 wrong bytes. 2 KB: 1,023
  arrived, all correct - the 1 KB ring was full while DOCKCOM was backed off.
- door2 (18:31:36): receive ring 1 KB to 16 KB.
- door3 (18:44:33): an empty DaynaPORT READ that carries the dock event (header byte 2, bit 40h) is not armed. Before
  it the reply carrying the event was itself armed, so T130X held it to the next ring: 0 bells, 30 polls. Now 22 B
  after 10 s quiet read at once; bells 3, polls 14 in 25 s.
- Bursts (115200, PC sends after 1 s, door3):

| Test | Bytes sent | Arrived | Breaks | Bells | Polls |
|---|---|---|---|---|---|
| 22 B after 10 s quiet | 22 | 22 | 0 | 3 (25 s) | 14 (25 s) |
| 2 KB | 2,048 | 2,048 | 20 (in sequence) | - | - |
| 8 KB | 8,192 | 7,168 | 69 | - | - |
| 16 KB | 16,384 | 13,568 | 94 | - | - |

  Bells and polls were logged for the first row only. The BlueSCSI log shows it received exactly 7,168 and 13,568
  bytes from the U232, in 1,527 and 3,110 packets, about 95% of them 2-6 B. The bytes are lost between the U232 and
  the Pico. Likely cause, not proven: EPX is shared with the ADM8515 and our NAK switch stops a transfer mid-flight
  (TinyUSB hcd: "host stop current transfer, not safe, can be racing"). Next: hardware flow control (U232 CTS/RTS),
  or the interrupt slot back with the stale-buffer cause fixed, or switch EPX only between packets.
- No Windows freeze at 8 or 16 KB with the receive-count guard in DOCKCOM (the earlier 16 KB freeze predates it).
- Flash: TBGET keeps 31 characters of a name, so `BlueSCSI_Pico_2_DaynaPORT_<suffix>.bin` lost its `.bin` and was
  never flashed (the 12-13 print3 flash likely too). One put stopped at 206 KB on an SD write error
  (`SdioCard::writeSector`); the read-back check refused the restart. `bs_flash.ps1` now deletes the old image
  before each put. Windows restarted around one BlueSCSI restart (uptime 11.7 min): unexplained.
- Wired ADM8515 set-up failed once at step 16 on the door1 boot, fine on the next restart.

## Poll back-off

The STATUS poll doubles from 50 ms to 800 ms while nothing is waiting either way, and drops to 50 ms on any
traffic or write (`DOCKCOM.VXD` md5 6e79d3d1...). Card: a line each way, the PC's reply after 4 s quiet read at
once within the back-off; no comm errors; agent up after.

## Not tested

- HyperTerminal or another terminal program; COMRADE95 on COM2.
- Throughput and long transfers; receive overrun handling; `PortTransmitChar`.
- Install from an INF (the registry file was used); the DAYNAIOS self-test path on v2.
