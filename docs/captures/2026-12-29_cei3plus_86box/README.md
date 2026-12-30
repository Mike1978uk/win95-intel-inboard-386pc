# CE-Infosys (CEI) 3Plus SCSI card in 86Box, 2026-12-29

A WD33C93A card with 64 KB of its own memory. Built from [Vortex286](https://www.vogons.org/viewtopic.php?p=1465088#p1465088)'s
tracing of a real board, their notes and their dump of its BIOS (version 3.11, 1993). Emulator only: nothing here has run on a real card.
Source: `src/scsi/scsi_cei3plus.c`, branch `cei-3plus`, worktree `86box_cei`; offered to 86Box on 12-30 as [#10686](https://github.com/86Box/86Box/pull/10686).

## Results

Each test starts DOS 6.22 with the card's own BIOS, copies a 600,001-byte file and compares every byte on the host (`cei_cmp.py`).

| Machine | Address, IRQ, BIOS | Result |
|---|---|---|
| 386DX-33, 16-bit slot | 320h, 5, C800h | FORMAT, copies, starts DOS from its own disk: all bytes match |
| same | 330h, 10, CC00h | starts, copies match |
| same | 340h, 11, D000h | starts, copies match |
| same | 320h, 15, E000h | starts, copies match |
| same | 350h, 15, D800h | The card's BIOS stops: "I/O address conflict" (below) |
| IBM XT, V20, 8-bit slot | 320h, 5, C800h | The original BIOS finds the disk, then hangs (below) |
| same, test copy of the BIOS | same | DOS from a floppy reads and writes the disk; the copy matches ([picture](xt_v20_8bit_slot.png)) |

The 340h/IRQ 11 and 320h/IRQ 15 rows were run again on the final build: copies match.

## Limits of the real card, from its BIOS

- **350h:** the BIOS tries only 320h, 330h and 340h when it runs from ROM. 350h is for software that brings its own driver.
- **Processor:** the BIOS uses 80186 instructions (PUSHA, PUSH immediate), so a V20, 80186, 286 or better. Not an 8088.
- **8-bit slot: no** (corrected 2026-12-30). The BIOS has code for one, but [Vortex286](https://www.vogons.org/viewtopic.php?t=112093&start=100) found that the high memory chip has no path to the low half
  of the bus, so this card cannot work there. The code is probably for a sister card. 86Box correction: [#10724](https://github.com/86Box/86Box/pull/10724).
- **IBM XT** (emulated only; the real card needs a 16-bit slot): the BIOS times its delays with port 61h bit 4, which the AT toggles and an XT does not, so it waits forever
  after the search. Vortex286: port 61h is read by a function at 15CBh. Skipping that delay (one byte at 15CBh, plus the
  checksum) is what the last row tests. The copy is for testing only and is not offered.
- **Starting from the disk:** the BIOS leaves that to the PC. The XT's own BIOS then goes to BASIC, so an XT needs a DOS floppy.
- 86Box can filter cards by slot, not by processor, so nothing stops someone choosing it with an 8088.

## Assumptions in the model

- Transfer rate 1.5 MB/s: not measured on this board.
- Bit 4 of the command register keeps the PC away from the chip, and in an 8-bit slot a byte written to base+5 lands in the low
  half. The BIOS's slot test needs that; removed in #10724 with the 8-bit slot.
- Command bits 2 and 12. Vortex286, 12-30: bit 2 is always clear and, with bit 3, chooses the memory chip that starts; bit 12 is set once, at 0BFBh.

## Test set-up traps

- This PC's BIOS starts from C: first, so a blank test disk needs a start sector that hands over to the floppy (`tofloppy.py`).
- Not tested: Windows 95, more than one drive, CD-ROM, disks over 32 MB, the OS/2 driver.
