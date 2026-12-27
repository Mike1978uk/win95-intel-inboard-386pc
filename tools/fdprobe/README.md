# FDPROBE - a look at a Future Domain TMC-950 SCSI card from DOS

For the TMC-850 / 850M / 830 / 840 / 845 family (8-bit cards with a TMC-950 chip and no I/O ports).

1. Start plain DOS. No EMM386 and no Windows running.
2. Run `FDPROBE`. It takes under a minute and writes `FDPROBE.TXT` in the current directory.

It reports the card's address, BIOS and drives, which interrupt it raises, and how fast bytes, words and dwords read through the
card's memory window, checking each against a slow read. **It never writes to a drive.** While it works it masks interrupts 2 to 7, and it
resets the SCSI bus only if a drive stops answering.

Tried in 86Box only (2026-12-27), on our model of the card: it finds the card and the disk, every byte is right at all three widths, and it names the
interrupt. Its speeds there mean nothing. Built to run on an 8088, but tried only on the 386-class bed. Source: `FDPROBE.C`.
