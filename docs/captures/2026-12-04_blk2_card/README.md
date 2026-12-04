# Whole-block DaynaPORT reads on the 5160 (2026-12-04, #50, #61)

Firmware 0004 (built 12:47:10, `bluescsi_log_fw4.txt`, SSID redacted): with READ CDB[5] bit 5 each packet and
its 6-byte header are padded together to 128 bytes, and an empty reply is 128 bytes, so every reply is whole
blocks. T130X (md5 `0774586E...`, cut 1 plus block mode for that READ) takes it with 53C400 block transfers.
Flashed from the 5160: `TBGET 1 5 -put`, read back byte-exact, `TBGET 1 5 -reboot`.

- `DAYNAPRB_blk.txt` (`1 5 1 -arp 192.168.68.1 -s 3 -blk`): ARP PASS; empty READ 4.78 ms minimum.
- `DAYNAPRB_stock2.txt` (same, no `-blk`): ARP PASS in 40 ms; empty READ 4.94 ms minimum, against 5.44 ms
  with the stage 2 driver (`../2026-12-04_blk_firmware_card/DAYNAPRB_stock.txt`): cut 1 on the card.
- `DAYNAPRB_stock.txt`: the first run after Windows started; no ARP reply, reads up to 0.9 s. Not repeated.
- `C400PRB.txt` (`1 5 0`): byte-identical to the stage 2 card run. `WRTEST.txt` (`1 5 0 2097000`): PASS, restored.

Not measured yet: the gain on reads that carry frames, where block mode replaces about five port accesses a
byte with one word read per two bytes. Needs a flood of frames, not ARP.
A Toolbox name over 32 characters is cut short: `BlueSCSI_Pico_2_DaynaPORT_fw4.bi` stays on the SD.
