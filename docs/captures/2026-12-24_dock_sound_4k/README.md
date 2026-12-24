# 2026-12-24: dock sound in 4 KB pieces, and file sending in blocks

5160, wired network, `tools/bluescsi/snd_cost.ps1`: `BEEPL.WAV`, 11,025 Hz 8-bit mono, 100 s. SPIN is free
processor time: passes of a fixed loop per 10 s, about 12,050 at rest.

| Playing | Commands/s | SPIN passes per 10 s |
|---|---|---|
| Drivers of 12-23, firmware `btui16` | 34.1 | 9,183 / 9,116 |
| Drivers of 12-23, firmware `btui17` | 34.3 | 8,569 / 9,099 |
| New `DOCKSND.VXD`, `btui17` | 12.9 | 9,495 / 9,987 |
| New `DOCKSND.DRV` as well (looks at a full buffer every 186 ms, not 50) | 12.9 | 9,710 / 10,248 |

- Rest is 3-4 commands a second, included above. The 100 s file was handed back after 100.5 s, all samples played.
- 1Ch 47h takes 4,096 bytes (firmware 0089) and says so in status byte 55 bit 1, only with the 32 KB buffer.
  The driver asks nothing new: without the bit it sends 512. New firmware with the old driver is measured above;
  old firmware with the new driver is not tested.
- The sound goes out straight from the driver's ring: no copy, 448 bytes less locked memory.

## Sending a file to the BlueSCSI: 98 s to 11 s

`T130X.MPD` moved the Toolbox's SEND FILE (D4h) a byte at a time; it now uses 128-byte blocks when the count in the
command matches the request.

| 997,240 bytes to the SD card | Before | After |
|---|---|---|
| `TBGET -put`, 512 bytes a command | 115 s | 28 s (1,102,544 bytes) |
| `TBGET -flash`, 8 KB a command, checked by CRC-32 | 98 s | 11 s |
| `TBGETD -flash` in DOS (`T130ASPI.SYS`) | | 50 s |

- "Update BlueSCSI" in the tray sends with the same command, so it should gain the same; not timed.
- `SGTEST` 2 MB on the BlueSCSI disk: no wrong bytes, 302 KB/s write, 396-404 KB/s read. All SCSI devices present
  on three starts.
- `-flash` of a file that is not firmware (`SCALE.WAV`): refused, in Windows and in DOS.

## 64 KB requests on removable disks

`SGTEST` 2 MB with the new `T130X.MPD`, a scratch file on each disk, deleted by the test. No wrong bytes, no read over
0.5 s. Not compared with the older driver.

| Disk | Write | Read, 4 KB requests | Read, 64 KB requests |
|---|---|---|---|
| Magneto-optical, 230 MB | 124 KB/s | 207 KB/s | 384-393 KB/s |
| Zip 100 | 188 KB/s | 154 KB/s | 370-379 KB/s |
| Jaz 2 GB | 239 KB/s | 257 KB/s | 414-417 KB/s |

## Flashing from DOS

DOS start, no Windows: `TBGETD 0 5 -flash BTUI17.BIN`, then `TBGETD 0 5 -reboot`. The BlueSCSI answered again 45 s
later with the staged file taken. The DOS network over the BlueSCSI does not survive its restart: restart the PC.

## Explorer: where a page goes

`EXPTIME`, 16-bit colour 800x600.

| Folder and view | A page, second pass | Same page drawn again | List's own work, drawing off |
|---|---|---|---|
| `SYSTEM`, as set, 27 of 113 items | 2,405 ms | 1,735 ms | 451 ms |
| `COMMAND`, small icons | | 653 ms | |
| `COMMAND`, list | | 758 ms | |
| `COMMAND`, details | 3,592 ms | 1,458 ms | 1,551 ms |

About 70 % of a repeat page in `SYSTEM` is drawing. Next: what the display driver does for one item.
