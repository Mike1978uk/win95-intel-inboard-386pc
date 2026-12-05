# Pico multifunction ISA cards: survey for the BlueSCSI LUN plan (2026-12-05)

Research only. Pages were read through a summarising fetch tool, not saved
verbatim; nothing was downloaded to `references/web_captures/`. Claims
below are only what the fetches returned. Source code was not read.

## 1. The cards

### PicoMEM / PicoMEM 2 (Freddy V)
- Memory: 128 KB zero-wait from Pico RAM (256 KB on v2), up to 1 MB from
  PSRAM (extra wait states), 4 MB LOTECH-style EMS, 16 KB granularity.
- Storage: 2 floppy + 4 disk images (INT 13h, from DOSBox) on microSD;
  a DOS redirector gives DOS 3.2+ access to SD/USB with any filesystem.
  Disk via emulated RAM about 3 MB/s (SD-limited); multi-sector reads
  overlap SD read with copy to PC memory.
- Network: NE2000 over WiFi (Pico W models); IRQ selectable, default 3.
  PicoMEM 2 lists NE2000 + WiFi with external antenna.
- USB mouse/joystick; v2 adds USB-A (drives, hubs), battery RTC, serial.
- Sound: AdLib, CMS, Tandy, Covox, SB (low compatibility on v1); v2 adds
  OPL3, GUS, GM MIDI, CD-ROM and CD-audio emulation.
- Sharing: PSRAM interface on PIO; SD shares the SPI bus with PSRAM so
  the PC IRQ is stopped during SD access. RP2040 at 270 MHz, RP2350 at
  360 MHz. IOCHRDY generation 120 ns (v1) -> 40 ns (v2). Core split
  not documented in what I read.
- Host notification: IRQ (v1 one line; v2 IRQ 3/5/6/7 independent). The
  README mentions a Pico-to-PC command path for "virtual control".
- DMA: v1 none to the PC; v2 selectable DMA 1/3, but DMA into
  PicoMEM-emulated RAM does not work when PicoMEM itself is the DMA user.
- NE2000 cost: a VOGONS poster (via search snippet) says the NE2000
  path drives IOCHRDY to slow the bus; the author says that code is
  assembly in cache RAM. No measured NE2000 throughput or XT CPU cost
  found anywhere. A user reported the card beats XT-IDE by ~100 KB/s in
  CheckIt on a 10 MHz XT (anecdote).

### PicoGUS (polpo)
- GUS (main), SB Pro 2/16 + OPL3, AdLib, MPU-401 (UART + intelligent),
  Tandy, CMS, game port joystick, Panasonic/MKE CD-ROM. USB mouse and
  joystick, USB mass storage (FatFS) in firmware credits. No network.
- PIO does the ISA bus; both cores used (bus handling and audio
  synthesis). 8-bit card only (GPIO count rules out 16-bit DMA). One
  jumper selects IRQ, two select DMA. Author says IRQ latency of PIO is
  what made RP2040 viable; a Pi 3 with polled bus thread was not fast
  enough. Streaming DMA was still work in progress in wiki/forum text.
- No XT/8088 numbers found.

### Others asked about
- yyzkevin, other Pico ISA cards: searched only incidentally; nothing
  found. Not covered.

## 2. Lessons for a SCSI target

- Bus timing is meet-or-wait: both cards hold IOCHRDY from PIO/assembly
  code in cache RAM, and keep the time-critical path on one core with
  everything else (WiFi, SD, USB) elsewhere. BlueSCSI already does the
  SCSI handshake in its own tight path; keep WiFi/USB/LUN work off it.
- Shared-bus peripherals force pauses: PicoMEM stops its IRQ while SD
  uses the shared SPI bus. Expect the same hazard if WiFi (CYW43 SPI)
  and SD share lines on the Pico 2 W; schedule around it, do not poll.
- Notification is a real IRQ line (PicoMEM IRQ 3/5/6/7, PicoGUS jumper).
  This supports our plan: hold the READ open and let the T130B IRQ wake
  the host rather than poll. These cards give no evidence about SCSI
  reselection; that part is ours to verify on the NCR 53C400.
- Batch: PicoMEM overlaps the next SD read with the current copy to the
  PC; apply the same by prefetching the next packet/block while the
  host drains the previous one.
- Cost per access matters on XT: the NE2000 path was reported to lengthen
  bus cycles via IOCHRDY. Our 3 ms empty poll is worse than any of
  that; a held READ removes it.

## 3. What a BlueSCSI LUN could offer (assessment, mine, not sourced)

| Function | Over SCSI? | Why |
|---|---|---|
| Network (DaynaPORT) | yes, done | Packet-oriented; needs IRQ not polling |
| RAM disk / extra storage | yes | Block device; at ~190 KB/s it is a disk, not memory |
| EMS / memory-mapped RAM | no | Needs bus memory cycles, not commands |
| RTC | yes, poor | Read a time block at boot/ on demand; drift/latency irrelevant; needs a small driver/utility |
| USB mouse/keyboard/joystick | partial | Events could be a polled or held-READ queue; mouse needs low latency + IRQ wake, so only with held READ; joystick poll rate unsuitable |
| USB storage | yes | Pass-through LUN, bandwidth bound by our SCSI path |
| Serial | partial | Byte stream through LUN with held READ; latency and no flow-control IRQ per byte |
| Bluetooth | partial | Same shape as USB HID/serial via Pico W radio |
| Audio (OPL/GUS/SB) | no | Needs real-time I/O-port decode and DMA/IRQ cadence a SCSI target cannot provide |
| Option ROM / BIOS hooks | no | Needs memory-mapped decode |

Anything needing port or memory decode (sound, EMS, ROM) is impossible
for a SCSI target. Anything block- or message-shaped is feasible, with
the held-READ-plus-IRQ design as the low-latency path.

## Sources

- https://github.com/FreddyVRetro/ISA-PicoMEM - README: function list,
  memory/EMS, disk, NE2000/WiFi (default IRQ 3), PicoMEM 2 changes, 3 MB/s
  disk, SPI sharing. Did not contain: core split, NE2000 throughput,
  architecture doc, XT benchmarks. Wiki not read.
- https://texelec.com/product/picomem-2/ - PicoMEM 2 feature list (Pico 2,
  USB-A, RTC, serial, NE2000 WiFi, OPL3/GUS). No performance numbers.
- https://github.com/polpo/picogus - README: emulated devices, USB,
  MIDI. Did not contain: cores/PIO/DMA, network, XT numbers.
- https://github.com/polpo/picogus/wiki/Configuring-and-using-your-PicoGUS
  (via search result) - IRQ/DMA jumpers, DMA required on v1.1.x. Page
  not fetched directly.
- https://hackaday.com/2023/11/21/picogus-for-all-your-isa-sound-card-needs
  (via search result only) - PIO bus, dual-core use, 8-bit design.
- https://www.vogons.org/viewtopic.php?p=1398471 - fetch returned 403;
  only the search-result snippets (IOCHRDY and NE2000 remarks, XT-IDE
  comparison) were seen. Treat as unverified. Other VOGONS pages
  appeared in results and were not opened.
