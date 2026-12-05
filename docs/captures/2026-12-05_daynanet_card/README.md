# DAYNANET on the 5160, 2026-12-05

Card boot 606. BlueSCSI v2 (Pico 2 W, firmware 0004) on the T130B under T130X.MPD; DaynaPORT ID 5 LUN 1.
DAYNANET.VXD 8,433 B (CRC F80C7721), DAYNAIOS.VXD 6,287 B (404C1BA9).

- Install with no Network panel and no hand-made registry move: DAYNANET.INF (no `CardType=FORCEENUM`)
  in `C:\WINDOWS\INF`, both VxDs beside it, and the SCSI devnode's ConfigFlags set from 40h (failed install)
  to 20h (reinstall) by `reinstall.reg`. At the next boot Windows installed it silently: Class Net,
  Driver `Net\0000`, bound to `MSTCP\0000` (`card_enum_scsi_after.reg`). VxDs then removed from the INF folder.
- `DNTEST net`: stage 17, NDIS status 0, block mode 1, MAC 00:80:19:8B:9E:8F.
- DHCP over WiFi: 192.168.68.71/22, gateway .1; the 3C509B keeps .62 (`ip.txt`).
- Ping from the host PC, 10 x 32 B: DaynaPORT 73-237 ms, average 128 ms; 3C509B 3-6 ms. The DaynaPORT
  figure includes the poll back-off (up to 32 ms per empty READ) and WiFi; it is the baseline for the
  no-polling work.
- Rollback: `card_enum_scsi_before.reg` (also `C:\DAYNA\BEFORE.REG`), then remove `Net\0000`.
