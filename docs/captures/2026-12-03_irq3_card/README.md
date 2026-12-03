# T130B interrupt reaches IRQ 3 (2026-12-03, #61 stage 2)

`tools/c400prb/PRBIRQ.EXE` in a DOS box on the 5160 (boot 590, card on T130X.MPD). It hooks INT 0Bh, unmasks
IRQ 3, and makes the 53C80 interrupt by asserting SEL with only the host ID bit while the select enable register
holds it (Linux `g_NCR5380_trigger_irq`); no target is addressed.

- Gate off (53C400 control bit 4 clear): chip interrupt flag set (BAS 18h), IRQ 3 handler ran 0 times.
- Gate on, two trials: handler ran once each, reading BAS 18h; reading register 7 cleared it.
- PIC mask before was ACh: IRQ 3 masked and claimed by no VxD, so free for T130X.

Result: the card is jumpered for IRQ 3, and bit 4 of the 53C400 control register gates the 53C80 interrupt onto
the bus, as the fork's model has it. Stage 2 can connect IRQ 3. `PRBIRQ.TXT` is the run's output.
