# Future Domain TMC-850M modelled in 86Box, 2026-12-27

For Simon's card ([plan](../../future_domain_tmc950_2026_12_24.md)). Fork branch `auto-irq9`, `8399e1b5d`; bed `vm_tmc950` (a copy of `vm_5160_dbg`),
card at DE00, IRQ 3, one 32 MB SCSI disk on ID 0.

| Proof | Result |
|---|---|
| Future Domain BIOS v8.5 (`TMC850M.BIN`) | Finds the card, lists the disk with the right name (at CE00) |
| Windows 95's own `fd8xx.mpd` (8,352 bytes, 95a) | Starts, disk is D: |
| `SGTEST` 1 MB, targets keep the bus | No wrong bytes; 634 KB/s written, up to 942 read |
| `SGTEST` 1 MB, targets disconnect | No wrong bytes; 455 disconnects, 455 reselections |
| [`FDPROBE`](../../../tools/fdprobe/README.md) from DOS | Card, disk and IRQ 3 found; bytes, words and dwords all read right ([report](fdprobe.txt)); with the BIOS on it reads out v8.5 ([report](fdprobe_bios_on.txt)) |

Speeds are the bed's: it does not price this card's bus. **Not checked against a real card.** Taken from how the two
programs use it, not from a data sheet: the bits below, that the interrupt means reselection, and what an access does when no byte is ready.

## Registers, from `fd8xx.mpd` and the v8.5 BIOS

| Bit | Status (read, base + 1C00h) | Control (write) |
|---|---|---|
| 01 | BSY | RST |
| 02 | MSG | SEL |
| 04 | I/O | BSY |
| 08 | C/D | ATN |
| 10 | REQ | start arbitration |
| 20 | SEL | parity on |
| 40 | parity error | interrupt on |
| 80 | arbitration done | drive the data bus |

Reading or writing base + 1E00h moves one byte and acknowledges it. The v8.5 BIOS looks at C800, CA00, CE00, DE00, E800 and EC00; the
Windows driver ends its list with EA00 instead.

## Installing it by hand

[`FD8.REG`](FD8.REG) turns an existing SCSI node (`Root\SCSIAdapter\0001`) into this card: `FD8XX.MPD`, memory DE000-DFFFF, IRQ 3. The file goes
in `WINDOWS\SYSTEM\IOSUBSYS`. So the driver runs on this machine type (Inboard, Windows 95a) once Windows holds the right address: Simon's "Init Failure"
is not the driver refusing an XT. (Cause found later that day: [capture](../2026-12-27_simon_init_failure/README.md).)

## A fault in our disconnect code (not in 86Box, which has none)

A target that disconnected let go of the bus only after four more status reads. `fd8xx.mpd` stops reading, so it was never reselected and
the disk hung. Fixed in the shared code (`ed514bb53`), so the T130B model has it too.

## On current 86Box, evening

Branch `tmc950-pr` moved to master of 12-27, 1 KB of RAM added at 1800h (Microsoft's MSD shows it on Simon's card), without our interrupt 9 change.
Windows 95 starts; [`SGTEST`](sgtest_master_ram.txt) on the card's disk, 1 MB six ways: 0 wrong. The RAM itself was not tested.

## The card's BIOS

With the card's BIOS on, its disk took over as C: ahead of the XT-CF, at CE00 and at DE00; the Windows tests ran with the BIOS off (`boot = 0`).
