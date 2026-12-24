# SIV V5.88 on the 5160, 2026-12-24

Red Ray's three requests, run after [the 12-10 logs](../2026-12-10_siv/README.md).

| Asked | Result |
|---|---|
| Help > Conversions > CPU MHz | [picture](cpu_mhz.png): average 136.3 MHz, low 135.0, high 137.7, minimum 4.490, maximum 144.9. The true speed is 83.5 MHz (CHKCPU, the same on every run since the multiplier was set); SIV's timings were all zero and its figure is a guard against dividing by zero (Ray, 12-24) |
| Hardware > CPU Detail > CPU Timers | [picture](cpu_timers.png): QPC 1.193 MHz, -0.001 % after about 100 s; Media and Tick 1.000 KHz, within 0.05 %; TSC 0.000; ACPI and HPET NA |
| File > Save Local | not finished: the 5160 froze in section 51 `[volumes]`, about 8 minutes in ([partial file](SIV_MIKE.txt), Windows product ID blanked) |

The file ends at the `[volumes]` heading. The screen clock stopped at 12:54; the mouse pointer still moved, Ctrl+Alt+Del
did something, but SIV would not close and the 5160 was powered off. Pings through the 3Com card were answered, the BlueSCSI's
network was silent. `[volumes]` probably asks Windows about each drive, so a drive on the SCSI card, or our driver for it, is
the suspect; not proven. The next start (781) had all 12 SCSI devices, scanner off, Yamaha included.

Ray's reading (12-24): SIV was waiting for floppy drives that are not connected to time out, and the file's last line is where it had
got to. Both drives are connected, but were empty and are known to be temperamental (owner), so a long wait on them is possible;
whether it would have ended is not checked. It does not explain the second freeze (start 784), when SIV was not running.

During the save a message says its tooltips need a later COMCTL32 than 5.00.2614.3600 ([picture](save.png)).
V5.89 (14-Dec-2026, `C:\SIV589`) fixes it: tooltips show with the same COMCTL32 ([picture](tooltip_589.png)). Save Local was not run again.

## Empty floppy drives, tried on their own

Start 789, both drives connected and empty, `COMMAND /F /C DIR` from the remote agent: A: "General failure" after 7.5 s, B: after
7.8 s. The agent answered throughout (longest 3.8 s) and the desktop was unharmed. So the empty drives alone do not freeze
Windows. SIV asks in another way, which was not tried. Ray's reply was sent by the owner on 12-24.
