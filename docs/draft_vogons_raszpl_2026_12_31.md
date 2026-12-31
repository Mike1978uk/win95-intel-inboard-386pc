# Reply to rasz_pl, Rancho thread. POSTED 2026-12-31: https://www.vogons.org/viewtopic.php?p=1465738#p1465738

```
Thanks for the listing, it had enough in it to name the chip family. I went through it with Claude Code (AI) against NCR's data sheet, so this comes from reading your listing only. Nothing has been run on a card.

It looks like an NCR 53C90 family chip (the "ESP"), most likely the 53C94 class, at 330h:

330/331  transfer count, low and high
332      FIFO (16 bytes)
333      command
334      read: status, write: target ID
335      read: interrupt cause, write: selection timeout
336      read: sequence step, write: sync period
337      read: bytes in the FIFO, write: sync offset
338      configuration 1
339      clock factor
33B      configuration 2
33C      configuration 3

The command values fit too: 02 resets the chip, 03 resets the SCSI bus, 42 selects with ATN, 10 transfers, 90 transfers with DMA, 11 and 12 finish a command.

The setup values: 17h in configuration 1 is own ID 7 with parity on. Clock factor 5 means a 20 to 25 MHz clock, and timeout 93h is then about 250 ms at 24 MHz.

Why 53C94 and not the first 53C90: it uses configuration 3, which the 53C90 does not have, and it uses 16-bit DMA on channel 6. The value 3 there sets up DMA in bursts, so I read the flag it stores as "can do bursts".

One thing I can't explain: it writes FFh to configuration 2 and expects DFh back. NCR's sheet does not account for that, so it may be another maker's version of the chip.

I could not find which board it is. It shares port 330h with the Adaptec 1542, but the registers are not the 1542's. The marking on the largest chip would settle it, if you can get a photo.

Data sheet: https://cdn.hackaday.io/files/18974811783616/NCR_53C94_53C95_53C96_Data_Sheet_Feb90.pdf
The same chip family is in the Linux driver esp_scsi and in NetBSD: https://man.netbsd.org/esp.4
```
