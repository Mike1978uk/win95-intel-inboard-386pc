# Retired and alternative drivers

Work that ran, taught us something, and was replaced, plus one fix that was built but never
needed. **Do not install these on a working system.** They are kept so that anyone heading down
the same route can see how far it went and why it stopped.

## Retired: worked, then replaced

| What it did | Files | Why it was retired | Use instead |
|---|---|---|---|
| **Parallel-port LS-120 driver for Windows 95** (`LS120MP.MPD`) - our own driver for the Imation SuperDisk on the printer port | [`ls120_mpd/`](ls120_mpd/), source [`drivers/imation_ls120_mpd/`](../../drivers/imation_ls120_mpd/) | It reads but cannot write. Two days after it worked, the vendor's own driver was brought up and does both, so ours had nothing left to offer. The reverse-engineering behind it became the 86Box parallel-port SuperDisk model ([86Box#8010](https://github.com/86Box/86Box/pull/8010)) | Vendor driver, [`dist/ls120_vendor/`](../ls120_vendor/) |
| **Compressed swap file** (`SWAPCOMP.VXD`) - compresses Windows' swap pages so fewer bytes cross the 8-bit bus | [`swapcomp/`](swapcomp/), source [`drivers/swapcomp/`](../../drivers/swapcomp/) | Paging was 4.5% faster, but Doom 95 with sound hung the machine six times out of six with it loaded, and played for 9 minutes without it. Cause not investigated | Nothing; Windows' own swap file |
| **XT-IDE port driver** (`.PDR`) - the first attempt at a 32-bit XT-IDE disk driver | [`docs/archive/xtide_pdr_retired/`](../../docs/archive/xtide_pdr_retired/) | Windows loads this kind of driver by scanning a folder at boot. A SCSI-style miniport is bound to the device itself, and that route shipped and runs the machine's `C:` drive | XT-IDE 32-bit driver, [`dist/xtide_mpd/`](../xtide_mpd/) |

## Alternative: built, never needed

| What it did | Files | Why it was never used |
|---|---|---|
| **Floppy drive-size fix** (`FD08FIX.COM`) - a DOS program that made the old IBM BIOS pass the "what size is this floppy drive?" question to Sergey's floppy ROM, which knows the answer | [`docs/archive/fd08fix_superseded/`](../../docs/archive/fd08fix_superseded/) | Moving the T130B card's ROM address with one DIP switch let Sergey's ROM load first and answer correctly, so no software was needed. Still the answer for a machine whose card ROMs cannot be rearranged |

For every approach tried on this project, including those that never became a driver, see
[`docs/what_worked_and_what_didnt.md`](../../docs/what_worked_and_what_didnt.md).
