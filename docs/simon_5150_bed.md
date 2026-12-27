# Simon's IBM 5150 as a virtual machine

A copy of Simon's PC in 86Box, to work on their problems without asking them to run every test. Bed `vm_simon` (not in git), our fork `auto-irq9`
from `859e888d5`. Started 2026-12-27. Their files and BIOS dump are theirs and stay outside the repository.

## What they have, and what the bed has

| Part | Simon's PC | Source | Bed |
|---|---|---|---|
| Board | IBM 5150, 64 KB | photo, 09-29 | Inboard machine with the 5150's switch wiring; the rest is a 5160 |
| BIOS | Super PC BIOS v2.5, 05/02/12 | their dump, 10-04 | same |
| Processor | Intel 486DX2, shown as 32 MHz (a 386 before November) | System Information picture, 12-24 | 486BL3 with a 387: the Inboard model takes no 486DX2 |
| Memory | 5 MB | Norton, 12-24 | same |
| Graphics | ATI Mach32 ISA, BIOS 112-18918-100 | MSD, 09-30 | Mach32 ISA, BIOS 112-18900-100 |
| SCSI | Future Domain, BIOS **v8.2** at DE00, interrupt 5 | MSD 09-30, `CONFIG.SYS` 12-24 | our TMC-850M, BIOS **v8.5** at DE00 |
| Disks | about 500 MB, 1 GB and 1 GB on SCSI, in September | MSD | one 2 GB SCSI disk, started by the card's BIOS |
| Floppy | 1.44 MB, Long Shine controller with its own BIOS at CC00 | MSD | plain controller, no BIOS |
| Ports | COM1, COM2, LPT1 | MSD | COM1, COM2, LPT1 |
| Network | none seen | MSD | 3C509B, for our remote agent only |

**Not modelled:** MSD shows 1 KB of RAM at DF80, inside the card's window (offset 1800h). Linux's driver for these cards mentions on-board RAM
too. Our model returns BIOS bytes there.

**Wanted from Simon:** a dump of the v8.2 BIOS, and the `FDPROBE` report.

## The BIOS dump

Taken with `INBRDPC.SYS` loaded, which changes six bytes at F000:E05B. Unchanged, it gives a black screen. Those bytes are put back in the bed's copy.

## Results

- Windows 95 (our 08-24 release) starts from the SCSI disk through the card's BIOS and reaches the desktop on their BIOS. Colours are wrong: that image has a
  Mach8 driver, Simon uses ATI's Mach32 driver.
- Simon's "Init Failure" on `fd8xx.mpd` reproduced and cured here: [capture](captures/2026-12-27_simon_init_failure/README.md).
- Two disks for it: `simon.img` (our release image, as Simon's) and `agent.img` (our test disk, with the remote agent and boot log on; used for the driver runs).
