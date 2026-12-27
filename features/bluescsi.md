# DaynaPORT+ for Windows: Wi-Fi over SCSI with a BlueSCSI

A BlueSCSI v2 (a small board that pretends to be SCSI devices, here on a Raspberry Pi Pico 2 W) answers as a network adapter, a disk and a remote-update channel through a SCSI card the PC already has. The network adapter needs no ISA slot and no interrupt line, which the 5160 does not have to spare.

Last checked against the work: 2026-12-27

**Status:** Network shipped; dock sound, printing and Bluetooth are previews. The firmware, drivers and tray in `dist/daynaport/` are the files running on the real 5160. The BlueSCSI is the 5160's network adapter; the 3Com card stays installed as a fallback with no default gateway ([README](../dist/daynaport/README.md#keeping-another-network-card)).

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [BlueSCSI_Pico_2_DaynaPORT.uf2](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) | BlueSCSI v2 firmware, with our patches | BlueSCSI v2 firmware with our patches | Hold BOOTSEL, plug the Pico into USB, copy the `.uf2` to the drive that appears. Later updates can go from the PC ([how](../dist/daynaport/README.md#install)) |
| [T130X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) · [T130X.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) | Ours | The SCSI card driver it needs | Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart |
| [DAYNANET.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.VXD) · [DAYNAIOS.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNAIOS.VXD) · [DAYNANET.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.INF) | Ours | The Windows 95 network driver | Put all three in `C:\WINDOWS\INF`, set the DaynaPORT device to reinstall, restart; Windows installs it and binds TCP/IP ([steps](../dist/daynaport/README.md#install)) |
| [DNTRAY.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTRAY.EXE) | Ours | Wi-Fi tray icon: network, signal, scan and join | Copy to `C:\DAYNA`; add `DNTRAY` = `C:\DAYNA\DNTRAY.EXE` under `HKLM\Software\Microsoft\Windows\CurrentVersion\Run` |
| [DNTEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTEST.EXE) | Ours | Checks the link: `DNTEST net`, `DNTEST bell` | Run from a DOS box |
| [SHA256.TXT](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/SHA256.TXT) | Ours | Checksums of the files above | - |

Detail: [`dist/daynaport/README.md`](../dist/daynaport/README.md).

## Internet clock and HTTPS proxy

Two firmware additions (patches 0017-0020): the board fetches the time over the
internet and hands it to the PC as a clock, and acts as a web proxy that fetches `https://` pages so the PC
never does the encryption. Install and use: [`docs/bluescsi_extras_guide.md`](../docs/bluescsi_extras_guide.md).

## Who this is for

The idea is not specific to this machine. Anyone with a vintage PC and a SCSI card Windows 95 can drive gets a Wi-Fi network adapter with no free slot or IRQ, and a way to update the board's firmware from the PC itself. What is machine-specific, and what was only tested here:

| Part | Needs | Tested on |
|---|---|---|
| Firmware patches (hosted LUNs, remote reboot, Wi-Fi power save off) | A BlueSCSI v2 on a Pico 2 W; other boards were not built | The real 5160 |
| Windows 95 network driver (`DAYNANET.VXD`) | SCSI card whose driver passes the commands through | The real 5160, on `T130X.MPD` only |
| `T130X.MPD` | Trantor T130B (53C400 chip) | The real 5160 |
| Wi-Fi tray icon (`DNTRAY.EXE`), diagnostics (`DNTEST.EXE`) | `DAYNANET.VXD` | The real 5160 |

Any SCSI adapter other than the T130B, and stock BlueSCSI or ZuluSCSI firmware, were not tested ([README](../dist/daynaport/README.md)).

## DaynaPORT+ for Windows

The DaynaPORT SCSI/Link was a 1990s Ethernet adapter that plugged into a SCSI port. The BlueSCSI and
ZuluSCSI boards can pretend to be one, using their Wi-Fi, and drivers for that existed for the Mac, Atari,
Amiga and DOS. **DaynaPORT+ for Windows** is ours: a Windows 95 network driver, a Wi-Fi icon in the
taskbar, and firmware additions that make the device fit a slow PC better. As far as we could find, it is
the first DaynaPORT driver for Windows 95 shown working on real hardware, and the only one with a Wi-Fi
tray icon. One other Windows driver project exists, Andrei Kazialetski's
[daynaport-scsilink-windows-driver](https://github.com/avkghost/daynaport-scsilink-windows-driver), whose
Windows 9x part was not yet ready for hardware tests when we read it ([search](../docs/daynaport_windows_prior_art_2026_12_06.md)).

### Why "+"

The plain DaynaPORT protocol was made for a 1990s Mac, and it costs a slow PC dearly: the computer has to
keep asking "any packets yet?", and every packet crosses the bus a byte at a time. The "+" is what we added
to the firmware to fix that, while the device still identifies itself as an ordinary DaynaPORT. Each
addition is switched on only when the driver asks for it, so a Mac, Amiga or DOS machine sees an
ordinary DaynaPORT, and our driver still works with plain firmware, just slower (not yet tested).

| Added | What it gives | Firmware patch |
|---|---|---|
| Doorbell | The board signals the PC when a packet arrives, so the PC stops asking | 0005 |
| Block transfers | Packets padded to whole 128-byte blocks, so the SCSI chip moves them in fast blocks instead of byte by byte | 0002, 0004, 0008 |
| Deeper queue | 64 packets held instead of 20, the newest dropped when full, so a slow PC loses fewer | 0002 |
| Counters | The PC can read where packets are waiting, for diagnosis | 0006 |
| Wi-Fi stays awake | Power save off once joined; a dozing radio held packets for seconds | 0007 |
| Several devices on one SCSI ID | Disk and network share one ID, freeing IDs on the chain | 0001 |
| Firmware update from the PC | Put new firmware on the SD card over SCSI, then reboot the board, without opening the machine | 0003 |

The driver tells DaynaPORT+ from plain firmware with one probe: an empty read returns 128 bytes on
DaynaPORT+ and 6 on plain firmware. The command details: [`docs/daynaport_command_spec.md`](../docs/daynaport_command_spec.md).

### Taking the "+" elsewhere

- **Other drivers:** any DaynaPORT driver, for DOS, the Mac or the Amiga, could use the additions by
  sending the same probe and setting the same bits in its read and write commands. Chris Lenderman's DOS
  packet driver is the obvious first candidate ([notes](../bluescsi/LENDERMAN.md)).
- **Other SCSI cards:** the Windows driver talks through Windows' own SCSI layer (`DAYNAIOS.VXD`), so it
  should run behind any SCSI card Windows 95 drives. Only the Trantor T130B has been tested. The doorbell
  needs the card's driver to watch for the board selecting the PC; our T130B driver does.
- **Other firmware:** the patches are against BlueSCSI v2 and are written to be offered upstream, each
  opt-in ([upstream](upstream.md#bluescsi-v2)). ZuluSCSI would need its own port; not tried.

## The problem

The 5160's 8-bit bus has few expansion slots, and every interrupt line is taken. The 3Com network card held a slot and IRQ 9 (which is IRQ 2 on this bus). No working Windows driver existed for the BlueSCSI's DaynaPORT network emulation (see above) ([`bluescsi/REPORT.md`](../bluescsi/REPORT.md); [`bluescsi/LENDERMAN.md`](../bluescsi/LENDERMAN.md)). Stock firmware also cannot interrupt the PC: a BlueSCSI never disconnects or reselects, so a driver has to poll.

## What we built

| Piece (file) | What it does | Status |
|---|---|---|
| Network driver (`DAYNANET.VXD`, `DAYNANET.INF`, `DAYNAIOS.VXD`) | A Windows 95 network adapter (an NDIS 3.0 driver; NDIS is Windows' network driver interface) over SCSI | Shipped |
| T130B SCSI driver (`T130X.MPD`) | Block transfers and a "doorbell" wake-up, so the PC does not keep asking for packets (waits under 100 us are still polled); disk requests of 64 KB since 2026-12-23 (large reads 285 -> 410 KB/s); see [storage-drivers.md](storage-drivers.md) | Shipped |
| Wi-Fi tray icon (`DNTRAY.EXE`) | Shows the Wi-Fi network and signal; pause and resume; scan and join networks; a message after every join, pause and resume; says when a key is refused; one copy runs | Shipped; the owner passed four tray checks on the 5160 on 2026-12-07 |

The tray icon follows Joshua Stein's [BlueSCSI Wi-Fi Desk Accessory](https://jcs.org/bluescsi) for the classic
Mac ([source](https://amendhub.com/jcs/wifi_da)), which shows the signal, scans and joins a network from the
Apple menu without editing the BlueSCSI's config file. `DNTRAY` brings the same to the Windows 95 taskbar;
no code was taken from it.
| Diagnostics (`DNTEST.EXE`) | Reports network state, doorbell and byte counters by block and by byte transfer | Preview |
| BlueSCSI firmware (`.uf2`, `.bin`) | Our patches against BlueSCSI-v2 `5e64e3b`; list below. `dist/daynaport/` holds the build with all of them (0001-0093) | Shipped for the network; dock and Bluetooth parts preview |
| Print ports for Windows 95 (`BSMON.DLL`) | `BLUESCSI:` prints to a network printer; `DOCK:` prints to a printer on the USB dock ([dist](../dist/bsmon/README.md), [source](../drivers/bsmon/README.md)) | Preview |
| Remote firmware update from the 5160 | Put a new firmware file on the SD card over SCSI, then reboot the board | Shipped in the README; proved twice on the real machine |

### Firmware patches ([`bluescsi/firmware/`](../bluescsi/firmware/))

| Patch | In plain English |
|---|---|
| 0001 | Several devices behind one SCSI ID (hosted LUNs), enabled by `EnableLUNs`; off by default |
| 0002 | Network reads the way a block-transfer SCSI chip wants them; receive queue 20 to 64 packets, dropping the new packet when full |
| 0003 | A reboot command, so a firmware file put on the SD card is flashed without a power cycle |
| 0004 | Network records padded to whole 128-byte blocks |
| 0005 | The doorbell: the board selects the host when a frame arrives, so the host need not poll |
| 0006 | Counters for doorbell and sends, so the host can see where frames wait |
| 0007 | Wi-Fi power save off once joined; a dozing radio left frames at the access point for seconds |
| 0008 | Accept a network write padded to whole blocks |
| 0009 | A USB host build that logs attached devices; default build unchanged |
| 0010 | Honour the allocation length in the DaynaPORT READ |
| 0011 | The TLS image as a hosted LUN |
| 0012 | A Toolbox command to delete a file |
| 0013 | Keep Wi-Fi joined while powered; rejoin after 60 s with no traffic |
| 0014 | Report the Wi-Fi link state to the host |
| 0015 | Report the outcome of the host's join |
| 0016-0020 | The web proxy, internet time for the host, and `https://` pages fetched on the board |
| 0021-0026 | USB host: enumeration logging, a log size cap, three chained hubs, reaching one LAN device directly |
| 0027-0031, 0036-0038 | The 5160's network over the dock's wired Ethernet (receive, send, link flag, self-test), on TinyUSB 0.21 |
| 0025, 0032-0035 | Printing from the SD card: convert DeskJet 500C output to raster and send it to a network printer |
| 0039-0041 | The dock's serial and parallel ports, a retry for dock start-up, and a print queue for the dock's printer |
| 0042 | Abort a dock request left unanswered for 3 s (a paper-out froze printing); report paper out and printer error |
| 0043 | Dock serial read as bulk (fixes stale bytes); 16 KB receive ring; dock event and doorbell; one log line per burst; timestamped log |
| 0044 | CH340 USB-serial cable driver and a dock sound test tone (`bluescsi.ini` `DockSoundTest`) |
| 0045-0048 | Dock sound alongside the network: the sound driver names its last interface at set-up; sound packets re-armed from the USB interrupt; network transfers split into 512-byte pieces while sound plays; ADM8515 starts at default speed if a link-partner read is refused |
| 0049 | Start-up diagnostics for dock hubs (to be removed) |
| 0050 | ASIX AX88772 Ethernet (Targus ACP45EUZ dock) |
| 0051-0052 | Second dock's serial and printer ports, USB error guards, sound input; the last sound sample is played and real dropouts counted |
| 0053 | 113 KB of RAM freed, quieter log |
| 0054-0056 | Bluetooth search by name, headset playback, Bluetooth on the Pico's second core; damaged USB descriptors no longer hang the card |
| 0057 | Each LUN keeps its own removable images and settings (on the 5160, 2026-12-17; removable images not tried) |
| 0058 | Optional timers for SCSI commands: the BlueSCSI answers in about 0.2 ms |
| 0059 | Printer port of the second Targus dock (ACP45EUZ); USB faults no longer retried without a pause |
| 0060 | A slow printer gets every packet once; with no paper the page waits and the 5160 carries on |
| 0061 | Bluetooth headset without the dock, sharing the radio with Wi-Fi; sound volume; no stuck sound when nothing is attached |
| 0062-0063 | A dock device whose set-up was lost at power-up is set up again; the headset is not called while the dock plays |
| 0064 | The tray reads the card only when network, dock or headset state changes: no polling of the 5160's bus |
| 0065 | A dock whose chips did not start after a BlueSCSI restart is reset from the host side, twice at most |
| 0066 | The settings file, which holds the Wi-Fi password, is no longer served to the host; the 5160 reads it with secrets hidden and changes switches through the firmware ([why](../docs/bluescsi_secrets_file.md)) |
| 0067 | A new Wi-Fi key is kept only once the link has held for 10 s; a wrong one is refused at once and the working network kept |
| 0068-0070 | A Wi-Fi join from the tray is no longer undone by the network it left; the tray shows signal bars only with the link up; a dock device no driver took counts as not started, so the dock reset covers it |
| 0071-0072 | The 5160 receives only multicast it asked for and only broadcasts about itself: the idle 5160 on the wired network has about 3.5% more CPU ([capture](../docs/captures/2026-12-20_idle_cost/README.md)) |
| 0073-0074 | Start-up and rarely used code kept in flash: 23 KB more free RAM (174 KB); the build's name in the log's version line |
| 0075 | Wired and Wi-Fi each switched on or off from the settings file or the tray; Wi-Fi left on is the fallback when the wire loses link |
| 0076 | The proxy also takes `GET https://...` from a browser set to use it, so a browser with no encryption of its own gets secure pages |
| 0077-0080 | Bluetooth headset searched for, paired and chosen from Windows; the dock sound chip unmuted when it starts |
| 0081-0082 | Logs and the live disk image protected from deletion over the network; settings file restored if it goes missing; a dock port that switches off is started again |
| 0083, 0089 | 32 KB of sound held on the BlueSCSI and taken 4 KB at a time: a program starting no longer breaks it ([capture](../docs/captures/2026-12-24_dock_sound_4k/README.md)) |
| 0084 | Fix: more than 1 KB at once to the dock's serial port overwrote memory (in builds from 0051-0082) |
| 0085 | Sound plays elsewhere while a headset is away, and a short radio stall is caught up |
| 0086-0087 | The web proxy strips pages down for a small browser ([capture](../docs/captures/2026-12-23_page_simplifier/README.md)) |
| 0088 | Firmware updated from Windows, checked before it is flashed |
| 0090 | Dock sound keeps playing while a page prints: 8 % of its packets before, 96.5 % now ([capture](../docs/captures/2026-12-24_print_with_sound/README.md)) |
| 0091-0092 | 12 KB more free memory; running out of memory no longer halts the BlueSCSI |
| 0093 | Finds the network printer when its address changed ([capture](../docs/captures/2026-12-27_dock_tests/README.md)) |

TinyUSB patches, alongside the firmware patches:

- `tinyusb-0.21-rp2-iso-repeat.patch`: a sound packet is re-armed from the USB interrupt.
- `tinyusb-0.21-rp2-host-buf-reclaim.patch`: a host buffer left busy is taken back instead of halting the board; this was the crash when a dock was unplugged or a hub with a PS/2 port was attached at start-up.

`SHA256SUMS` in that folder covers only the first `.uf2` and patch 0001; the published build's checksums are in [`dist/daynaport/SHA256.TXT`](../dist/daynaport/SHA256.TXT). The ready-to-flash image is `BlueSCSI_Pico_2_DaynaPORT.uf2` in [`dist/daynaport/`](../dist/daynaport/). Design: [`bluescsi/DESIGN.md`](../bluescsi/DESIGN.md); template config: [`bluescsi/sdcard/bluescsi.ini`](../bluescsi/sdcard/bluescsi.ini).

### Update the firmware from the PC itself

Now: the tray's "Update BlueSCSI..." from Windows, or `TBGET 1 5 -flash` then `-reboot` (`TBGETD` from DOS); [steps](../dist/daynaport/README.md#install).

Firmware before `btui16`: with the Toolbox enabled in `bluescsi.ini`, the PC puts the new image on the SD card over SCSI, reads it back and compares, then asks the board to reboot and flash. A 699 KB image takes 109 s to put and 87 s to read back by the first method ([`bluescsi/REMOTE_ACCESS.md`](../bluescsi/REMOTE_ACCESS.md)); a later script put 685 KB in 60 s ([`docs/next_session_2026_12_07.md`](../docs/next_session_2026_12_07.md)). Plugging the board into a PC over USB (BOOTSEL) stays the recovery path.

## USB dock: the 5160's network over wired Ethernet (2026-12-10)

The BlueSCSI's USB host (Pico 2 W, RP2350) enumerates the whole Targus PAEPR090 dock: four chips behind three chained hubs. They are an ADMtek ADM8515 USB Ethernet (07A6:8515), a C-Media USB audio chip (0D8C:0001), Targus 0711:0230 and 047E:1001.

The 5160's DaynaPORT network now runs over the dock's wired Ethernet. The MAC is the same as on Wi-Fi and only one link is used at a time; pulling the cable falls back to Wi-Fi in about 3 s. On the real 5160, copying an 826 KB file through the V9x agent, round trip byte-identical:

| Direction | Wired | Wi-Fi |
|---|---|---|
| PC to 5160 | 95.8 KB/s | 88-99 KB/s |
| 5160 to PC | 62.0 KB/s | not measured the same way |

Earlier the same day, on TinyUSB 0.18, it was 32 KB/s and timed out PC to 5160. The USB link alone measures about 490 KB/s each way, so the limit is now the 5160's SCSI bus (the T130B), not USB. The slower 5160-to-PC figure is open. Moving to TinyUSB 0.21.0 with our patch, plus firmware patches 0029-0031, fixed three faults (two in TinyUSB 0.21's RP2350 host, one frame-length bug in our driver): [`docs/adm8515_boot_hang_2026_12_08.md`](../docs/adm8515_boot_hang_2026_12_08.md). A wired self-test sender is [`tools/bluescsi/wired_test.py`](../tools/bluescsi/wired_test.py).

The same dock's other chips are an MCT USB-serial (0711:0230) and a USS720 USB-parallel (047E:1001) ([chips](../docs/dock_serial_parallel_2026_12_11.md)).

### Three docks (2026-12-14)

All three docks. "Works" means proven on the 5160; the list is the record of what the firmware supports.

| Function | Targus PAEPR090 (first dock) | Targus ACP45EUZ | Targus PA075 port replicator (its driver disk also lists the PA095, likely the same chips) |
|---|---|---|---|
| Ethernet | ADMtek ADM8515 (07A6:8515): **works** | ASIX AX88772A (0B95:772A): **works** | none |
| Sound | C-Media (0D8C:0001): **works**, test tone | C-Media (0D8C:0105): **works**, test tone | none |
| Serial | MCT U232 (0711:0230): **works** | Prolific PL2303 (067B:2303): no driver yet | MCT U232 (0711:0230): **works** |
| Parallel | USS720 (047E:1001): **works** | Prolific PL2305 (067B:2305), USB printer class: **prints** (2026-12-17) | USS720 (047E:1001): **works** |
| PS/2 keyboard/mouse | none | does not finish enumerating | MCT (0711:0260): no driver |
| Hub chips | Cypress 04B4:6560 x2, TI 0451:2036 | NEC USB 2.0 hub | Philips ISP1521 (04CC:1521) |

The Targus ACP45EUZ Ethernet measured 154 KB/s out and 90 KB/s in, files byte-identical, the same as the ADM8515 (the 5160 is the limit). Docks can be unplugged and plugged in while running ([detail](../docs/dock_hubs_2026_12_14.md)), and can stay attached at start-up. Before the guards below, a power-up with the ACP45EUZ attached halted the BlueSCSI 0.4 s after the AX88772 attached (a USB data-sequence error, which TinyUSB treats as fatal), taking its disk and the DaynaPORT off the 5160. With the guards the error fails that one transfer and is logged. On 2026-12-18 the BlueSCSI started five times with the ACP45EUZ attached, logged those errors each time, and did not halt; once, the printer port's set-up was lost among them, which patch 0062 now repeats ([results](../docs/captures/2026-12-18_dock_back/README.md)).

**Do not use a USB serial cable for a loop test on the BlueSCSI.** The firmware's serial loop test and its `DockSerialLoop` setting were removed (2026-12-14) and are not coming back; the CH340 cable was dropped. Test serial through the dock's port and the 5160's `COMTEST.EXE` instead.

## USB dock: serial and parallel ports (2026-12-11)

The 5160 reaches the dock's serial and parallel ports through vendor commands on the DaynaPORT device, so Windows needs no new device ([commands and results](../docs/dock_serial_parallel_2026_12_11.md)).

- Serial, 115200 baud 8N1, both directions: 34 bytes to the 5160 and 26 back, exact, no overruns.
- Printer: a 1,380-byte text file printed whole on a dot-matrix printer in 46 s, the printer's own speed. The firmware holds a 4 KB print queue, so a printer that stops taking data holds only the queue, never the USB link the network shares.
- Windows 95 prints to the dock's printer through the `DOCK:` port of `BSMON.DLL` with any printer driver ([README](../drivers/bsmon/README.md)); one WordPad job reached the printer. The printer's own error lamp on one driver's opening codes is the printer, not the port.
- Not yet: a Windows LPT2, keyboard and mouse. DOS ports and a Windows COM2 followed ([below](#the-docks-ports-from-dos-and-windows-2026-12-13)). A Windows 95 restart hung under the full boot menu and not under the one without the LS-120 driver ([record](../docs/restart_hangs_2026_12_11.md)); cause not settled.

## USB dock: sound (2026-12-14)

Both docks' C-Media chips play a 1 kHz test tone at 48 kHz through the same standard USB audio driver. Sound packets per 10 s under load (10,000 = every 1 ms frame):

| Load | First dock (ADM8515) | Targus ACP45EUZ (AX88772A) |
|---|---|---|
| Idle | 9,998-10,000 | 10,000 |
| 5160 sending | 9,964-9,985 | 9,966-9,992 |
| 5160 receiving | 9,994-10,002 | 9,997-10,005 |
| Network speed during sound | 138 out / 87 in KB/s | 137 out / 86 in KB/s (154/90 without sound) |

How: sound packets are queued from the USB interrupt, and network transfers are split into 512-byte pieces while sound plays so none crosses a 1 ms frame. [Results](../docs/dock_sound_plan.md).

Test tone proven. Windows 95 sound proven on the 5160 (2026-12-14): a second wave-out device, "BlueSCSI dock sound", played an 11 kHz WAV through the dock's speakers, clean ([`dist/docksnd/`](../dist/docksnd/README.md), [design and results](../docs/dock_sound_plan.md)). It needs firmware `wav2` (patches 0051-0052) and `DockSound = 1`. A buffer is returned up to 2 s before it is heard; 22 KB/s cap until the bus rate is measured. Since 2026-12-24 sound goes in 4 KB pieces: 34 -> 13 SCSI commands a second ([results](../docs/captures/2026-12-24_dock_sound_4k/README.md)). The DOS player `DOCKWAV.COM` is built, not yet run. The Targus dock's microphone input is not used yet.

## Bluetooth headset (2026-12-15)

Windows 95 sound played on a Bluetooth headset through the Pico 2 W's own radio, with no extra hardware: 100 s of
scales, heard clean. The card, the disk and the wired network stayed up. It uses the same Windows sound device as
the dock ([`dist/docksnd/`](../dist/docksnd/)).

Off by default; the tray switches it on, searches, pairs and picks the headset.

No dock is needed (2026-12-17): the headset played 100 s a floor away from the 5160, over the same radio as Wi-Fi, with
0.9 s lost and no gaps heard. Wi-Fi gives way while sound plays (pings 329 ms typical, 2 of 106 lost) and is back to
normal afterwards. With the dock's wired network, or no Wi-Fi, the headset gets its full rate.
[Results](../docs/captures/2026-12-17_no_dock/README.md).

With no wired network the headset and Wi-Fi share one radio: sound may skip during downloads, and downloads run at about
half speed while it plays (measured 2026-12-23: 44-86 KB/s against 92-122). The tray's Bluetooth menu says so while it applies.
A headset plays nothing for its first 8-9 s after connecting (the one tried); an installed sound card plays meanwhile.
[Listening tests](../docs/captures/2026-12-23_headset/README.md).

Known limits. Not tested: stereo material, no Wi-Fi configured, any SCSI
card but the T130B. Details: [`docs/bluetooth_plan.md`](../docs/bluetooth_plan.md).

## The dock's ports from DOS and Windows (2026-12-13)

| Piece | What it gives | Where |
|---|---|---|
| `DOCKDOS.COM` | DOS printer port LPT2 and serial port COM2 on the dock | [dist/dockdos](../dist/dockdos/) |
| `DOCKCOM.VXD` | Windows 95 serial port COM2 (a VCOMM port driver); install with `DOCKCOM.INF` | [drivers/daynaport](../drivers/daynaport/); not yet in `dist/` |
| `COMTEST.EXE` | Serial port tester | [dist/comtest](../dist/comtest/) |

Bursts over about 1 KB lost bytes between the dock's serial chip and the Pico; firmware 0084 fixes a send buffer overrun that begins at 1 KB, not retested yet; rates other than 115200 are untested (the PC end, a UDS10 serial server, stays at its configured rate). [Capture](../docs/captures/2026-12-13_dockcom_card/).

## Printing from Windows 95 (2026-12-10, 2026-12-11)

Windows 95 prints with no manual step on port `BLUESCSI:`, using its in-box HP DeskJet 500C driver, over Wi-Fi or the wire ([capture](../docs/captures/2026-12-10_bsmon_print/README.md)); printer off gives a failed job in under 100 s. The board converts `PRINT.PCL` (HP DeskJet 500C PCL3, what Windows 95's driver writes) to PWG raster on the card, at 360 dpi, using 11 KB of RAM in 1 KB slices between SCSI commands, and sends it to the Epson ET-2850 over IPPS. A colour test page printed this way on 12-10; the PCL was the 12-07 capture, delivered through the 5160 with Toolbox. Firmware patches 0032-0034. Printing to the dock's printer is above. Not yet: the printer's "printed/failed" back to the print dialog ([plan](../docs/printing_via_pico_2026_12_07.md)).

A bug found on the way: print-job file names starting with "PR" made the BlueSCSI register LaserWriter printer devices at free SCSI IDs (ID 0 since the 12-07 test, IDs 1 and 2 briefly on 12-10). Patch 0034 stops it; the stray folders were removed.

New tools: [`tools/bluescsi/card_flash.ps1`](../tools/bluescsi/card_flash.ps1) stages, verifies and restarts the card's BlueSCSI over Toolbox with no hands needed.

## Results

Same 5160, 486 at 83 MHz, T130B on the 8-bit bus, 3Com card disabled for DaynaPORT figures. 1 MB file copies, five runs after a warm-up, every file identical, 0 retransmits ([capture](../docs/captures/2026-12-05_blockwrite_card/README.md), boot 631):

| | DaynaPORT | 3Com 3C509B |
|---|---|---|
| PC to 5160 | 71, 89, 99, 100 KB/s (34 on the first after boot) | 36 KB/s |
| 5160 to PC | 102, 117, 124, 117, 127 KB/s | 166 KB/s |
| Ping, 1472 bytes | mean 21 ms | not measured |

Sources for the 3Com column: [`docs/daynaport_network_writeup.md`](../docs/daynaport_network_writeup.md). The 3Com card still sends faster to the PC. Padding writes to whole blocks was worth it: before, the 5160-to-PC direction was 15 KB/s in the first build, 115-119 in the build before padding, and 102-127 after (same writeup). Six clean shutdowns since the shutdown fix (boots 626-631).

## Try it

Files and install steps: [`dist/daynaport/`](../dist/daynaport/README.md). You need a BlueSCSI v2 on a Pico 2 W with `EnableLUNs = 1` and Wi-Fi credentials, an empty `NE51.hda` image on the SD card, and a T130B at 0x340 with IRQ 3. On an Intel Inboard 386/PC one extra setting is needed first, listed in the README. The network driver was installed on the real machine by a route that needs a registry edit; Add New Hardware and Update Driver were not tried.

## How it was done

- Measure what the real SCSI chip does with short reads and fix the emulator's model of it before trusting a driver there ([plan](../docs/t130b_miniport_plan.md)).
- Count bytes by mode on the card, then remove what costs: batching all queued frames into one write, padding it to whole blocks ([capture](../docs/captures/2026-12-05_blockwrite_card/README.md)).
- Find out what the board can and cannot do before building: BlueSCSI never reselects, and reselection is not feasible on the board as built, so the doorbell holds a read parked and selects the host ([`bluescsi/RESELECT_PINS.md`](../bluescsi/RESELECT_PINS.md), [writeup](../docs/daynaport_network_writeup.md)).
- Prove the patched firmware loaded before reading any result: `log.txt` shows the version.

## In progress / planned

| Item | Status |
|---|---|
| USB host (a USB dock's Ethernet, serial and printer; USB sticks; keyboard and mouse as devices behind the SCSI ID) | Dock Ethernet, serial, printer, DOS ports, a Windows COM2 and Windows 95 sound work from the 5160 (above). Not yet: a run of the DOS player ([plan](../docs/dock_ports_dos_and_com2_plan.md), [sound](../docs/dock_sound_plan.md)); sticks not driven yet ([`bluescsi/USB_PLAN.md`](../bluescsi/USB_PLAN.md)) |
| Printing to a network printer: Win95 prints with an in-box HP DeskJet 500C driver, the board converts to the printer's own raster and sends it over IPP | Done: Windows 95 prints through the board to a network printer (see "Printing from Windows 95" above). Open: print status back to the print dialog ([plan](../docs/printing_via_pico_2026_12_07.md)) |
| Bluetooth from the tray (on/off, pair, dock or headset) | Done: on/off, search, pair, Forget and playback device (see Bluetooth headset above); some checks owed ([`docs/worklist.md`](../docs/worklist.md)) |
| Bluetooth gamepad, then a serial link, using the Pico 2 W's own radio | Planned, after USB storage ([`docs/worklist.md`](../docs/worklist.md)) |
| TLS offload: the board does the encryption, the PC keeps TCP. Idea from @andrew-hoffman | Assessed only; nothing built. Needs a Windows client and a Winsock shim ([`docs/bluescsi_tls_idea_2026_11_30.md`](../docs/bluescsi_tls_idea_2026_11_30.md)) |
| DOS packet drivers: Chris Lenderman (@cml37) and Mike Brutman's `DP.COM` | Our DOS ASPI driver for the T130B is published ([`dist/t130b_aspi/`](../dist/t130b_aspi/README.md)); Brutman's packet driver, with our LUN option kept as a patch ([`drivers/daynaport/dpl/`](../drivers/daynaport/dpl/README.md)), got a DHCP lease and pings on the 5160 ([storage page](storage-drivers.md#dos-scsi-driver-for-the-t130b-t130aspisys)). DOS printer and serial ports for the dock are done (`DOCKDOS.COM`, above) |
| Receive filter in the firmware (drop broadcast and multicast the PC has not asked for) | Done 2026-12-20 (0071-0072): wired idle 11,794 to 12,206 loop passes per 10 s ([capture](../docs/captures/2026-12-20_idle_cost/README.md)) |

## Not done yet / not tested

- Any SCSI adapter other than the T130B under `T130X.MPD`; stock BlueSCSI or ZuluSCSI firmware; boards other than the Pico 2 W; any PC other than the 5160.
- Plain firmware under our network driver.
- Targus ACP45EUZ serial (Prolific PL2303) driver; PS/2 keyboard and mouse ports behind dock hubs; microphone input.
- The 3Com figures were measured with both cards enabled, the DaynaPORT figures with the 3Com card disabled, because two cards on one subnet broke TCP connects ([writeup](../docs/daynaport_network_writeup.md)).

## Links

- Source: [`bluescsi/`](../bluescsi/), [`dist/daynaport/`](../dist/daynaport/), [`drivers/daynaport/`](../drivers/daynaport/), [`drivers/t130b_mpd/`](../drivers/t130b_mpd/README.md)
- Issue: [#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50) (open), [#61](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61)
- Docs: [network writeup](../docs/daynaport_network_writeup.md), [command spec](../docs/daynaport_command_spec.md)
- Related: [storage-drivers.md](storage-drivers.md)
