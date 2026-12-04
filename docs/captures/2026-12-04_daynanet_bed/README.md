# DAYNANET on the bed, 2026-12-04

Bed `vm_5160_dbg`, DaynaPORT model on the T130B, ID 5 LUN 0. DAYNANET.VXD 8,409 B (CRC CDC3BBF8).

- `DNTEST net`: stage 17, NDIS status 0, block mode 1, MAC 00:80:19:0F:D4:A2, loaded 13.3 s into boot.
- DHCP over the DaynaPORT: 10.0.3.15/24, gateway 10.0.3.2 (`ip.txt`, WINIPCFG /BATCH); 3C509B 10.0.2.15.
- `PING -n 4 10.0.3.2`: 4/4 replies, 20, 6, 6, 6 ms.
- Devnode: driver bound to `Enum\SCSI\DAYNA___SCSI/LINK_______2\...` by hand (`move.reg`); the
  root devnode the Network panel made is disabled. On a root devnode the adapter starts before the bus scan.
- Not working: Windows restart hangs at shutdown with DAYNANET loaded (black screen or "shutting down"),
  twice; a hard reset then boots cleanly. Not looked at yet.
