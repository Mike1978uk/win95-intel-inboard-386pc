# Reply to Disruptor and Vortex286 in the Inboard thread (t=112093), 2026-12-28

Approved by the owner and posted 12-28: https://www.vogons.org/viewtopic.php?p=1465166#p1465166 The names, link and list become BBCode when posted.

```
@DISRUPTOR@ Thank you, two weeks is no problem at all.

Your changer made me smile: my own 5160 has the same drive, a Nakamichi MJ-5.16S, on a Trantor T130B. Our DOS driver for that card sees it as five CD-ROM drives, one for each disc (LUN 0 to 4); I checked that again today. The new driver passes on the LUN in the same way, but it hasn't met a changer yet, so yours will be its first.

On disconnect/reconnect: the Windows 95 driver does support it now. A slow drive can let go of the bus while it works, and the hard disk carries on meanwhile. That came in after my post above, and it's tested in 86Box only. You're right about the DOS driver: it doesn't, so a drive keeps the bus until its command is done. DOS does one thing at a time anyway, so the program just waits, up to 30 seconds for each step, which should give a changer time to swap a disc.

Please download the files again before you test; both drivers are newer than when I posted:
@LINK@

If mkarcher uses the external disk as well: the ST01's own BIOS runs it in DOS, not our driver, so the 1 GB limit Vortex describes applies.

@VORTEX@ Thank you, this is a big help. I checked our drivers against your notes:

@LIST@
TMC-840 and 841: you found a real mistake of ours. We listed them as working, and they would not have. NetBSD's driver says the same as you, and names the 880 and 881 too. Both our drivers now notice the swapped MSG and C/D by themselves. I tested that on an emulated ST01 with the two signals swapped: the old DOS driver finds no drives there, the new one finds the disk and the CD-ROM drive.
ST01 and 1 GB: you are right, and our page is corrected. The 3.2 BIOS has no 10-byte commands. It gives an error past 1 GB; it doesn't wrap round to the start of the disk.
The disk sizes for each BIOS version, the RAM sizes and the rest are in our notes on the card, with your name.
@ENDLIST@
Your point about 8.x and disks over 8 GB is useful too: my friend Simon has a 36 GB disk on that card. Simon ran an earlier build of the DOS driver on it, a real TMC-950, and every byte read back right. That is still our only run on a real card.

If either of you knows someone with a TMC-840, 841, 880 or 881, I'd love to hear how the new version does on it.

As before, this work is done with the help of an LLM, Claude Code; that includes the drivers and this post.

Thank you both again for your continued input.

Mike
```
