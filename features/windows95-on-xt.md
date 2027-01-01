# Windows 95 on a 1983 IBM PC/XT

Windows 95 boots to a usable desktop - keyboard, mouse, 32-bit programs, sound, network and accelerated video - on a real IBM 5160 (PC/XT) fitted with an Intel Inboard 386/PC, a 1987 card that replaces the XT's 8088 with an 80386. The XT motherboard underneath was never designed for Windows, so every place Windows assumes an AT-class PC had to be found and fixed.

Last checked against the work: 2027-01-01

**Status:** Shipped. First confirmed on the real machine on 2026-08-05 (keyboard, mouse, a 32-bit application); sound, video and network were confirmed on the real machine on 2026-08-24 ([writeup](../docs/windows95_on_inboard386pc_writeup.md)). Video: <https://youtu.be/KxuKTNQyBKE>

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [86Box-Inboard-emulator-win64.zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) | 86Box, with our changes | This project's 86Box build with the Inboard model, ROMs and a configuration | Unzip anywhere and run `86Box.exe`. Current [86Box](https://github.com/86Box/86Box/releases) also has the Inboard 386/PC machine |
| [Disk image, `...-sound-network-working-20260824.7z`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-sound-fixed-v2) | Microsoft's Windows 95, with our patches | Windows 95 installed, with sound and network working | Unpack with 7-Zip. Emulator: Settings, Storage, set the hard disk to the `.img`. Real machine: write it to a 2 GB CF card |
| [Every fix to Windows' own files](system-fixes.md) | Mostly Microsoft files, patched by us | For patching your own install instead | One paragraph per file on that page |

The image is from 2026-08 and predates the drivers on the other pages; add those from their pages.

**One line to add first:** the image's `C:\WINDOWS\IOS.INI` lacks `inbrdpc.sys` under `[SafeList]`, so Windows refuses every 32-bit disk or SCSI driver.
Add it on its own line, save and restart ([why, and how to check](../docs/ios_safelist_howto.md)). The next image will include it.

![The IBM 5160 running the Windows 95 desktop, with the SCSI chain, LS-120 SuperDisk and an ALPS GlidePoint keypad stacked on it](../screenshots/IMG_0735.jpeg)

## On the real machine

Grabbed on the 5160 itself, 2026-12-27.

![The 5160's desktop at 800x600, 16-bit colour](images/desktop_5160.png)

*The desktop. There is no wallpaper file: [the display driver paints it](wallpaper.md).*

![My Computer on the 5160: drives A: to M:](images/my_computer_5160.png)

*Thirteen drives: two floppies, the CF boot disk, three removable drives, the BlueSCSI's disk, a five-disc CD changer and a CD-RW.*

![Device Manager on the 5160, two views](images/device_manager_5160.png)

*The disk card (XT-CF), the SCSI card, the video card and the Dayna network adapter run on our own drivers. The SuperDisk's warning
sign is expected: its driver was left out of this start.*

![System Properties, Performance: 5.0 MB of RAM, file system 32-bit, virtual memory 32-bit](images/performance_5160.png)

*5 MB of memory, with file system and virtual memory both 32-bit: no drive goes through DOS or the BIOS.*

An earlier photograph of the same screen: [System Properties](../screenshots/859107A7-D1BF-4D25-B79F-9600C608573F.JPG).

## The problem

The 5160 has an 8-bit bus, one interrupt controller (an "8259 PIC", which handles IRQs - interrupt requests from devices), no 8042 keyboard controller, and DMA (direct memory access, the chip that moves data without the CPU) that can only reach the first 1 MB, because its page register holds 4 bits. The Inboard adds a 386, but not any of that.

Windows 95 assumes the opposite on every point: a keyboard controller at ports 0x60/0x64, a second interrupt controller for IRQ 8-15, and drivers that put DMA buffers anywhere below 16 MB. None of these fail loudly. Keystrokes are silently discarded, audio plays whatever sits in adapter ROM, Setup hangs. The Inboard also needs its own 1987 driver, `INBRDPC.SYS`, to map RAM and gate the A20 line; the machine does not boot without it. And 5 MB of RAM needs a 4 MB daughterboard designed by [Stynx and Harrison Frazier](https://forum.vcfed.org/index.php?threads/inboard-386-pc-2mb-expansion-clone.78562/) (VCFed).

## What we built

| Area | What it does | Status | Page |
|---|---|---|---|
| Fixes to Windows' own files | Keyboard, interrupts, DMA, sound, floppy, boot menu | Shipped; real machine | [system-fixes.md](system-fixes.md) |
| 32-bit disk driver for the XT-IDE / XT-CF card | Runs the boot disk | Shipped; real machine | [xtide-driver.md](xtide-driver.md) |
| Other storage: SCSI chain, LS-120 SuperDisk | 32-bit access to the SCSI devices and the parallel-port drive | Shipped; real machine | [storage-drivers.md](storage-drivers.md) |
| ATI Mach8 display driver | 800x600, 256 and 65,536 colours | Preview; real machine | [mach8-driver.md](mach8-driver.md) |
| DirectX on the Mach8 and Sound Blaster Pro | DirectDraw, Direct3D, DirectSound | See page | [directx.md](directx.md) |
| Desktop background drawn by the driver | Wallpaper handling in the display driver | See page | [wallpaper.md](wallpaper.md) |
| Network over SCSI (BlueSCSI) | A Wi-Fi network adapter on the SCSI card | Shipped; real machine | [bluescsi.md](bluescsi.md) |
| Inboard model in 86Box | Run all of this without the hardware | Merged upstream | [upstream.md](upstream.md) |
| Remote agents, test beds, skills | How it was built from a modern PC | Reusable | [tools-and-skills.md](tools-and-skills.md) |
| People and sources | | | [contributors.md](contributors.md) |
| Work that was replaced | | Retired | [retired.md](retired.md) |

What works: full desktop and Start Menu, keyboard, mouse, 32-bit applications, Sound Blaster Pro audio, networking (a 3Com 3C509B card, or a [BlueSCSI](bluescsi.md)), ATI Mach8 video, and no real-mode storage drivers left in `CONFIG.SYS`. The machine now runs a 486BL3 upgrade module at 2x, with `CTCHIP34` setting the clock multiplier and cache from `AUTOEXEC.BAT` ([config](../docs/5160_tuned_config.md)).

## Results

- Video, sound and networking run at the same time on the real machine ([earlier README](../docs/archive/README_2026_12_06.md#what-works)).
- `CONFIG.SYS` carries four `DEVICE` lines and none is storage ([earlier README](../docs/archive/README_2026_12_06.md#what-works)).
- Every fix lists its test status and md5: [FIXES.md](../FIXES.md).

## Try it

**In the emulator (no hardware needed).** Download the [emulator build](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) (a Windows build of this project's 86Box fork with the Inboard model, ROMs and a working config), then take a disk image from the [`win95-sound-fixed-v2` release](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-sound-fixed-v2). Do not use the images on `win95-desktop-v1`: they carry the corrupted `VDMAD.VXD` that causes the Sound Blaster Pro BSOD. The sound fix is applied after you install the Sound Blaster driver ([FIXES.md](../FIXES.md)).

**On real hardware.** You need a real Inboard 386/PC in a PC/XT, the 4 MB daughterboard, and an XT-IDE controller. Write the image to a 2 GB CF card.

**The releases predate later work.** Later drivers (Mach8 display, DirectX, DirectSound, the network over SCSI) are in [`dist/`](../dist/README.md), not in the release images. All releases: <https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases>.

## How it was done

- Start from the emulator, confirm it matches the real machine, then fix one failure at a time ([writeup, chronology](../docs/windows95_on_inboard386pc_writeup.md)).
- The emulator's Inboard model is a port of SuperFury's [UniPCemu](https://superfury.itch.io/unipcemu) `hardware/inboard.c`.
- Measure on the machine rather than reasoning from source: Windows' own logs (`BOOTLOG.TXT`, `IOS.LOG`) named causes nobody had suspected ([what worked and what didn't](../docs/what_worked_and_what_didnt.md)).

## Not done yet / not tested

- Floppy media change: a fatal exception after changing disks several times was seen in 86Box by another user and not reproduced here ([#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18), open).
- The 83-key XT keyboard has no key for the UK `\`; set Windows to the US layout.

## Links

- [Full writeup](../docs/windows95_on_inboard386pc_writeup.md), [earlier README](../docs/archive/README_2026_12_06.md), [FIXES.md](../FIXES.md), [`dist/`](../dist/README.md)
- Photo of the Performance tab with all drives in MS-DOS compatibility mode, the state described in [#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17) (not the current state): [photo](../screenshots/67E4810E-1C2C-4203-AFA8-52FD1A197855.JPG)
