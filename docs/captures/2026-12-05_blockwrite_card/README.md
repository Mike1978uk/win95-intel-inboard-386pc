# Block-mode DaynaPORT sends on the 5160, 2026-12-05 (evening)

T130X.MPD 10,240 B (CRC 9F76DB2E, SHA-256 F497D83C…), DAYNANET.VXD 9,229 B (CRC 0C5E5933).
Previous builds on the card: `C:\DAYNA\T130X.S3`, `C:\DAYNA\DAYNANET.S2`. 3C509B disabled for every figure.

Cause of the slow 5160 -> PC direction: a DaynaPORT WRITE went by byte PIO (`block_ok` allowed only READs).
Not frame loss: pings of 32-1472 B all answered, Win95 `netstat -s` showed 5 retransmitted segments in total.
The pktmon captures `dnget.etl`/`dnget2.etl` hold no packets (filter 192.168.68.7, not .71).

| | before | after |
|---|---|---|
| Ping 1472 B (10) | 105-195 ms, mean 122 | 22-62 ms, mean 33-36 |
| 1 MB PC -> 5160 | 82-87 KB/s | 52 (first), 83 KB/s |
| 1 MB 5160 -> PC | 15 KB/s | 65, 69 KB/s; data identical, 0 retransmits |

Shutdown: DAYNANET stops at Sys_VM_Terminate and ignores completions after it. Before: fault 0E at
0028:BFF7B54B and a hang at "Windows is shutting down" (agent reboot, 18:52). After: two clean agent reboots
(boots 626, 627).

Receiver after a BlueSCSI restart: bare `TBGET 1 5 -reboot`, no `DNTEST rxon`. DAYNANET counted one receive
error (UNIT ATTENTION), sent ENABLE itself; the agent was reachable again 16 s later.

DNTRAY started detached: two threads, no fault in 20 s. The agent's screenshot helper failed (Win32 1460), so
the icon was not seen by us.
