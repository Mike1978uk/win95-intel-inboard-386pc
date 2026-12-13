# DOCKCOM.VXD (Windows COM2 on the dock) on the card, 2026-12-13

Windows, boot entry LEAN, firmware `print3`, Targus ACP45EUZ dock; UDS10 serial cable on the dock's serial port,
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

## Poll back-off

The STATUS poll doubles from 50 ms to 800 ms while nothing is waiting either way, and drops to 50 ms on any
traffic or write (`DOCKCOM.VXD` md5 6e79d3d1...). Card: a line each way, the PC's reply after 4 s quiet read at
once within the back-off; no comm errors; agent up after.

## Not tested

- HyperTerminal or another terminal program; COMRADE95 on COM2.
- Throughput and long transfers; receive overrun handling; `PortTransmitChar`.
- Install from an INF (the registry file was used); the DAYNAIOS self-test path on v2.
