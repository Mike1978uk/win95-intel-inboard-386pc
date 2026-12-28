# SCSI layer's DMA buffer kept within the XT's reach (`SCSIPORT.PDR`)

**Made by:** Microsoft's file, patched by us.
**Status:** Loads and runs on the real 5160. The fix itself is untested: no SCSI card here uses DMA.

## Install

Copy `SCSIPORT.PDR` to `C:\WINDOWS\SYSTEM\IOSUBSYS\SCSIPORT.PDR`, keeping the original, and restart.

`maxPhys 0x1000 -> 0xff` and `0xfef -> 0xff`, the two `_PageAllocate` ISA-DMA
ceilings in Microsoft's `SCSIPORT.PDR`. Four bytes, all inside a `push imm32`,
no instruction boundary moved. Technique 62.

| | md5 |
|---|---|
| stock (OSR1, off this machine's CF) | `1e3dcdf0` |
| patched | `3f85fa2b` |

## Why it was not needed before, and is now

A runtime trace across a full verified boot showed the DMA page register
programmed six times, all channel 1 - nothing but the SB Pro does ISA DMA on
this machine, so SCSIPORT's allocation was never exercised. Enabling the
Imation miniport's `ECP=1 DMA=3` is what makes it live: with ECP on, the
driver declares a `DmaChannel` and SCSIPORT owns the bounce buffer.

Without this, a buffer above 1 MB does not fault - the 4-bit page latch drops
the high bits and the transfer runs against a different physical address.
Silent wrong data.

## Blast radius

SCSIPORT also serves `XTIDEMP.MPD` (the boot disk) and `T130.MPD`. Constraining
the buffer below 1 MB is correct for all of them on this machine, but `C:` is
in the blast radius if anything is wrong.

## Remove

Copy your saved original back over `C:\WINDOWS\SYSTEM\IOSUBSYS\SCSIPORT.PDR` from real-mode DOS. (Not tested.)

With no saved copy, the stock file is on the Windows 95 OSR1 CD, inside a cabinet; extract it with `EXTRACT`. Which
cabinet holds it is not recorded here. The stock file patched has md5 `1e3dcdf03756be3e57df860b717230c8`.

⚠ **Loads on the real 5160, not yet proven correct.** This file (`3f85fa2b`) is what the card boots
with, and the XT-CF write tests of 2026-10-11 ran on top of it; no test has yet sent SCSI DMA
through its buffer.
