# Draft: a VOGONS thread of its own for the SCSI drivers

Posted 2026-12-28 with the owner's approval: https://www.vogons.org/viewtopic.php?t=113592

Edited the same evening. The owner added a line that Claude Code was used: **VOGONS rule 9 asks for AI use to be disclosed**, and a moderator asked for it. Then the
second version of the Windows driver and the real-card run went in.

Title: New DOS and Windows 95 drivers for Future Domain TMC-850 and Seagate ST01/ST02 SCSI cards - testers wanted

```
I've written new DOS and Windows 95 drivers for two families of old 8-bit SCSI cards: the Future Domain TMC-850 and the Seagate ST01/ST02.

(the owner's line about Claude Code)

They are free, with source:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/tmc850_st01]Drivers, install steps and test program[/url]

[b]The DOS driver now runs on a real TMC-850, my friend Simon's. The Windows driver has only run in the 86Box emulator so far, on a TMC-850M and an ST01.[/b] I'm looking for people with a real card, an ST02 included. Please use a disk you can lose.

[b]DOS: TMCASPI.SYS[/b]
[list]
[*]An ASPI driver, for CD-ROM drives and other SCSI devices. The card's BIOS still runs the hard disks.
[*]Runs on an 8088 and takes 2.4 KB of memory.
[/list]
[b]Windows 95: TMCX.MPD[/b]
[list]
[*]One driver for both families. Windows 95 has its own for the TMC-850 but none for the ST01.
[*]Finds the card by itself and needs no interrupt.
[*]Notices when a drive pauses and a byte is lost, and does the command again slowly.
[*]In 86Box, on the ST01, it writes at about 917 KB/s against 751 for Microsoft's TMC-850 driver changed to run that card. Reads are about the same.
[*]New since the first version of 28 December: a slow CD drive no longer freezes Windows while it works. If your TMCX.MPD is 6,656 bytes, please download it again.
[*]Not tested with tape drives, so please don't use it for backups on tape.
[/list]
[b]The safest first test[/b] is TMCTEST in DOS. Without /WRITE it only reads, so please leave /WRITE off on a disk you care about.

If you try any of it, please tell me the card, its BIOS version, the PC and what happened, working or not.

Both cards are also in 86Box now, for its next version.

Thank you to Vortex and Disruptor, whose notes on these cards in [url=https://www.vogons.org/viewtopic.php?t=112093]my Inboard 386 thread[/url] got this started, and to my friend Simon, who ran our early DOS timing test on a real card.
```
