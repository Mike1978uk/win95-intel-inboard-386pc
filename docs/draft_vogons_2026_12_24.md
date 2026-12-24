# VOGONS replies, 2026-12-24

Drafts for the owner to edit and send. Nothing posted.

## Vortex (ST01 / TMC-950) - SENT 2026-12-24

Hi Vortex,

Thank you, this is a real help, and it corrects something I got wrong. I had told Disruptor the ST01 was a DMA card. As you say it is plain memory mapped I/O, so my DMA warning does not apply to it. I was wrong about the T130B chipset too.

Your timing is good, because a friend of mine has a Future Domain card of this family in his IBM 5150 with an Inboard 386/PC. His DOS driver is DCAM950, so it looks like a TMC-950. Windows 95's own driver for it, fd8xx.mpd, does not start on his machine, so his disk runs through the DOS driver.

I found the FD8XX source you mentioned in the NT 3.51 DDK. It has the whole register layout: one control/status address and a 512 byte window for the data. It also explains the "dribbling drive" problem, where the card holds the bus waiting for a slow drive and can end up one byte ahead, so it handshakes the first 16 bytes of a block by hand. It copies the rest a byte at a time. I also found the TMC-900 manual on archive.org.

One question if you don't mind. Do you know if the TMC-950 data window works with 16-bit or 32-bit moves, which the 8-bit bus would split into bytes? NetBSD's notes say the ST01 differs from it only in the addresses and the SCSI ID, which matches what you said about the memory map.

If I get anywhere with a driver for his card I will post it here, and with the right addresses it might be a start for the ST01 as well.

Thanks again,
Mike

## Red Ray (SIV) - SENT 2026-12-24 by the owner, in their own wording

Hi Ray,

Thanks for the explanation of the GPU part, that makes sense. I ran all three on the 5160 with the released V5.88. It started with no crash again.

CPU MHz: this one does give a speed. Most of the 200 passes are between about 137 and 145 MHz, with a few low ones (4.490, 49.15, 98.29, 98.93). Average 136.3, low 135.0, high 137.7, minimum 4.490, maximum 144.9 MHz. CHKCPU says 83.5 MHz on this machine, so SIV reads high, but it is steady.

CPU Timers: the QPC looks fine. It reports 1.193 MHz, and after about 100 seconds its offset was -0.001 s (-0.001 %). Media and Tick are 1.000 KHz, within 0.05 %. ACPI, HPET and Kernel QPC are NA. The TSC and CPU CLK show 0.000, and as far as I know this CPU has no TSC. The System line showed 0.000 MHz in the picture but 10.000 MHz when I read it about a minute before.

Save Local: this one did not finish. It worked through the sections slowly and was at number 43 [key-names] after 8 minutes. About two minutes later the machine stopped responding, although Windows still answered a ping. I don't know which section it had reached. My SCSI card has a CD changer, a CD writer, a Zip, a Jaz, an MO drive and a network adapter on it, so I wonder if it was one of the drive sections. Is there a way to leave sections out, or to log which one it is on? There was also a message about the tooltips needing a later COMCTL32 than V5.00.2614.3600, which is in the third picture.

Mike

Attach: cpu_mhz.png, cpu_timers.png and save.png from docs/captures/2026-12-24_siv/
