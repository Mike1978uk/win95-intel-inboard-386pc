# mTCP NetDrive on the card, 2026-12-13

DOS boot (DOSNET) with `DEVICE=C:\DPTEST\NETDRIVE.SYS` after `T130ASPI.SYS`; mTCP NetDrive 2026-10-10
(http://www.brutman.com/mTCP/mTCP_NetDrive.html) on the DaynaPORT packet driver (`DPL.COM` at 0x61), the BlueSCSI's
DaynaPORT on the dock's wired Ethernet. Server on the PC (`netdrive_windows_amd64.exe serve -port 2002`), image
`tools/netdrive/images/scratch16.dsk` (16 MB FAT16, made by the server). Plan: `docs/netdrive_5160_plan.md`.
Batch: `ND.BAT`; output `NDOUT.TXT`.

## Results

- `DHCP.EXE` over the DaynaPORT: lease at the first attempt, 192.168.68.71.
- `NETDRIVE CONNECT 192.168.68.70:2002 scratch16.dsk D:`: connected as D: (the driver's first letter).
- PC -> 5160: `PCTO5160.TXT` (97 bytes, put in the image on the PC) copied and typed correctly.
- 5160 -> PC: `NETDRIVE.EXE` (48,722 bytes) copied to `D:\TOPC.EXE`; read back out of the image on the PC,
  md5 608af699... equal to the original.
- Session: 132 blocks in, 100 out, 3 retries; server latency 36 ms. `NETDRIVE.SYS` 8,784 bytes resident.

## Not tested

- Speed (no timing taken), large files, the 3Com at 0x60, read-ahead and write-size options (`-mra`, `-mws`).
- `PING.EXE` options: it takes `-count`, not `-c`; the batch's ping did not run.
