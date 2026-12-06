# Making Windows 95 fit an XT

Windows 95 was written for AT-class PCs. This page lists every change made to Windows' own files and to the machine's start-up set-up so that it runs on a PC/XT with an Intel Inboard 386/PC. Most are a few bytes in a Microsoft driver; each is a patch of the original, not a replacement.

**Status:** Shipped, with test status per item below. Every file, with md5 and download: [FIXES.md](../FIXES.md).

## The problem

The XT motherboard has no 8042 keyboard controller, one interrupt controller (PIC; routes device interrupts, IRQs, to the CPU), 8-bit slots, and DMA (direct memory access) that reaches only 1 MB. Windows 95 assumes the reverse on each count, and its failures are silent. See [windows95-on-xt.md](windows95-on-xt.md).

## What we built

| Fix (file) | What it does in plain English | Status |
|---|---|---|
| Keyboard driver rebuilt from the 1995 DDK (`VKD.VXD`, `custom_vkd/`) | Windows' keyboard driver checks port 0x64, which only an AT's 8042 answers, and throws away every keystroke when it gets no answer. Rebuilt from the Windows 95 DDK source (the driver kit, with its 1995 tool chain) with that check changed | Shipped; real machine |
| Keyboard library (`KEYBOARD.DRV`) | The same port-0x64 assumption, one layer up | Shipped; real machine |
| Interrupts (`VPICD`) | See [below](#interrupts-using-irq-29-on-a-machine-with-one-interrupt-controller) | Shipped; real machine since 2026-11-18 |
| DMA controller driver (`VDMAD.VXD`) | Neuters the second DMA controller an XT does not have | Shipped; real machine, 2026-08-23 |
| Sound Blaster Pro audio (`MSSBLST.VXD`) | See [DMA](#dma-the-1-mb-reach) | Shipped; real machine, 2026-08-24 |
| Sound start-up stutter (`MSSBLST.DRV`) | One byte: the wave driver's playback block was 62 ms, shorter than the time the disk and paging can hold off the interrupt at start-up. Now 250 ms | Shipped; start-up sound clean by ear on the real machine, 2026-12-01; other sounds not tested |
| Floppy (`HSFLOP.PDR`) | See [below](#floppy-drives) | Loads and reads/writes on the real machine; media change open |
| Board driver self-test skip (`INBRDPC.SYS`) | Skips Intel's self-test, which the emulator failed and the real card passed | Shipped; needed |
| INT 68h vector (`IVT68FIX.COM`) | Points an interrupt vector that was left uninitialised at the BIOS's own return instruction; must be the last `AUTOEXEC.BAT` line | Shipped |
| Setup stall (`WAIT86.COM`) | Provides a BIOS wait call the XT lacks, so Setup no longer hangs on a port Windows traps | Proven in the emulator only |
| Buffered `VMM32.VXD` ([#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10)) | See [below](#buffered-vmm32-and-the-ibm-5150) | Shipped; real 5160 and a 5150 |
| Spare shadow RAM (`SHADRAM.VXD`, [`dist/shadram/`](../dist/shadram/)) | The card reserves 128 KB for ROM copies; half is never used. This gives 112 KB to Windows | Shipped; real machine: 28 pages added |
| Memory refresh (`REFR64.COM`, [`dist/refresh/`](../dist/refresh/)) | Refreshes memory every 53.6 us instead of IBM's 15.08 us. Each refresh holds the bus, so fewer free it | Loads on the real machine; warm soak and floppy at this setting not yet confirmed |
| Timer tick (`MinTimeSlice=54` in `SYSTEM.INI`, [#45](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/45)) | Slows Windows' timer tick to 55 ms. Each tick costs a port access, which is slow on this machine | Confirmed on the real machine; DOS boxes and serial at 55 ms not checked |
| IOS SafeList for `INBRDPC.SYS` ([#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17)) | See [below](#letting-windows-use-32-bit-disk-drivers) | Shipped; real machine |
| Boot menu ([`tools/bootmenu/`](../tools/bootmenu/)) | `CONFIG.SYS` menu: FULL, LEAN (less locked RAM), OFFLINE (network and LS-120 off, for CD or tape writing), SAFE (Safe Mode: `INBRDPC.SYS` loaded) | Shipped; SAFE is the only working Safe Mode because F5 skips `INBRDPC.SYS` |

### Interrupts: using IRQ 2/9 on a machine with one interrupt controller

An AT has two interrupt controllers. IRQ 2 is not a real input there: it is the cascade, the wire to the second controller, and the second controller's IRQ 9 is delivered through it. An XT has one controller and IRQ 2 is a real input on slot pin B4. A network card set to IRQ 9 on this machine therefore drives pin B4, which is IRQ 2.

Stock Windows (`VPICD`, the virtual PIC driver) treats IRQ 2 as the cascade and drops the interrupt. It also tells the lone controller it has a slave, so the CPU reads an undefined vector, and the IRQ 2 handler never signals end-of-interrupt, which blocks IRQ 3-7. The patch ([`patch_vpicd_irq2.py`](../vxd-patches/patch_vpicd_irq2.py), 37 bytes) declares no slave, makes the IRQ 2 vector run the IRQ 9 handler against the master, and moves IRQ 9's mask bit to master input 2. The 3Com 3C509B driver stays stock. Result: the network card sits on IRQ 9 (= IRQ 2) and IRQ 3 is free for the Trantor SCSI card.

In 86Box (2026-09-26) the card got a DHCP lease and ping 4/4 ([doc](../docs/vpicd_irq2_patch_2026_09_26.md)). On the real machine, with Windows' interrupt controller patch combined with the buffered mode below, the desktop, 3C509B (IRQ 9), SCSI card (IRQ 3), Zip, floppy, keyboard and mouse all work ([FIXES.md](../FIXES.md)). The same patch also neuters the phantom slave controller at ports 0xA0/0xA1 (36 sites). Issue [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42), closed. An alternative patch that rewrote the IRQ in the network driver instead ([notes](../drivers/3c509b/ELNK3_IRQ9_TO_IRQ2_HWREAD_PATCH.md)) was a candidate and was not tested on the real machine.

### DMA: the 1 MB reach

The 5160's DMA page register is 4 bits, so DMA reaches 1 MB; Windows 95's ISA drivers assume 16 MB. A buffer above 1 MB is not an error: the register drops the high bits and the transfer uses the wrong memory. `MSSBLST.VXD` asked for memory below 16 MB, was given `0x4E0000`, and the card played whatever was at `0x0E0000`: adapter ROM. The fix is two bytes (`maxPhys 0xFFF` to `0xFF`). The same class of change is in the floppy driver (`HSFLOP.PDR`), the SCSI port driver (`SCSIPORT.PDR`, boots, no SCSI DMA test yet), and, built but not tested, the printer-port and QIC-117 tape drivers. The method is the [`win9x-dma-driver-audit` skill](../.claude/skills/win9x-dma-driver-audit/SKILL.md), with `tools/sweep_image_dma.py` to audit a whole install. @andrew-hoffman called the 4-bit page register from the hardware before it was measured.

Issue [#5](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/5) (a Sound Blaster Pro BSOD) was a different bug: this project's own first `VDMAD` patch wrote two bytes into the middle of an instruction. Three copies of that build remain in the repo, labelled as the ones not to use ([`vxd-patches/README.md`](../vxd-patches/README.md)). Fixed 2026-08-23.

### Floppy drives

Floppy DMA is channel 2, and wrong bytes fail the CRC (error check) so the driver retries forever. `HSFLOP_XTDMA.PDR` has the one-byte fix and loads on the real machine (2026-09-06). Read and write were measured on 2026-09-09: 121 KB written twice to different sectors, three binary compares clean. Floppy sizes first reported wrongly (720K for both drives, [#25](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/25), closed 2026-09-07): the Trantor SCSI card's option ROM claimed `INT 13h` before Sergey's floppy ROM could. Moving the Trantor's ROM address with a DIP switch fixed it with no software. Issue [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18) is open: media change.

### Buffered VMM32 and the IBM 5150

Intel's own interrupt driver and the IBM BIOS program the 8259 as a single, buffered controller; stock Windows programs it as a cascade. The patch (6 bytes, [doc](../docs/issue10_vpicd_buffered_2026_11_18.md)) matches Intel's. `VMM32.VXD` is a combined, compressed file, so it is patched by converting it down, patching and converting it back (steps in the script headers; needs [patcher9x](https://github.com/JHRobotics/patcher9x)). On a real IBM 5150 with 1982 ROMs, this `VMM32.VXD` plus deleting `C:\WIN386.SWP` cleared an "Insufficient memory" stop (reported by Simon, 2026-11-21, #10; why deleting the swap file helps is not verified).

### Letting Windows use 32-bit disk drivers

Windows' I/O Supervisor falls back to the BIOS for any disk when something it does not know has hooked `INT 13h`. Here that is `INBRDPC.SYS`. Adding `inbrdpc.sys` to `[SafeList]` in `IOS.INI` is a manual edit no installer makes ([how-to](../docs/ios_safelist_howto.md)). The find was @andrew-hoffman's, measured in 86Box before it was tried here. Reading `IOS.LOG` took units on real-mode drivers from six to one; the effect of the whitelist alone was not separated from removing an ASPI driver in the same boot ([#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17), closed).

## Results

- Memory: 28 pages (112 KB) added by `SHADRAM.VXD` on the real machine; speed change measured 0.05% for an earlier 16-page version ([README](../dist/shadram/README.md)).
- Refresh at divisor 64: 3-6% faster bus transfers; dword VGA writes 1.98 to 1.86 us/byte ([README](../dist/refresh/README.md)).
- Timer tick: idle CPU +6%, +60% during a big copy (`MinTimeSlice=54`); a 36 MB copy 0.7% faster ([config](../docs/5160_tuned_config.md)).

## Try it

Patched files and install steps: [FIXES.md](../FIXES.md), [`vxd-patches/README.md`](../vxd-patches/README.md), [`dist/post-install-fixes/`](../dist/post-install-fixes/). `VDMAD`, `VKD` and `VPICD` are bundled into `VMM32.VXD` by Setup: a file copied afterwards is ignored, so use a pre-monolith image or the patched `VMM32.VXD`. Check the md5 before copying anything.

## How it was done

- Static read of the Microsoft binaries, then a byte-checked patch script that refuses to write unless every original byte matches ([IRQ 2 doc](../docs/vpicd_irq2_patch_2026_09_26.md)).
- Keyboard fixed at source, using the genuine 1995 DDK toolchain ([`custom_vkd/`](../custom_vkd/)).
- Windows' own logs first: `BOOTLOG.TXT` tells which copy of a driver loaded ([what worked](../docs/what_worked_and_what_didnt.md)).

## Not done yet / not tested

- Floppy media change ([#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18), open).
- `SCSIPORT.PDR` with real SCSI DMA; the printer-port and tape DMA patches; Windows file sharing over the patched 3C509B driver.
- Refresh at divisor 64: warm soak and floppy format at that setting.
- `WAIT86.COM` is proven in the emulator only.

## Links

[FIXES.md](../FIXES.md) | [`vxd-patches/`](../vxd-patches/) | [`custom_vkd/`](../custom_vkd/) | [what worked and what didn't](../docs/what_worked_and_what_didnt.md) | issues [#5](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/5), [#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10), [#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17), [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18), [#25](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/25), [#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42), [#45](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/45)
