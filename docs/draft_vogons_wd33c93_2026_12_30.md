# Drafts, 2026-12-30: reply to Vortex286, and a thread for the WD33C93 drivers

Both posted 2026-12-30 with the owner's approval: [the reply](https://www.vogons.org/viewtopic.php?p=1465594#p1465594) and [the thread](https://www.vogons.org/viewtopic.php?t=113611).

## 1. Reply in https://www.vogons.org/viewtopic.php?t=112093

```
@Vortex286 Thank you, and well found. The OS/2 driver moves data the same way ours does, which is good to know. It also showed us something we had missed: WD33C93 register 11h sets the shortest time per byte even without synchronous transfers. The WDATXT's BIOS sets 40h there; our drivers now use 20h, as the OS/2 driver does.

The DOS and Windows 95 drivers are ready to try, for the WDATXT-FASST and the CEI 3Plus. As a bonus they also run the Maynard 16-bit SCSI Adapter, a card with the same chip that was already in 86Box:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/wd33c93]Drivers, install steps and test program[/url]

They have only run in 86Box so far, so yours would be the first real card. The DOS driver is the safe start, on your 286:

1. DEVICE=C:\WD33ASPI.SYS in CONFIG.SYS
2. WD33TEST 0 (the number is the SCSI ID of a disk). It only reads. Please leave /WRITE off on a disk you care about.

What it prints at start-up and the test's output are all I need. If you have time, two things only a real card can tell us:
- Is it faster or slower than SST's own driver on your PC? In the emulator the two read at about the same speed.
- Does it also pass with W1 set for demand-driven (blind) I/O? If a drive pauses in the middle of a block, our driver should notice and read again more slowly.

If anything goes wrong in those modes, adding /P makes it wait for every byte.

One question: does any of your cards have a zero-wait-state jumper?

As before, this work is done with the help of an LLM, Claude Code; that includes the drivers and this post.

Thank you for your continued input.

Mike
```

## 2. New thread, in the forum where https://www.vogons.org/viewtopic.php?t=113592 is

Title: New DOS and Windows 95 drivers for WDATXT-FASST, CE-Infosys 3Plus and Maynard 16-bit SCSI cards - testers wanted

```
Here are new DOS and Windows 95 drivers for three ISA SCSI cards with the Western Digital WD33C93 chip:
[list]
[*]Western Digital WDATXT-FASST (8-bit)
[*]CE-Infosys 3Plus SCSI (16-bit)
[*]Maynard 16-bit SCSI Adapter
[/list]
They are written with the help of an LLM, Claude Code, as is this post. They are free, with source:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/wd33c93]Drivers, install steps, limits and test program[/url]

[b]They have only run in the 86Box emulator so far, not on a real card.[/b] I'm looking for people with one of these cards. Please use a disk you can lose.

[b]DOS: WD33ASPI.SYS[/b]
[list]
[*]An ASPI driver, for CD-ROM drives and other SCSI devices. The card's BIOS still runs the hard disks.
[*]Takes about 4 KB of memory. Runs on an 8088 with the WDATXT-FASST; the other two cards need a 286.
[/list]
[b]Windows 95: WD33X.MPD[/b]
[list]
[*]One driver for all three cards; pick yours by name when you install it.
[*]Needs no interrupt on the WDATXT-FASST and the Maynard.
[*]Not tested with tape or removable drives.
[/list]
Both drivers notice when a drive pauses and bytes are lost, and do the command again slowly.

[b]The safest first test[/b] is WD33TEST in DOS. Without /WRITE it only reads.

If you try any of it, please tell me the card, its BIOS version, the PC and what happened, working or not.

The WDATXT-FASST and the 3Plus will also be in 86Box's next version; the Maynard was there already.

Thank you to Vortex286, who traced the first two cards and shared the notes, datasheet and BIOS in [url=https://www.vogons.org/viewtopic.php?t=112093&start=100]my Inboard 386 thread[/url]. Without that there would be no drivers.

Which old SCSI cards do you still use? If yours has no Windows 95 driver, or a poor DOS one, tell me which it is. My drivers for the Future Domain TMC-840/850/880 and Seagate ST01/ST02 are [url=https://www.vogons.org/viewtopic.php?t=113592]here[/url].
```
