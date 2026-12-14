# Sound through a USB dock (`DOCKSND.DRV`, `DOCKSND.VXD`)

**Status:** Tested on an IBM 5160 with an Intel Inboard 386/PC, Windows 95, Trantor T130B, 2026-12-14. Heard on the dock's speakers, clean.

Windows 95 lists a second wave-out device, "BlueSCSI dock sound", beside the Sound Blaster. Sound goes over SCSI to the BlueSCSI, which plays it through the dock's USB sound chip.

## Requirements

- A BlueSCSI with our firmware, build `wav2` (patches 0051-0052) or later, and `DockSound = 1` in `bluescsi.ini`.
- A dock with a USB sound chip (C-Media 0D8C:0001 on the Targus docks tried).
- `DAYNAIOS.VXD` (our DaynaPORT driver, [`../daynaport/`](../daynaport/)) installed. It is unchanged.

## Install

1. Copy `DOCKSND.DRV` and `DOCKSND.VXD` to `C:\WINDOWS\SYSTEM`.
2. Add `wave1=docksnd.drv` under `[drivers]` in `SYSTEM.INI`.
3. Restart Windows.

## Undo

Remove the `wave1=docksnd.drv` line and restart.

## Test

Copy `WAVPLAY.EXE` and `SCALE.WAV` to the PC and run `WAVPLAY.EXE SCALE.WAV` (11025 Hz, 8-bit mono, 5.2 s). On the 5160 it played four times, every buffer returned in 3.6-3.9 s.

## Files

| File | Bytes | md5 |
|---|---|---|
| `DOCKSND.DRV` | 2808 | `e23fc8f0be01033f40e5e656f4457ad8` |
| `DOCKSND.VXD` | 14271 | `0b5bd2af3581b6514af7acea904b1db6` |
| `WAVPLAY.EXE` | 4608 | `b28c52f87b7cca31eb547efc011ad775` |
| `SCALE.WAV` | 57914 | `d1d46ed446f8f9d3eadf24ba445b49e4` |

Source: [`drivers/docksnd/`](../../drivers/docksnd/). Design and results: [`docs/dock_sound_plan.md`](../../docs/dock_sound_plan.md).

## Limits

- Formats up to 22,050 bytes/s; Windows' wave mapper converts others. The cap stays until the bus rate is measured.
- A buffer is returned up to 2 s before it is heard (8 KB in the driver, 16 KB in the BlueSCSI at 11 kHz). Fine for playback, not for lip sync.
- DOS: `DOCKWAV.COM` is built, not yet run on the card.
