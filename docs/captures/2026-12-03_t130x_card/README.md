# T130X.MPD stage 1 on the 5160 (2026-12-03, #61)

Card switched with `T130X_ON.REG` (node `SCSIAdapter\0001`, `Polling=1`); `T130X_OFF.REG` restores `T130.MPD`.
BlueSCSI ID 5 (disk LUN 0, DaynaPORT LUN 1).

- `C400PRB_t130x.TXT` (`C400PRB 1 5 0`): every short read exact - READ CAPACITY 8 bytes, MODE SENSE 196/188 bytes,
  READ into 1024 gives 512 and leaves the rest untouched. Same commands through `T130.MPD`: `../2026-12-03_c400_card/`.
- `WRTEST 1 5 0 2097000`: 1, 3 and 8 sector writes read back exact; 12-byte MODE SELECT OK; the 12 sectors saved first
  and restored, checked same. PASS.
- `DAYNAPRB_t130x.TXT` (`DAYNAPRB 1 5 1 -arp 192.168.68.1 -src 192.168.68.64 -s 3`): **ARP reply from the router after
  28.8 ms** - the first clean frame. Empty poll ~12 ms per READ (T130.MPD: ~139 ms).
