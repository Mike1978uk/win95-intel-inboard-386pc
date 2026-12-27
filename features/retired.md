# Retired work

Some work ran, taught something, and was replaced. It is kept so nobody heads down the same route without seeing how far it went and why it stopped. Do not install any of it on a working system.

**Status:** Retired. Nothing here is needed to run Windows 95 on an XT. Full table: [`dist/retired/README.md`](../dist/retired/README.md).

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [LS120MP.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/retired/ls120_mpd/LS120MP.MPD) · [LS120MP.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/retired/ls120_mpd/LS120MP.INF) | Ours | Our LS-120 driver, replaced by the vendor's | Do not install; use the [SuperDisk driver](storage-drivers.md#download-and-install) |
| [SWAPCOMP.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/retired/swapcomp/SWAPCOMP.VXD) | Ours | Compressed swap file, retired | Do not install; it can stop Windows (see below) |

## What we built, and why it was replaced

| What it was | Why it was replaced |
|---|---|
| Parallel-port LS-120 driver for Windows 95 (`LS120MP.MPD`): our own driver for the Imation SuperDisk | It read but could not write. Two days after it worked, the vendor's own driver was running and did both. The reverse-engineering behind it became the 86Box parallel-port SuperDisk model ([86Box#8010](https://github.com/86Box/86Box/pull/8010)). Use the [vendor driver](../dist/ls120_vendor/) |
| Compressed swap file (`SWAPCOMP.VXD`): compresses Windows' swap pages so fewer bytes cross the 8-bit bus | Paging was 4.5% faster, but Doom 95 with sound hung the machine six times out of six with it loaded and played for 9 minutes without it. Cause not investigated. Windows' own swap file is used |
| First XT-IDE 32-bit disk driver (`.PDR`) | Windows loads this kind of driver by scanning a folder at boot. A SCSI-style miniport is bound to the device itself, and that route shipped. Use the [XT-IDE driver](../dist/xtide_mpd/). Files: [`docs/archive/xtide_pdr_retired/`](../docs/archive/xtide_pdr_retired/README.md). |
| Floppy drive-size fix (`FD08FIX.COM`): made the old IBM BIOS pass the drive-size question to Sergey's floppy ROM | Never needed. Moving the Trantor card's ROM address with one DIP switch let Sergey's ROM answer first. Still the answer for a machine whose card ROMs cannot be rearranged |

The inventory of every approach tried, including those that never became a driver, is in [what worked and what didn't](../docs/what_worked_and_what_didnt.md); the retired items' folders hold the files and notes.

## Why it is kept

- Negative results save the next person time: each line above is a dead end somebody else does not need to re-walk.
- The LS-120 work fed an emulator model that is now upstream. The swap driver's files and checksum build are in [`dist/retired/swapcomp/`](../dist/retired/swapcomp/).

## Not done yet / not tested

- The cause of the Doom 95 hang with the compressed swap file was not investigated.

## Links

[`dist/retired/`](../dist/retired/README.md) | [what worked and what didn't](../docs/what_worked_and_what_didnt.md) | [system-fixes.md](system-fixes.md)
