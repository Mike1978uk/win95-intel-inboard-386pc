# DAYNANET on SCSI cards other than the T130B (86Box, 2026-12-29, unfinished)

**So far:** on the emulated TMC-850M and ST01 the network driver starts, gets an address, pings and
copies 1 MB each way intact. The T130B reference was not measured, so there is no comparison yet.

Exe `86box_next\build\src\86Box.exe`, DaynaPORT+ at SCSI ID 5, 3C509B kept for the agent. Installed
files: `TMCX.MPD` md5 `8025e375...`, `DAYNANET.VXD` `ba3de70f...`, `DAYNAIOS.VXD` `c3569ad5...` (dist).

| | TMC-850M | ST01 |
|---|---|---|
| `DNTEST net` | stage 17, NDIS status 0, block 1 | the same |
| Address / gateway, by DHCP | 10.0.3.15 / 10.0.3.2 | the same |
| Ping, 4 packets | all answered | all answered |
| 1 MB each way over the DaynaPORT | identical | identical |
| DaynaPORT counters before -> after the copy (sent, received) | 7, 6 -> 1230, 1597 | 7, 6 -> 1227, 1597 |
| Idle READs per second (about 70 s) | 17.9 | 18.0 |
| Idle CPU, `M8IDLE 0 60 60` | mean 9.5 %, peaks 100 % | mean 1.5 %, peak 17 % |

- The 1 MB took 20 s PC to guest and 10 s back on both, host-timed. Emulator figures; they say
  nothing about a 5160.
- The TMC-850M CPU figure was taken about two minutes after boot, with no settle first: repeat it
  before comparing.
- `DNTEST` found no failure on either card.

The beds are copies of `vm_st01w` (its Windows already had `DAYNANET` and a `TMCX` node), not of
`vm_simon`. The TMC-850M bed uses the ST01's device node: only the emulated card was changed
(BIOS at C800), no TMC-850 entry was installed.

## Not run

- The T130B reference.
- Device Manager check for an error mark.
- Network while the disk on the same card is busy (4 MB copy).
- Settled CPU figure.
- TMC-840, any real card, long runs, more than 1 MB.

## Where to pick up

`vm_dn_tmc` and `vm_dn_st01` are kept and work (about 4 GB each). Both were shut down cleanly.

| Bed | Agent over 3C509B | Agent over DaynaPORT |
|---|---|---|
| `vm_dn_tmc` | 9891 | 9893 |
| `vm_dn_st01` | 9892 | 9894 |

1. Start with `tools\bed_launch.ps1 -Seconds 0 -AllowMouse`; wait about two minutes for the agent.
2. `C:\M8IDLE.EXE 10 10 600`, then the Device Manager and disk-busy checks. The SCSI disk is
   `scsi2g.img`; find its drive letter with `v9xctl list`.
3. Reference: copy `vm_dayna`, ports 9890 and 9895, put the dist `DAYNAIOS.VXD` and `DAYNANET.VXD`
   in (check the md5: the first put can fail while the agent is starting), and swap its 2 MB
   `c400test.img` for a copy of `vm_st01w\scsi2g.img` (63, 16, 3949) so the 4 MB copy fits.
