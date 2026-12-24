# 2026-12-24: T130X splits long disk requests (bed)

Aim: let the network in during long disk reads (`../2026-12-24_disk_with_network/README.md`). `build.ps1 -Cut 16`: while the
network is in use, a READ(10) or WRITE(10) over 16 KB goes out as 16 KB commands with the bus free in between. The network
driver sends through the disk's queue, so that queue stays open; one disk request may wait there. After three other
commands the disk has its turn. With no network traffic since the last long request nothing is split.

Bed `vm_5160_dbg`, SCSI disk `cuttest.img` (ID 6, 32 MB), modelled DaynaPORT. Test build `-CutAlways` splits every long request.

| `SGTEST` | Driver before | Split, md5 `84CB19CC...` |
|---|---|---|
| Wrong bytes | 0 | 0 |
| 64 KB direct reads | 1,087 KB/s | 726-842 KB/s |
| Slowest 64 KB read | 63-69 ms | 153-156 ms |

- 4 MB written by the old driver read back right (the last two passes were cut off by the time limit). 512 KB each way over the
  network during an `SGTEST` run: file identical, PASS.
- The bed cannot say how much the network gains: it does not price the bus. The 5160 run: `../2026-12-24_split_reads_5160/README.md`.
- One read in 1,024 took about 8 s on both drivers, as on 12-23 (bed only).

## SCSIPORT ignores a timer request while one is pending

First build: reads stalled for 2 s, the doorbell timeout. `SCSIPORT.PDR` 0x100664 sets a "timer pending" flag and returns at once
if it was already set, so a sooner request is lost; a time of 0 cancels (0x100693). The driver now cancels first. The 20 ms
check on a held command (`-Hold`) had the same fault in the shipped driver: it only runs if the interrupt is lost.
