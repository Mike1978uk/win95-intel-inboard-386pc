# 2026-12-23: 64 KB disk requests in T130X (#57)

`T130X.MPD` built with `-Waits -Hold 3 -SpcSg` from `35a60ebf` (md5 `DFF6A738...`) against the shipped one
(`E201082A...`). SCSIPORT cut disk requests to 4 KB because the driver refused scattered data.
**Not shipped: the Yamaha CD-RW question below is open.**

Tool: `tools/xtsect/SGTEST.EXE`, every byte checked, 2 MB on the BlueSCSI disk, idle 5160.

| 5160 | Shipped | `-SpcSg` |
|---|---|---|
| Read, 64 KB requests | 280-288 KB/s | 403-417 KB/s |
| Read, 24 KB requests | 269-275 | 381-386 |
| Read, 4 KB requests | 244-259 | 243-251 |
| Read through the cache | 286-288 | 375-380 |
| Write, 64 KB (`SGTEST`) | 192-224 | 302 (one run) |
| Slowest read, idle | 304 ms | 281 ms |
| Network to / from the disk (1 MB file) | 82-88 / 107-108 | 87-96 / 115-117 |
| Slowest read, network busy (4 MB) | 4,459 ms (one run) | 1,256 and 717 ms |

- No wrong bytes in any run, buffers 1, 512 and 2047 bytes off a page included. Files written by either driver
  read back on the other, across restarts.
- The 3-8% estimate was wrong: about +44% on large reads.
- Expected risk: SCSIPORT delays a request whose address range overlaps the network read that waits on the bus.
  No sign of it: busy waits were no longer than on the shipped driver.
- Bed: 920 -> 1,200-1,440 KB/s. Reads there also stall for 8 s, on both drivers; the 5160 does not.

## Open: the Yamaha CD-RW (ID 1)

It had a drive letter before the first restart (boot 759). It was missing on boot 762 (new driver) and still
missing on 763 (shipped driver); boots 760 and 761 were not checked. So either it was switched off, or it stopped
answering and a warm restart does not clear it (the driver does not reset the bus at start). `LUNSCAN` cannot tell:
ASPI answers from the list made at boot. Next: look at the drive, power it off and on, restart on each driver.

## Trial with a roll-back that needs no agent

Four lines in `AUTOEXEC.BAT` after `:MENUDONE`, removed again afterwards. The start after an unfinished one puts
`C:\WINDOWS\TEMP\T130X.OLD` back. `T130TRY.1` arms it; delete `T130TRY.2` once the new driver has proved itself.
Used for real twice on 12-23, no hands needed.

```
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 COPY C:\WINDOWS\TEMP\T130X.OLD C:\WINDOWS\SYSTEM\IOSUBSYS\T130X.MPD > NUL
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 DEL C:\WINDOWS\TEMP\T130TRY.2
IF EXIST C:\WINDOWS\TEMP\T130TRY.1 REN C:\WINDOWS\TEMP\T130TRY.1 T130TRY.2
```
