# Draft: 86Box pull request for the CEI 3Plus (approved by the owner and sent 2026-12-30 as #10686)

Gates passed 12-29 (docs/captures/2026-12-29_cei3plus_gates). The owner saw it start DOS and copy files.

## Title

SCSI: Add the CE-Infosys 3Plus

## Body

Adds the CE-Infosys (CEI) 3Plus, an ISA SCSI card with a WD33C93A and 64 KB of its own memory. The chip fills that memory and the PC reads it through a data port, so the card uses no ISA DMA. It uses the WD33C93 core that is already in 86Box, unchanged.

Vortex286 on VOGONS traced a real board, worked out its ports and command bits, and supplied its BIOS (version 3.11, 1993). Without that this card could not have been added.

It is a 16-bit card that also works in an 8-bit slot, so it is offered on both kinds of machine.

**Tested**

- With its own BIOS on a 386DX-33: format, system transfer and copies on a 31.5 MB disk, then starting DOS from that disk. Every copied file matches byte for byte.
- Ports 320h, 330h and 340h, and IRQ 5, 10, 11 and 15.
- In an 8-bit slot on an IBM XT with a V20: copies match, but only with a test copy of the BIOS (see below).
- Added and configured from the Settings window, on an AT and an XT; it is not listed when its BIOS image is missing.
- Before and after, no difference: four machines without the card, and the Maynard and WDATXT cards, which share the chip code.

**Limits that come from the card's own BIOS**

- It needs a V20, 80186 or better, not an 8088.
- On an IBM XT it finds the disk and then hangs: it times a delay with port 61h bit 4, which an XT does not toggle. I expect a real XT to do the same. For the test above I skipped that delay.
- It does not look for the card at 350h. That address is only useful to other software.
- IRQ 10, 11 and 15 can be chosen on an XT, as on the real jumpers, but do nothing in an 8-bit slot.

**Not tested / not modelled**

- Not compared with a real card. The transfer rate, 1.5 MB/s, is an assumption.
- Windows 95, OS/2, more than one drive, CD-ROM and disks above 32 MB.

The BIOS image goes to 86Box/roms separately.

This was written with AI help (Claude).

🤖 Generated with [Claude Code](https://claude.com/claude-code)
