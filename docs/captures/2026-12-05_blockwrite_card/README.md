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

DNTRAY started detached: two threads, no fault in 20 s. The agent's screenshot helper failed (Win32 1460); the
owner confirmed the icon and its menu on the card. Starts with Windows: HKLM Run `DNTRAY`.

## Several frames per WRITE (boot 628)

DAYNANET packs every queued frame into one WRITE (CDB[5] 80, 4-byte header per frame, zero header ends it);
T130X passes CDB[5] through. T130X.MPD CRC B4093BA3, DAYNANET.VXD 9,365 B CRC FF67CB77; previous builds
`C:\DAYNA\T130X.S4`, `DAYNANET.S3`, restored by `C:\DAYNA\ROLLBACK.BAT`.
2,561 frames in 1,403 WRITEs. 1 MB 5160 -> PC 80, 104, 117, 121 KB/s; PC -> 5160 27 (first after boot), 66, 85,
90 KB/s; every file identical, 0 retransmits. Third clean shutdown.

## Byte counter (boot 629, T130X CRC C003F107)

T130X counts DaynaPORT data bytes by direction and mode (`DNTEST t130x 5 0`, last line). One 1 MB each way, after
a warm-up put:

| | WRITEs | sent block | sent PIO | PIO share of time (5 accesses x 5.7 us a byte) |
|---|---|---|---|---|
| PC -> 5160, 70 KB/s | 455 | 1,792 | 31,337 (ACKs, ~69 B) | ~6 % |
| 5160 -> PC, 115 KB/s | 222 | 1,086,592 | 11,507 (~52 B tails) | ~4 % |

Padding WRITEs to whole blocks (firmware drain + driver) would gain 4-6 %: parked. Received data was all block
mode (1,144,704 B for the put). 5160 -> PC averaged 4.9 KB, ~3.3 frames, per WRITE.

## WRITEs padded to whole blocks (boot 631)

Firmware `_m` (patch 0008): a WRITE with CDB[5] bit 5 takes its padding after the zero header, and `1C 7F` reports
feature bit 0 at +54 (`DNTEST bell`: "features 01"). DAYNANET pads each batched WRITE to 128 when the bit is set
(DAYNANET.VXD 9,453 B CRC CDFE61E9; previous `C:\DAYNA\DAYNANET.S4`). First build checked the feature before
the second block probe set `nd_block`, so it never padded; the counter showed it (81 KB still PIO).
DaynaPORT bytes out: 2,340,224 block, 0 PIO. Ping 1472 B mean 21 ms (was 33).

| 1 MB, after a warm-up | PC -> 5160 | 5160 -> PC |
|---|---|---|
| before padding (boot 629) | 70, 82 KB/s | 115-119 KB/s |
| padded (boot 631) | 34 (first), 71, 89, 99, 100 | 102, 117, 124, 117, 127 |

Every file identical, 0 retransmits. Six clean shutdowns since the DAYNANET stop fix (boots 626-631).
