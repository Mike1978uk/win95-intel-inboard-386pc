# Fixes to Windows' own files for the XT (`MSSBLST_INBOARD.VXD` and others)

Patched copies of Windows 95 driver files for a machine whose DMA reaches only 1 MB, plus audit scripts that
check other drivers for the same fault. The instructions below are for the sound fix; every other file has its
entry on [Making Windows fit an XT](../../features/system-fixes.md).

| In this folder | For |
|---|---|
| `MSSBLST_INBOARD.VXD`, `MSSBLST_stock.VXD` | Sound Blaster Pro sound ([below](#applying-the-sound-fix)) |
| `MSSBLST_INBOARD.DRV` | Start-up sound stutter ([below](#the-start-up-stutter-fix-mssblstdrv)) |
| `HSFLOP_XTDMA.PDR`, `HSFLOP_stock.PDR` | Floppy ([how](../../features/system-fixes.md#floppy-hsfloppdr)) |
| `ELNK3_NOMCAST.VXD` | 3Com 3C509B network card ([how](../../features/system-fixes.md#3com-3c509b-without-every-multicast-frame-elnk3vxd)) |
| `LPT_INBOARD.VXD`, `QIC117_INBOARD.VXD` | Printer port fast mode, floppy tape; untested |
| [`ctchip34/`](ctchip34/README.md) | CPU clock and cache at boot |
| [`scsiport_xt_dma/`](scsiport_xt_dma/README.md) | SCSI layer's DMA buffer |
| `scripts/` | [Checking any other driver](#checking-any-other-driver) |

**Made by:** Microsoft's files, patched by us; `ELNK3_NOMCAST.VXD` is 3Com's driver as shipped with Windows 95,
patched by us. The audit scripts in `scripts/` are ours.
**Status:** The Sound Blaster Pro fix is confirmed on real hardware (2026-08-24); the start-up stutter fix
too (2026-12-01). `LPT_INBOARD.VXD` and `QIC117_INBOARD.VXD` are built and audited, not tested.

## Checksums

The sound files' are in their sections below.

| File | md5 |
|---|---|
| `ELNK3_NOMCAST.VXD` | `73f85aeeb2a06e72b6a5aab605a8fa63` |
| `HSFLOP_XTDMA.PDR` | `8e695d00c20c6e43084d91d8ed111c52` |
| `HSFLOP_stock.PDR` | `b792b2818b452d3ddf74ae5c3c40db36` |
| `LPT_INBOARD.VXD` | `cbbd4bcf25374ab543c5a37676a90f3c` |
| `QIC117_INBOARD.VXD` | `aef4cc4bfd8e796239639ca743d77134` |

## Install

1. Install the Sound Blaster Pro driver in Windows 95 first. These files go on top of it, not onto the disk
   image.
2. Sound fix: with the CF card in a reader (say it mounts as `D:`), run `./tools/deploy_sound_fix.sh /d`
   from the project repo. Or by hand, copy `MSSBLST_INBOARD.VXD` over `D:\WINDOWS\SYSTEM\MSSBLST.VXD`.
3. Optional, start-up stutter fix: copy `MSSBLST_INBOARD.DRV` over `C:\WINDOWS\SYSTEM\MSSBLST.DRV` from DOS
   (or with the CF card in a reader). Details under "The start-up stutter fix".
4. Restart.

Notes:

- The script checks the file already on the card against its md5, refuses anything it was not derived from,
  backs the original up to `D:\PREPATCH\` and verifies the copy.
- `LPT_INBOARD.VXD` and `QIC117_INBOARD.VXD`: a plain file copy over `C:\WINDOWS\SYSTEM\LPT.VXD` or
  `QIC117.VXD` (keep the originals), then restart. Untested: neither device is on the 5160.

## Remove

1. Sound fix: `./tools/deploy_sound_fix.sh /d --revert` puts the original back from `D:\PREPATCH\`. By hand,
   copy `MSSBLST_stock.VXD` over `MSSBLST.VXD`.
2. Stutter fix: put the stock `MSSBLST.DRV` back (keep it before you copy; a copy is in
   `dist/havedisk-sbpro/`).
3. Restart.

**Apply these AFTER you have installed a driver, not to the disk image.**


> **Alternative for the Sound Blaster Pro fix:** it can also be installed in one step, with no copy
> afterwards, via the Have Disk package in
> [`dist/havedisk-sbpro/`](../havedisk-sbpro). That package is **untested**; the copy-over-the-top
> route described here is the one confirmed on real hardware and remains the default.


## Why this exists separately from the image

The pre-monolith image does not contain `MSSBLST.VXD`. Nothing does, until you install the
Sound Blaster Pro driver — at which point Windows extracts a **stock, unpatched** copy out of
`WIN95_xx.CAB` in `C:\WIN95`. So the fix cannot be baked into the image; it has to be applied
after the driver lands.

The same is true of any other driver you install later.

## The bug, briefly

The IBM 5160 has a **4-bit DMA page latch**: DMA reach is 20-bit, 1 MB. Windows 95's drivers assume
24-bit, 16 MB. A driver that allocates its DMA buffer above 1 MB does not crash — the page register
silently drops the high bits and the DMA controller transfers against a completely different
physical address.

For the Sound Blaster Pro that meant `MSSBLST.VXD` allocating at `0x4E0000` and the card DMAing from
`0x0E0000` — adapter ROM space. It played ROM contents. That is the distortion.

```
before:  [dmapage] ch=1 val=4E -> page=0E  *** TRUNCATED, buffer is above 1MB ***
after:   [dmapage] ch=1 val=09 -> page=09  ok
```

Confirmed fixed on real hardware, 2026-08-24.

## Applying the sound fix

With the CF card in a reader (say it mounts as `D:`), from the project repo:

```
./tools/deploy_sound_fix.sh /d
```

It md5-checks the file already on the card and refuses anything it was not derived from, backs the
original up to `D:\PREPATCH\`, verifies the copy landed, and reverts with `--revert`.

Or by hand — copy `MSSBLST_INBOARD.VXD` over `D:\WINDOWS\SYSTEM\MSSBLST.VXD`. Same size, so nothing
else needs to change.

| File | md5 |
|---|---|
| stock | `cc7e63aacb1f599fcd5b3fa1eb98169c` |
| patched | `dcf32b4a7d8dbcc47e659847742417b6` |

## The start-up stutter fix (MSSBLST.DRV)

**Confirmed on real hardware 2026-12-01:** start-up sound clean (owner, by ear); md5 of the loaded
file verified on the card. One byte changed (`mov cl,4` to `mov cl,2`): the wave driver's DSP block
goes from 62 ms to 250 ms, so the PIO disk and paging cannot starve it during start-up. Not
separately tested: other desktop sounds, a DirectSound game. The Have Disk package still ships the
stock `MSSBLST.DRV` for now.

Windows holds the driver open. Install the Sound Blaster Pro driver first, then either copy
`MSSBLST_INBOARD.DRV` over `C:\WINDOWS\SYSTEM\MSSBLST.DRV` from DOS (or with the CF in a reader), or
copy it as `MSSBLST.NEW` and add to `WININIT.INI`:

```
[rename]
C:\WINDOWS\SYSTEM\MSSBLST.DRV=C:\WINDOWS\SYSTEM\MSSBLST.NEW
```

Restart. Keep the stock file to undo. Independent of the `.VXD` fix; use both.

| File | md5 |
|---|---|
| stock | `832370426db9827742fb13e5aa838697` |
| patched | `bdb2c63f1cc9ec2678be71f0ddad5fb8` |

## Checking any other driver

`scripts/vxd_dma_audit.py` is read-only and takes seconds:

```
python scripts/vxd_dma_audit.py D:/WINDOWS/SYSTEM/SOMEDRIVER.VXD
```

To check a whole install at once, against a raw image:

```
python scripts/sweep_image_dma.py yourimage.img
```

To patch one it flags:

```
python scripts/patch_vxd_dma_maxphys.py IN.VXD OUT.VXD
```

**Read the verdict, do not patch everything it lists.** `maxPhys` around 16 MB means the driver is
deliberately declaring an ISA DMA constraint — patch that. `maxPhys = 0xFFFFF` means "anywhere", an
ordinary allocation that never touches DMA — leave it alone, because forcing it low spends the only
DMA-capable RAM the machine has.

## Also included

`LPT_INBOARD.VXD` and `QIC117_INBOARD.VXD` — the parallel port and QIC-117 tape drivers have the
same 16 MB assumption. **Built and audited, but not tested**, because neither device is in use on the
machine this was developed on. Correctness rather than a known fix. Treat accordingly.

## Credit

The 4-bit page register was called correctly, from the hardware and before any of it was measured,
by **@andrew-hoffman** on
[issue #5](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/5).
