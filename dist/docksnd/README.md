# Sound through a USB dock (`DOCKSND.DRV`, `DOCKSND.VXD`)

**Status:** Tested on an IBM 5160 with an Intel Inboard 386/PC, Windows 95, Trantor T130B, 2026-12-14 to 2026-12-27. Heard on the dock's speakers, clean; volume, dock unplugged and plugged back during a sound, and a Windows restart after sound all pass (`docs/captures/2026-12-18_dock_back/README.md`).

Windows 95 lists a second wave-out device, "BlueSCSI dock sound", beside the Sound Blaster. Sound goes over SCSI to the BlueSCSI, which plays it through the dock's USB sound chip. Windows' own Volume Control sets its volume: a main and a wave slider, each with Mute (2026-12-27 build).

## Requirements

- A BlueSCSI with our firmware, build `wav2` (patches 0051-0052) or later, and `DockSound = 1` in `bluescsi.ini`. Pause, and sound that runs on while programs
  start, need the firmware in [`../daynaport/`](../daynaport/) (patch 0083). Volume, and sound
  that finishes with no dock attached, need patch 0061 or later.
- A dock with a USB sound chip (C-Media 0D8C:0001 and 0D8C:0105 on the Targus docks tried), or a Bluetooth headset (patch 0055 or later).
- `DAYNAIOS.VXD` (our DaynaPORT driver, [`../daynaport/`](../daynaport/)) installed. It is unchanged.

## Install

1. Copy `DOCKSND.DRV` and `DOCKSND.VXD` to `C:\WINDOWS\SYSTEM`.
2. Add `wave1=docksnd.drv` and `mixer1=docksnd.drv` under `[drivers]` in `SYSTEM.INI`. The second line gives Volume Control its sliders.
3. Restart Windows.

## Undo

Remove the `wave1=` and `mixer1=docksnd.drv` lines and restart.

## Test

Copy `WAVPLAY.EXE` and `SCALE.WAV` to the PC and run `WAVPLAY.EXE SCALE.WAV` (11025 Hz, 8-bit mono, 5.2 s). On the 5160 every buffer returns in about 5.5 s.
`WAVPLAY.EXE SCALE.WAV BlueSCSI 25` plays it at 25 % volume.
For the sliders, [`make_tune.py`](../../tools/dock_sound/make_tune.py) makes 90 s of steady music: play it in Media Player and open the speaker by the clock.

## Files

| File | Bytes | md5 |
|---|---|---|
| `DOCKSND.DRV` | 6672 | `bb005d6ecdc2f8e080d06123a38f55ee` |
| `DOCKSND.VXD` | 14651 | `10315171a7a13b998ae84391f6735817` |
| `WAVPLAY.EXE` | 6144 | `2d0ed4d6cd44a9620f658c8555add43f` |
| `SCALE.WAV` | 57914 | `d1d46ed446f8f9d3eadf24ba445b49e4` |

Source: [`drivers/docksnd/`](../../drivers/docksnd/). Design and results: [`docs/dock_sound_plan.md`](../../docs/dock_sound_plan.md).

2026-12-24 build: sound goes to the BlueSCSI in 4 KB pieces with firmware `btui17` or later, 512 bytes before that:
34 -> 13 SCSI commands a second while playing, and more free processor time ([results](../../docs/captures/2026-12-24_dock_sound_4k/README.md)).

## Limits

- Pull the dock while it plays and the sound stops; it goes on once the dock is back ([2026-12-28](../../docs/captures/2026-12-27_dock_tests/README.md)). Firmware before 0095 can leave the dock off: update.
- Formats up to 22,050 bytes/s; Windows' wave mapper converts others. The cap stays until the bus rate is measured.
- Up to 40 KB is queued (8 KB in the driver, 32 KB in the BlueSCSI: 3.6 s at 11 kHz, 1.8 s at 22 kHz), so starting a program
  does not break the sound. The last buffer is returned once it has been heard, the others earlier. Pause and stop act at once.
  Fine for playback, not for lip sync.
- A headset sharing the BlueSCSI's radio with Wi-Fi may skip during downloads.
- DOS: `DOCKWAV.COM` is built, not yet run on the card.
