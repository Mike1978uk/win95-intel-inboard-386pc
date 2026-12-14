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

Tested 2026-12-14: an iso OUT synced to SOF goes out in about 99% of
frames on the RP2350 SIE with the network idle; the tone plays. See
Results, 2026-12-14 below.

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

## Results, 2026-12-14

Build snd2 (FW Version Dec 14 2026 10:05:08, md5 dc0ad8a9...): a steady
1 kHz tone through the dock's C-Media 0D8C:0001 audio out, heard on the
5160's speakers plugged into the dock's headphone socket. Log: "Sound:
audio device, 2 ch 16-bit, 1 rate(s) incl. 48 kHz, endpoint 06: test
tone"; alt 1 selected, no rate request (one rate only). snd1 never played:
it read `DockSoundTest` in the class driver init, which runs before the SD
card is mounted, so it always read 0; snd2 reads it in
`platform_post_sd_card_init()`.

Contention, packets per 10 s (full rate 10000; failed 0 throughout):

| Load | Packets | Heard |
|---|---|---|
| idle | 9851-9906 (~99%) | steady tone |
| disk only (12 local COPYs of an 848 KB file, no network) | 9836-9913 (~99%) | no breaks |
| disk + network (agent fetching the 848 KB file from the 5160's disk, 124 KB/s) | ~6300 (~63%) | crackly, in line with disk activity (the disk paced the network) |
| network only (200 KB file fetched 48 times from Windows' cache, 157 KB/s) | 5251-5292 (~53%) | breaking a lot |

Conclusion: network traffic (the ADM8515 USB Ethernet's bulk transfers)
takes the frames; disk does not. Cause, from the named risk above and
consistent with the counts but not proven: the RP2 host has one shared
transfer slot (EPX); a bulk transfer holds it and the iso packet misses its
1 ms frame. A missed iso frame cannot be resent, so buffering (PicoGUS /
PicoMEM style, `docs/dock_sound_bt_research_2026_12_13.md` section 7) does
not fix it.

Fix direction: periodic-first scheduling (iso packet at the start of each
frame, bulk uses the rest), or limit the network's share while sound plays,
which fits the one-device-at-a-time selector. Owner: sound and heavy
network rarely coincide; web audio could be cached to disk before playing.

Side result: 157 KB/s is the fastest DaynaPORT transfer recorded on this
machine; the earlier ~120 KB/s "ceiling" was disk-bound.

Sound and network together (snd3 to snd9). Sound packets per 10 s (10,000
= every 1 ms frame), network speed:

| Build | Change | Idle | 5160 sending | 5160 receiving |
|---|---|---|---|---|
| snd3 | packets queued from the main loop | ~9,900 | 155 KB/s: ~5,300 (53%) | 91 KB/s: ~7,200 (72%) |
| snd6 | packets re-armed from the USB interrupt | ~9,990 | 155 KB/s: 8,874-8,912 (89%) | 90 KB/s: 9,359-9,385 (94%) |
| snd7 | sends split into 512-byte pieces while sound plays | | 139 KB/s: 9,947-9,976 | ~9,360 (receives not yet split) |
| snd8 | receives split too | 9,998-10,000 | 138 KB/s: 9,964-9,985 (99.7-99.9%) | 87 KB/s: 9,994-10,002 |
| snd9 | clean build, counters removed (md5 e5e56599) | | 139 KB/s | 87 KB/s; sound 9,954-10,000 |

snd6: the remaining loss matched one-for-one network bulk transfers over
1 ms (1516-byte frames take ~1.5 ms on the shared endpoint). snd8: no slot
waits of 1 ms or more; received file byte-identical, 0 receive errors.
snd9: sent and received files intact; all four dock devices up; tone then
switched off (`DockSoundTest` = 0) and restart verified.

Fixes:

1. The sound driver named its first, not last, interface at set-up, so
   every dock device after it was never set up (firmware 0045).
2. Sound packet re-armed from the USB interrupt (0046 +
   `bluescsi/firmware/tinyusb-0.21-rp2-iso-repeat.patch`).
3. Network adapter (ADM8515) starts at the default speed if the
   link-partner read is refused at start-up; seen in 2 of 4 boots (0047).
4. Network transfers split into 512-byte pieces only while sound plays:
   about 11% send speed and 3% receive speed lost during sound, none
   otherwise (0048).

`card_flash.ps1` now resends a short upload once: `TBGET -put` twice
reported success after sending too few blocks (693,760 of 848,044 and
144,384 of 849,516 bytes), cause unknown.

Logs: `docs/captures/2026-12-14_dock_sound/`.

## Step 2, proven 2026-12-14

Build `wav2` (FW Version "Dec 14 2026 15:33:56", patches 0051-0052).
On the card under Windows 95, `DNTEST dock wav SCALE.WAV` (11025 Hz 8-bit
mono, 5.2 s) sent 57,870 bytes in 4.4 s with no refusals; the BlueSCSI
played all 57,870 frames, 1 short packet (the end of the sound).
`DOCKWAV.COM` (DOS, through `T130ASPI.SYS`) is built, not yet run.

- Enable: `DockSound = 1` in `bluescsi.ini`.
- `1C 48`: set format, 4 bytes: rate (LE16, 4000-48000), bits (8 or 16),
  channels (1 or 2).
- `1C 47`: send up to 512 bytes of sound. Taken whole, or refused when
  the 16 KB buffer is full.
- The Pico converts to 48 kHz 16-bit stereo with linear interpolation.
- Dock status (`1C 40`) gains bytes 52-63: free bytes (u16), flags
  (1 device up, 2 taking data), source frames played (u32), short
  packets (u32).
- Network transfers are split only while sound data arrived in the last
  second.

## Step 3: Windows 95 wave driver (built and proven, 2026-12-14)

An earlier design (a protected-mode API in `DAYNAIOS.VXD`, blocking calls) was replaced.

- `DOCKSND.DRV`, 16-bit (Open Watcom): `wodMessage`; a background task
  (`mmTaskCreate`) hands buffers to the VxD. Formats up to 22,050 bytes/s;
  the wave mapper converts others.
- `DOCKSND.VXD`, dynamic, loaded by the .DRV through VXDLDR: 8 KB ring;
  sends sound to the BlueSCSI (`1C 48` format, `1C 47` data) through
  `DAYNAIOS`'s ring-0 API asynchronously, as `DOCKCOM.VXD` does for COM2,
  so Windows never waits on the SCSI bus. A 50 ms timer runs only while
  sound is waiting or the BlueSCSI is still playing. `DAYNAIOS.VXD`
  unchanged.
- Firmware `wav2` (patches 0051-0052), `DockSound = 1`.
- Install: copy both to `C:\WINDOWS\SYSTEM`, add `wave1=docksnd.drv` under
  `[drivers]` in `SYSTEM.INI`, restart. Undo: remove the line.

Result (real 5160): Windows lists "BlueSCSI dock sound" beside "Sound
Blaster Playback (220)". `WAVPLAY.EXE SCALE.WAV` (11025 Hz, 8-bit mono,
5.2 s) played four times: opened in the file's format, buffers returned in
3.6-3.9 s, close 0, clean sound from the dock's speakers (owner listened).

Limits: a buffer is returned up to 2 s before it is heard (VxD ring 8 KB +
BlueSCSI 16 KB at 11 kHz): fine for playback, not lip sync. 22 KB/s cap
until the bus rate is measured. DOS: `drivers/dockdos/DOCKWAV.COM` built,
not yet run on the card.

Files: [`dist/docksnd/`](../dist/docksnd/README.md), source
`drivers/docksnd/`.
