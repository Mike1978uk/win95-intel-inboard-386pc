# VOGONS drafts: the two SCSI cards in 86Box (2026-12-28, for the owner to approve and post)

Post after the 86Box pull request for the TMC-850M is open, and put its link in. One post can hold both.

## To Vortex

```
Hi Vortex,

The Future Domain TMC-850M is now offered to 86Box: <link>. An AT starts from the card's own BIOS, and Windows 95 runs a disk on it with its own FD8XX driver.

Your tip that the ST01 is a close relative was right, so we have that one in 86Box too and will offer it next. It shows itself twice at C800 and CA00, just as you said. It also turned out that Microsoft's FD8XX driver runs the ST01 once its register addresses are moved 200h lower, so Windows 95 now has a driver for it:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/drivers/st01

So far that is in the emulator only, not on a real card.

Thanks for the BIOS notes and for pointing us to the FD8XX source, they saved us a lot of guessing.
```

## To Disruptor

```
Hi Disruptor,

You asked in September about the ST01. We don't have one, but we now have it emulated in 86Box, where DOS starts from it, and there is a Windows 95 driver:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/drivers/st01

Windows 95 needs a 386, so that won't help in mkarcher's turbo XT, but a DOS driver is next on our list.

It has only run in the emulator so far. If mkarcher is willing, two things from the real card would help: the BIOS version on its label, and how the jumpers are set. We also have a small DOS test program for the card; it takes under a minute and never writes to a drive:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/tools/fdprobe

Thanks for suggesting it, we wouldn't have looked at this card otherwise.
```
