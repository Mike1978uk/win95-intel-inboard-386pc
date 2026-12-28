# VOGONS post: the two SCSI cards (2026-12-28, for the owner to post)

BBCode, for Vortex and Disruptor. Thread: https://www.vogons.org/viewtopic.php?p=1465088#p1465088

```
@Vortex @Disruptor - an update on the two SCSI cards you helped us with.

Both have been accepted into 86Box and will be in its next version:
[list]
[*][url=https://github.com/86Box/86Box/pull/10604]Future Domain TMC-850M[/url]
[*][url=https://github.com/86Box/86Box/pull/10608]Seagate ST01[/url] (the version with the 16 KB BIOS)
[/list]
In the emulator, a 386 AT starts from a disk on either card. Windows 95 on our emulated XT with the Inboard 386/PC runs a disk on either card too, with every byte read back correctly.

[b]Windows 95 driver for the ST01[/b]
Windows 95 comes with a driver for the TMC-850M but not for the ST01. Vortex, you were right that the two are close relatives: Microsoft's FD8XX driver runs the ST01 once its register addresses are moved 200h lower. We can't share Microsoft's file, so there is a small DOS program that makes the ST01 driver from the one on your own Windows 95 CD. The program, the set-up file and the steps are here:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/drivers/st01]ST01 driver for Windows 95[/url]

The driver has only run in the emulator so far, so please treat it as untested on a real card and don't try it on a disk you care about.

[b]DOS[/b]
Disruptor, Windows 95 needs a 386, so this won't help in mkarcher's turbo XT yet. A DOS driver for both cards is next on our list. If mkarcher is willing, two things from the real ST01 would help us: the BIOS version on its label, and how the jumpers are set. We also have a small DOS test program for these cards. It takes under a minute and never writes to a drive:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/tools/fdprobe]FDPROBE[/url]

Thank you both for your continued input. Vortex, your BIOS notes and the pointer to the FD8XX source saved us a lot of guessing. Disruptor, we wouldn't have looked at the ST01 if you hadn't asked.
```
