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

## 7. PicoGUS and PicoMEM (2026-12-14)

Source read from shallow clones; links pinned to the commit read.
PicoGUS `205460c44e8171d325b735adedcab29b1e11485e` (7 Dec 2026), PicoMEM
`15d91a6ca57a97bb2c7bc5bfa35bde9e5cd2249d` (1 Dec 2026). Line numbers are at those commits.
Neither project plays through USB audio. Neither runs a clock it does not own:
the output clock is the Pico's own, so neither shows how to follow a USB
device's 1 ms frame clock. Section 7.5 says what that leaves open.

PG = https://github.com/polpo/picogus/blob/205460c44e8171d325b735adedcab29b1e11485e/
PM = https://github.com/FreddyVRetro/ISA-PicoMEM/blob/15d91a6ca57a97bb2c7bc5bfa35bde9e5cd2249d/

### 7.1 Buffer depth and underruns

- PicoMEM, block pool: 8 buffers of 64 stereo 16-bit frames, 2 KB total; one is
  always held back as the one playing, so at most 7 are queued.
  - `src/lib/pm_audio/pm_audio_i2s/pm_audio.h` L9-14 (PM: `PM_SAMPLES_PER_BUFFER`
    64, `PM_AUDIO_BUFFERS` 8); output rate `PM_AUDIO_FREQUENCY` 49716 (the OPL rate).
  - 64 frames = 1.29 ms; 7 queued = about 9 ms. Arithmetic, not a stated figure.
  - `take_mixed_buffer()` (pm_audio.h L51): called from the DMA-done interrupt.
    Nothing ready: `audio_underruns++` and a permanently zeroed spare buffer
    (`poolend`) is played. An underrun is therefore a block of silence, never a
    repeated or stale block.
  - `take_empty_buffer()` (L68): the mixer gets a buffer only while fewer than
    `PM_AUDIO_BUFFERS-1` are queued; otherwise NULL and it stops.
  - `pm_audio_domix()` (`src/audio_devices/dev_audiomix.cpp` L113-): called from the
    main loop, mixes up to 4 blocks per call, "before giving some time for the rest"
    (L122). Producer fills in the main loop; the consumer is interrupt-driven DMA
    (`audio_i2s.c` L119-127, `audio_start_dma_transfer`, re-armed in
    `audio_i2s_dma_irq_handler`), set to `PICO_HIGHEST_IRQ_PRIORITY` (L112) with a
    comment that the sound cuts if it is not.
  - `dev_audiomix_diag()` (L246): prints the underrun count every 5 s, only when
    nonzero. Printing is kept off the hot path.
  - Lacked: any statement of why 64 x 8 was chosen. The pool comment "Was 5 before AI
    try (CD Debug)" says only that 5 was too few for CD audio.
- PicoMEM, host-side byte FIFO: `AFIFO8_SIZE` 1024 bytes, start threshold half full
  (512) (`src/audio_devices/audio_fifo8.h` L15-18); `AUDIO_FIFO_SIZE` 4 KB for the
  16-bit FIFO (`audio_fifo.h` L43). At 10 kHz 8-bit mono 512 bytes is about 51 ms
  of prefill (arithmetic).
- PicoMEM, a slow, bursty producer: the Sound Blaster direct-DAC path
  (`src/audio_devices/sbdsp/wm_sbdsp.cpp`, `sbdsp_dac_servo()` L903) takes one
  byte per host `OUT`, so the host paces it, as ours will. `wm_sbdsp.cpp` is the
  "WM10" board variant (`audio_devices/CMakeLists.txt` L25, `BOARD_WM10`); the stock
  PicoMEM build uses `sbdsp.cpp` (L30). Which one a given PicoMEM firmware runs: not checked.
  - The rate is measured, not assumed: samples delivered per 41 ms window (32 blocks)
    set the resample rate; a small correction pulls the FIFO to a target level of 160
    bytes (`SB_DAC_FIFO_TARGET`, L818, "~16 ms at 10 kHz: latency vs. the guest's
    delivery gaps"). Start threshold 32 bytes (about 3 ms).
  - Source comments record what failed: a correction per 64-frame block turned a
    +-10 sample FIFO wobble into +-1 % FM at hundreds of Hz (audible roughness); an
    early period-based lock that ignored gaps pinned the rate 8 % high and starved
    the FIFO; a hold-off of the correction to once per window cured both.
  - Dry FIFO in DAC mode: hold the last value, creep one step per sample toward
    mid-scale only after a full block of dryness. Comment: snapping to silence on
    every gap was an audible click.
  - Dry FIFO in DMA mode: `sbdsp_updatebuffer()` (L1674) returns early and the rest of
    the block stays zero (the block was cleared before mixing).
- PicoGUS, output path (Sound Blaster, GUS, OPL): no block buffer at the output at all.
  - A PWM timer interrupt at the sample rate (`sbplay.cpp` L165, L289-298,
    `audio_sample_handler()` L178) mixes one stereo frame and writes it straight into
    the PIO transmit FIFO (L224). OPL frames come from a 256-frame FIFO
    (`OPL_FIFO_SIZE` L98) topped up in 256-frame slices from the main loop
    (`OPL_FILL_PER_ITER` L171), sized so the USB drive task still runs often.
  - If the OPL FIFO is empty the handler adds nothing for OPL that tick (L206).
    What the I2S state machine does on an empty transmit FIFO is not handled in the
    source; the interrupt is the only producer. Inference only: the PIO program
    stalls on an empty transmit FIFO.
  - SB PCM: a ring of 8 decoded frames (`SB_RING_SIZE`, `sbdsp/sbdsp.h` L123), refilled
    by chained host DMA requests; when it runs empty the interpolator holds the last
    sample ("graceful degradation", `sbdsp.cpp` L340).
  - CD audio: `AUDIO_FIFO_SIZE` 2048 stereo frames, start threshold 256 frames,
    comment: must exceed one 588-frame CD sector "to absorb slow USB/FAT reads"
    (`audio/audio_fifo.h` L36-40; `fifo_add_samples()` sets RUNNING at the threshold
    and `fifo_take_samples()` returns to STOPPED only when fully drained,
    `audio_fifo.c`). Hysteresis: start at 256, run to empty.
  - Lacked: no underrun counter anywhere in PicoGUS output code that I found.
- How each follows the host: PicoGUS is a bus master of the transfer. It asserts DRQ
  and the host's DMA controller pushes bytes (`sbdsp_dma_isr` L497, `DMA_Multi_Start_Write`
  L347); it requests more only when the ring has room. The pull is demand-driven by
  the Pico. Ours is the reverse: the 5160 pushes in `1Ch 47h` blocks, so the Pico
  cannot slow the sender except by reporting free space in `1Ch 40h`.

### 7.2 Resampling and mixing

- PicoGUS, SB PCM to 44.1 kHz: phase accumulator `rateratio = rate << 12 / 44100`
  (`SB_RSM_FRAC` 12, `sbdsp.h` L111), integer only. `sbdsp_generate_sample()`
  (`sbdsp.cpp` L329-379): linear interpolation between two held frames, done with the
  RP2040 hardware interpolator `interp0` in blend mode when `INTERP_SB_LINEAR=1`
  (CMakeLists L404, in one target block), else a plain integer lerp. No figure for cost.
- PicoGUS, OPL 49716 to 44100: two paths in `sbplay.cpp`. `USE_LINEAR_RESAMPLER`
  (L131-157): 16.16 fixed-point lerp. Otherwise `StereoResampler` (L160,
  `sw/resampler/resampler.hpp` L141): a 13-tap windowed-sinc FIR evaluated as a cubic
  in the phase, coefficients generated by `resampler/taps.py` (Korneliusz Osmenda, MIT),
  the FIR inner loop in hand-written Thumb assembly (`resampler_compute_fir()` L19),
  16-bit samples, 32-bit accumulators, 64-bit phase. I found no definition of
  `USE_LINEAR_RESAMPLER` in `CMakeLists.txt`, so the FIR path looks like the default;
  not confirmed by a build. The mono `Resampler` has a `//broken downsampling` comment
  (L133); the stereo class is the one used. Our ratios are all upsampling (11025,
  22050, 44100 to 48000). The source shows the FIR used only at 49716 to 44100
  (ratio 1.13). Its quality or cost at 11025 to 48000 (4.35x): unknown.
- PicoGUS, GUS: no resampling. The GUS output rate follows the active voice count
  (rate = GUS clock / (32 x channels)); `update_gus_timing()` (`gusplay.cpp` L91-)
  retunes the PWM interrupt period and the I2S PIO divider together instead.
  Not usable for us (the dock's 48 kHz is fixed) but it shows the clock-follow idea.
- PicoGUS clock: 370 MHz, set at run time (`CMakeLists.txt` L68-73: "370MHz is
  extremely closely evenly divisible by 44100Hz"), so the PWM sample interrupt period is
  8390 clocks (truncated to an integer). Rate is picked from the system clock; the same divider
  feeds the PIO clock for the I2S bit clock (`audio_i2s_minimal_setup()`,
  `audio/audio_i2s_minimal.c` L51: `divider = sys_clk * 4 / rate`, 16.8 fixed point).
  Both counters come from one clock, so the interrupt and the I2S output cannot drift
  against each other.
- PicoMEM, SB PCM (8-bit mono): `sbdsp_updatebuffer()` (`wm_sbdsp.cpp` L1674, L1730-1748):
  32-bit phase accumulator (`increment += sample_step`, step = rate << 32 / 49716),
  linear interpolation between two 8-bit samples, then `ssat #16` saturating add into
  the mix buffer. The comment says linear interpolation replaced zero-order hold to
  remove aliasing images. Older `sbdsp/sbdsp.cpp` L1132 is the zero-order-hold form.
  Stereo is a stub in both (empty `if (sbdsp.dma_stereo)` branch): not implemented.
- PicoMEM, mixing: every device adds into one 16-bit stereo block in
  `pm_audio_domix()` (L113-): clear the block, call each active device's
  `*_updatebuffer()` (OPL, SB, CMS, Tandy, Covox, GUS, MPU, CD), then scale by a Q8
  master gain (L194; skipped at unity "to save CPU"). Saturation is per device, not at
  the end. Fixed-point throughout; no float seen in these paths.
- PicoMEM CPU cost: hooks exist (`oplperf_end()` L70, `mpuperf_end()`) that print
  percent CPU per 1000 blocks, but no figure is written in the source or README.
- Unknown: the cost of either resampler per output frame on RP2350 at our clock. Neither
  project states one. PicoMEM 2 uses an RP2350; PicoGUS 2 boards exist
  (`sw/boards/picogus2.h`); both overclocked (PicoGUS 370 MHz, PicoMEM 270 MHz on
  the RP2040 per README). Not measured here.

### 7.3 How output is driven

- Both drive an external I2S DAC (PCM5102 named in the PicoMEM README) from a PIO state
  machine using the stock `audio_i2s.pio` from pico-extras (PicoMEM keeps a local copy,
  `src/lib/pm_audio/pm_audio_i2s/audio_i2s.pio`, header "Copyright (c) 2020 Raspberry
  Pi"; PicoGUS links `pico_audio_i2s`, `CMakeLists.txt` L215, README L58). Autopull,
  32-bit threshold, MSB first.
  - PicoGUS: own `audio_i2s_minimal.c` (setup only, no DMA, no buffer pool). Samples are
    pushed by the CPU from the PWM interrupt (7.1). Pins 16-18, PIO1 SM3
    (`CMakeLists.txt` L95-98).
  - PicoMEM: its own small copy of the pico-extras I2S layer, with the SDK buffer-pool
    replaced by `pm_audio.cpp`. One DMA channel, re-armed per 64-frame block in the
    DMA interrupt (`audio_i2s.c` L119-135); rate set from the system clock, same
    divider formula as PicoGUS (L46-54).
- So: PicoGUS = per-sample interrupt, no DMA; PicoMEM = DMA from a block pool, mixed
  ahead in the main loop. For USB iso OUT the PicoMEM shape fits: the 1 ms frame is
  192 bytes = 48 stereo frames of 16 bits (our plan), a block queue drained from a
  fixed-rate event.
- USB audio: confirmed absent in both. `grep` of both trees for `tud_audio`,
  `tuh_audio`, `isochron`, `UAC` and "usb audio" found none. PicoGUS uses TinyUSB host
  for HID joystick, mouse and a USB disk only (`sw/usbplay.cpp`, `sbplay.cpp` L170,
  `tuh_task()`); PicoMEM uses it for mouse, joystick and disk
  (`src/USB_Host_Driver*`). Neither speaks to a sound device over USB.

### 7.4 XT-class host notes

- PicoMEM targets 8086/8088 PCs and 8-bit ISA (README). Rev 1.x has no DMA line: its Sound
  Blaster used a "DMA emulation (Memory copy via an interrupt), the compatibility is
  low" (README L102); 1.2A/2.0 add hardware DMA (README L148). Our link has no DMA
  either; the bytes arrive by programmed I/O or SCSI transfer, so the PicoMEM 1.x
  experience (host-driven, bursty, software pump) is the nearest comparison.
- Bus stall hazard, stated in PicoMEM source: any blocking `printf` on the core
  that services the bus write while the board holds CHRDY becomes a permanent stall
  (`wm_sbdsp.cpp`, comment at `DSP_DMA_PAUSE`; "plus risks the alarm-pool-vs-
  PIC_RemoveEvent deadlock"). The diagnostic printers are kept off the bus-handling
  core and print only when something is wrong (`sbdsp_dac_stats_print()` is silent on a
  healthy stream). Matches the repo's standing rule against per-transfer logging.
- PicoGUS stretches the bus cycle with IOCHRDY from the PIO program (`sw/isa/isa_io.pio`
  L23-30, `isa_dma.pio` L23-31); the changelog adds an optional 2 us extra IOCHRDY on
  status reads (`/mpuwait`). It is an 8-bit card: no high DMA, which SB16 software
  tolerates (CHANGELOG L111). Neither project shows a measured XT audio data rate.
- Not in either source: any figure for sound over a 4.77 MHz 8088 bus, or any design
  where the host sends audio in blocks; the SB-emulating cards all emulate the
  host's DMA or port rate. Our block push (`1Ch 47h`) has no model in either.

### 7.5 What this gives the Pico-side mixer, and what it does not

- Block pool, interrupt-drained, silence-on-dry, counted: PicoMEM shape, and its
  underrun counter printed at low rate. Fits the 1 ms USB frame with a queue of
  192-byte frames.
- Depth to start from: PicoMEM plays at 7 queued 1.29 ms blocks (about 9 ms) for
  mixed devices and 16 ms for a host-paced 8-bit stream, after tuning. Both were
  tuned on a bus that is faster than ours (our SCSI ceiling about 120 KB/s, 1Ch
  commands of 512 bytes = 2.7 ms of 48 kHz stereo 16-bit but 46 ms of 11025 8-bit
  mono, arithmetic). Our depth should be set from measured gaps, not copied.
- Rate follow: measure delivered samples over a window of tens of ms and smooth; add a
  small level correction once per window, never per block; hold the last value on a
  short gap. Prefill before start (start threshold, with start-at-N, stop-at-empty
  hysteresis as in the PicoGUS CD FIFO).
- Open and not answered by either project: following a *USB device's* 1 ms frame
  clock (the dock's 48 kHz is its own crystal; the Pico's is another). Both projects
  generate their own sample clock, so the sender drifts against nothing. In our case
  the iso OUT cadence is the host controller's frame (Pico side), the dock free-runs,
  and the C-Media chip's adaptive/asynchronous mode is not read from its descriptor
  yet. No source consulted shows it.
- Not shown anywhere here: RP2350 resampler cost, RAM for a larger block pool, or
  mixing alongside Wi-Fi traffic.

## 8. PicoUacHost: how isochronous output is sent (2026-12-14)

Source: https://github.com/ledlaux/PicoUacHost at commit 44f29629ffb14e4905e3dcddd5d965f966c1a6ab
(12 Dec 2026), shallow clone read, not run. Files: `src/uac_host.cpp` (912 lines), `src/uac_ring.h`.
Datasheets: https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf (section 12.7) and
https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf (section 4.1).

1. **Mechanism: EPX, started from the SOF interrupt. No hardware-polled slot, no SOF_SYNC.**
   - `usb_irq()`, `HOST_SOF` branch (uac_host.cpp:480-499): reads `sof_rd`, calls `run_from(S_ISO_IN)`.
   - `run_from()` (343-401), `S_ISO_OUT` (354-367): `build_play_packet()`, copy into `epx_data`,
     `target(g_play_ep)`, `epx_type(TYPE_ISO)`, `buf_arm(len|DATA0|LAST|FULL)`, `sie_start(SEND_DATA)`.
     `sie_start` (70-74) writes SIE_CTRL, then START_TRANS. `grep SOF_SYNC` finds nothing: the
     start is "inside the SOF interrupt" only, the case our patch improves on.
   - Per frame, EPX runs in turn, each step started from the buffer-done interrupt of the one
     before (header comment 197-205): iso IN capture, iso OUT playback, feedback poll, MIDI IN
     poll, MIDI OUT.
2. **Why RP2350 only (comment, not errata).** uac_host.cpp:203-206 gives two reasons:
   MIDI needs `STOP_EPX_ON_NAK` ("without it a NAKed poll would keep EPX busy for the whole
   frame"), and playback "resamples in the interrupt and needs the RP2350's FPU". Gate is
   `#if defined(USB_NAK_POLL_STOP_EPX_ON_NAK_BITS)` (207-213). So the RP2040 limit is the
   Cortex-M0+ having no FPU, plus no NAK-stop. No USB-controller iso-OUT erratum is cited.
   RP2350 datasheet 12.7.2.1-12.7.2.2.2 lists E3/E4 (interrupt-slot bugs) as fixed on RP2350 and
   STOP_EPX_ON_NAK as new; nothing there about iso OUT.
3. **Other traffic: none besides MIDI; no hubs, one device** (README "Limits"). The only
   coexistence rule is in the SOF branch (483-489): if the previous frame's step has not
   finished, `sie_stop()` aborts it (counts a lost packet if it was iso IN) and the new
   frame starts. So audio wins by aborting whatever holds EPX. Bulk is not used except MIDI,
   and MIDI bulk is held to one packet per frame by stop-on-NAK. No bulk-with-audio test.
4. **Buffering.** Playback ring `g_pring`: `RING_FRAMES = 2048` stereo frames, about 43 ms at
   48 kHz (uac_ring.h:24), shared type with capture. The ISR reads it through a resampler
   (`g_prs`). Underrun: the resampler zero-fills the rest of the packet (uac_ring.h:217) and
   counts `underruns`; the iso packet is still sent. Capture loss: `lost_packet()`
   (uac_host.cpp:281-287) pushes a hold of the last frame. The packet count per second is
   exposed (`playbackPacketsPerSecond`, `g_play_pps`), a ready-made metric like ours.
5. **Datasheet on hardware-polled slots (route 1).**
   - Slots: 15, "interrupt endpoints", polled once per SOF, round-robin, each with its own
     endpoint/buffer control register and ADDR_ENDP register, OUT allowed (INTEP_DIR bit;
     "FULL + AVAILABLE if an OUT transfer"); RP2350 12.7.3.9.4, RP2040 4.1.2.9.4.
   - Packet size: iso buffer max 1023 bytes, others 64 (RP2350 12.7.3.7). Whether a slot
     may hold an iso-type endpoint or a >64-byte buffer is **not stated**; the slot text
     says "interrupt" and "single-buffered" only. Unknown.
   - The controller polls slots "in the background when there are no software controlled
     transactions taking place" (RP2350 12.7.3.9 intro, RP2040 4.1.2.9 intro). So a bulk
     transfer already running on EPX still delays the slot poll: slots do not pre-empt EPX.
   - SOF_SYNC text (12.7.3.9): the controller keeps a 64-byte transaction clear of SOF; for
     longer iso packets "software is responsible for preventing collisions": use SOF_SYNC and
     limit packets per frame. Ours is 192 bytes, so this applies. "If a transaction is set up
     with multiple packets, SOF_SYNC only applies to the first packet": the datasheet itself
     says a multi-packet transfer crosses frames.
   - Not found: any project using a slot for iso, or any erratum on it. Lacked: slot
     behaviour with type=iso. Our `references/tinyusb_master/hcd_rp2040.c:18` says the
     controller's interrupt poller is unused in our TinyUSB, polled "on EPX in software".
6. **Route (b), splitting bulk per frame.** PicoUacHost shows the shape: one transfer per
   step, next step started from the previous one's completion, abort at SOF. It never faces a
   long bulk, so it has no evidence either way for our case. The datasheet's multi-packet
   remark supports the hypothesis; a measurement (EPX state at each SOF while Ethernet is
   busy) would settle it. Unknown from source.

**For our firmware**
- Route 1 (iso OUT in a hardware-polled slot): **unknown, leaning not**. Reason: slot polling
  only runs when EPX has no software transaction, so it cannot pre-empt a bulk in flight, and
  the datasheet does not say a slot takes iso type or >64 bytes.
- Fix that the source does support: end bulk work at the frame boundary (cap bulk per frame
  or abort EPX at SOF as PicoUacHost does, `sie_stop()` then start the iso packet).
- Cheapest next test: count how often EPX is busy at SOF while Ethernet is busy, before
  changing the scheduler.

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
