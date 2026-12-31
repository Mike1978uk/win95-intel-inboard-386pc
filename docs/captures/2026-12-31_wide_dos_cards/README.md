# 32-bit moves in the DOS drivers for the Future Domain and Rancho groups, 2026-12-31

86Box only, our build of 2026-12-31. 86Box does not charge for the width of a bus access, so the gain on a 5160 (22 % less time per byte for 32-bit than for 16-bit,
[measured there](../2026-12-20_iochrdy/README.md)) does not show here. These runs show that the drivers are right, not how fast they are on a card.

`TMCTEST` / `N53CTEST` with `/WRITE`, then `ASPITST`. KB/s read / write. All PASS.

| Driver | PC | Before | New |
|---|---|---|---|
| `TMCASPI.SYS` 5, `a9f0054b`, TMC-850M ([output](future_domain_386.txt)) | 386 class | 1948 / 488 | 1990 / 488 |
| same ([output](future_domain_8088.txt)) | 8088 | not run beside it | 116 / 29 |
| `N53CASPI.SYS` 2, `c2383d32`, Rancho ([output](n53c400_dos.txt)) | 386 class | 3951 / 3849 | 4072 / 3977 |
| same | 8088 | not run beside it | 248 / 240 |

- The drivers look at the processor as they load: 32-bit moves on a 386 or better, 16-bit below.
- `TMCTEST` used to add up single commands timed with the PC's 55 ms clock, which gave 1331 KB/s for one driver and 2329 for the other, the same on every run. It now times
  three seconds of commands as one. Figures from the older `TMCTEST` (md5 `ff312127`) on a fast PC are not to be trusted; on the slow ones they are near.
