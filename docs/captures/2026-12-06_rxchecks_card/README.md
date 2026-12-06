# DAYNANET receive checks on the card, boot 635 (2026-12-06)

Idea from avkghost's driver ([comparison](../../avkghost_code_comparison_2026_12_06.md), "Worth adopting" 1):
a record over 1,518 bytes, under 18, or running past the READ data is garbled; it is counted in
`GEN_RCV_ERROR` and ends the walk. A zero length still ends a reply normally.

Driver `DAYNANET.VXD` 9,469 B, SHA-256 1B1ADBEB...C617798, CRC 68D22F95; previous build kept on the card as
`C:\WINDOWS\SYSTEM\DAYNANET.OLD` (9,453 B, the `dist/daynaport` build). Firmware unchanged (`_v`).

`DNTEST net` after the run: stage 17, block 1, sent 4,337 (errors 0), received 4,907 (errors 1).
The one error is either a failed READ or a garbled record: both feed the same counter. Not separated.

1 MB agent put/get, `Measure-Command` round each `v9xctl` call, warm-up included:

| | KB/s | Published, boot 631 |
|---|---|---|
| PC -> 5160 | 86, 92, 87, 85 | 71, 89, 99, 100 |
| 5160 -> PC | 97, 88, 99, every file identical | 102, 117, 124, 117, 127 |

5160 -> PC is lower than published; not explained, no A/B with the old driver run.

Also found: `C:\DNTEST.EXE` on the card was an old 5,632 B build without `net`; it read "net" as target ID 0
and sent a MAC read and 20 READ(6) to the XT-IDE disk (read-only, no write). Replaced with the `dist` build
(SHA-256 E9B1A2F9...D1D96E); old one kept as `C:\DNTEST.OLD`.
