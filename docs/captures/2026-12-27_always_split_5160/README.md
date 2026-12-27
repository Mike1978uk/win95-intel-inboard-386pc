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

## Bed, same day: the hang did not repeat

`vm_5160_dbg`, a disk on ID 6 that disconnects, cut on every ID, `SGTEST` 1 MB while a batch file copied on the same disk, three runs each:

| Driver | Result | Longest pause |
|---|---|---|
| The one that hung (`84CB19CC`) | 3 of 3 pass, no wrong bytes | 8.4 s |
| With the `cut_go()` fix (`9D881F2C`) | 3 of 3 pass, no wrong bytes | 8.4 s |
| Published (`37BE00C4`) | 3 of 3 pass, no wrong bytes | 8.1 s |

The 8 s pauses come with the published driver too, so splitting does not cause them; nothing was outstanding on the bus in those looked at. Cause not known.
Every one of about 23,000 disconnects (most of them the network's) was reselected, and no command went to a disconnected drive, so the fault fixed below was never hit.

## Two suspects, from the source, neither proven

1. After a split request, the ordinary one that waited behind it may disconnect. `cut_go()` still told SCSIPORT the drive was ready for another
   request, which would overwrite the outstanding one. **Fixed.**
2. A piece may not disconnect, so a drive that seeks or spins up keeps the bus and the driver polls for up to 10 s, then resets the bus. The
   bed's disk never does this. **Avoided** by splitting only on the SCSI ID that also carries the network adapter: the BlueSCSI never disconnects.

Next, on the 5160 with the owner there: `7DFAB616...` (both of the above), rollback armed, all disks, the Jaz several times, once after it has
stopped its motor.
