# Next session, from 2026-12-10

Prescribed work goes to a cheaper agent without being asked (CLAUDE.md, Models and agents).

## State

- Card BlueSCSI runs `C:\bs\P2H21_pcl3` (TinyUSB 0.21.0, firmware 0029-0034). Dock cable in: the 5160's network runs
  over the Targus dock's wired Ethernet, 96 KB/s in, 62 out. Write-up `docs/adm8515_boot_hang_2026_12_08.md`.
- Flash and restart over Toolbox, no hands: `tools/bluescsi/card_flash.ps1 <image.bin>`.
- Printing with no PC: `PRINT.PCL` on the card's SD root is converted and sent to the ET-2850 (printed 12-10).
- Firmware tree `C:\bs\src`, branch `usb-pegasus`, local only; git identity now set there.

## Next, in order

1. **Win95 print port "BlueSCSI:"**: a 32-bit port monitor DLL from the DDK's LOCALMON sample, sending each job to the
   BlueSCSI through our T130B path; firmware accepts typed print writes and appends to `PRINT.PCL`. First a bed proof
   that a monitor in SPOOL32.EXE can reach our driver/ASPI. Research: `docs/win95_port_monitor_research_2026_12_10.md`.
   Owner names the Win95 printer (e.g. "ET-2850 via BlueSCSI").
2. **Typed replies on the parked READ** (the "name badge" after the doorbell): one header byte - frame, serial, print
   status - so serial and print share one channel without extra commands.
3. **DaynaPORT+ throughput**: bytes are at the bus ceiling (block READ ~190 KB/s, 0WS jumper already on); per-frame
   command overhead is about a third. Batch more frames per READ/WRITE, then V.42bis-style compression (Pico
   compresses, 5160 driver decompresses); research and SWAPCOMP's measured costs in
   `docs/daynaport_compression_research_2026_12_10.md`. 5160 -> PC 62 KB/s on wired is a separate fault in our send path.
4. PL2303 serial, then the printer class; ACP45EUZ dock drivers (AX88772A).

## Owner to decide

- Issue #50 status comment (drives `features/progress.md`, now stale). Owner writes it; draft on request.
- The stray LaserWriter devices at SCSI IDs 0-2 (12-07 to 12-10) sat on the M2512A MO drive's ID 0 and the Yamaha's
  ID 1; fixed by firmware 0034. Check the MO drive if it misbehaved in that window.
