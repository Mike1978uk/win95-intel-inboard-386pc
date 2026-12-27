# Published builds of the T130B SCSI driver (`T130X.MPD`)

The current build is described in [dist/daynaport](../dist/daynaport/README.md). Earlier entries, moved from its file table.

- our T130B miniport: block-mode transfers, doorbell wake-up (`drivers/t130b_mpd/`).
- 2026-12-17 build: dock sound and printer data in blocks too (SCSI bus 29 % busy during sound, was 75 %).
- 2026-12-21 build (md5 `e201082a`, commit `a28ddaf8`): a Zip at SCSI ID 3 that is slow to answer is resumed by IRQ 3 instead of polled, so programs keep 62.9 % of idle CPU during Zip use, was 55.7 % ([capture](captures/2026-12-21_t130x_waits/README.md)).
- 2026-12-23 build (md5 `dff6a738`, commit `35a60ebf`): disk requests of 64 KB, was 4 KB; large reads 285 -> 410 KB/s ([capture](captures/2026-12-23_t130x_large_requests/README.md)).
- 2026-12-24 build (md5 `37be00c4`): files sent to the BlueSCSI go in blocks, 1 MB of firmware in 11 s, was 98 s ([capture](captures/2026-12-24_dock_sound_4k/README.md)). A CD-RW went missing on two starts, both after driver trials with heavy disk use, cause unknown; if a drive goes missing, power it off and on
