# T130X.MPD stage 1 on the bed (2026-12-03, #61)

Bed `vm_5160_dbg`, fork exe built 16:04 with the 53C400 block model, a patterned 2 MB SCSI disk at ID 6
(`c400test.img`: every 128-byte block of LBA 0-7 reads `L<lba>B<block>`). `C400PRB 1 6 0`.

| Command | T130.MPD on the new model (= the card) | T130X.MPD |
|---|---|---|
| READ 1 sector into 1024 | sector, then its last block again | the sector, rest untouched, overrun reported |
| MODE SENSE 256 (210 bytes) | block 0 twice, 82 bytes lost | all 210 bytes |
| READ CAPACITY 256 (8 bytes) | previous sector's last block | `00 00 0F EF 00 00 02 00` |
| MODE SENSE DBD 256 (202 bytes) | block 0 twice | all 202 bytes |

The T130.MPD column matches the card's runs in `docs/captures/2026-12-03_c400_card/`. Windows boots and shuts down
cleanly on T130X.MPD. Whole probe: 18.6 s.
