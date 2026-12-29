# Draft: 86Box pull request for the WDATXT-FASST (NOT APPROVED, NOT SENT)

Fill the Tested section from the results only. Owner approves the wording and does the hands-on check (G10) first.

## Title

SCSI: Add the Western Digital WDATXT-FASST

## Body

Adds the Western Digital WDATXT-FASST, an 8-bit ISA SCSI card from the late 1980s: a WD33C93 behind a WD83C580A bus chip, with a Columbia Data Products SST BIOS. It uses the WD33C93 core that is already in 86Box.

Vortex286 on VOGONS traced a real board, wrote down its ports and jumpers, and pointed me to its BIOS. Without that this card could not have been added. The chip follows Western Digital's WD33C93A data sheet, and the transfer rate comes from the SST owner's manual.

The card's software needs four things from the data sheet that the core did not do yet. They are switched on by this card only, so the Maynard and PC-98 cards should run as before:

- polled data during Select-And-Transfer goes through the data register
- a drive that ends a command early gives an "unexpected phase" interrupt
- after that, Select-And-Transfer resumes from the Command Phase register
- a "disconnected" interrupt follows the end of the command

**Tested**

- With its own BIOS 3.33: format, system transfer and copies on a 31.5 MB disk, then starting DOS from that disk, in all four transfer modes (DMA 1, DMA 3, polled, demand-driven). Every copied file matches byte for byte.
- With the original 1993 DOS drivers and interrupts on: a 1.8 MB copy matches, and an ASPI test program passes.
- On a 386DX-33 AT, a plain 8088 XT and the Inboard 386 machine.
- Added and configured from the Settings window; it is not listed when its BIOS image is missing.
- Before and after, no difference: four machines without the card, and one with the Maynard card, which starts as before (start-up only, no driver).

**Not tested / not modelled**

- Not compared with a real card.
- The PC-98 card that shares the WD33C93 core: I do not have its ROMs.
- Windows 95, more than one drive, CD-ROM and disks above 32 MB.
- The BIOS uses commands 14h and 16h to fetch status and message bytes. The data sheet lists them for the target role only; that the chip accepts them from the initiator is inferred from the BIOS.
- Disconnect and reselect, and the length of a selection timeout.

The BIOS image goes to 86Box/roms separately.

This was written with AI help (Claude).

🤖 Generated with [Claude Code](https://claude.com/claude-code)
