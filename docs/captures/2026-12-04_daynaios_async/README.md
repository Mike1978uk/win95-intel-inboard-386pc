# DAYNAIOS ring-0 async API, 2026-12-04

`DAYNAIOS.VXD` 6,287 B (CRC32 404C1BA9) adds the ring-0 API (open, submit, close; completion by callback) and
DeviceIoControl 3, which chains N submits, each from the previous one's callback. `DNTEST.EXE` 6,144 B (BBCED81F)
in `C:\V9XREMOTE` (the bed's root directory is full: Win32 82 on a put to `C:\`).

5160, boot 604, `DNTEST -a 100`:

```
MAC read: IOR 0 SRB 01 SCSI 00 xfer 18, 3196 us, sense 00/00/00
first READ: IOR 0 SRB 12 SCSI 00 xfer 128, 3333 us, sense 00/00/00
20 READs, mean 14001 us, worst 223594 us
async: 100 of 100 READs, 0 errors, 12800 bytes, last IOR 0 SRB 12 SCSI 00, 3022 us each
```

Bed `vm_5160_dbg` (DaynaPORT+ model, boot 394), `DNTEST`: async 50 of 50, 0 errors, 6,400 bytes, 2,726 us each;
the DeviceIoControl READs 31,798 us mean.

- Empty block READ through the ring-0 path: 3.02 ms on the card, against 4.06 ms through WNASPI32
  (`../2026-12-04_blk2_card/`). The DeviceIoControl test path costs several times more per READ
  (round trip, allocation, two copies) and is not the driver's path.
- Callbacks resubmitting from completion context work on both, with no slot leak over 100 requests.
