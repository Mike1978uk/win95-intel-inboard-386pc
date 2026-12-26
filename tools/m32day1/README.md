# M32DAY1 - first look at an ATI Mach32 from DOS

Run `M32DAY1` before Windows starts; it writes `M32DAY1.TXT`. Reports the BIOS, chip, bus width and memory, then
the cost of a byte sent through the VGA window (A0000h) and through the drawing engine (E2E8h). On a Mach8 it
reports the BIOS and the VGA window only.

Tried in 86Box only (2026-12-26): the card is identified and every test finishes. Its speeds there mean nothing,
because the bed does not charge real bus time for video memory.
