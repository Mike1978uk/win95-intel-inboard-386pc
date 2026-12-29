# SB Pro Have Disk package in a bed, 2026-12-29

Question: does `dist/havedisk-sbpro` install, and do sounds other than the start-up one play?

## Setup

- Bed `vm_sbpro`, a copy of `vm_5160_mcp` (Windows 95 4.00.950, DirectX 7, 5 MB, Mach8, SB Pro 220/5/1), `86box_auto` build.
- Found in the bed: `MSSBLST.VXD` already our patched one (`dcf32b4a`); `MSSBLST.DRV` and `MSOPL.DRV` stock.
- For the baseline the stock `MSSBLST.VXD` (`cc7e63aa`) was put back through `WININIT.INI` and a restart. Hash checked after.

## Install

Route: System > Device Manager > Sound Blaster Pro > Properties > Driver > **Change Driver** (retail Windows 95 has no "Update Driver") > Have Disk > typed `C:\SBPRO`.
The README's Add New Hardware route was not run.

| Step | Seen |
|---|---|
| Change Driver | "Building driver information database" for about 2 minutes, then Select Device |
| Have Disk | Install From Disk, default `A:\` ([picture](install_from_disk.png)) |
| Path typed, OK | Select Device listing one model, Creative Labs Sound Blaster Pro ([picture](model_list.png)) |
| OK | Back to the Driver tab. No copy, version or restart dialog was seen (screenshots at intervals, not continuous) |
| OK, Close | No restart prompt |
| Restart (by hand) | Desktop comes up, no error ([picture](after_restart.png)) |

## Files

| File | Right after install | After restart | Same as dist |
|---|---|---|---|
| `MSSBLST.VXD` | `dcf32b4a`, 17,562 | `dcf32b4a` | yes |
| `MSSBLST.DRV` | `83237042`, 40,848 | `83237042` | yes |
| `MSOPL.DRV` | `628634f7`, 17,952 | `628634f7` | yes |

The two `.DRV` files were in use: the install wrote `WININIT.INI` renames from `msopl.001` and `mssblst.001`, applied at the restart. It did not ask for one.
`SBPRO-XT.INF` was sent with LF line ends (md5 `62af4145`, the raw download). Windows accepted it.

## Playback

Tool: a small program using `waveOut` that waits for the buffer to be marked done and times it. Generated 8-bit tones.

| Sound | Length | Stock run 1 | Stock run 2 | Package run 1 | Package run 2 |
|---|---|---|---|---|---|
| 11 kHz mono | 4 s | done, 4.04 s | 4.02 | 4.02 | 4.02 |
| 11 kHz stereo | 4 s | **open error 7** | 4.04 | 4.03 | 4.04 |
| 22 kHz mono | 5 s | **write error 7** | 5.03 | 5.03 | 5.04 |
| 22 kHz stereo | 5 s | 5.27 | 5.18 | 5.15 | 5.15 |
| 44 kHz mono | 4 s | 4.07 (16 bytes short) | 4.13 | 4.13 | 4.13 |
| 22 kHz mono | 15 s | 14.93 | 14.97 | 14.94 | 14.94 |
| 22 kHz mono, 3 times running | 5 s | 5.03 each | 5.03 each | 5.03 each | 5.03 each |

No freeze and no timeout. Error 7 is "not enough memory"; seen only in the first run after a restart, with the stock driver. The first run with the package was after a restart plus a few minutes of other work, so this does not compare the two.

## Second run: package with the stutter-fixed `MSSBLST.DRV` (`bdb2c63f`)

Fresh copy of the bed image, stock `MSSBLST.VXD` and `.DRV` in place (hashes checked), same Change Driver route.

| File | Before restart | After restart | Same as dist |
|---|---|---|---|
| `MSSBLST.VXD` | `dcf32b4a` | `dcf32b4a` | yes |
| `MSSBLST.DRV` | `83237042` (stock, held open) | `bdb2c63f` | yes |
| `MSOPL.DRV` | `628634f7` | `628634f7` | yes |

The playback set ran twice: every sound finished, no error. 11 kHz stereo and 22 kHz mono took about 0.2 s longer
than with the stock `.DRV` (4.23 s against 4.04, 5.22 s against 5.03); the others about the same.

**Removal:** Device Manager > Remove, confirm, restart. No Sound Blaster listed afterwards; the three files stay.

**Add New Hardware** (on that bed, after the removal): No > Sound, video and game controllers > Have Disk >
typed `C:\SBPRO` > factory default settings > Finish. It asked to shut down and fit the card
([picture](add_new_hardware_end.png)); answered No and restarted. Sound Blaster Pro listed, three hashes as dist,
the playback set ran once: all finished.

## Not tested

- What the sounds sound like: completion and timing only. Wrong data from a buffer above 1 MB would still "complete".
- Where the stock or patched driver's DMA buffer landed.
- 16-bit sounds, 44 kHz stereo, recording, MIDI, mixer, DirectSound.
- Add New Hardware on a Windows that never had the driver (the files were already in `SYSTEM`).
- Whether the start-up sound stutters.
- The real 5160.
