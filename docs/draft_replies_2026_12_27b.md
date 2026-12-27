# Replies, 2026-12-27 (evening)

Simon's sent by the owner 2026-12-27; Ray's too, with `siv590_5160.png` attached; small edits to the wording are not recorded here. The first three replies of the day are in [draft_replies_2026_12_27.md](draft_replies_2026_12_27.md).

## Simon - SENT

```
Hi Simon,

That is great news, thank you for trying it and for the pictures. Your Performance page now says 32-bit for both the file system and virtual memory, so Windows is using its own driver for your SCSI disk and no longer going through DOS.

Yes, please do write it up on vcfed.org. You found it on a real 5150, and it can catch anyone with an Inboard and a Windows disk driver. The short version is: add inbrdpc.sys under [SafeList] in C:\WINDOWS\IOS.INI and restart. The longer explanation is here if you want to link to it:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/blob/master/docs/ios_safelist_howto.md
The line was missing from the Windows image I published, so that one was my fault. It will be in the next image.

You are right about the Adaptec 6260. I looked it up in Adaptec's own data sheet: its DMA is 8-bit only, and it can also do ordinary transfers 8 bits at a time. The address pins are fine too. It uses only the first ten, and they are all on an 8-bit slot. The difficulty is the card around the chip. On the AHA-1520 the DMA jumpers go to the longer 16-bit part of the slot, so a 5150 can't reach them. Of its interrupts (9, 10, 11 and 12) only 9 reaches an 8-bit slot, where it is called 2. So I would try it without DMA, on interrupt 9. I have not checked whether the Windows driver can work 8 bits at a time. Do you have one of these cards, and which model is it?

Good luck with Winstone 96. I would like to know if it gets past 1-2-3 now that the disk is right.

Thanks again for all your help with this,
Mike
```

## Ray (SIV) - SENT

```
Hi Ray,

It works: with SIV32L -SIVRES the logos show, the Blue Lightning chip, IBM and Windows 95. Picture attached, taken on the 5160 itself. That is an 8-bit 1983 PC with 5 MB of memory.

There was no wallpaper to remove. Our own display driver paints the desktop background itself, so Windows is not holding a picture for it. A normal 800x600 wallpaper cost about 2.3 MB of memory on this machine, which is why we did it. The details and pictures are here if you want a look:
https://github.com/Mike1978uk/win95-intel-inboard-386pc/blob/master/features/wallpaper.md

Mike
```

Checked on the 5160: Windows' setting still names `DXTWALL.BMP`, but that file is not on the disk, so nothing is loaded.
