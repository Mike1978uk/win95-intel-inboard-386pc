# Windows 95 on an IBM PC/XT

### The XT that can.

**Windows 95, DirectX and Wi-Fi networking on a real 1983 IBM 5160**, fitted with an Intel Inboard
386/PC accelerator card. The XT was never meant to run Windows: an 8-bit bus, one interrupt
controller, no keyboard controller, and DMA that reaches only the first megabyte. This project found
and fixed each place Windows 95 assumes a later PC, then kept going: its own disk, display, sound and
network drivers, DirectX, and the emulator support so anyone can try it without the hardware.

📼 **[Watch the video](https://youtu.be/KxuKTNQyBKE)** · 💾 **[Install the drivers](dist/README.md)** ·
🖥️ **[Try it in the emulator](#try-it)** · 🔎 **[Find it by what you have](#find-it-by-what-you-have)** · 📖 **[Full writeup](docs/windows95_on_inboard386pc_writeup.md)**

![The IBM 5160 running Windows 95](screenshots/IMG_0735.jpeg)

**Its screen, grabbed on the 5160 itself on 2026-12-27:**

![The 5160's Windows 95 desktop, its background painted by our display driver](features/images/desktop_5160.png)

![Device Manager on the 5160: CD changer, CD-RW, BlueSCSI, Jaz, Zip, magneto-optical and CF disks; Mach8 video, network, SCSI and sound cards](features/images/device_manager_5160.png)

More: [every drive, and Windows running fully 32-bit](features/windows95-on-xt.md#on-the-real-machine).

## Find it by what you have

Each link has the download and the install steps.

### Not only for an XT

Written for this project, but nothing in them needs an XT or an Inboard. Most have run on our 5160 and in 86Box only, so
**[tell us](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/new) how they do on your PC**. Windows 95 unless it says DOS.

**SCSI and disk cards**

| You have, or want | Go to |
|---|---|
| **Trantor T130B SCSI card** | [Windows 95 and DOS drivers](dist/t130b/README.md), in daily use on our 5160; the DOS one also for an 8088 XT |
| **Rancho RT1000B, Longshine LCS-6821N or Corel LS2000 SCSI card** | [Windows 95 and DOS drivers](dist/n53c400/README.md), the DOS one also for an 8088 XT; tested in 86Box only so far |
| **Future Domain TMC-840 to 881, or Seagate ST01 / ST02 SCSI card** | [Windows 95 and DOS drivers](dist/tmc850_st01/README.md), run by Simon on a real TMC-850; the others tested in 86Box only · [which BIOS](dist/tmc850_st01/BIOS.md) · [ROMs for 86Box](roms/README.md#scsi-cards-we-added-to-86box) |
| **Western Digital WDATXT-FASST, CE-Infosys 3Plus or Maynard 16-bit SCSI card** | [Windows 95 and DOS drivers](dist/wd33c93/README.md); the DOS one has run on a real WDATXT-FASST and a real 3Plus, the rest in 86Box only |
| **XT-IDE or XT-CF card** | [Windows 95 disk driver](dist/xtide_mpd/README.md) |

**BlueSCSI and USB**

| You have, or want | Go to |
|---|---|
| **BlueSCSI v2 (Pico 2 W)** and a T130B | [Wi-Fi network and firmware](dist/daynaport/README.md) · [everything it can do](features/bluescsi.md) |
| **USB on a PC that has none**, through that BlueSCSI | [USB cards as drives](dist/usbcards/README.md) · [dock sound](dist/docksnd/README.md) · [printing](dist/bsmon/README.md) · [dock printer and serial port in DOS](dist/dockdos/README.md) |

**Video, sound and keyboard**

| You have, or want | Go to |
|---|---|
| **ATI Graphics Ultra (Mach8)** | [Display driver with DirectX](dist/mach8/README.md) · [3D demos](dist/demos/README.md) |
| **A patterned wallpaper in little memory**, any graphics card | [Painted Desktop](dist/paintdesk/README.md) |
| **Sound Blaster Pro**, for DirectX games | [DirectSound driver](dist/directsound/README.md) |
| **ALPS GlidePoint Keypad** | [Keypad driver](dist/gpkey/README.md) |

**Useful programs**

| You have, or want | Go to |
|---|---|
| **The right time**, from the internet | [TIMESYNC, over any network](dist/timesync/README.md) · [TBGET, from a BlueSCSI](dist/tbget/README.md) |
| **A stuck DOS window closed** without switching off | [DOSEND](dist/dosend/README.md) |
| **An old DOS PC controlled over the network** | [Remote agent for DOS](dist/dos-agent/README.md), any network card with a packet driver |
| **Small checks** | [SCSI cache settings](dist/scsicache/README.md) · [serial port tester](dist/comtest/README.md) |

### For an XT, or an Inboard 386/PC

| You have, or want | Go to |
|---|---|
| **Windows 95 on an XT-class PC** | [Every fix to Windows' own files](FIXES.md) · [how to apply them](dist/post-install-fixes/README.md) |
| **Sound Blaster Pro in an XT** | [Sound fixes](dist/post-install-fixes/README.md) · [one-step installer](dist/havedisk-sbpro/README.md) |
| **LS-120 SuperDisk on an XT's parallel port** | [Driver set-up](dist/ls120_vendor/README.md) |
| **A faster XT bus** | [Slower memory refresh](dist/refresh/README.md) |
| **Inboard 386/PC** | [Spare RAM for Windows](dist/shadram/README.md) · [Blue Lightning cache and double clock](dist/blcpu/README.md) |

Not listed? [Everything installable](dist/README.md).

## What the project delivered

Each item has its own page: what it is, why it was hard here, measured results, and how to install it.
Catching up? **[What is new](features/whats_new.md)**, one line each.

| | What | Result | Status | Download |
|---|---|---|---|---|
| 🖥️ | **[Windows 95 on the XT](features/windows95-on-xt.md)** | Desktop, keyboard, mouse, 32-bit programs, sound, video and network on the real machine | Shipped | [Emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) · [disk image](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-sound-fixed-v2) |
| 🔧 | **[Making Windows fit an XT](features/system-fixes.md)** | Byte-level patches to Windows' own keyboard, interrupt, DMA, sound and floppy drivers, each checked against the original. Includes a 37-byte patch that lets a network card use IRQ 2/9 on a machine with one interrupt controller | Shipped | [VMM32](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VMM32_buffered.VXD) · [sound](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.VXD) · [SHADRAM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/shadram/SHADRAM.VXD) · [all fixes](features/system-fixes.md) |
| 💽 | **[XT-IDE 32-bit disk driver](features/xtide-driver.md)** | Windows 95 runs the 8-bit XT-IDE / XT-CF card in protected mode instead of through the BIOS. As far as we could find, the first ([search](docs/xtide_prior_art_2026_12_06.md)) | Shipped | [XTIDEMP.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.INF) |
| 🗄️ | **[SCSI, LS-120 and CD-ROM](features/storage-drivers.md)** | Every SCSI card we drive on one page, and a parallel-port LS-120 SuperDisk | Shipped / preview | [LS-120 INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/120PPD95.INF) · [all files](features/storage-drivers.md#download-and-install) |
| 📇 | **[Trantor T130B SCSI card](dist/t130b/README.md)** | One Windows 95 driver and one DOS driver, both run on a real card. The Windows one works by interrupt: a network frame read in 10.7-14 ms against 170-208 ms byte by byte | Shipped | [zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/T130B.ZIP) · [T130X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) · [DOS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/T130ASPI.SYS) · [DOS test](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/ASPITST.COM) |
| 📇 | **[Rancho RT1000B, Longshine LCS-6821N and Corel LS2000 SCSI cards](dist/n53c400/README.md)** | One Windows 95 driver and one DOS driver for three 8-bit cards with the T130B's chip. **They now work in an 8088 XT**, which the makers' own software did not manage; includes a modified Corel ROM that adds XT support | Emulator only | [zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/N53C400.ZIP) · [N53CX.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CX.INF) · [DOS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CASPI.SYS) · [DOS test](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/n53c400/N53CTEST.EXE) |
| 📇 | **[Future Domain and Seagate ST01 SCSI cards](dist/tmc850_st01/README.md)** | One Windows 95 driver and one DOS driver for the TMC-840, 841, 850, 880, 881, ST01 and ST02. Both run on a real TMC-850; the TMC-840 and ST01 were tested in 86Box, where we added those three cards | Preview | [zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/TMC850.ZIP) · [TMCX.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCX.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCX.INF) · [DOS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tmc850_st01/TMCASPI.SYS) · [BIOS list](dist/tmc850_st01/BIOS.md) · [ROMs](roms/README.md#scsi-cards-we-added-to-86box) |
| 📇 | **[Western Digital WDATXT-FASST, CE-Infosys 3Plus and Maynard SCSI cards](dist/wd33c93/README.md)** | One Windows 95 driver and one DOS driver for three cards with the WD33C93 chip. We added the first two to 86Box, from @Vortex286's board tracing | DOS driver run on a real WDATXT-FASST; the rest 86Box only | [zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/scsi-drivers-2026-12-28/WD33C93.ZIP) · [WD33X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33X.INF) · [DOS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33ASPI.SYS) · [DOS test](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/wd33c93/WD33TEST.EXE) |
| 🎨 | **[Mach8 display driver](features/mach8-driver.md)** | Our own Windows 95 driver for the ATI Graphics Ultra: 1.045 times the speed of the driver Windows ships, pixel-identical in all 35 drawing tests; 16-bit colour | Preview | [M8DISP.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.DRV) · [DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) · [REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.REG) |
| 🎮 | **[DirectX, DirectXT and demos](features/directx.md)** | DirectDraw and Direct3D on the Mach8, dxdiag's tests pass, Doom 95 at 320x200, our own 3D demo at 36.78 fps on the real machine, and a DirectSound driver for the Sound Blaster Pro | Preview / shipped | [SBDS.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/directsound/SBDS.VXD) · [DirectDraw/3D](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) |
| 🖼️ | **[Wallpaper and painted desktop](features/wallpaper.md)** | Choose a pattern, colours and text for any graphics card, from 38 KB of memory; or our Mach8 driver paints the desktop with no picture at all | Preview | [PAINTDSK.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/paintdesk/PAINTDSK.EXE) · [DXTWALL.BMP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/DXTWALL.BMP) · [script](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_wallpaper.py) |
| 📶 | **[DaynaPORT+ for Windows: Wi-Fi over SCSI](features/bluescsi.md)** | Our Windows 95 driver and tray icon turn a BlueSCSI board on the SCSI card into a network adapter: 92-94 KB/s into the 5160 over Wi-Fi ([capture](docs/captures/2026-12-23_headset/README.md)) against 36 KB/s for the ISA network card. As far as we could find, the first shown working on real hardware ([search](docs/daynaport_windows_prior_art_2026_12_06.md)) | Shipped | [firmware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) · [DAYNANET.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.VXD) · [DNTRAY.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTRAY.EXE) · [TBGET.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGET.EXE) · [BSMON.DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/bsmon/BSMON.DLL) |
| 🕰️ | **[Internet clock for PCs with no clock chip](docs/bluescsi_extras_guide.md#1-internet-clock-for-the-host)** | A standard IBM 5160 has no battery clock. The BlueSCSI fetches the time from the internet and `TBGET` sets the Windows clock at every boot; PCs with a battery clock use [`TIMESYNC.EXE`](dist/timesync/README.md) | Shipped | [TBGET.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGET.EXE) · [TIMESYNC.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/timesync/TIMESYNC.EXE) · [guide](docs/bluescsi_extras_guide.md) |
| 🔌 | **[USB docks on the BlueSCSI](features/bluescsi.md)** | Wired Ethernet (154 KB/s out, 90 KB/s in, [measured](docs/dock_hubs_2026_12_14.md)), sound, serial and printer ports for the 5160 from a laptop dock on the BlueSCSI's USB port. Three Targus docks tried | Network shipped / rest preview | [firmware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) · [sound](dist/docksnd/README.md) · [printing](dist/bsmon/README.md) · [DOS ports](dist/dockdos/README.md) |
| 💾 | **[USB cards as drives](dist/usbcards/README.md)** | A USB card reader on the BlueSCSI gives each memory card a drive letter in Windows 95, read and write, about 150 KB/s; cards up to 256 GB read | Preview | [USBDRV.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/usbcards/USBDRV.VXD) · [firmware and tray icon](dist/daynaport/README.md) |
| 🔁 | **[Upstream: what we gave back](features/upstream.md)** | 35 pull requests merged into the [86Box](https://github.com/86Box/86Box) emulator, including the Inboard 386/PC itself, five SCSI cards and a SCSI network adapter; the DOS version of the [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent); a fix in [Watt-32](https://github.com/gvanem/Watt-32); [BlueSCSI](https://github.com/BlueSCSI/BlueSCSI-v2) patches next | 35 pull requests merged | [Emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) |
| 📋 | **[Progress: being worked on, and done](features/progress.md)** | Every open piece of work with where it stands, and everything finished, taken from the GitHub issues | Kept current | |
| 🛠️ | **[Tools and skills](features/tools-and-skills.md)** | Remote control of the XT over the network, emulator test beds, and the written methods behind the work | In use | [V9XAGNT.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dos-agent/V9XAGNT.EXE) |
| 🗃️ | **[Retired work](features/retired.md)** | What was built, worked, and was replaced, and why, so nobody repeats it | Kept for reference | [list](dist/retired/README.md) |

Every number above is measured on the real machine and linked from its page.

## Try it

**In the emulator, no hardware needed.** Download the
[emulator build](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip)
(this project's 86Box fork with the Inboard model, ROMs and a working configuration) and a disk image
from the [`win95-sound-fixed-v2` release](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-sound-fixed-v2).
Current [86Box](https://github.com/86Box/86Box) also has the Inboard 386/PC machine.

**Before adding any of our disk or SCSI drivers to the image,** add one line it lacks: open `C:\WINDOWS\IOS.INI`, put
`inbrdpc.sys` on its own line under `[SafeList]`, save and restart. Without it Windows refuses every 32-bit disk driver
([why, and how to check](docs/ios_safelist_howto.md)). The image runs without it; the next image will include it.

**On a real XT.** You need an Intel Inboard 386/PC, the
[4 MB daughterboard](https://forum.vcfed.org/index.php?threads/inboard-386-pc-2mb-expansion-clone.78562/)
(Windows 95 does not fit without it), and an XT-IDE or XT-CF card. Write the image to a 2 GB CF card.
Windows 95 install media is not included; the [writeup](docs/windows95_on_inboard386pc_writeup.md#reproducing-this)
lists what to patch on your own install.

**Just the drivers.** Everything installable is in [`dist/`](dist/README.md), one folder each, with
install steps and checksums. Several work on any Windows 95 PC with the same card. Fixes to Windows'
own files are listed in [`FIXES.md`](FIXES.md); apply the sound fix *after* installing the Sound
Blaster driver.

⚠️ The release images are from 2026-08 and predate the drivers above; take those from `dist/`. Do
not use the images on `win95-desktop-v1`: they carry a corrupted `VDMAD.VXD`.

## The machine

IBM 5160 with its 1986 BIOS · Intel Inboard 386/PC with a 486 upgrade module at 83 MHz and a 387-class
FPU · 5 MB RAM · Lo-tech XT-CF (boot disk) · ATI Graphics Ultra (Mach8) · Sound Blaster Pro ·
Trantor T130B SCSI with a BlueSCSI v2, Zip, CD changer, MO, CD-RW and tape · 3Com 3C509B network card (kept as a fallback with no default gateway; the BlueSCSI is the main network) · Targus USB dock on the BlueSCSI (wired Ethernet, printer, serial) · Sergey Kiselev's
floppy BIOS for 1.44 MB and 1.2 MB drives. Current set-up: [`docs/5160_tuned_config.md`](docs/5160_tuned_config.md).

It has also run on an IBM 5150 with the same accelerator ([#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10)), and on
maniek86's [M8SBC-486](https://maniek86.xyz/projects/m8sbc_486_win95.php), a 486 board designed from scratch with the XT's single interrupt
controller and no DMA.

## What is being worked on

| List | What is in it |
|---|---|
| **[Work list](docs/worklist.md)** | Everything still to do, by component |
| **[Done list](docs/worklist_done.md)** | Everything finished, newest first, with links to the results |
| **[Issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues)** | The larger pieces, each with its current state at the top; comments welcome |
| **[Progress](features/progress.md)** | The issues on one page: open, and closed with dates |

## Where things are

| Folder | What is in it |
|---|---|
| [`features/`](features/) | One page per achievement (start here) |
| [`dist/`](dist/README.md) | Everything installable, tested, with checksums; [`dist/retired/`](dist/retired/README.md) for replaced work |
| [`FIXES.md`](FIXES.md) | Every patched Windows file, with its test status |
| [`drivers/`](drivers/) | Source of the drivers |
| [`bluescsi/`](bluescsi/) | BlueSCSI firmware patches and notes |
| [`vxd-patches/`](vxd-patches/), [`custom_vkd/`](custom_vkd/) | Patches to Windows' system drivers, and the rebuilt keyboard driver |
| [`86box_full/`](86box_full/) | The 86Box fork with the Inboard model |
| [`roms/`](roms/README.md) | ROMs read from our cards, and the 86Box ROM set |
| [`tools/`](tools/), [`.claude/skills/`](.claude/skills/) | Test and deployment tools; written methods |
| [`docs/`](docs/) | Writeups, measurements and plans |
| [`hardware/`](hardware/) | The Inboard's own driver and logic analysed |

## People

Thank you to everyone who has given time to this project, and especially
[@andrew-hoffman](https://github.com/andrew-hoffman), whose steers changed its direction several times.
Everyone, and the work we built on: [contributors](features/contributors.md).

## Contributing

Results from a machine that is not this one are the most useful thing anyone can send, working or
not. You do not need an Inboard: much of this was found in 86Box. Open work and how to help:
[`CONTRIBUTING.md`](CONTRIBUTING.md) and the [issues](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues),
each with its current state at the top.

## Licence

[MIT](LICENSE) for this project's own work. Third-party material keeps its own licence: 86Box and our
changes to it are GPL-2.0, the Mach8 display driver is GPL-3.0-or-later, ROM dumps belong to their
owners, and the patched Microsoft and vendor drivers remain theirs (the patches are ours).
[`LICENSE`](LICENSE) sets out the split; each driver's folder states its own licence.
