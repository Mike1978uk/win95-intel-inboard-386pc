# How long the disk drivers hold Windows up, 2026-12-31

5160, idle first (`M8IDLE`), `T130X.MPD` version 8, `XTIDEMP.MPD` `de0af89a`. [`GAPS`](../../../tools/xtsect/README.md) reads the clock for 30 s and counts every gap
over 100 ms while `SGTEST` writes and reads 2 MB, mostly in 64 KB requests. [Output](gaps.txt).

| Disk working | Gaps, two runs | Longest | Total of 30 s |
|---|---|---|---|
| none | 0, 0 | 0 | 0 |
| C:, CompactFlash (`XTIDEMP.MPD`) | 143, 126 | 351, 390 ms | 23.4, 21.6 s |
| G:, BlueSCSI (`T130X.MPD`) | 126, 126 | 871, 580 ms | 22.2, 21.7 s |

- A 64 KB request alone takes about 140 ms on C: (457 KB/s) and 170 ms on G: (380 KB/s), and the processor carries every byte. The total cannot go away without DMA, which
  neither card has here.
- The length of one stop can: cut the request up inside the driver and let Windows run between the pieces. On C: each pause waits for a timer tick (13.7 ms), three to a
  request: estimated 10-20% off the disk's speed ([why, and why a lower limit fails](../2026-12-28_cf_with_network/README.md)). Not built.
- `T130X.MPD` already cuts requests for the network's sake, yet G: has the longest stops. Not explained: look there first.
- `SGTEST` uses the processor itself between requests, so part of the total may be its own turns. Not separated.
