# WD33C93 drivers, version 1: tests in 86Box (2026-12-30)

`WD33X.MPD` md5 `e1b6e9bd70d545cae49302afb947edbc`, `WD33ASPI.SYS` md5 `40aab3a7164065503bd9d11f38a6811c`,
`WD33TEST.EXE` md5 `61357bcb651f99b4636db1c978d22b90`. Emulator only.

## DOS ([all output](dos_all.txt))

Each run: `WD33TEST 0 /WRITE`, then `ASPITST`. KB/s: read / read waiting for every byte / write.

| Run | Set-up | Ours |
|---|---|---|
| `wd_blind` | 386, WDATXT-FASST, fast blocks | 1865 / 635 / 1965 |
| `wd_cpu` | 386, WDATXT-FASST, a byte at a time | 636 / 635 / 783 |
| `wd_dma` | 386, WDATXT-FASST, DMA 3 | 316 / 316 / 316 |
| `cei` | 386, 3Plus, BIOS 3.11 | 608 / 606 / 613 |
| `may` | 386, Maynard, CPU | 636 / 635 / 782 |
| `may_dma` | 386, Maynard, DMA | passes; 86Box takes no time for it, so its speeds mean nothing |
| `at_blind`, `at_cpu`, `at_dma3` | 286 AT, WDATXT-FASST | 446 / 318 / 470, 319 / 318 / 186, 315 / 314 / 315 |
| `xt_blind`, `xt_cpu`, `xt_dma` | 8088 XT, WDATXT-FASST | 109 / 79 / 104, 79 / 79 / 68, 304 / 300 / 304 |
| `g0` | as `wd_blind`, card's BIOS off, DOS from a floppy | 1865 / 635 / 1965 |
| `v_blind`, `v_cpu`, `v_dma` | 386, WDATXT-FASST, **SST's 1993 driver**, `/QUICK` | 1851 / 1834 / 1580, 646 / 643 / 610, 316 / 315 / 316 |

All pass. SST's driver failed or hung on the short and odd lengths of the full test, so it was run without them.

## Windows 95

`SGTEST` writes 1 MB and reads it back in several sizes, comparing every byte. All pass, none wrong.

| Card | PC | Output |
|---|---|---|
| WDATXT-FASST, fast blocks | XT with Inboard 386/PC | [two runs](win95_wdatxt_blind.txt) |
| 3Plus | 386, 16 MHz | [run](win95_cei3plus.txt) |
| Maynard | 386, 16 MHz | [run](win95_maynard.txt) |

- WDATXT-FASST a byte at a time: 226 KB/s written, 300-311 read, PASS. The output was not kept.
- Two files from a CD-ROM on the WDATXT-FASST were identical to the disc image.
- All three install with Have Disk, by name.
- Speeds are only good once Windows has settled: a run 10 seconds after the desktop came up gave 302 to 1542 KB/s.

## A drive that pauses

86Box [changed for the test](pausing_drive.diff): the drive stops after every 300 (or 5,000) data bytes, and bytes read meanwhile are lost.

| | Result |
|---|---|
| DOS, fast blocks, every 300 / 5,000 | PASS, 497 / 614 KB/s read (`g300`, `g5000`) |
| DOS, a byte at a time, WDATXT-FASST and Maynard | PASS, 563 KB/s read |
| Windows 95, fast blocks, every 300 | [PASS](win95_wdatxt_pausing_drive.txt), 241-265 KB/s in 24 to 64 KB pieces |

The card's own BIOS 3.33 does not survive this in fast blocks: the PC stops at "Starting MS-DOS", before any driver of ours. The DOS runs in fast blocks
therefore start from a floppy with that BIOS off.

## Not covered

A real card; tapes and removable drives; removing the Windows driver; a DOS CD-ROM driver on top; EMM386; network adapters.
