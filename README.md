# Windows 95 on an IBM PC/XT

**Windows 95, DirectX and Wi-Fi networking on a real 1983 IBM 5160**, fitted with an Intel Inboard
386/PC accelerator card. The XT was never meant to run Windows: an 8-bit bus, one interrupt
controller, no keyboard controller, and DMA that reaches only the first megabyte. This project found
and fixed each place Windows 95 assumes a later PC, then kept going: its own disk, display, sound and
network drivers, DirectX, and the emulator support so anyone can try it without the hardware.

📼 **[Watch the video](https://youtu.be/KxuKTNQyBKE)** · 💾 **[Install the drivers](dist/README.md)** ·
🖥️ **[Try it in the emulator](#try-it)** · 📖 **[Full writeup](docs/windows95_on_inboard386pc_writeup.md)**

![The IBM 5160 running Windows 95](screenshots/IMG_0735.jpeg)

## What the project delivered

Each item has its own page: what it is, why it was hard here, measured results, and how to install it.

| | What | Result | Status | Download |
|---|---|---|---|---|
| 🖥️ | **[Windows 95 on the XT](features/windows95-on-xt.md)** | Desktop, keyboard, mouse, 32-bit programs, sound, video and network on the real machine | Shipped | [Emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) · [disk image](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-sound-fixed-v2) |
| 🔧 | **[Making Windows fit an XT](features/system-fixes.md)** | Byte-level patches to Windows' own keyboard, interrupt, DMA, sound and floppy drivers, each checked against the original. Includes a 37-byte patch that lets a network card use IRQ 2/9 on a machine with one interrupt controller | Shipped | [VMM32](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VMM32_buffered.VXD) · [sound](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.VXD) · [SHADRAM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/shadram/SHADRAM.VXD) · [all fixes](features/system-fixes.md) |
| 💽 | **[XT-IDE 32-bit disk driver](features/xtide-driver.md)** | Windows 95 runs the 8-bit XT-IDE / XT-CF card in protected mode instead of through the BIOS. As far as we could find, the first ([search](docs/xtide_prior_art_2026_12_06.md)) | Shipped | [XTIDEMP.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.INF) |
| 🗄️ | **[SCSI, LS-120 and CD-ROM](features/storage-drivers.md)** | Our own interrupt-driven T130B SCSI driver: a network frame read in 10.7-14 ms against 170-208 ms byte by byte | Shipped / preview | [T130X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) · [INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) · [LS-120 INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/120PPD95.INF) · [DOS T130B driver](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/t130b_aspi/T130ASPI.SYS) |
| 🎨 | **[Mach8 display driver](features/mach8-driver.md)** | Our own Windows 95 driver for the ATI Graphics Ultra: 1.045 times the speed of the driver Windows ships, pixel-identical in all 35 drawing tests; 16-bit colour | Preview | [M8DISP.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.DRV) · [DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) · [REG](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DISP.REG) |
| 🎮 | **[DirectX, DirectXT and demos](features/directx.md)** | DirectDraw and Direct3D on the Mach8, dxdiag's tests pass, Doom 95 at 320x200, our own 3D demo at 36.78 fps on the real machine, and a DirectSound driver for the Sound Blaster Pro | Preview / shipped | [SBDS.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/directsound/SBDS.VXD) · [DirectDraw/3D](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/mach8/M8DD32.DLL) |
| 🖼️ | **[Wallpaper and painted desktop](features/wallpaper.md)** | The driver paints the desktop background itself, about 2.3 MB of RAM back on a 5 MB machine; scripts to make your own | Preview | [DXTWALL.BMP](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/DXTWALL.BMP) · [script](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wallpaper/make_wallpaper.py) |
| 📶 | **[DaynaPORT+ for Windows: Wi-Fi over SCSI](features/bluescsi.md)** | Our Windows 95 driver for the DaynaPORT network device a BlueSCSI emulates, with a Wi-Fi tray icon; as far as we could find, the first shown working on real hardware ([search](docs/daynaport_windows_prior_art_2026_12_06.md)). The "+" is our firmware additions for slow PCs: up to 100 KB/s into the 5160 against 36 KB/s for the ISA network card ([capture](docs/captures/2026-12-05_blockwrite_card/README.md)). The same board is a web proxy for `https://` pages, and a file and firmware channel from the PC (`TBGET.EXE`). | Shipped | [firmware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) · [DAYNANET.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.VXD) · [DNTRAY.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTRAY.EXE) · [TBGET.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGET.EXE) · [BSMON.DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/bsmon/BSMON.DLL) |
| 🕰️ | **[Internet clock for PCs with no clock chip](docs/bluescsi_extras_guide.md#1-internet-clock-for-the-host)** | A standard IBM 5160 has no battery clock and boots to the wrong date. The BlueSCSI fetches the time from pool.ntp.org about 25 s after power-up and hands it to the PC over SCSI; `TBGET 1 5 -settime` in the Startup group sets the Windows clock at every boot. Works with any host that can send a SCSI command, our network driver not needed. A machine with a battery clock (this one has a SmartWatch) uses [`TIMESYNC.EXE`](dist/timesync/README.md) instead: it sets the Windows clock from the internet and stores it in the clock chip, so network certificates and logs carry the right time. | Shipped | [TBGET.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGET.EXE) · [TIMESYNC.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/timesync/TIMESYNC.EXE) · [guide](docs/bluescsi_extras_guide.md) |
| 🔌 | **[USB docks on the BlueSCSI](features/bluescsi.md)** | The BlueSCSI's USB port runs laptop docks for the 5160. Wired Ethernet on two chips (ADMtek ADM8515, ASIX AX88772A): 154 KB/s out and 90 KB/s in, the 5160's own limit. Windows 95 plays sound through the dock's speakers as a second sound device ([driver](dist/docksnd/README.md)); while sound plays the network runs at 138 and 87 KB/s and the sound loses under 0.3% of 1 ms frames ([results](docs/dock_sound_plan.md)). Serial and parallel ports from DOS and Windows 95, and printing to the dock's printer. Three Targus docks so far: PAEPR090, ACP45EUZ, PA075 ([chips](docs/dock_hubs_2026_12_14.md)) | Preview | [firmware](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) |
| 🔁 | **[Upstream: what we gave back](features/upstream.md)** | 24 pull requests merged into the [86Box](https://github.com/86Box/86Box) emulator, including the Inboard 386/PC itself; the DOS version of the [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent); a fix in [Watt-32](https://github.com/gvanem/Watt-32); [BlueSCSI](https://github.com/BlueSCSI/BlueSCSI-v2) patches next | 27 contributions accepted | [Emulator](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/download/win95-desktop-v1/86Box-Inboard-emulator-win64.zip) |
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
