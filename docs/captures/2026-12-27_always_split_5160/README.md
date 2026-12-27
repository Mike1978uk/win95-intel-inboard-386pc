# T130X that always splits long disk requests, 5160, 2026-12-27

`build.ps1 -Cut 16 -CutAlways` (md5 `84CB19CC...`, start 792) against the published driver (`37BE00C4...`, start 791), same day,
wired network, `tools/bluescsi/disk_with_net.ps1`. **Faster, but the Jaz hung on it: not published, rolled back.**

| KB/s, to / from the 5160 | Published | Always split |
|---|---|---|
| Network alone | 87 / 117, 86 / 117 | 81 / 118, 92 / 118 |
| Network with the disk busy | 11 / 16, 17 / 21, 12 / 16 | **26 / 28, 24 / 24, 20 / 25** |
| Disk alone, 4 MB copy | 246, 237 | 244, 243 |

All network files identical; all 14 SCSI devices present on starts 791, 792 and 793.

## Every disk, `SGTEST` 2 MB, always split ([output](drives_always_split.txt))

- BlueSCSI, MO, Zip: no wrong bytes. The Zip had reads of up to 1.0 s; not yet compared with the published driver.
- **Jaz: never finished.** The agent stopped it at 3 minutes. Pings were still answered on both networks, the agent was not, the mouse
  moved, and Ctrl+Alt+Del could not restart Windows. The owner switched it off. 1,966,080 of 2,097,152 bytes of the file were there.
- Start 793: the AUTOEXEC guard had put the published driver back by itself. Same test on the Jaz: passed in 50 s, no wrong bytes, one run.

## Suspect, from the source, not proven

A piece of a split request may not disconnect; the ordinary request that waits behind it may. After it does, `cut_go()` still tells SCSIPORT
the drive is ready for another request, though the disconnected one is outstanding. The normal path does not. The Jaz and MO disconnect;
the BlueSCSI never does.

Built, not run: splitting only on the SCSI ID that also carries the network adapter (`309CE42F...`). Next, on the bed first, whose T130B
can make targets disconnect: reproduce the hang with `84CB19CC`, fix `cut_go()`, then the narrower build. On the 5160: the Jaz several times.
