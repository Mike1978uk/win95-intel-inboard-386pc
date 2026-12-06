# DirectSound driver for the Sound Blaster Pro (`SBDS.VXD`)

Gives DirectX games a direct path to the Sound Blaster Pro, so they stop paying for Windows' slow
sound emulation.

**Made by:** Ours.
**Status:** Shipped. Tested on the real 5160, 2026-11-26. md5 below.

## Install

1. Copy `SBDS.VXD` to `C:\WINDOWS\SYSTEM`.
2. Open `C:\WINDOWS\SYSTEM.INI` and, under `[386Enh]`, add the line `device=SBDS.VXD`.
3. Restart Windows.

## Remove

1. Delete the `device=SBDS.VXD` line from `SYSTEM.INI`.
2. Restart. DirectX goes back to its emulation.

Windows 95 has no DirectSound driver for the Sound Blaster Pro, so DirectX falls back to emulating
it through the ordinary wave driver. That emulation costs a game about a fifth of its frame rate on
the 5160, even when it is silent. This driver gives DirectSound a direct path to the card: it plays
from one buffer the card reads by DMA, and when nothing is playing it stops the card completely,
so nothing crosses the bus.

## Requirements

- Windows 95 with DirectX installed (tested with DirectX 7).
- A Sound Blaster Pro installed with Windows' own driver, so it is the first Root\MEDIA device.
  On an XT-class machine, use [`../havedisk-sbpro/`](../havedisk-sbpro/) for that.
- 8-bit sound only: mono up to 44.1 kHz, stereo up to 22.05 kHz, which is what the SB Pro does.

## Files

| File | Size | md5 |
|---|---|---|
| `SBDS.VXD` | 14,916 | `7a68e0bdf914a4f550c5ec8332fdf11c` |

Rebuilt byte-identical on 2026-12-06 from commit `f64380f3` with `drivers/sbds/build.ps1`
(no `-Trace`), matching the copy put on the 5160 on 2026-11-26.

## How it was tested

On the 5160: Doom 95 with sound, twice (two buffer underruns in a full session; good by ear), and
a DirectDraw benchmark before and after, with every frame's pixels identical and frame rates within
normal variation. Record: [`docs/captures/2026-11-26_sbds_card/`](../../docs/captures/2026-11-26_sbds_card/README.md).

**Not tested:** any machine other than the 5160; 16-bit sound cards; DirectX versions other than 7.

## Source and history

Source [`drivers/sbds/`](../../drivers/sbds/), design
[`docs/sbds_design_2026_11_23.md`](../../docs/sbds_design_2026_11_23.md), issue
[#58](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58).
