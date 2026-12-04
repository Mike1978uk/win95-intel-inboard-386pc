# DAYNAIOS.VXD first run on the 5160, 2026-12-04

`drivers/daynaport/DAYNAIOS.VXD` (5,775 B, CRC32 C10BA0B2) in `SYSTEM\IOSUBSYS`, boot 603, T130X `8202A7B1...`.
`C:\DNTEST.EXE` (5,632 B, CRC32 841A5884) through the V9x agent:

```
5 devices from IOS:
  DCB C1010FF8 bus 1 ID 0 LUN 0 type 00  XT-IDE  TRANSCEND
  DCB C1010558 bus 1 ID 3 LUN 0 type 00  IOMEGA  ZIP 100
  DCB C1013E68 bus 1 ID 4 LUN 0 type 01  HP      C1537A
  DCB C1013F98 bus 1 ID 5 LUN 0 type 00  BLUESCSIHARDDRIVE
  DCB C10140D0 bus 1 ID 5 LUN 1 type 03  Dayna   SCSI/Link
using DCB C10140D0
MAC read: IOR 0 SRB 01 SCSI 00 xfer 18, 3224 us, sense 00/00/00
  MAC 00:80:19:8B:9E:8F
first READ: IOR 0 SRB 12 SCSI 00 xfer 128, 3819 us, sense 00/00/00
  header 00 00 00 00 00 00
20 READs, mean 8310 us, worst 90092 us
```

- Ring 0 reaches the DaynaPORT through `IOR_SCSI_PASS_THROUGH` and T130X. The boot was normal.
- A short READ ends SRB 12h (data over/underrun) with IOR 0 and the true length: the NDIS driver counts that as success.
- One empty block READ, 3.8 ms here, includes the DeviceIoControl round trip and a 4 KB copy each way. The 20-READ mean
  is pulled up by one 90 ms outlier; the probe should report a median next time.
