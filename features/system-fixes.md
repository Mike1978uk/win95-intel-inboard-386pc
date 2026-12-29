# Making Windows 95 fit an XT

Last checked against the work: 2026-12-29

Windows 95 was written for AT-class PCs. These are the files that make it run on an IBM PC/XT with an
Intel Inboard 386/PC: most are a few bytes changed in one of Microsoft's own drivers, a few are small
programs of our own. Each entry says who made the file, what it does, how to install it, and links the download.
Byte-level detail of each patch: [FIXES.md](../FIXES.md). Checksums are there too, except those under
[Checksums](#checksums) below.

**Before you start.** Setup combines the keyboard, interrupt and DMA drivers into one file,
`VMM32.VXD`. After that, copying a single driver into place is silently ignored. On an installed
system, use the patched `VMM32.VXD` below; on a fresh install, drop the single drivers into
`WINDOWS\SYSTEM\VMM32\` before Setup combines them. Keep every original you replace.

## Keyboard, interrupts and DMA

### Windows' core drivers, patched (`VMM32.VXD`)

**Made by:** Microsoft's file, patched by us.

The single file that carries the keyboard, interrupt and DMA fixes below, built from the 2026-08-24
release image. Replace `C:\WINDOWS\SYSTEM\VMM32.VXD` from DOS and reboot. On an IBM 5150 with the
1982 ROMs, also delete `C:\WIN386.SWP`. Tested on the real 5160 and on a 5150.
**[Download VMM32_buffered.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VMM32_buffered.VXD)**

### Keyboard (`VKD.VXD`)

**Made by:** Microsoft's source, changed and rebuilt by us.

Windows' keyboard driver checks port 0x64, which only an AT's keyboard controller answers, and
throws away every keystroke when it gets no reply. Rebuilt from Microsoft's 1995 driver kit source
with that check changed. Fresh install only: copy into `WINDOWS\SYSTEM\VMM32\` as `VKD.VXD`. Tested
on the real machine.
**[Download VKD_CUSTOM_INT09FIX_v2.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/custom_vkd/build/VKD_CUSTOM_INT09FIX_v2.VXD)**

### Keyboard library (`KEYBOARD.DRV`)

**Made by:** Microsoft's file, patched by us.

The same port 0x64 assumption, one layer up. Copy to `C:\WINDOWS\SYSTEM\KEYBOARD.DRV`. Tested on the
real machine.
**[Download KEYBOARD_INBOARD.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/osr1/KEYBOARD_INBOARD.DRV)**

### Interrupts (`VPICD`), including IRQ 2/9

**Made by:** Microsoft's file, patched by us.

Makes Windows treat the XT's single interrupt controller as single, and lets a card set to IRQ 9 work
([how](#irq-29-on-a-machine-with-one-interrupt-controller)). Fresh install only: copy into
`WINDOWS\SYSTEM\VMM32\` as `VPICD.VXD`. Tested on the real machine.
**[Download VPICD_INBOARD_BUF.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VPICD_INBOARD_BUF.VXD)**

### DMA controller (`VDMAD.VXD`)

**Made by:** Microsoft's file, patched by us.

Stops Windows driving a second DMA controller the XT does not have, which crashed Windows when the
Sound Blaster played. Fresh install only: copy into `WINDOWS\SYSTEM\VMM32\` as `VDMAD.VXD`. Tested on
the real machine.
**[Download VDMAD_INBOARD_FIXED.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VDMAD_INBOARD_FIXED.VXD)**

### GlidePoint keypad (`GPKEY.VXD`)

**Made by:** Ours.

Makes the numeric keypad of the ALPS GlidePoint Keypad, a serial touchpad with a keypad, work in
Windows 95 without the vendor's DOS programs. Copy to `C:\WINDOWS\SYSTEM`, add `device=gpkey.vxd` under
`[386Enh]` in `SYSTEM.INI` (for COM2 also `GPKeyBase=2F8`), and restart. Tested on the real machine,
all 17 keys.
**[Download GPKEY.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/gpkey/GPKEY.VXD)** ([README](../dist/gpkey/README.md))

## Sound

### Sound Blaster Pro audio (`MSSBLST.VXD`)

**Made by:** Microsoft's file, patched by us.

Without it, digital sound plays as noise: the driver's buffer lands where the XT's DMA cannot reach
([why](#dma-the-1-mb-reach)). Install the Sound Blaster Pro driver first, then copy this to
`C:\WINDOWS\SYSTEM\MSSBLST.VXD` and reboot. Tested on the real machine.
**[Download MSSBLST_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.VXD)**

### Start-up sound stutter (`MSSBLST.DRV`)

**Made by:** Microsoft's file, patched by us.

Plays sound in 250 ms blocks instead of 62 ms, so disk activity at start-up no longer makes the
sound skip. Copy to `C:\WINDOWS\SYSTEM\MSSBLST.DRV` from DOS (Windows holds it open). Tested on the
real machine.
**[Download MSSBLST_INBOARD.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.DRV)**

DirectSound for the same card is our own driver: [DirectX page](directx.md).

## Disks and floppy

### 32-bit disk access (`IOS.INI`)

**Made by:** A setting.

Not a file to download: one line. Windows refuses its 32-bit disk drivers when the Inboard's driver
has hooked the disk BIOS. Add `inbrdpc.sys` on its own line under `[SafeList]` in
`C:\WINDOWS\IOS.INI` and reboot. The published 2026-08 disk image lacks this line. Every storage driver here depends on it
([how-to](../docs/ios_safelist_howto.md)). Tested on the real machine.

### Floppy (`HSFLOP.PDR`)

**Made by:** Microsoft's file, patched by us.

The floppy driver has the same out-of-reach DMA buffer as the sound driver; reads fail and retry
forever. Copy to `C:\WINDOWS\SYSTEM\IOSUBSYS\HSFLOP.PDR` and reboot. Tested on the real machine.
**[Download HSFLOP_XTDMA.PDR](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/floppy/HSFLOP_XTDMA.PDR)**

### SCSI port driver (`SCSIPORT.PDR`)

**Made by:** Microsoft's file, patched by us.

Keeps the SCSI layer's DMA buffer within the XT's reach. Copy to
`C:\WINDOWS\SYSTEM\IOSUBSYS\SCSIPORT.PDR` and reboot. Runs on the real machine; no SCSI card here uses
DMA, so the fix itself is untested.
**[Download SCSIPORT.PDR](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/post-install-fixes/scsiport_xt_dma/SCSIPORT.PDR)**

### Printer port and floppy tape (`LPT.VXD`, `QIC117.VXD`)

**Made by:** Microsoft's files, patched by us.

The same DMA fix for the parallel port's fast mode and for QIC-117 tape drives on the floppy
controller. Copy over the originals in `C:\WINDOWS\SYSTEM\`. Untested: neither device is on this
machine.
**[Download LPT_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/dma/LPT_INBOARD.VXD)** ·
**[Download QIC117_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/dma/QIC117_INBOARD.VXD)**

The XT-IDE, SCSI and SuperDisk drivers have their own pages: [XT-IDE](xtide-driver.md),
[SCSI and LS-120](storage-drivers.md).

## Memory and speed

### Spare shadow RAM (`SHADRAM.VXD`)

**Made by:** Ours.

The Inboard sets aside 128 KB for copies of ROMs and uses half. This gives the rest to Windows: 112 KB
on the real machine. Copy to `C:\SHADRAM.VXD` and add `device=C:\SHADRAM.VXD` under `[386Enh]` in
`SYSTEM.INI`. Tested on the real machine.
**[Download SHADRAM.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/shadram/SHADRAM.VXD)** ([README](../dist/shadram/README.md))

### CPU cache and double clock (`BLCPU.SYS`)

**Made by:** Ours.

Switches on the cache and 2x clock of an IBM Blue Lightning upgrade CPU from `CONFIG.SYS`, before EMM386. In use on the real machine.
**[Download BLCPU.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/blcpu/BLCPU.SYS)** ([README](../dist/blcpu/README.md))

### Memory refresh (`REFR64.COM`)

**Made by:** Ours.

Refreshes memory about 3.5 times less often than IBM's setting, which frees the bus: 3-6% faster
transfers. Add `C:\REFR64.COM` to `AUTOEXEC.BAT`; `REFR18.COM` puts IBM's setting back. Tested on the
real machine. Your memory may need IBM's rate; if anything misbehaves, use `REFR18`.
**[Download REFR64.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/refresh/REFR64.COM)** ·
**[Download REFR18.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/refresh/REFR18.COM)** ([README](../dist/refresh/README.md))

### Timer tick (`SYSTEM.INI`)

**Made by:** A setting.

Not a file: one line. Each timer tick costs a slow port access on this machine. Add
`MinTimeSlice=54` under `[386Enh]` in `SYSTEM.INI`: idle CPU up 6%, up 60% during a large copy.
Tested on the real machine.

### CPU clock and cache (`CTCHIP34`)

**Made by:** Third-party tool, unchanged; our settings file.

Sets the 486 upgrade chip's double clock and cache from `AUTOEXEC.BAT`, replacing the
vendor's `revto486.sys`, which halts during Windows 95's start-up. Install steps in its
[README](../dist/post-install-fixes/ctchip34/README.md). Tested on the real machine.

## Start-up

### Inboard driver self-test skip (`INBRDPC.SYS`)

**Made by:** Intel's driver, patched by us.

Intel's board driver, with its self-test skipped. Needed only on 86Box builds from before August
2026, which failed the test; the real card passes it. Copy to `C:\INBRDPC.SYS`.
**[Download INBRDPC_selftest_skip.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/osr1/INBRDPC_selftest_skip.SYS)**

### Interrupt 68h vector (`IVT68FIX.COM`)

**Made by:** Ours.

A 20-byte program that fills in an interrupt vector the XT BIOS leaves empty. Make it the last line
of `AUTOEXEC.BAT`. Tested on the real machine.
**[Download IVT68FIX.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/ivt68fix/IVT68FIX.COM)**

### Setup stall (`WAIT86.COM`)

**Made by:** Ours.

Adds a BIOS wait call the XT lacks, so Windows 95 Setup no longer hangs before the help files. Add
to `AUTOEXEC.BAT` before `IVT68FIX.COM`, during Setup. Tested in 86Box.
**[Download WAIT86.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wait86/WAIT86.COM)**

### Boot menu

**Made by:** Ours.

A `CONFIG.SYS` menu: FULL, LEAN (less locked memory), OFFLINE (network and SuperDisk off, for
writing CDs or tape) and SAFE. SAFE is the only Safe Mode that works here, because F5 skips the
Inboard's driver. Files in [`tools/bootmenu/`](../tools/bootmenu/).

## Network

### 3Com 3C509B without every multicast frame (`ELNK3.VXD`)

**Made by:** 3Com's driver as shipped with Windows 95, patched by us.

The card cannot filter multicast frames, so stock Windows takes every one on the LAN across the
8-bit bus. One byte stops that. Copy over `C:\WINDOWS\SYSTEM\ELNK3.VXD` after the card is installed,
and reboot. Tested on the real machine.
**[Download ELNK3_NOMCAST.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/post-install-fixes/ELNK3_NOMCAST.VXD)**

## Checksums

| File | md5 |
|---|---|
| `VKD_CUSTOM_INT09FIX_v2.VXD` | `a79bf2bbadfbc2f7438078805f61ca62` |
| `KEYBOARD_INBOARD.DRV` | `f9451d439d90f5efe21d22e4c3a13750` |
| `LPT_INBOARD.VXD` | `cbbd4bcf25374ab543c5a37676a90f3c` |
| `QIC117_INBOARD.VXD` | `aef4cc4bfd8e796239639ca743d77134` |
| `IVT68FIX.COM` | `8c313abc0477a3e200ee55aede5e56bc` |
| `WAIT86.COM` | `978f7dcc5df8fff6e5e5f4d84b6c933d` |

## How two of the fixes work

### IRQ 2/9 on a machine with one interrupt controller

An AT has two interrupt controllers, and IRQ 2 is the wire between them. An XT has one, and IRQ 2 is
a real slot pin, so a card set to IRQ 9 on an XT arrives on IRQ 2. Stock Windows treats IRQ 2 as
that wire and drops the interrupt. A 37-byte patch runs the IRQ 9 handler for IRQ 2 against the
single controller, and the network card's own driver stays stock. That freed IRQ 3 for the SCSI
card ([patch](../vxd-patches/patch_vpicd_irq2.py), [notes](../docs/vpicd_irq2_patch_2026_09_26.md)).

### DMA: the 1 MB reach

The XT's DMA can address only the first megabyte; Windows 95's drivers assume 16 MB. A buffer above
1 MB is not an error: the address wraps and the transfer uses the wrong memory. The sound driver was
given a buffer at 4.9 MB and played the adapter ROM at 0.9 MB. The fix is a change of one or two
bytes in each driver. Check your own drivers with
[`vxd_dma_audit.py`](../dist/post-install-fixes/scripts/vxd_dma_audit.py); the method is the
[`win9x-dma-driver-audit` skill](../.claude/skills/win9x-dma-driver-audit/SKILL.md).
@andrew-hoffman called the 4-bit page register from the hardware before it was measured.

Open work on these fixes is on the [work list](../docs/worklist.md).

## Links

[FIXES.md](../FIXES.md) (checksums and detail) | [`vxd-patches/`](../vxd-patches/) | [`custom_vkd/`](../custom_vkd/) | [what worked and what didn't](../docs/what_worked_and_what_didnt.md)
