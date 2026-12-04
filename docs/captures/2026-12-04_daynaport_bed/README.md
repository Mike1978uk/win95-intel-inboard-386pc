# DaynaPORT+ bed model with DAYNAIOS.VXD, 2026-12-04

Fork `auto-irq9` + `src/network/net_daynaport.c` (unpriced `86box_auto/build`, clean MINGW64 build), bed
`vm_5160_dbg` with CD-ROM 5 replaced by `net_02_card = daynaport_plus` (SLiRP) at SCSI 0:05; config before the
change kept as `86box.cfg.pre_dayna`. `DAYNAIOS.VXD` CRC32 C10BA0B2, `DNTEST.EXE` 841A5884, boot 393:

```
4 devices from IOS:
  DCB C1010F94 bus 1 ID 0 LUN 0 type 00  XT-IDE  86B_HD00
  DCB C10110CC bus 1 ID 3 LUN 0 type 00  IOMEGA  ZIP 100
  DCB C101127C bus 1 ID 5 LUN 0 type 03  Dayna   SCSI/Link
  DCB C1010228 bus 1 ID 6 LUN 0 type 00  86Box   86B_HD01
using DCB C101127C
MAC read: IOR 0 SRB 01 SCSI 00 xfer 18, 6659 us, sense 00/00/00
  MAC 00:80:19:0F:D4:A2
first READ: IOR 0 SRB 12 SCSI 00 xfer 128, 14041 us, sense 00/00/00
  header 00 00 00 00 00 00
20 READs, mean 30413 us, worst 82901 us
```

- Same statuses as the card (`../2026-12-04_daynaios_card/`): MAC SRB 01, empty block READ SRB 12h with 128 bytes.
  LUN 0 on its own ID here, LUN 1 on the card: both routes the driver must cover.
- Bed timings are not measurements.
- First boot with the device: Win95 stops at New Hardware Found (Unknown Device) until answered; "Do not install
  a driver" was chosen. The NDIS INF installs through the same dialog.
