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

Inline IN/OUT (T130X md5 `8202A7B1...`, 8,192 B; bed C400PRB identical, WRTEST PASS): `DAYNAPRB_blk_inline.txt`
ARP PASS in 10 ms, empty READ 4.07 ms minimum; `DAYNAPRB_stock_inline.txt` ARP PASS, 4.06 ms. `C400PRB_inline.txt`
byte-identical, `WRTEST_inline.txt` PASS. Empty READ over the day: 5.44 -> 4.94 (cut 1) -> 4.06 ms.

Frame throughput (owner approved): DAYNAPRB `-arp 192.168.68.61 -src 192.168.68.250` makes the PC learn .250 =
the BlueSCSI; the PC then sends 1,400-byte UDP to .250 at 200/s for 30 s. Earlier attempts without an IP
(broadcast, static neighbour) delivered nothing (`DAYNAPRB_flood_*.txt`, `DAYNAPRB_uni_blk.txt`).

- `DAYNAPRB_ip_blk.txt`: READs carrying two full frames (~2.9 KB) take 10.7-14 ms; 561,112 B in the 3 s
  back-to-back interval, about 190 KB/s.
- `DAYNAPRB_ip_stock.txt`: the same READs by PIO take 170-208 ms, about 16 KB/s. Block mode: about 13x.
