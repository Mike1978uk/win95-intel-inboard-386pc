# SIV V5.88 on the 5160, 2026-12-24

Red Ray's three requests, run after [the 12-10 logs](../2026-12-10_siv/README.md).

| Asked | Result |
|---|---|
| Help > Conversions > CPU MHz | [picture](cpu_mhz.png): average 136.3 MHz, low 135.0, high 137.7, minimum 4.490, maximum 144.9. CHKCPU says 83.5; the difference is not explained |
| Hardware > CPU Detail > CPU Timers | [picture](cpu_timers.png): QPC 1.193 MHz, -0.001 % after about 100 s; Media and Tick 1.000 KHz, within 0.05 %; TSC 0.000; ACPI and HPET NA |
| File > Save Local | not finished. At section 43 `[key-names]` 8 minutes in; about 2 minutes later the 5160 left the network |

The hang: Windows still answered pings through the 3Com card, while the BlueSCSI's network was silent and the remote
agent did not answer. The save's later sections read the drives, so the SCSI bus is the suspect; not proven.

During the save a message says its tooltips need a later COMCTL32 than 5.00.2614.3600 ([picture](save.png)).
