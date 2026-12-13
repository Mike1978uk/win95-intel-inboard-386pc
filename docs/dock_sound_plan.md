# Dock sound plan

Goal: sound from the 5160 through the Targus dock's USB audio device,
played by the BlueSCSI Pico 2 W. The Pico does the device work; the
5160 sends whole blocks only. See `docs/dock_ports_dos_and_com2_plan.md`.

## One path, several outputs (owner, 12-13)

The 5160 side below (1Ch 47h/48h, a second Win95 wave device) is the same
whatever plays the sound; only the Pico's output changes. Outputs, cheapest
first, from `docs/dock_sound_bt_research_2026_12_13.md`:

1. USB audio on either dock: PAEPR090 (0D8C:0001, no recording seen) or
   ACP45EUZ (0D8C:0105, a CM108: microphone unconfirmed). Needs isochronous
   transfers on the Pico's USB host; PicoUacHost does both directions, so read
   it before patching TinyUSB. The same work gives a dock microphone (iso IN).
   First: upstream TinyUSB's `audio_host` example on a bare Pico 2 with a dock or
   headset; upstream now has a host audio class, untested on RP2 (research doc s3).
2. Bluetooth headphones (A2DP) from the Pico 2 W's own radio: no USB iso, but
   RAM (heap ~73 KB, shared with TLS) and Wi-Fi coexistence are unmeasured.
3. Bluetooth headset microphone (HFP): last; needs an unofficial SCO patch.

Recording, when a microphone exists, is a wave-in device on the same path.
The gamepad is separate: its USB receiver (0079:181C) plugs into the dock and
reaches Win95 through a joystick minidriver for VJOYD.

## The device

C-Media 0D8C:0001 "USB Audio", config 1. Interface 0 = audio control
(01/01). Interface 1 = audio streaming (01/02): alt 0 has no endpoint,
alt 1 has endpoint 06, isochronous OUT, 192 bytes (48 kHz, 16-bit,
stereo = 192 bytes per 1 ms frame). No recording interface seen.

## Design

1. Pico side
   - Select alt 1; set 48 kHz (UAC1 SET_CUR on the endpoint).
   - Send one 192-byte iso OUT packet every frame from a ring buffer.
   - Convert what the 5160 sends (8 or 16 bit, mono or stereo, 11025,
     22050 or 44100 Hz) to 48 kHz 16-bit stereo on the Pico.
   - Silence when the buffer runs dry. Volume through the feature unit.
2. 5160 side (vendor SCSI command 1Ch on the DaynaPORT LUN)
   - New 1Ch 47h "sound data": all-or-nothing, up to 512 bytes.
   - New 1Ch 48h sets the format.
   - 1Ch 40h status gains buffer free bytes and samples played, for the
     wave driver's position.
3. Windows 95: a wave-out driver, a second sound device next to the
   SB Pro, not a replacement. Default 11025 Hz 8-bit mono (11 KB/s);
   the SCSI link (~120 KB/s) is shared with networking. 22050 allowed.
4. Later: DOS; Bluetooth headphones (same Pico-side mixer).

## Order

1. Pico plays a built-in test tone, no 5160 involved. This step decides
   the iso question below.
2. 47h from DNTEST with a WAV file.
3. Windows driver.

## Risk: isochronous in the host stack

The TinyUSB RP2 host driver does not support isochronous in 0.21.0.
Tree: `C:\Users\lycet\bluescsi-toolchain\tinyusb-0.21.0\src`.

Evidence
- `portable/raspberrypi/rp2040/hcd_rp2040.c:578-640` `hcd_edpt_open`:
  only two paths. Interrupt endpoints take one of 15 hardware slots
  (line 599 onward). Everything else, iso included, goes to the shared
  EPX with `ep->dpram_buf = epx_data` (line 600). No iso case.
- `hcd_rp2040.c:180-181` `epx_ctrl_prepare` writes the transfer type
  into the buffer-type field, so an iso OUT would carry the iso type
  bit, but nothing schedules it: a transfer starts when queued
  (`sie_start_xfer`, line 160), not once per frame.
- `hcd_rp2040.c:408-432`: SOF interrupt is used only to rotate EPX
  between pending endpoints, not to drive periodic transfers.
- `hcd_rp2040.c:639-653` `hcd_edpt_close`/`hcd_edpt_abort_xfer`: both
  return false, "not implemented yet". Closing alt 1 cannot be clean.
- No host audio class in the tree: `src/class/audio/` holds
  `audio_device.c` only. `class/midi/README_midi_host.md:37-49` says
  the host MIDI driver skips audio streaming interfaces. We would
  parse interface 1 ourselves and call `tuh_edpt_open` directly.
- This tree's file has local edits; line numbers are not upstream's.

Not tested: whether an iso OUT queued from the SOF callback goes out
once per frame on the RP2350 SIE. The test tone is that test.

Outside sources
- https://github.com/hathach/tinyusb/issues/2776 : RP2040 HCD
  interrupt/bulk endpoint hang on data-toggle errors; author says the
  HCD wants a rewrite on EPX only. Gave: the HCD is fragile; lacked
  anything on iso.
- https://github.com/ledlaux/PicoUacHost : register-level full-speed
  host for RP2040/RP2350, UAC1, no hubs, iso IN into a ring buffer
  from the USB interrupt, one packet per frame. States playback
  (iso OUT) needs the RP2350, RP2040 does capture only. Gave: proof
  iso OUT is claimed on the RP2350 without TinyUSB; lacked the method
  for OUT and any TinyUSB statement (a search snippet said TinyUSB
  host has no iso; the README page does not repeat it).
- https://github.com/sekigon-gonnoc/Pico-PIO-USB/pull/214 : iso IN
  added to Pico-PIO-USB (microphone example). Gave: PIO host can do
  iso; lacked OUT. README notes `PIO_USB_EP_SIZE` default 64, raise
  to 256+ for 48 kHz stereo.
- Searches found no TinyUSB issue or PR adding iso to the RP2 HCD.

Fallbacks, cheapest first
1. Patch the RP2 HCD: open iso OUT on EPX, enable the SOF interrupt,
   and on each SOF start one 192-byte OUT. Needs an iso type
   path in `hcd_edpt_xfer` and reserving EPX against bulk traffic
   (Ethernet, serial, printer share it).
2. Port PicoUacHost's register-level iso OUT idea for this endpoint
   only, beside TinyUSB. Needs reading its source.
3. Pico-PIO-USB on spare GPIOs for the audio device alone: separate
   controller, no EPX contention, but iso OUT is not shown in its
   sources and the dock would need a second port path.

## Risk: 1 ms timing next to SCSI

A packet is due every 1 ms. The Pico also services the 5160's SCSI
phases and the other dock devices. Late packet = audible gap; the
ring buffer hides jitter only to its depth, and a missed frame cannot
be resent. Keep the SOF handler short (copy 192 bytes, start, return),
convert samples outside it, and count missed frames in 1Ch 40h status.
EPX contention is the larger worry: a long bulk transfer holding EPX
delays the iso packet; test with network traffic running.
