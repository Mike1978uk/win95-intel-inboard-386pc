# Next session - 2026-12-09 (repo `master`; firmware `C:\bs\src` branch `proxy-ping`)

Prescribed work goes to a cheaper agent without being asked: Opus diagnosis/driver code; Haiku every commit and
push (exact paths, `git commit -F`, push from PowerShell, trailer Claude Opus 5.5); Sonnet research and write-ups.

## State (2026-12-07, late)

- **5160 BlueSCSI** runs `C:\bs\P2H_ipp3.bin`: patches 0001-0025 as a USB host build (clock, HTTPS proxy, log cap,
  webcam enumeration, printing). Wi-Fi, clock and agent checked after the flash. Recovery: `C:\bs\P2D_tls2_knowngood.uf2`.
- **The BlueSCSI prints by itself** (12-07, firmware `P2H_ipp3`, 0001-0025): `PRINT.PWG` on its SD card went to
  the ET-2850 over IPPS; renamed `PRINTED.PWG`. bluescsi.ini on the card has `[Print] Printer = 192.168.68.55`
  (read at boot). Still on the PC: the PCL3-to-PWG converter. FAILED.PWG on the card is a leftover; delete it.
- **Printing works from the PC**: Win95 DeskJet 500C output (captured on the card, `C:\PRNCAP`) converted by
  `tools/print/pcl3_to_pwg.py`, sent by `tools/print/ipp_print.py`; two colour pages printed on the ET-2850, the
  second clean after the `ESC ?` fix. Three printers on the card print to `FILE:`.
- **Camera**: Sonix 0C45:64AB enumerates on the 5160's BlueSCSI at full speed; 320x240 uncompressed or MJPEG,
  iso up to 956 B/ms. Enumeration had failed on TinyUSB's 256-byte descriptor buffer (0023).
- **Ethernet driver** (ADM8515) still parked on `usb-pegasus-wip`; when it returns, log like Wi-Fi: link, speed,
  errors, periodic counts, never per frame.

## Next, in order

1. **Print through the Pico, no PC**: done up to IPPS from the Pico. Left: converter in C on the Pico (core 1, row by
   row, against `tools/print/pcl3_to_pwg.py`), Win95 `WIN.INI` `[ports]` file port plus a helper that puts the job,
   printer found by mDNS `_ipp._tcp`. Tidy the card's printers: keep the DeskJet 500C as "Network Printer (BlueSCSI)". Plan:
   `docs/printing_via_pico_2026_12_07.md`.
2. **Camera frames**: isochronous host on RP2350 (lead: adafruit/circuitpython PR #11450); frames to the 5160.
   `docs/video_via_pico_research_2026_12_07.md`.
3. Ethernet driver boot hang, on the desk (second BlueSCSI available).
   New docks bought (owner, 12-07): Targus ACP45EUZ, PAEPRO92E and PA075E, plus other USB devices. First read
   each one's USB IDs and descriptors on the PC (scratchpad `u.cs` method); a different Ethernet chip may avoid
   the ADM8515 hang.
4. IE with proxy 172.31.86.1:8080; browser phase 4 (simplifier). YouTube links via an Invidious-style page plus a
   network converter (yt-dlp, ffmpeg): `docs/browser_design_2026_12_06.md`.
5. Bluetooth plan doc before code: tethering (as Kevin's PicoPCMCIA does), gamepad, headphones and headset mic as a
   second sound device that is default while paired, a tray app for all BlueSCSI features.
6. Publish the proxy firmware to `dist/daynaport/` (owner's OK, G10): the download is still 0001-0015.
