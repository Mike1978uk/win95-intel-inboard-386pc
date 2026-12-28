# Two unattended DOS visits on the 5160, 2026-12-28

`AUTOEXEC.BAT` ran a job of its own in the DOS network entry, then returned to Windows. Start 809 (first), start 810 (second).

| Check | First visit | Second visit |
|---|---|---|
| T130B DOS driver | published, 3,350 bytes, `b166b203` | new, 3,396 bytes, `ef773b4b` |
| Its memory (`MEM /C`) | [3,008 bytes](v1_3.txt) | [3,056 bytes](v2_3.txt) |
| `BLCPU.SYS` at start-up | [`cache on, clock 2x`](v1_0.txt) | [same](v2_0.txt) |
| `BLCHECK` | all settings right, [twice](v1_1.txt) | [all right](v2_1.txt) |
| `ASPITST`, LUN 0 | [PASS](v1_4.txt), 7 devices | [PASS](v2_4.txt), the same 7 |
| `ASPITST`, LUN 1 | [PASS](v1_5.txt) | [PASS](v2_5.txt), the same |
| `ASPITST`, LUN 2 to 5 | - | [PASS](v2_A.txt) ([3](v2_B.txt), [4](v2_C.txt), [5](v2_D.txt)) |
| DaynaPORT: DHCP, ping | lease, [4 of 4](v1_8.txt) | lease, [4 of 4](v2_8.txt) |

- The Nakamichi MJ-5.16S changer answers as a CD-ROM drive on LUN 0 to 4, one per disc, and not on LUN 5. No disc was read.
- One `BLCHECK` earlier that day read register 1001h byte 4 as 90; here it read F0 three times. Not explained.
