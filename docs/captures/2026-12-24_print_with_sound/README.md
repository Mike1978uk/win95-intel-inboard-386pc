# 2026-12-24: dock sound while a page prints

5160, wired network, Targus dock, Brother M1109, the same 40-line page (2,688 bytes). Sound packets per 10 s; 10,000 is full.

| Firmware | Sound packets while printing | Page |
|---|---|---|
| `btui17` | 749-854 (8 %) | about 55 s |
| `mem1` (patches 0090-0092) | 9,644-9,659 (96.5 %) | about 54 s |

- A busy printer's packet held the one USB channel for 500 ms of every 550; it now holds it 4 ms of every 104.
- 529 packets were withdrawn; 529 x 4 ms is 2.1 s of the 54 s, which accounts for the missing 3.5 %.
- The dock sends a packet every ms, silence included. `BEEPL.WAV` (100 s) was started for the last 10 s of the page: the rate
  did not change, and the file was handed back whole after 101.7 s.
- All 2,688 bytes were taken by the printer, none twice. The sheet and the sound have not been checked by the owner yet: listen for
  ticks about ten a second. If heard: a shorter hold and a longer wait.
- `run.txt`: the log lines.
