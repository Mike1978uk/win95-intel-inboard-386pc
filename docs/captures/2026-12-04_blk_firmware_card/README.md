# 2026-12-04: our BlueSCSI firmware on the 5160 (#50, #61)

T130X stage 2 (boot 593), BlueSCSI v2 Desktop 50-pin, Pico 2 W. Firmware = upstream 5e64e3b plus
`cloud/bluescsi/firmware/0001` (hosted LUNs), `0002` (block-friendly reads, 64-packet queue, ring-full
drop), `0003` (Toolbox reboot DBh). `bluescsi.ini`: `Debug = 0` (template `cloud/bluescsi/sdcard/`).
WiFi name redacted to `<SSID>` in the logs.

- `DAYNAPRB_stock.txt`, `DAYNAPRB_blk.txt` (`1 5 1 -arp ... -s 3 [-blk]`, firmware 0002): ARP PASS in both
  modes, 32 / 40 ms; `-blk` frames (64, 234 B) parse with 128-byte padding. Empty READ min 5.4 ms
  (stage 2 run with `Debug = 1`: ~9.5 ms).
- `C400PRB.txt` (`1 5 0`): byte-identical to `../2026-12-04_t130x_stage2_card/C400PRB_stage2.TXT`.
  `WRTEST.txt` (`1 5 0 2097000`): PASS, restored.
- `LUNSCAN.txt` (`1 0 1 2 3 4 5 6`): ID 0 NEC M2512A (MO), 1 Yamaha CRW4416S, 2 Nakamichi MJ-5.16S LUN 0-4,
  3 Zip 100, 4 HP C1537A (DDS), 5 BlueSCSI disk + DaynaPORT LUN 1. All through T130X.
- Firmware update from the 5160: `TBGET 1 5 -put C:\FWOTA.BIN BlueSCSI_Pico_2_DaynaPORT_o.bin` (699 KB,
  109 s), read back byte-exact (87 s), jumper power cycle: `bluescsi_log_after_ota.txt` "Firmware update
  successful!", file deleted. Repeated with firmware 0003: `BSLOG_A.txt` (build 11:06:09).
- After the first update: no frames at all for two DAYNAPRB runs (stock and `-blk`,
  `DAYNAPRB_*_after_ota.txt`) although the log says Wi-Fi connected; cause not found. The next boot passed.
  Every boot logs one Wi-Fi authentication failure before connecting, good boots included.
- Reboot from the 5160: `TBGET 1 5 -reboot` -> `TBGET_reboot.txt` st 01; `BSLAST_B.txt` ends "Toolbox
  reboot requested", `BSLOG_B.txt` is the new boot. ARP PASS 17.7 ms after it; `C400PRB_after_reboot.txt`
  byte-identical.
