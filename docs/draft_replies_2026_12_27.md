# Replies, 2026-12-27

Drafts. All three sent by the owner 2026-12-27; any edits to the wording are not recorded here.

## Vortex (VOGONS) - SENT

```
Hi Vortex,

Thank you, this is just what I needed. I don't know my friend's BIOS version yet, so I will ask him, along with how his jumpers are set.

I looked inside the Windows 95 fd8xx.mpd and it agrees with you. It tries C800, CA00, CE00 and DE00, and then E800 and EA00 as well. It only does that if Windows has not given the card an address. If Windows has, it tests that one and no other, so a wrong address in Device Manager could be all that is wrong on his machine.

It doesn't need the BIOS to find the card. It checks the data window directly, and only looks at the BIOS to choose the drive order. The string in my copy is "IBM F1 BIOS" rather than P2. I have a v8.5 BIOS image with the same string in it, which fits what you said about 8.4 and 8.5 scanning in reverse.

Thanks as well for the explanation about the ST01 being found twice. I would not have worked that out. If I try 16-bit or 32-bit moves on the data window I will post what happens.

Thanks again for your continued help,
Mike
```

## Simon - SENT

```
Thanks for the video link, and for working on the answers. No rush.

Three more things about the SCSI card, if you have it in front of you:
1. The BIOS version it shows when the PC starts, for example v8.2 or v8.5.
2. Which address and interrupt its jumpers are set to.
3. In Device Manager, the card's Resources page. The Windows driver only looks at the address shown there, so it has to match the jumpers. If there is a "Basic configuration" with a memory range and no interrupt, please try that one too: the driver can work without an interrupt.

Thanks again for all your help,
Mike
```

## Ray (SIV) - SENT

```
Hi Ray,

I ran [ Volumes ] in V5.89 with floppies in both drives. It did not freeze this time. The window opened in under a minute and listed all 13 drives, A: to M:. Picture attached. The disk in A: is not reading properly, so its label is nonsense, but SIV carried on past it. I have not repeated the full save.

The tooltip on CPU-0 works, second picture.

Mike
```

Attach: volumes_1.png and tooltip_cpu0.png from docs/captures/2026-12-27_siv_floppies/
