# Mach32 Graphics Ultra+ (102-19310-42) reference files

Card page: https://theretroweb.com/expansioncards/s/ati-graphics-ultra-plus
Nothing here was executed. ATI/Microsoft binaries: check licensing before committing.

| File | Bytes | md5 | Source | What it is |
|---|---|---|---|---|
| `jumpers/52557.pdf` | 112522 | f52303f2a760929a552f8e46215f56da | https://theretroweb.com/expansioncard/documentation/52557.pdf | Micro House sheet, 1 page; lists connectors CN1-CN3, no jumpers |
| `dos_utils_2.60/mach32.zip` | 2816183 | db79976aa4ac2e18dbe981729ef71b55 | https://theretroweb.com/uploads/drivers/mach32-662b268421499136697915.zip | ATI Mach32 package 2.60; inner zips extracted to x/ and unz/ |
| `dos_utils_2.60/x/m32utl.zip` | 358628 | cb074ec2ce9d853c5d617a54b63f8df3 | inside mach32.zip | Install/configuration utilities v2.3 (INSTALL.EXE, MOUSE.COM/SYS, TEST.EXE) |
| `dos_utils_2.60/x/32w95dpm.zip` | 19245 | 099fe99646558b7ee14ec7baf82714be | inside mach32.zip | Windows 95 DPMS update (ATI.VXD, ATISETUP.EXE); no atim32.drv |
| `card_bios/at-ultra.zip` | 53701 | 494dc38329092c2f0b8b352978d0d8a2 | https://theretroweb.com/expansioncard/bios/at-ultra-691d6f7f6a4cd620880326.zip | Two U9/U7 ROM pairs, 112-19302/3-100 and 112-19310/11-101; not installed |
| `win95_rtm_from_local_cabs/atim32.drv` | 94768 | 3811c1a4e54e7fa77a2bcdf10cfa92c5 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM Mach32 display driver |
| `win95_rtm_from_local_cabs/ati.vxd` | 25737 | 08ab1d2e0de3987015e7cfb4c6e9203d | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM ATI mini-VDD |
| `win95_rtm_from_local_cabs/msdisp.inf` | 40877 | bcb4ebf0c16d4e405696b376a2a23cd8 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM display INF, section [ATI32] |
| `win95_rtm_from_local_cabs/msmouse.inf` | 13322 | 4aea80fed3862a5975cc52ac4ed87304 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM mouse INF |
| `win95_rtm_from_local_cabs/msmouse.vxd` | 15804 | 08e33700bcc5f448fe9b59b11886cfd9 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM mouse VxD |
| `win95_rtm_from_local_cabs/mouse.drv` | 7712 | 6a0f5a8122e9cbeb0f8854dc15004b89 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM mouse driver |
| `win95_rtm_from_local_cabs/vmouse.vxd` | 32815 | a38f78007339e603c0d3e70f0ecf6ab5 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM VMOUSE |
| `win95_rtm_from_local_cabs/machine.inf` | 30827 | 7c93caf188cbcd8f7fc617189c362e62 | local: C:\Users\lycet\OneDrive\Desktop\Qemu_stuff\DWNLOADS\Win95 (files dated 1995-07-11) | RTM machine INF |
| `win95_osr2_from_local_cabs/atim32.drv` | 99184 | 5a8d0c29a8e3aeed7d24297314f8bf0b | local: C:\Users\lycet\OneDrive\Desktop\256gb usb\USB Drive\WIN95\WIN95_02.CAB (dated 1996-08-24, OSR2) | OSR2 Mach32 atim32.drv |
| `win95_osr2_from_local_cabs/atim32.dll` | 11264 | b32829a8c9fdf5a186616619a382e51f | local: C:\Users\lycet\OneDrive\Desktop\256gb usb\USB Drive\WIN95\WIN95_02.CAB (dated 1996-08-24, OSR2) | OSR2 Mach32 atim32.dll |
| `win95_osr2_from_local_cabs/ati.vxd` | 27440 | 45f0904197e3743bd1aa82e128851e0b | local: C:\Users\lycet\OneDrive\Desktop\256gb usb\USB Drive\WIN95\WIN95_02.CAB (dated 1996-08-24, OSR2) | OSR2 Mach32 ati.vxd |
| `win95_dx_from_ati_cd524/ATIM32.DRV` | 99184 | e4ec175bbcc0071d97e8cc0c6721e38a | https://archive.org/download/ati-524-cd/ATI_524CD.iso/ATIPLAY%2FDDRAW%2FDIRECTX%2FDRIVERS%2FUSA%2FATIM32.DRV | dated 1997-07-14, DirectX redistributable on ATI CD 5.24 |
| `win95_dx_from_ati_cd524/ATIM32.DLL` | 10752 | 1f08215c2c01335ea9a12bf049fade67 | https://archive.org/download/ati-524-cd/ATI_524CD.iso/ATIPLAY%2FDDRAW%2FDIRECTX%2FDRIVERS%2FUSA%2FATIM32.DLL | same set |
| `win95_dx_from_ati_cd524/ATI.VXD` | 27427 | c6db4097ef51f71754c671b7f6452012 | https://archive.org/download/ati-524-cd/ATI_524CD.iso/ATIPLAY%2FDDRAW%2FDIRECTX%2FDRIVERS%2FUSA%2FATI.VXD | same set |
| `win95_dx_from_ati_cd524/DXATI.INF` | 9752 | a41eec78a77735ba0b0ac84117433ff1 | https://archive.org/download/ati-524-cd/ATI_524CD.iso/ATIPLAY%2FDDRAW%2FDIRECTX%2FDRIVERS%2FUSA%2FDXATI.INF | DirectX ATI INF; Mach32 ISA = *PNP090A |

## Mouse resources

| Source | I/O | IRQ |
|---|---|---|
| ATI INSTALL (INSTALL.EXE, INSTALL.HLP) | Primary 23Ch, secondary 238h, or disabled (factory default) | menu 2,3,4,5; recommended for a PC: 5 primary, 4 secondary |
| msmouse.inf [InPort.LogConfig] | 4@230-23f%fffc(3ff::) | 3,4,5,7,9 |
| msmouse.inf [Bus.LogConfig] | 23c-23f(3ff::) | 3,4,5,9 |

## Windows 95 display entry (msdisp.inf, RTM)

`*PNP090A` -> [ATI32], "ATI Graphics Ultra Pro (mach32)"; Ultra+ is not named.
[VGA.LogConfig]: I/O 3B0-3BB, 3C0-3DF; memory A0000-AFFFF, B8000-BFFFF, ROM C0000-C7FFF (with alternatives); no IRQ.
[ATI32.AddReg] lists 16 bpp to 1024x768 and 24 bpp to 800x600.

## 8-bit slot reports

- First-hand, fetched: wondow, 2015-05-28, https://forum.vcfed.org/index.php?threads/26866/ :
  "I just tried an ATI MACH32 16 bit on my Tandy 1000 TX and it seems to work fine." (A 286 machine with 8-bit slots; model not stated.)
- ATI's own INSTALL.HLP: "When the card is installed in an 8 bit slot, 8 bit operation will automatically be selected" (said of ROM operation).
- Unverified: VOGONS returns 403. A search tool's summary reported Mach32 ISA working in XT-class 8-bit slots; wording not checked against the page.
  https://www.vogons.org/viewtopic.php?p=1406340 , http://www.vogons.org/viewtopic.php?p=1285763 , http://www.vogons.org/viewtopic.php?p=1299802
  (the last reads as a prediction, per that summary).

## Not found / not done

- No jumper or 8/16-bit switch documentation for this board. TEST.EXE has the generic string "Ensure IRQ jumper is set"; inspect the card.
- No failure report for a Mach32 ISA in an 8-bit slot, and no report from a 5160/8088.
- No ATI-released Windows 95 Mach32 display driver found; https://ardent-tool.com/video/ATI_mach32_Drivers.html says the bundled ones are the most current. ATI released the DPMS update above.
- https://files.mpoli.fi/hardware/DISPLAY/ATI/ ATIM32.ZIP, W95-*.ZIP/EXE not examined.
- MSMINI.INF: not in the local RTM cabs.
- https://www.dosdays.co.uk/topics/graphics.php and the VCFed wiki list JU1 2/3 for Mach8 and "Ultra" cards, not Mach32.
- A web.archive.org fetch of a VOGONS thread was blocked by the session's permission classifier; not retried.
