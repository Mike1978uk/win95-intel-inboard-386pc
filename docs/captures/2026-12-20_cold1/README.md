# 2026-12-20: firmware 0073 (`cold1`) against `bc1`, on the 5160

`tools/bluescsi/ab_rates.ps1`, card at the desktop, dock and cable in, 1 MB each way over the DaynaPORT
(agent put/get) and to/from the BlueSCSI disk (F:, serial 5A91-4911). Three rounds each, KB/s:

| build | to 5160 | from 5160 | disk write | disk read |
|---|---|---|---|---|
| `bc1` (0068-0072), heap 151,344 B | 98.4 / 100.9 / 99.4 | 125.7 / 125.1 / 125.1 | 94.6 / 101.5 / 100.3 | 148.8 / 147.1 / 150.2 |
| `cold1` (+0073), heap 174,272 B | 97.6 / 99.2 / 99.2 | 124.3 / 127.2 / 125.5 | 103.9 / 102.9 / 103.7 | 151.6 / 151.9 / 149.4 |

Rates unchanged within the spread; 22.9 KB more heap. Flash log: "Firmware update successful", staged image
md5 780680992; the FW Version line was the same as `bc1` (built by hand, not through `fw_build.ps1`, so the
build-time file was not recompiled). Builds now carry their name in that line (0074).
