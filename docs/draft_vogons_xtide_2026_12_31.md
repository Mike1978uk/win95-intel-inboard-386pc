# VOGONS thread for the XT-IDE driver. POSTED 2026-12-31: https://www.vogons.org/viewtopic.php?t=113620 (with "Reply here, or open an issue on GitHub" added at the owner's request)

Title: XT-IDE and Lo-tech XT-CF: 32-bit disk driver for Windows 95

```
Windows 95 has no driver for the 8-bit XT-IDE and XT-CF cards, so it runs the disk through the BIOS in MS-DOS compatibility mode. This is a 32-bit driver for them. As far as I could find it is the first one for Windows 9x; if you know of another, please say.

It runs the C: drive of my IBM 5160 with an Intel Inboard 386/PC, on a Lo-tech XT-CF. The machine does not have to be an XT: Windows 95 on any 386 or 486 with one of these cards is what it is for.

What it does:
- the disk leaves compatibility mode
- requests of up to 64 KB: 64 KB file reads at 457 KB/s here
- waits for the card at measured times instead of polling it all the time, so the bus is free for other cards

Which cards:
- Lo-tech XT-CF: tested on a real one
- XT-IDE Rev 1, or Rev 2/3/4 set to "XTIDE rev1" in the XTIDE Universal BIOS: tested in 86Box only
- XT-IDE Rev 2/3/4 in the default "Hi-Speed" setting: not supported

Known limit: the processor moves the data, so a 64 KB request keeps it busy for about 140 ms on my machine. With a BlueSCSI network adapter the network slows down while the disk is busy; I have not measured it with an ordinary network card.

Back up the disk first. I would like to hear from anyone with a real XT-IDE card, that is the part I can't test.

Driver, install steps and source: https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/xtide_mpd

The driver was written with Claude Code (AI); I test it on the real machine.

This is part of a bigger project, Windows 95 on an IBM XT, with SCSI, video, sound and network drivers too: https://github.com/Mike1978uk/win95-intel-inboard-386pc
```

Line added 2026-12-31 to the first post of the Future Domain, WD33C93 and Rancho threads (the Inboard post already links the home page):

```
Everything from this project, with drivers for other cards too: https://github.com/Mike1978uk/win95-intel-inboard-386pc
```
