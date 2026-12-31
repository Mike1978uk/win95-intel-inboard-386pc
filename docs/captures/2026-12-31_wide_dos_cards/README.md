# 32-bit moves in the drivers for the Future Domain and Rancho groups, 2026-12-31

86Box only, our build of 2026-12-31. 86Box does not charge for the width of a bus access, so the gain on a 5160 (22 % less time per byte for 32-bit than for 16-bit,
[measured there](../2026-12-20_iochrdy/README.md)) does not show here. These runs show that the drivers are right, not how fast they are on a card.

`TMCTEST` / `N53CTEST` with `/WRITE`, then `ASPITST`. KB/s read / write. All PASS.

| Driver | PC | Before | New |
|---|---|---|---|
| `TMCASPI.SYS` 5, `a9f0054b`, TMC-850M ([output](future_domain_386.txt)) | 386 class | 1948 / 488 | 1990 / 488 |
| same ([output](future_domain_8088.txt)) | 8088 | not run beside it | 116 / 29 |
| `N53CASPI.SYS` 2, `c2383d32`, Rancho ([output](n53c400_dos.txt)) | 386 class | 3951 / 3849 | 4072 / 3977 |
| same | 8088 | not run beside it | 248 / 240 |

## Rancho group, Windows 95

`N53CX.MPD` version 2 (`d3735492`) and version 1 (`5340622a`), each in a copy of the same bed (XT with Inboard, 486-class, card without BIOS, installed with Have Disk), both beds
running at the same time, after `M8IDLE`. `SGTEST D: 4`, KB/s; every byte compared, **0 wrong**.

| | Version 1 ([output](rancho_windows_v1.txt)) | Version 2 ([output](rancho_windows_v2.txt)) |
|---|---|---|
| Read, 64 KB pieces | 1486-1647 | 1789-1883 |
| Read, 24 KB pieces | 2630 | 3400 |
| Read, 4 KB pieces | 1700 | 1633 |
| Written, 64 KB pieces | 1523 | 1399 |

One pass of each; the beds were closed before a second one ended, so small differences mean nothing. [Another run](rancho_windows_v2_first.txt) of version 2 alone also passed.
All are below version 1's 2,072-2,089 of 12-30, with two beds sharing the PC. Noticing a lost byte was tested on the T130B's build of the same source, not on this one.

## Notes

- The DOS drivers look at the processor as they load: 32-bit moves on a 386 or better, 16-bit below.
- `TMCTEST` used to add up single commands timed with the PC's 55 ms clock, which gave 1331 KB/s for one driver and 2329 for the other, the same on every run. It now times
  three seconds of commands as one. Figures from the older `TMCTEST` (md5 `ff312127`) on a fast PC are not to be trusted; on the slow ones they are near.
