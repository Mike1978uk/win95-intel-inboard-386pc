# 2026-12-24: split disk reads on the 5160

`T130X.MPD` built with `-Cut 16` (md5 `8742435F...`, design in `../2026-12-24_split_reads_bed/README.md`), start 789, wired
network, firmware `mem1`, `tools/bluescsi/disk_with_net.ps1`. The shipped driver's figures are from
`../2026-12-24_disk_with_network/README.md`, the same day.

| | Shipped | Split |
|---|---|---|
| Network alone, to / from the 5160 | 85 / 116 KB/s | 89 / 116 KB/s |
| Network with the disk busy, to / from | 15 / 28 KB/s (one run) | **18 / 23 and 18 / 18 KB/s** |
| Disk alone, 4 MB copy | 273 KB/s | 268 KB/s |
| Disk command with the network busy, mean / longest | - | 89 / 166-235 ms |

- **No gain: not shipped.** The shipped driver was put back.
- Data right: 512 KB each way, twice, with the disk busy; 2 MB read from the BlueSCSI disk over the network. No rollback needed.
- All 14 SCSI devices present, the Yamaha CD-RW included, on this start and on 790 with the shipped driver back.
- One combined run did not start: the remote agent's reply to `VOL` came back unusable. It worked when repeated.

## Why, probably

A 64 KB command holds the bus about 140 ms, a 16 KB one about 36 ms (estimate). A mean of 89 ms means about half the commands
were still 64 KB, so only about one long request in five was split. The driver splits only when a network command has run since
the last long request, and a network held off by the disk seldom gets one in. Inferred from the times, not traced.

Next: keep splitting for a set time after the last network command, not for one request. Try the always-split build
(`-CutAlways`) first: if that does not help either, the bus is not the limit and the idea is dropped.
