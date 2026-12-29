# `TMCX.MPD` reads faster than Microsoft's driver, 2026-12-29

86Box, Windows 95, Seagate ST01, 2 GB SCSI disk; `SGTEST D:\SGTEST.TMP 1 keep`. New driver md5 `8025e375ee7e123d4995264ba7a5ef61`. **Not tried on a real card.**

**Cause:** the driver waited for each of the last 16 bytes of every 512-byte block, two looks at the card a byte. The card maker's
[sample](../../future_domain_tmc950_2026_12_24.md) waits for the last one only. It now waits for the last 4, so that the middle stays in whole dwords.

| KB/s | Before (12-29) | After, two runs | Microsoft's (12-28) |
|---|---|---|---|
| Read, 64 KB pieces | 1034-1038 | 1307-1328 | 1022-1033 |
| Read, 24 KB pieces | 1001 | 1274-1280 | - |
| Read, 4 KB pieces | 654 | 819-824 | 632 |
| Write, 64 KB pieces | 1034 | 768 and 1519 | 751 |

- A run straight after Windows started gave 227-818 KB/s and is left out: the machine was still busy.
- The older 846-979 KB/s for our driver was not seen again: on the same bed it now read as fast as Microsoft's before the change.
- 86Box does not charge for the bus as a 5160 does, so expect a different gain on a real card.
- Cards made to lose bytes, [reading](loses_reads.txt) (`TMC_STALL=4999`) and [writing](loses_writes.txt) (`TMC_STALLW=4999`): PASS, nothing wrong, 84-105 KB/s in large pieces.
