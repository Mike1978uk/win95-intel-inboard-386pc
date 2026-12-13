# Dock sound, Bluetooth audio, mic and gamepad: research, 2026-12-13

Desk research only; nothing run on the card. Each source: URL, what it gave,
what it lacked. "Unknown" = no source shows it. Source dates are as the pages
show them. Feeds `docs/dock_sound_plan.md` and the worklist items "Sound through the
dock's C-Media", "Bluetooth on the BlueSCSI", "USB webcam".

## 1. Bluetooth audio out (A2DP source) on Pico 2 W

- A2DP source exists as a BTstack example, built only for `PICO_BOARD=pico_w`
  (also used for Pico 2 W). Source lives in `pico-sdk/lib/btstack/example`.
  - https://arduino-pico.readthedocs.io/en/latest/a2dp.html : A2DP source and
    sink in the Arduino core; SBC encode "takes a significant share of CPU";
    suggests overclocking for MP3/AAC re-encode. Lacked: sample rates, RAM, CPU figures.
  - https://github.com/raspberrypi/pico-examples/blob/develop/pico_w/bt/README.md :
    listed by a search result only. Not opened (the master-branch URL gave 404).
- Working product on Pico 2 W: https://github.com/wasdwasd0105/PicoW-usb2bt-audio
  - Gave: USB sound card to Bluetooth headphones; SBC baseline, AAC, LDAC, LHDC;
    Pico 2 W and RP2350B-Plus-W only; original Pico W dropped from V0.8.
    Needs pico-sdk 2.1.1 with local patches.
  - Lacked: RAM, CPU, Wi-Fi, latency, sample rate, and why Pico W was dropped.
- RAM: https://arduino-pico.readthedocs.io/en/latest/bluetooth.html : Bluetooth
  (Classic + BLE) costs "around 80 KB flash and 20 KB RAM" for the stack.
  Lacked: A2DP or SBC encoder buffers. **A2DP source in 40-60 KB extra RAM: unknown**
  (no measured figure found). The 20 KB stack figure leaves room on paper; the
  SBC encoder and PCM ring are not counted in any source.
- Rate handling: https://groups.google.com/g/btstack-dev/c/9wXYJNiEVYQ : maintainer
  says change rate by pause / reconfigure / start, or stay at 48 kHz and use
  `btstack_resample.c` to upsample. Matches the Pico-side mixer in the plan.
- Wi-Fi alongside: no documented limit found for the CYW43439.
  - https://www.raspberrypi.com/news/new-functionality-bluetooth-for-pico-w/ : Wi-Fi and
    Bluetooth share one SPI link to the chip; launch (SDK 1.5.1) had no Classic ACL/SCO.
    Lacked: current status, throughput, coexistence limits.
  - https://www.farnell.com/datasheets/3758304.pdf : CYW43439 lists adaptive frequency hopping
    and Bluetooth/WLAN coexistence as features. Contents page only; no numbers.
  - https://www.github.com/earlephilhower/arduino-pico/issues/1837 : one report of
    difficulty running both. Details not read.
  - https://arduino-pico.readthedocs.io/en/latest/bluetooth.html : its coexistence
    section covers the ESP-Hosted path only, not the CYW43.
- Verdict: feasible (shipping examples exist). RAM and Wi-Fi-plus-A2DP behaviour
  must be measured on the card; no source gives either.

## 2. Headset microphone (HFP / HSP)

- Status: https://groups.google.com/g/btstack-dev/c/7wl68Jpygog : BTstack's author,
  13 May 2025: "not possible to use SCO, and with that HSP and HFP, on Pico (2) W".
- https://github.com/raspberrypi/pico-sdk/issues/1461 : open since Jul 2023
  (milestone 2.6.0). mSBC negotiation works; the SCO link never completes
  (no "synchronous connection complete" event). BTstack already routes SCO over HCI
  (`ENABLE_SCO_OVER_HCI`); the chip is the fault. Infineon has not shipped a fix.
  A USB dongle with a CYW20704 does SCO over HCI.
- **New, dated 13 Dec 2026 in that issue:** https://github.com/coroiu/cyw43439-btpatch :
  runtime patch (apply over the chip's backplane after BT init) that creates the
  missing SCO buffer pool.
  - Gave: CVSD and mSBC over eSCO through HCI; CVSD mic frames lossless; mSBC 0 bad
    frames over 5 runs of 20 s; Apache-2.0.
  - Limits stated: one board (Pico Plus 2 W), one headset (WH-1000XM3), one SCO link;
    only pico-sdk 2.1.1 firmware (other builds refused); no HV3 legacy SCO; controller
    reset seen once in 15 CVSD runs; example compiled, not run; mSBC audio not
    verified by ear.
  - Lacked: RAM/flash cost, Wi-Fi coexistence, A2DP-to-HFP switching.
- Sample rates: CVSD 8 kHz, mSBC 16 kHz, 16-bit mono (HFP specification; the
  patch page above confirms both codecs run). A2DP-to-HFP switch cost: **unknown**
  (no source measures it; a profile switch means a new connection setup).
- BTstack build flags: https://github.com/bluekitchen/btstack/blob/8cbbcccdda01807650583e5dc712acc4367be5d3/doc/manual/docs/how_to.md :
  `ENABLE_SCO_OVER_HCI`, `ENABLE_HFP_WIDE_BAND_SPEECH`. Lacked: Pico-specific advice.
- Verdict: headset mic over the Pico's own radio is now possible but depends on a
  patch tied to one firmware build and untested beyond one headset. Not a base to
  plan on; playback-only A2DP first.

## 3. USB audio isochronous on the RP2040/RP2350 native host

Correction (Opus, from the source, 12-13): upstream TinyUSB master, newer than the 0.21 the
firmware uses, has a USB Audio host class (playback and capture, UAC1/UAC2):
https://github.com/hathach/tinyusb/blob/master/src/class/audio/audio_host.c . Its example
`examples/host/audio_host` (mic echoed to speaker, test tone) lists `mcu:RP2040` in `only.txt`
(commit 1b53f8a60, "restrict example to supported hcd"). The upstream RP2 host driver
(`hcd_rp2040.c`) writes each endpoint's transfer type into EPX but has no iso-specific code
or per-frame scheduling, unlike the WCH (4a397cb94) and EHCI (a84f3e8d9) ports, which gained
iso commits. Builds for RP2: listed; works on RP2: no test record found. Test it on a bare
Pico 2 with the example before anything else.

State of the list in `dock_sound_plan.md`, with additions:

- https://github.com/hathach/tinyusb/issues/2776 : unchanged (HCD fragile, wants
  EPX-only rewrite). No iso.
- https://github.com/hathach/tinyusb/discussions/1261 : RP2040 host has one shared
  endpoint block for control, bulk and iso. Lacked: any iso answer.
- TinyUSB RP2 HCD: searches this session found no PR adding iso to the RP2 host driver.
  Recent RP2 HCD PRs are fixes only: #4311, #4313 (closed Nov 2026), #4613 (open).
  #4579 "isochronous in ring buffer" is for the DWC2 port, not RP2.
  (via https://github.com/hathach/tinyusb/pulls search results; not each opened.)
- https://github.com/ledlaux/PicoUacHost : register-level full-speed host, not
  TinyUSB. Iso IN into a ring buffer, one packet per 1 ms frame, UAC1 only,
  mic input supported. README says audio output needs RP2350, RP2040 is input
  only. Same work covers iso IN (microphone) and iso OUT (playback) on the
  native controller. Lacked: tested devices, commit dates, any TinyUSB statement.
  This is the only native-port route found. Reading its source is the next step.
- https://github.com/sekigon-gonnoc/Pico-PIO-USB/pull/214 : iso IN only (mic example),
  still open; latest maintainer comment 12 Dec 2026 asks for two changes. PIO USB uses
  spare GPIOs and PIO blocks, not the native port.
- https://github.com/adafruit/circuitpython/pull/11450 : iso IN merged into
  CircuitPython 23 Sep 2026, on the Pico-PIO-USB stack. IN only. The tests shown
  were HID, not audio. (Also named in the worklist webcam item.)
- Not iso OUT anywhere except PicoUacHost: no other project doing playback to a
  USB audio device from RP2040/RP2350 native or PIO host was found.
- Microphone: the same register-level iso IN work covers capture; the dock
  chip's mic existence is the open question (section 4).

## 4. C-Media chips

- 0D8C:0105 (Targus ACP45EUZ dock): C-Media **CM108** ("CM108 Audio Controller").
  - https://linux-hardware.org/?id=usb:0d8c-0105 : name, class 01-01-00.
  - https://the-sz.com/products/usbid/index.php?v=0x0D8C&p=0x0105 : same name.
  - https://oemdrivers.com/devid/usb-vid_0d8c-pid_0105-mi_00 : "CM108 USB Sound Card Module".
  - Microphone: **unknown**. CM108 datasheet (https://mikrocontroller.net/attachment/192639/CM108_DataSheet_v1.6.pdf;
    seen via search snippet, not read) says the chip can be jumpered for
    speaker (playback only) or headset (playback plus record) mode. Inference
    only: the dock dump shows audio at MI_00 and HID at MI_03, leaving
    interfaces 1 and 2 for streaming, which fits playback plus record. Needs a
    descriptor dump (`lsusb -v` or the card's own enumeration log).
- 0D8C:0001 (Targus PAEPR090 dock): a CM102-A/CM102S datasheet snippet
  (https://www.scribd.com/document/502340364/574-00002-0-CM102A-102S-4) lists
  idProduct 0001 and a one-input, one-output, one-feature-unit audio function.
  Page not opened. Chip: likely CM102 family, **unconfirmed**. Mic: the plan's own
  enumeration saw no recording interface, so none on this dock; no outside source
  confirms.
- The usb.ids file itself could not be read here (certificate error on one mirror,
  truncated copy on another). No usb.ids line for 0001 seen.

## 5. Gamepad, 0079:181C

- https://linux-hardware.org/?id=usb:0079-181c : "DragonRise Gamepad", class 03-00-00
  (HID), 102 computers, drivers listed `hid-core`/`usbhid`. Lacked: product name
  beyond "Gamepad", report layout.
- Not found anywhere: whether the receiver is 2.4 GHz proprietary (it is a
  USB receiver, so not Bluetooth by the owner's description) and its HID report
  descriptor. **Report layout: unknown.** It needs to be dumped on the card
  (TinyUSB HID host gives the descriptor).
- Linux driver: `hid-dr` covers only 0079:0006/0011 and two others in the lists seen
  (https://sources.debian.org/src/linux/6.1.4-1/drivers/hid/hid-dr.c); 181C is not
  shown there, so generic HID is the safe assumption. Not confirmed.
- Win95 joystick path (Microsoft HID/joystick docs, originally written for
  95/98):
  - https://learn.microsoft.com/en-us/windows-hardware/drivers/hid/joystick-support
    and https://msdn.microsoft.com/en-us/library/ff542265(v=vs.85).aspx : the system
    joystick VxD `VJOYD.VXD` plus `MSJSTICK.DRV`; non-game-port devices use a
    VxD minidriver that registers callbacks with VJoyD; polled on `joyGetPos` /
    `joyGetPosEx`; INF registers the minidriver under the joystick registry key;
    up to 16 devices. Lacked: the DDK sample code and the port-201h detail.
  - https://techshelps.github.io/MSDN/TECHART/html/msdn_extdirect.htm : DirectInput
    joystick extension, minidriver registration. Page not read closely.
  - Win95 `joyGetNumDevs()` returns 16 once any driver exists
    (https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/133/065.HTM).
- Route A (cheap): a joystick minidriver VxD for VJOYD that fetches an axis/button
  record from the Pico (1Ch command) on `joyGetPos`. Cost: a VxD plus a poll
  per game frame; polls cross the slow bus, so cache a record on the card and
  read at most per frame. Documentation here is the Windows 9x-era Microsoft page; the
  Win95 DDK itself was not opened.
- Route B: the game port at 0x201. The 5160 has one, on its Sound Blaster Pro, but
  the Pico cannot drive it: the BlueSCSI reaches the 5160 only over SCSI. Ruled out.

## 6. Bandwidth

Ceiling about 120 KB/s measured, shared with networking; sound should stay well under half.

| Format | KB/s | Share of 120 |
|---|---|---|
| 11025 Hz 8-bit mono | 11.0 | 9% |
| 11025 Hz 16-bit mono / 8-bit stereo | 22.1 | 18% |
| 22050 Hz 8-bit mono | 22.1 | 18% |
| 22050 Hz 16-bit mono / 8-bit stereo | 44.1 | 37% |
| 22050 Hz 16-bit stereo | 88.2 | 74% |
| 44100 Hz 16-bit mono | 88.2 | 74% |
| 44100 Hz 16-bit stereo | 176.4 | over the ceiling |
| Mic, 8 kHz 16-bit mono (CVSD) | 16.0 | 13% |
| Mic, 16 kHz 16-bit mono (mSBC) | 32.0 | 27% |

Arithmetic only; overheads per 1Ch command not included.
- Resample to 48 kHz on the Pico: BTstack resampler named above; the USB
  plan needs 192 B/ms at 48 kHz stereo 16-bit (from the dock descriptor). Cost on
  RP2350: **unknown**, not measured.

## What this means for the plan

Feasible routes, cheapest first:
1. **Pico test tone to the dock's chip over the native port** (existing plan step 1).
   Cost: read PicoUacHost, then one iso OUT test. Risk: no iso in TinyUSB's RP2
   host; PicoUacHost does it beside TinyUSB, so sharing the one controller with
   Ethernet, serial and printer is the unsolved part.
2. **A2DP to Bluetooth headphones** (Pico-side mixer, no USB iso). Cost: measure RAM and
   Wi-Fi coexistence on the card. Risk: free heap about 73 KB shared with mbedTLS;
   no source gives SBC encoder RAM; Pico 2 W only (original Pico W dropped by the one
   shipping project).
3. **Gamepad via VJOYD minidriver**; no iso needed. Cost: dump the HID descriptor
   of 0079:181C, write a VxD. Risk: Win95 DDK minidriver details unread; USB HID
   host class on this receiver untested.
4. **Dock microphone** (USB iso IN on 0D8C:0105): same iso work as route 1. Risk:
   mic existence on the CM108 dock unconfirmed; the other dock (0001) has none seen.
5. **Bluetooth headset mic (HFP)**: last. Needs the 13 Dec 2026 SCO patch, tied to one
   firmware build, one tested headset. Risk: controller resets, no coexistence data.

Changes to `dock_sound_plan.md`: the plan says 0D8C:0001 is the dock's device, but the
ACP45EUZ dock carries 0D8C:0105 (CM108, mic unconfirmed). Add 0105 and the iso IN
mic path. PIO-USB iso IN is now merged in CircuitPython (PR 11450). Bluetooth
section: HFP is no longer "impossible" (patch above) but A2DP is the only
supported route.
