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

## Not tested

- HyperTerminal or another terminal program; COMRADE95 on COM2.
- Throughput and long transfers; receive overrun handling; `PortTransmitChar`.
- Install from an INF (the registry file was used); the DAYNAIOS self-test path on v2.
