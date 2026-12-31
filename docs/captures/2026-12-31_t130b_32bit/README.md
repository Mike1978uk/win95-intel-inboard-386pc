# The T130B takes 32-bit reads, 2026-12-31

5160, plain DOS, BlueSCSI disk, reading only. The published DOS driver with one change: `rep insd` for reads of 8 sectors or more
([change](test_driver.diff)); shorter ones stay on 16-bit reads. [Output](dos_5160_32bit.txt).

| Driver | Read |
|---|---|
| Published version 3, same morning ([output](../2026-12-31_t130b_drivers/dos_5160.txt)) | 445 KB/s |
| 32-bit test | **586, 586 KB/s** (+32%) |

- The card answers at `base+6` and `+7` as at `+4`: eight single reads (16-bit) gave the same bytes as one 8-sector read (32-bit); odd starts and lengths right.
- 86Box answers at `+4` and `+5` only, so a bed cannot test this until its T130B is changed.
- Part of the gain is the loop: the published driver reads word by word with `in`/`stosw`, the test one uses a string instruction. Not separated.
- Writes and Windows followed the same day, with a fault that is older than this change: [a lost byte](../2026-12-31_lost_byte/README.md).
- The Yamaha CD-RW (ID 1) did not answer from the first device list on, before any 32-bit read, and is missing in Windows with the published driver too.
  It was there at the start before. Cause not known.
