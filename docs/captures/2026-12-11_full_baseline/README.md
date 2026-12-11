# Full-fat baseline on the card, 2026-12-11

From today the card boots the FULL menu entry by default (owner, 12-11): LS-120 and Nero loaded, network on.
Every bench is measured in this state, so switching anything off can only improve on it.

State: boot 649, LS-120 reinstalled through Add New Hardware from `dist/ls120_vendor/` (master-only
`SD120PPD.MPD`, md5 `4fafb2e9...`), drive connected and powered; the owner read and wrote it as `M:`.
Network is the BlueSCSI DaynaPORT (`T130X.MPD`, polled READs); 3C509B off. Firmware `P2H21_tray1`.

## LS-120 start-up (`BOOTLOG.TXT`)

`Initing sd120ppd.mpd` `A4B74` -> `Init Success` `A4C07`: 147 ticks, ~8 s (12-04 package figure: 113 ticks).

## Memory (`M8MEM.TXT`, label `full_d11`, idle desktop)

| counter | value |
|---|---|
| `cpgLocked` | 1,789,952 B (1.71 MB) |
| `cpgSwapfileInUse` | 4,440,064 B |
| `cpgDiskcache` | 163,840 B (min 131,072, max 262,144) |
| `cPageIns` / `cPageOuts` since boot | 6,297 / 2,719 |

`cpgFree` reads 0 here as in every card reading; use `cpgLocked` and the swap counters.

## Idle cost (`IDLECOST.TXT`, label `full_d11`, three runs, passes/s mean)

| KB | run 1 | run 2 | run 3 | mean | 2026-11-05 `base` mean |
|---|---|---|---|---|---|
| 1 | 30822 | 32624 | 31724 | 31723 | 26903 |
| 4 | 10304 | 9891 | 10176 | 10124 | 9743 |
| 8 | 5244 | 5238 | 5036 | 5173 | 5058 |
| 12 | 3596 | 3558 | 3593 | 3582 | 3421 |

The 11-05 base differs in more than one way (LEAN-era driver set, 3C509B network, older Mach8 driver), so the
comparison only says the full-fat card with DaynaPORT polling is not slower for a running program than 11-05.
The cost of the polling alone (the activity light the owner saw at idle) needs an A/B with the DaynaPORT
disabled; held READ and the receive filter are the fixes (`docs/worklist.md`, #50).
