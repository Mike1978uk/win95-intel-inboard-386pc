# Video via the Pico: research, 2026-12-07

Ideas (owner): (A) USB webcam on the BlueSCSI Pico, shown on the 5160; (B) a video proxy like the web proxy.
Research only; nothing built. Figures marked "est." are this note's own arithmetic, not measurements.
Facts used: SCSI to the Pico ~190 KB/s; I/O byte 5.7 us; full-screen Mach8 redraw ~4.3 fps; Pico ~125 KB heap free.

## Recommendation

1. Transcode on a LAN helper (PC or small server), never on the Pico. The Pico relays bytes, as it does for the web proxy.
2. Emit a format our own player draws, not an AVI codec: 160x120 or 320x240, 4-bit grey or 8-bit palette, dirty 4x4 blocks. Video 1 (CRAM) is the in-box fallback.
3. Webcam (A): do not start on the Pico. TinyUSB host has no UVC class and no isochronous host on RP2040/RP2350. Feed webcam frames from the helper PC first.
4. First test costs no Pico work: a pre-made 160x120 file played from the 5160 disk, to find the decode and Mach8 draw ceiling.

## 1. Codecs

Win95 installs Indeo R3.1, R3.2, Cinepak, MS RLE and MS Video 1 (CRAM). Indeo 4/5 are not in the Microsoft list.
- Microsoft KB Q142946, https://techshelps.github.io/MSDN/KB/Source/win95x/q142946.htm: lists the 32-bit codecs installed with Win95. Gives no speeds.
- A Mediachance FAQ (https://www.mediachance.com/faqvideo1.htm) says Indeo 4/5 install by default; this conflicts with Microsoft. Not resolved here.

| Codec | Decode on a 486 | Encode on a Cortex-M33 |
|---|---|---|
| MS Video 1 | Cheapest. 4x4 blocks; skip, 1, 2 and 8-colour types; byte-level state machine, no multiplies. Used at 160x120 on 486s (VOGONS report below). | Simplest. Fixed 4x4 grid, per block pick skip / 1 / 2 / 8 colours by thresholds. No codebook. Est. 1200 blocks (160x120) at ~300 cycles = ~2.5 ms; 320x240 ~10 ms. |
| Cinepak | Low (plays on a 25 MHz 68030). VOGONS report: 40 MHz 486, 320x240 at ~12 fps. One codebook lookup per 4x4 block. | Expensive: per-strip codebook training. Fixed codebook means 256-entry nearest search: est. ~5 M ops per 160x120 frame, ~30 ms or more; 320x240 four times that. No fixed-codebook or MCU encoder found. |
| Indeo 3 (IV31/32) | Low to moderate; Intel says it plays on a wide range of machines. No 486 figures found. | Asymmetric; 1990s sources say not real time. Not attractive. |
| MS RLE | Trivial. | Trivial, but compresses video poorly. |
| Custom (ours) | Cheapest: the 5160 only copies changed 4x4 blocks to the Mach8. | Cheapest: frame diff plus threshold, 4-bit grey. |

Our-own-format size, est.: 160x120 4-bit grey = 9.6 KB raw per frame. At 190 KB/s that is a 20 fps ceiling uncompressed; dirty-block coding shrinks it. The Mach8 write path, not decode, is likely the limit: 160x120 is 1/16 of a 640x480 screen (est.), and a full screen runs 4.3 fps.

Sources:
- https://wiki.multimedia.cx/index.php/Microsoft_Video_1: block types and byte layouts; says "a rather simple algorithm". Gives no speeds, nothing on encoders.
- https://wiki.multimedia.cx/index.php/Cinepak: "very low decoding complexity", 68k playable at 320x240 15 fps. FFmpeg's encoder is "simple, not optimised", much slower than the proprietary one. Vintage players accept 3 strips at most. No codebook sizes, no fixed-codebook encoder.
- https://en.wikipedia.org/wiki/Cinepak: designed for 320x240 at CD-ROM 150 KB/s; plays on a 25 MHz 68030. No frame rates, no Win95 detail.
- https://education.siggraph.org/static/HyperGraph/video/codecs/Indeo.html: Indeo 3.2 compresses about a third faster than Cinepak. No 486 figure.
- https://github.com/atauenis/webone/wiki/YouTube-playback: lists Video 1 and H.263 as preinstalled on Win9x. No 486 or Win95 numbers.
- VOGONS threads, read only as search snippets (not opened; 403): https://www.vogons.org/viewtopic.php?p=596561 and https://www.vogons.org/viewtopic.php?p=889990. Source of the 486 anecdotes; treat as unverified.
- Not found: any measured fps table for Cinepak, Indeo or Video 1 on a 386/486. A 486 ceiling would have to be measured on the card.

## 2. Real-time encode on the RP2350

Feasible only for the simple cases, and unmeasured.
- Video 1 style or our own diff format at 160x120: est. a few ms per frame, fits one core. 320x240 YUY2 is 150 KB, more than the ~125 KB heap, so it needs row-by-row processing.
- Cinepak at 160x120 with a fixed codebook: est. 30 ms or more per frame, borderline; 320x240 no.
- Projects found:
  - https://github.com/JBlitzar/pd-usb-uvc: RP2040/RP2350 plays 160x120 1-bit XOR-diff video, ~9 fps; RP2040 delta frames 4-59 ms, keyframes 135-140 ms. Playback and UVC output, not a capture encoder. Its README says UVC on the Pico does not work on Windows.
  - https://github.com/yjdwbj/rp2040-uvc: RP2040 as a UVC device (OV2640, YUYV 320x240, 1-25 fps). Device side, not host.
  - Hackaday project log, https://hackaday.io/project/204450-macchiato-dx-practical-video-badge-with-rp2040/log/245116-bring-up: proposes MJPEG at 1-2 Mbps as a low-effort option; an estimate, not a benchmark.
- Not found: any RP2040/RP2350 Cinepak, Video 1 or MJPEG encoder, or a TJpgDec benchmark. TJpgDec is a decoder only; encoding JPEG on the Pico would need other code.

## 3. Webcam on the Pico (TinyUSB host)

- TinyUSB `src/class` has audio, bth, cdc, dfu, hid, midi, msc, mtp, net, printer, usbtmc, vendor, video (https://api.github.com/repos/hathach/tinyusb/contents/src/class). A request for `video_host.c` returns 404: the video class is device only.
- `hcd_rp2040.c` (https://raw.githubusercontent.com/hathach/tinyusb/master/src/portable/raspberrypi/rp2040/hcd_rp2040.c, grepped): handles control, bulk and interrupt (interrupt on a bulk-style path). The file never names isochronous. Hardware has one shared endpoint block for control/bulk/iso (https://github.com/hathach/tinyusb/discussions/1261). The bulk workaround ran at ~64 KB/s in that discussion.
- CherryUSB discussion says RP2040 has no host iso port: https://github.com/cherry-embedded/CherryUSB/discussions/82 (third party, may be old).
- Counter-evidence: Adafruit says CircuitPython "recently gained" iso host on RP2040/RP2350 (https://github.com/adafruit/circuitpython/pull/11450, linked from https://learn.adafruit.com/usb-host-camera-on-fruit-jam). Tested with Logitech C270/C920, MJPEG 320x240 or smaller, no fps given. I did not open the PR; it is the lead to read next.
- Pico-PIO-USB with a webcam: nothing found.
- Full-speed limits: iso max 1023 bytes per 1 ms frame, ~1 MB/s best case. YUY2 160x120 is 38 KB per frame (~26 fps at the ceiling, est.); 320x240 is 154 KB (~6 fps, est.). Only MJPEG makes 320x240 workable, and the camera must offer a full-speed mode, which many do not (see camera section).
- Not found: any TinyUSB host UVC demo for RP2040.

## 4. Online video for retro machines

- WebOne, https://github.com/atauenis/webone (YouTube wiki above): self-hosted HTTP proxy, needs yt-dlp and ffmpeg, runs on Linux/Windows/macOS. Emits AVI, MPEG-1/2/4, ASF/NetShow, H.263, Video 1, Flash MJPEG, Ogg, WebM. Closest to our case; no 486 settings documented.
- Hackaday, https://hackaday.com/2025/10/31/making-youtube-work-in-the-netscape-4-5-browser-on-windows-98: Netscape 4.5 on Win98 via a proxy, MPEG-1. Not opened in full.
- 68kTube, https://forums.macrumors.com/threads/youtube-transcoding-proxy.2380461: classic Mac proxy, Windows server. Not opened in full.
- RetroStream and keenmaster486's project (VOGONS: https://www.vogons.org/viewtopic.php?p=796433): Plex to MPEG-2 for Win98/XP; Linux, one client. Not opened.
- Not found: a hosted public service. All are self-hosted.
- Terms: YouTube's terms restrict downloading outside its own player; check them before publishing anything that does it.

## 5. Where to transcode

- Pico: H.264/VP9 decode alone is out of reach on a 150 MHz M33 with ~125 KB; encode on top is worse. It can fetch small pre-encoded files at most.
- LAN helper: yt-dlp plus ffmpeg (WebOne already does this) producing our small format or Video 1 at 160x120. The Pico forwards over the existing DaynaPORT/HTTP path or a SCSI-side file.
- Webcam later: helper PC captures (Windows camera, no driver change), encodes, serves like a video file. The Pico UVC route waits on iso host support.

## Camera check: EMEET SmartCam C950 4K (USB 328F:00E7)

Read-only, 2026-12-07, with a small PowerShell/C# DeviceIoControl script (USB hub IOCTLs, same path USBView uses). No driver changed, nothing installed. The script lives in the session scratchpad, not the repo.
- USBView was not installed: it ships inside the large Windows SDK/WDK; winget has no standalone build. UsbTreeView (`UweSieber.UsbTreeView`) is on winget but uses the same hub request.
- Read OK: device descriptor (bcdUSB 2.00, class EF/02/01, IAD) and the full 884-byte high-speed configuration. Enumerated at high speed.
- NOT readable: the device qualifier (type 6) and the other-speed configuration (type 7). Windows rejected both requests, so whether the camera offers any full-speed mode is unknown from this PC.
- What the high-speed descriptor shows: MJPEG (format 1) frames 3840x2160, 2560x1440, 1920x1080, 1280x960, 1280x720, 1024x576, 960x720, 800x600, 640x480, 640x360; YUY2 (format 2) 640x480 and 640x360. Iso alternate settings carry 192 to 5120 bytes per microframe, all above the 1023-byte full-speed limit. So the high-speed modes cannot run on the Pico; only a separate full-speed mode could.
- To settle it: plug the camera into a full-speed-only host or a USB 1.1 hub and see whether it enumerates and offers a mode. A USB 2.0 camera that lacks a device qualifier is a camera without full-speed support. Not tried; it needs the Pico or a hub the owner chooses.

## Camera check: Sonix "Laptop_Integrated_Webcam" (USB 0C45:64AB)

Same read-only method, 12-07. Enumerates at high speed. Formats: YUY2 and MJPEG, each at 1280x720, 640x480,
352x288, 320x240, 176x144 and 160x120, at 30/20/15/10/5 fps. Isochronous alternate settings: 128, 256, 800 bytes
and three high-bandwidth ones. The 128/256/800-byte settings fit the full-speed 1023-byte limit; whether the
camera offers them at full speed is still unread (qualifier and other-speed requests refused, as above).
Native 160x120 YUY2 needs no scaling on the Pico. Settle on the desk Pico with the enumeration-logging build.

**Settled on the 5160, 12-07 (firmware 0023):** the Sonix camera enumerates on the BlueSCSI at full speed. Full-speed
formats: 320x240 uncompressed and 320x240 MJPEG; isochronous settings 128, 256, 512, 600, 800, 956 bytes per ms
(up to ~956 KB/s). Enumeration first failed silently: TinyUSB refused its config descriptor over 256 bytes.

**Owner's leads, 12-07:** Invidious-style front ends (plain HTML, direct stream URLs, still H.264) for browsing and
search through the proxy; ProtoWeb's WarpStream (a community retro proxy with pre-transcoded 2006-era YouTube
videos for 90s hardware, archived catalogue only) as the no-helper option. Neither checked yet.

## WarpStream, looked at 2027-01-02 (owner's link)

http://www.warpstream.org, part of ProtoWeb. An old browser must use the proxy `wayback.protoweb.org:7851`; no helper PC of our own.
Read from a PC through that proxy; nothing has been played on the 5160.

- 128,430 videos, mostly 2006-2007, plus modern channels that gave permission (The 8-Bit Guy, LGR, CuriousMarc).
- Players: RealPlayer 6+, Windows Media Player 6.4+, Flash 7+. Settings offer 56k, 128k, 192k and 300k.
- Their stated minimum for Windows 95: 90 MHz Pentium, 128 MB, PCI graphics. The 5160 is below it.
- Windows Media streams are ASF over HTTP (`/stream_asf?v=<id>&q=1..4`). First 64 KB of one video, from the ASF header:

| Setting | Picture | Video | Sound (MP2) | Header's maximum |
|---|---|---|---|---|
| 56k (`q=1`) | 176x144 | MP43 (Microsoft MPEG-4 v3) | 16 kHz, 16 kbit/s | 216 kbit/s |
| highest (`q=4`) | 352x288 | MP43 | 32 kHz, 64 kbit/s | 264 kbit/s |

- Network: even the header's maximum is 27-33 KB/s; the 5160 takes 87 or more. Not the limit.
- Drawing: 176x144 at 256 colours is about 97 ms a frame through the Mach8 (3.819 us/B), so at most 10 pictures a second; about half at 65,536 colours.
- Decoding MPEG-4 on this processor: not measured, likely the limit. RealPlayer's stream was not looked at.

Next: play one video at 56k on the 5160 in Windows Media Player 6.4, browser proxy set, and count pictures a second.
