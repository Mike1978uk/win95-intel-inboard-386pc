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

## A/B in the same conditions (boots 637, 638)

The bounds check was tightened to one unsigned range compare (`lea`/`cmp`/`ja`, 3 bytes and a branch less per
frame). Tightened build SHA-256 700E213F...3C5A0E. Five 1 MB runs each way after a warm-up:

| KB/s | Old driver, boot 637 | Tightened, boot 638 |
|---|---|---|
| PC -> 5160 | 87, 99, 103, 91 | 98, 99, 97, 48, 92 |
| 5160 -> PC | 110, 107, 128 | 95, 121, 126, 117, 127 |
| Receive errors | 0 of 5,303 | 1 of 6,363 |

No speed difference; the boot 635 figures were conditions. With the new driver each run shows one receive
error, likely with the 48 KB/s run (a dropped record, then a TCP retransmit). The old driver cannot count that
class. Next: split failed READs from garbled records.

## Firmware: upstream base + 0010 + TLS (#464), boot 638

Flashed as `_w` with `tools/bs_flash.ps1` (read back identical). DaynaPORT hosted as ID 5 LUN 1 again. 1 MB:
PC -> 5160 99, 98, 103, 102, 99; 5160 -> PC 126, 127, 129, 128, 129, all identical. Receive errors 1 -> 2,
one across the board restart. DNTEST: block mode, 50 of 50 overlapped READs clean.
