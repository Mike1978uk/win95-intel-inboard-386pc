# SIV V5.88 on the 5160, 2026-12-24

Red Ray's three requests, run after [the 12-10 logs](../2026-12-10_siv/README.md).

| Asked | Result |
|---|---|
| Help > Conversions > CPU MHz | [picture](cpu_mhz.png): average 136.3 MHz, low 135.0, high 137.7, minimum 4.490, maximum 144.9. CHKCPU says 83.5; the difference is not explained |
| Hardware > CPU Detail > CPU Timers | [picture](cpu_timers.png): QPC 1.193 MHz, -0.001 % after about 100 s; Media and Tick 1.000 KHz, within 0.05 %; TSC 0.000; ACPI and HPET NA |
| File > Save Local | not finished: the 5160 froze in section 51 `[volumes]`, about 8 minutes in ([partial file](SIV_MIKE.txt), Windows product ID blanked) |

The file ends at the `[volumes]` heading. The screen clock stopped at 12:54; the mouse pointer still moved, Ctrl+Alt+Del
did something, but SIV would not close and the 5160 was powered off. Pings through the 3Com card were answered, the BlueSCSI's
network was silent. `[volumes]` probably asks Windows about each drive, so a drive on the SCSI card, or our driver for it, is
the suspect; not proven. The next start (781) had all 12 SCSI devices, scanner off, Yamaha included.

During the save a message says its tooltips need a later COMCTL32 than 5.00.2614.3600 ([picture](save.png)).
