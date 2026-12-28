# VOGONS and Simon: the Windows 95 driver for the two SCSI cards (2026-12-28)

## VOGONS

```
@Vortex @Disruptor - one more for the two SCSI cards: we now have our own Windows 95 driver, and it runs both the Future Domain TMC-850 family and the Seagate ST01/ST02. There is no need to make one from Microsoft's file any more. The DOS driver is in the same folder:
[url=https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/tmc850_st01]Windows 95 and DOS drivers for TMC-850 and ST01/ST02[/url]

What it does:
[list]
[*]Moves data 32 bits at a time where the drive allows it.
[*]Notices when a drive pauses and a byte is lost, and does the command again slowly.
[*]Finds the card by itself and needs no interrupt.
[/list]
In 86Box, on the ST01, it writes at about 917 KB/s against 751 for Microsoft's driver, and reads at about the same speed. Every byte read back was right, also with an emulated card that loses bytes on purpose, and a CD-ROM drive works too.

What it does not do yet: let a slow drive off the bus while it works, so Windows waits for a tape or CD drive that is winding or seeking.

It has only run in the emulator so far. If you or mkarcher try it on a real card, please use a disk you can lose, and let us know how it goes, working or not.

Thank you both again for your continued input.
```

## Simon (vcfed conversation)

```
Hi Simon,

Your card now has a Windows 95 driver of our own as well, next to the DOS one:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/tmc850_st01

It moves data 32 bits at a time, which was 9% quicker than single bytes in the DOS test you ran on your card. It also notices if the drive pauses and a byte gets lost, and does that command again. So far it has only run in 86Box, where everything it read back was right.

There is no need to change anything: Microsoft's driver works on your 5150. If you would like to try ours, please only do it with a disk you can lose. The steps are on that page. In short: remove the Future Domain entry in Device Manager, then add ours with Have Disk. To go back, remove ours and add the Future Domain card again from Windows' own list.

If you do try it, I'd love to know how it goes, working or not. Your tests on the real card are what made this driver possible, so thank you again.

Mike
```
