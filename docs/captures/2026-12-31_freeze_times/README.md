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
- `T130X.MPD` already cuts every long BlueSCSI request into 16 KB pieces, about 43 ms each. Reading G:, stops were [60-180 ms](g_read_by_length.txt) with almost none of
  10-50: two to four pieces pass before a program runs, so the pauses often let nothing in. Why is not known. The longest stops (593 ms) came with writing.
- The two clocks disagree in that run (8.0 s against 5.2 s of stops), so take the lengths as rough.
- Once, a 4 KB read from G: showed [21.8 s](g_4mb_sgtest.txt), data right. A real stall or a clock misreading: not known.
- The best lever is fewer bus crossings: [32-bit reads](../2026-12-31_t130b_32bit/README.md), +32% in DOS.
- Owner, 12-31: the XT-IDE driver keeps its speed, so its requests are not cut.
- `SGTEST` uses the processor itself between requests, so part of the total may be its own turns. Not separated.
