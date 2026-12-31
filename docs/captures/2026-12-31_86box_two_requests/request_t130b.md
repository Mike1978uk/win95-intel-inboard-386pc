The emulated Trantor T130B is more forgiving than the real card. A driver that loses data on real hardware can work perfectly in 86Box, and drives never let go of the SCSI bus while they are busy. This makes the model match a real T130B, so a driver that works here is much more likely to work on the card. It also brings back Trantor's own Windows driver, which stopped finding the card in November.

Nothing new appears for most users. People writing or testing SCSI drivers get a more honest card, plus one new T130B setting, off by default.

What changes:

1. Data moves in whole 128-byte blocks. The real card only hands over a full block, and loses one that the drive cuts short. The model used to know the drive's own length and hand over the short block. Measured on a real T130B, and the model now gives the same results in the same test.
2. New setting, "Targets disconnect before data". A drive that has the driver's permission lets go of the bus, then calls the card back, which raises the 5380's selection interrupt. This is standard SCSI behaviour that the model did not have. The 1 ms before the drive calls back is my own choice, standing in for a seek, not a measurement.
3. The card's interrupt line now needs a real pending interrupt. Before, switching the line on raised one with nothing waiting, and the next real one was lost.
4. The card's reset bit clears the card's own registers only. Before, it also reset the SCSI bus and dropped the command in progress.
5. On the T130B, a card reset no longer raises an interrupt. Trantor's Windows driver writes 80h to the control register and expects exactly 80h back. Since cc70d1b6b it reads 81h and gives up. That change is needed by the Rancho RT1000B, so the other cards keep it.
6. The T130B now answers at ports +6 and +7 too, as the real card does, so 32-bit reads and writes work.

1, 3 and 4 also affect the other cards that use the same chip. Only the T130B has been compared with real hardware.

Tested in 86Box: Windows 95 with Trantor's driver and with my own, each with the new setting on and off; DOS with Trantor's drivers (disk and CD); the T130B, Longshine and Rancho cards starting from their own BIOS; and DOS on 386 machines with VGA, ET4000AX and Cirrus GD5428 and no SCSI card.

Not tested: a real drive that disconnects on a real T130B (mine never does), the other 53C400 cards against real ones, and the Corel LS2000. Ports +6 and +7 were measured on the real card but have no test of their own here.

This was written with AI help (Claude) and checked against my own card.
