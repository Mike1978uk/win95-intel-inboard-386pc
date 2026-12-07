# Next session — 2026-12-08 (repo `master`; firmware `C:\bs\src` branch `proxy-ping`)

Prescribed work goes to a cheaper agent without being asked: Opus diagnosis/driver code; Haiku every commit and
push (exact paths, `git commit -F`, push from PowerShell); Sonnet research and write-ups, no commits.

## State at hand-off (2026-12-07, late)

- **BlueSCSI** reflashed on the desk (BOOTSEL + UF2) to the known-good proxy build, byte-identical to
  `bluescsi/firmware/BlueSCSI_Pico_2_DaynaPORT_proxy.bin` (patches 0001-0020: clock, HTTP/HTTPS proxy, no USB
  host). Recovery image `C:\bs\P2D_tls2_knowngood.uf2`. SD card tidied (8 GB, 3.3 GB free). Owner refitting it in
  the 5160; first job: confirm agent, Wi-Fi, clock (`TBGET 1 5 -time`), then the HTTPS proxy once.
- **Two APIX blue screens** (exception 0E in VxD APIX, Windows 95's ASPI layer) came from my USB debug build:
  TinyUSB level-2 logging wrote every Ethernet transfer to the SD card (100 MB in one boot) and starved SCSI.
  The next build (`P2H_peg2`, quiet) then hung at boot after "TLS: loaded 33 root certificates", before
  "USB host: running", with no dock attached. Log: scratchpad `bslog_hang_e3.txt`, copied into this doc below.
- **Rule from it:** keep a recovery UF2 for every flash; never run `BLUESCSI_USB_DEBUG` on the card with traffic.

## Uncommitted in `C:\bs\src` (do not lose)

- `lib/BlueSCSI_platform_RP2MCU/usb_pegasus.cpp` (new), CMake and platform poll hooks: ADM8515 driver, first cut.
  With the debug build it worked: dock's 100 Mbit link light came on (driver reset the MAC and PHY). Quiet build
  hangs at boot: find why on the desk first (no dock needed to reproduce); suspects: `usbh_app_driver_get_cb`
  changing driver order at `tuh_init`, `busy_wait_ms` in the task, the poll hook. Test with BOOTSEL + UF2 only.
- `usb_host_log.cpp` hub-port PROBE block (debug only): remove before committing.
- The Pico SDK's `lib/tinyusb/src/host/hub.c` carries our hub fix (`hub.c.orig` beside it); the patch is
  committed as `bluescsi/firmware/tinyusb-hub-descriptor-wvalue.patch`. Worth offering upstream (owner posts).

## Next, in order (owner's list 12-07)

1. **Log size cap** in the firmware (owner agreed in principle): stop writing `log.txt` past ~1 MB with one line
   saying so. Small; goes in the next build.
2. **USB Ethernet** (worklist #50 Targus): fix the boot hang, then link/frames on the card, then the ADM8515 as a
   DaynaPORT back end. The Targus PAEPR090 here has a dead second hub (3 sockets, serial, parallel, audio never
   enumerate on any host; Windows 11 confirms); only Ethernet + 2 sockets work. Owner ordered PA075E (serial,
   parallel, PS/2), PAEPR092E (same as this dock) and ACP45EUZ: read their USB IDs on the PC when they arrive.
3. **USB storage** next: the card reader (3207:0300) as a hosted LUN.
4. **Printing** (worklist item, `docs/printing_via_pico_2026_12_07.md`): Win95 print-to-file captures
   (LaserJet, Epson Stylus) on the bed, then IPP Everywhere on the Pico (IPPS over the BearSSL now in the proxy).
   Owner can test on the ET-2850 any time.
5. **Bluetooth** (worklist item): Pico 2 W radio, BTstack; a gamepad as joystick first. Write the plan doc
   before code: RAM after lwIP + TLS (heap ~125 KB free), radio sharing with Wi-Fi.
6. Open from earlier: first-join BADAUTH timing, IE with proxy 172.31.86.1:8080, TLS 1.3 only if a site needs it.

## Done 12-07 (all pushed, see `git log`)

Firmware 0019 internet clock + Toolbox DDh "TIME"; 0020 HTTPS through the proxy (`cacerts.pem`, 33 roots);
0021 USB debug option; TinyUSB hub fix; TBGET `-time`/`-settime` with 2-minute wait, shipped in `dist/tbget/`;
user guide `docs/bluescsi_extras_guide.md`. Commit trailers: two commits say Haiku 5.5, the rest Opus 5.5 —
owner has not chosen.

## Hang log (quiet Ethernet build, no dock attached), last lines

```
=== Network Initialization ===
Wi-Fi MAC: 00:80:19:8B:9E:8F
Connecting to Wi-Fi SSID "PLUSNET-FNC9QZ" with WPA/WPA2 PSK
TLS: loaded 33 root certificates from cacerts.pem
```
