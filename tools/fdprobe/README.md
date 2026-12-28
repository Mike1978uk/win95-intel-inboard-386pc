# FDPROBE - a look at a Future Domain TMC-950 or Seagate ST01 SCSI card from DOS

For 8-bit cards with no I/O ports: the TMC-850 / 850M / 830 / 840 / 845 family (TMC-950 chip) and the Seagate ST01 and ST02,
which have the same registers at other addresses. It works out which it has.

1. Start plain DOS. No EMM386 and no Windows running.
2. Run `FDPROBE`. It takes under a minute and writes `FDPROBE.TXT` in the current directory.

It reports the card's address, BIOS and drives, which interrupt it raises, and how fast bytes, words and dwords read through the
card's memory window, checking each against a slow read. **It never writes to a drive.** While it works it masks interrupts 2 to 7, and it
resets the SCSI bus only if a drive stops answering.

Run on a real card on 2026-12-27 by Simon (an IBM 5150), whose report is in
[the TMC-950 notes](../../docs/future_domain_tmc950_2026_12_24.md). Also run in 86Box on our model of the card; speeds there mean nothing.
Built to run on an 8088. Source: `FDPROBE.C`.
