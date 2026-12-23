# 2026-12-23: 64 KB disk requests in T130X (#57)

`T130X.MPD` built with `-Waits -Hold 3 -SpcSg` from `35a60ebf` (md5 `DFF6A738...`) against the shipped one
(`E201082A...`). SCSIPORT cut disk requests to 4 KB because the driver refused scattered data.
**Shipped 12-23** in `dist/daynaport/`.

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

## Where the time goes

2 MB in 32 KB reads (`DRVTIME`), two runs each:

| | Shipped before | `-SpcSg` |
|---|---|---|
| Commands | 521 | 66 |
| Driver waiting on the SCSI bus | about 235 ms | about 65 ms |
| Total | 8.44 / 8.51 s | 6.91 / 6.92 s |

Most of the 1.6 s is processor time per command, not bus time. The data bytes themselves cost the same.
Yamaha CD-RW, a 640 KB file: 185 KB/s before; 228-279 KB/s after (4 runs), same checksum.
Dock sound on the new driver: a 20.0 s file played in full in 20.3 s.

## Open: the Yamaha CD-RW (ID 1)

Present on boot 759, missing on 762 (new driver) and 763 (old), 760 and 761 not checked; back after a power cycle.
Not seen again on the next 10 checked starts, 5 of them on the new driver, 2 of those right after a heavy load. Cause unknown.
Not tried: the scanner off, as it was at the time. The driver does not reset the bus at start, so a stuck drive
needs a power cycle. `LUNSCAN` cannot tell: ASPI answers from the list made at boot.

## Explorer (`EXPTIME`, `C:\WINDOWS\SYSTEM`, 113 files)

First and second opening after a start:

| | Before, cache 128-256 KB | Before, 512-1024 KB | `-SpcSg`, 128-256 KB |
|---|---|---|---|
| Folder filled | 35.9 / 23.1 s | 50.6 / 32.7 s | 37.8 / 28.2 s |
| Scrolling, first pass, a page | 5.3 / 4.8 s | 8.9 / 5.3 s | 6.8 / 4.6 s |
| Scrolling again, a page | 3.5 / 2.2 s | 1.8 / 2.3 s | 2.2 / 2.3 s |
| Drive list | 23.8 s | 35.9 s | 24.4 s |

- Opening is paging: no free memory, 25-85 page-ins a second (`card_explorer_perflog.csv`).
- Scrolling again still takes over 2 s a page with almost no disk activity and the processor at 100%: processor or
  drawing work. Not yet split.
- The larger cache did not help; `SYSTEM.INI` stays at 128-256.
- The owner's two minutes for the drive list was during the load test; not reproduced.

## Trial with a roll-back that needs no agent

Four lines in `AUTOEXEC.BAT` after `:MENUDONE`, removed again afterwards. The start after an unfinished one puts
`C:\WINDOWS\TEMP\T130X.OLD` back. `T130TRY.1` arms it; delete `T130TRY.2` once the new driver has proved itself.
It ran unattended on every trial on 12-23.

```
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 COPY C:\WINDOWS\TEMP\T130X.OLD C:\WINDOWS\SYSTEM\IOSUBSYS\T130X.MPD > NUL
IF EXIST C:\WINDOWS\TEMP\T130TRY.2 DEL C:\WINDOWS\TEMP\T130TRY.2
IF EXIST C:\WINDOWS\TEMP\T130TRY.1 REN C:\WINDOWS\TEMP\T130TRY.1 T130TRY.2
```
