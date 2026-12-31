# Published builds of the T130B SCSI driver (`T130X.MPD`)

The current build is described in [dist/daynaport](../dist/daynaport/README.md). Earlier entries, moved from its file table.

- our T130B miniport: block-mode transfers, doorbell wake-up (`drivers/t130b_mpd/`).
- 2026-12-17 build: dock sound and printer data in blocks too (SCSI bus 29 % busy during sound, was 75 %).
- 2026-12-21 build (md5 `e201082a`, commit `a28ddaf8`): a Zip at SCSI ID 3 that is slow to answer is resumed by IRQ 3 instead of polled, so programs keep 62.9 % of idle CPU during Zip use, was 55.7 % ([capture](captures/2026-12-21_t130x_waits/README.md)).
- 2026-12-23 build (md5 `dff6a738`, commit `35a60ebf`): disk requests of 64 KB, was 4 KB; large reads 285 -> 410 KB/s ([capture](captures/2026-12-23_t130x_large_requests/README.md)).
- 2026-12-24 build (md5 `37be00c4`): files sent to the BlueSCSI go in blocks, 1 MB of firmware in 11 s, was 98 s ([capture](captures/2026-12-24_dock_sound_4k/README.md)). A CD-RW went missing on two starts, both after driver trials with heavy disk use, cause unknown; if a drive goes missing, power it off and on
- 2026-12-28 build (md5 `7dfab616`, build flags in `drivers/t130b_mpd/build_ledger.tsv`): long requests to the BlueSCSI go in 16 KB pieces, so a packet waits at most 46 ms behind the disk, was 178 ms; from the 5160 29 KB/s with the disk busy, was 22; the disk itself is about 10 % slower ([capture](captures/2026-12-28_t130x_network_first/README.md))
- 2026-12-31 build (md5 `b74328df`, version 8): block transfers no longer stop early in standard 86Box; the card is reset after a write only under 128 bytes left ([capture](captures/2026-12-31_t130b_drivers/README.md)).
- 2026-12-28 evening build (md5 `81ac0137`): reads a long SCSI message whole before it refuses it ([capture](captures/2026-12-28_t130b_long_message/README.md)).
