# 53C400 short reads on the T130B, measured through T130.MPD (2026-12-03, #61)

`tools/c400prb/C400PRB.EXE 1 5 0` on the 5160 (BlueSCSI hosted disk, ID 5 LUN 0). Reads only. Each buffer is filled
with A5h first.

| Command | Target sends | Host buffer gets |
|---|---|---|
| READ 1 sector, BufLen 512 | 512 | the sector |
| READ 1 sector, BufLen 1024 | 512 | the sector, then the sector's **last 128 bytes again**, then untouched; HaStat 12h |
| MODE SENSE(10), BufLen 256 | 128 | the 128 bytes, then the same 128 again |
| MODE SENSE(10), BufLen 255 | 128 | the 128 bytes, rest untouched (odd length: T130.MPD uses PIO) |
| READ CAPACITY, BufLen 256 after sector 0 | 8 | sector 0's last 128 bytes; **the 8 bytes never arrive** |
| READ CAPACITY, BufLen 256 after sector 1 | 8 | sector 1's last 128 bytes (zeros) |
| MODE SENSE DBD, BufLen 256 after sector 0 | 120 | sector 0's last 128 bytes; the 120 bytes never arrive |

So on this chip:

- A block reaches the host only when all 128 bytes are in. A block the target leaves part-way is never made ready,
  and its bytes are lost to the host.
- Read while not ready, the buffer port hands out the last whole block again, from its start - across commands.
- T130.MPD (`0x117d3`): when the 53C80 becomes accessible with the buffer still not ready it returns 12h, and its
  error path (`0x11b33`) still reads one 128-byte block into the caller's memory. That is the DaynaPORT "junk".
- Lengths whose low byte is not 0 go by PIO in T130.MPD (`0x11a32`) and arrive correctly.
