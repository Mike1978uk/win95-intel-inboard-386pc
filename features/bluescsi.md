# DaynaPORT+ for Windows: Wi-Fi over SCSI with a BlueSCSI

A BlueSCSI v2 (a small board that pretends to be SCSI devices, here on a Raspberry Pi Pico 2 W) gives an old PC
a network adapter through the SCSI card it already has: no free ISA slot or interrupt needed. With our firmware and
drivers the same board also prints, plays sound, sets the clock and, with a USB dock, adds wired Ethernet and ports.

**Status:** Network shipped; the rest mostly preview. Tested on one machine: an IBM 5160 with an Intel Inboard 386/PC,
Windows 95 and a Trantor T130B SCSI card.

Last checked against the work: 2027-01-02

## What you get

"Pico 2 W" means the BlueSCSI alone, with no dock. Every row also needs a SCSI card. On real hardware only the T130B was tested;
the network adapter also works in the emulator through [our driver for the Rancho RT1000B, Longshine LCS-6821N and Corel LS2000](../dist/n53c400/README.md).

| Feature | Works on | State | What it needs |
|---|---|---|---|
| [Wi-Fi network](#network) | Windows 95 | Shipped | Pico 2 W |
| Network under DOS | DOS | Preview | Pico 2 W, [our DOS SCSI driver](../dist/t130b_aspi/README.md), Brutman's packet driver with [our LUN patch](../drivers/daynaport/dpl/README.md) |
| [Wired network](#network) | Windows 95 | Shipped | USB dock with Ethernet |
| [Tray icon](#the-tray-icon) | Windows 95 | Shipped | Pico 2 W |
| [Sound and volume](#sound-and-volume) | Windows 95 | Preview | USB dock with a sound chip |
| [Bluetooth headset](#bluetooth-headset) | Windows 95 | Preview | Pico 2 W and a headset |
| [Printing to a network printer](#printing) | Windows 95 | Preview | Pico 2 W, network printer |
| [Printing to the dock's printer](#printing) | Windows 95, DOS | Preview | USB dock with a printer port |
| [Serial port](#dock-ports) | Windows 95 (from source), DOS | Preview | USB dock with a serial port |
| [Firmware update from the PC](#firmware-updates) | Windows 95, DOS | Preview | Pico 2 W |
| [Internet clock](#clock-and-web-proxy) | Windows 95, any SCSI host | Shipped | Pico 2 W |
| [Secure web pages (proxy)](#clock-and-web-proxy) | Any browser on our network driver | Preview | Pico 2 W |
| [USB cards as drives](../dist/usbcards/README.md) | Windows 95 | Preview | USB card reader |

## Download and install

Needed first: a Pico 2 W BlueSCSI, `EnableLUNs = 1` and your Wi-Fi name and password in `bluescsi.ini`
([template](../bluescsi/sdcard/bluescsi.ini)), an empty `NE51.hda` image on the SD card, and a T130B at 0x340 on IRQ 3.
On an Intel Inboard 386/PC, add `INBRDPC.SYS` to the safe list in `IOS.INI` ([detail](../dist/daynaport/README.md#requirements)).

**Network and tray**

| File | Made by | What it is | How to install |
|---|---|---|---|
| [BlueSCSI_Pico_2_DaynaPORT.uf2](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/BlueSCSI_Pico_2_DaynaPORT.uf2) | BlueSCSI v2 firmware, with our patches | BlueSCSI v2 firmware with our patches | Hold BOOTSEL, plug the Pico into USB, copy the `.uf2` to the drive that appears. Later updates can go from the PC ([how](../dist/daynaport/README.md#install)) |
| [T130X.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.MPD) · [T130X.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/T130X.INF) | Ours | The SCSI card driver it needs | Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart |
| [DAYNANET.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.VXD) · [DAYNAIOS.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNAIOS.VXD) · [DAYNANET.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DAYNANET.INF) | Ours | The Windows 95 network driver | Put all three in `C:\WINDOWS\INF`, set the DaynaPORT device to reinstall, restart; Windows installs it and binds TCP/IP ([steps](../dist/daynaport/README.md#install)) |
| [DNTRAY.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTRAY.EXE) | Ours | Tray icon: network, sound output, headset, firmware update | Copy to `C:\DAYNA`; add `DNTRAY` = `C:\DAYNA\DNTRAY.EXE` under `HKLM\Software\Microsoft\Windows\CurrentVersion\Run` |
| [DNTEST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/DNTEST.EXE) | Ours | Checks the link: `DNTEST net`, `DNTEST bell` | Run from a DOS box |
| [SHA256.TXT](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/daynaport/SHA256.TXT) | Ours | Checksums of the files above | - |

**Extras.** All ours; each needs the firmware above.

| File | What it is | How to install |
|---|---|---|
| [DOCKSND.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/docksnd/DOCKSND.DRV) · [DOCKSND.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/docksnd/DOCKSND.VXD) | Sound on a dock or headset; needs the network driver | [Steps](../dist/docksnd/README.md#install); for a dock also set `DockSound = 1` |
| [BSMON.DLL](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/bsmon/BSMON.DLL) · [BSMINST.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/bsmon/BSMINST.EXE) | Printer ports `BLUESCSI:` and `DOCK:` | [Steps](../dist/bsmon/README.md#install); `EnableToolbox = 1` |
| [TBGET.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGET.EXE) · [TBGETD.EXE](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/tbget/TBGETD.EXE) | SD card files, firmware update, clock (Windows / DOS) | [Use](../dist/tbget/README.md) |
| [DOCKDOS.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/dockdos/DOCKDOS.COM) | DOS `LPT2` and `COM2` on the dock | [Steps](../dist/dockdos/README.md#install); DOS boot entry only |

## Network

A Windows 95 network adapter over SCSI, on Wi-Fi or a dock's cable. It copies the DaynaPORT SCSI/Link, a 1990s
Ethernet adapter that BlueSCSI and ZuluSCSI can imitate. As far as we could find, ours is the first DaynaPORT driver
for Windows 95 shown working on real hardware
([search](../docs/daynaport_windows_prior_art_2026_12_06.md)).

The "+" is what we added for a slow PC: the board signals when a packet arrives instead of being asked, packets move
in 128-byte blocks, 24 are queued, and only traffic the PC asked for is passed on. Other machines still see a plain
DaynaPORT ([detail](../docs/bluescsi_history.md#why-), [commands](../docs/daynaport_command_spec.md)).

| On the 5160 | To the 5160 | From the 5160 | Measured |
|---|---|---|---|
| Wi-Fi | 92-94 KB/s | 119-122 KB/s | 12-23 ([capture](../docs/captures/2026-12-23_headset/README.md)) |
| Dock cable | 90 KB/s | 154 KB/s | 12-14 ([detail](../docs/dock_hubs_2026_12_14.md)) |
| 3Com 3C509B ISA card, for comparison | 36 KB/s | 166 KB/s | 12-05 ([writeup](../docs/daynaport_network_writeup.md)) |

- The three rows are separate tests on different dates; compare them roughly.
- One link at a time. The cable wins; pulling it falls back to Wi-Fi in about 3 s. Each can be switched off.
- Ping, 1472 bytes over Wi-Fi: mean 21 ms (12-05).
- During a long disk copy the network falls from 92 / 117 KB/s alone to 19 / 29
  ([capture](../docs/captures/2026-12-28_t130x_network_first/README.md)).
- The 3Com card can stay as a fallback with no default gateway ([how](../dist/daynaport/README.md#keeping-another-network-card)).
- `T130X.MPD` also serves the other SCSI drives ([storage page](storage-drivers.md)).

## The tray icon

- Shows Wi-Fi bars or wired, a dot for the dock, blue while a headset is connected.
- Network: pause, resume, wired and Wi-Fi switches, scan and join. The Wi-Fi password is saved on the BlueSCSI once it
  connects; the PC keeps none, and the settings file is not served to it ([why](../docs/bluescsi_secrets_file.md)).
- Select sound device: sound card, dock or a paired headset.
- Bluetooth headset: on or off, search, pair, forget, signal.
- Update BlueSCSI.
- No BlueSCSI when Windows starts: it closes itself, with no icon and no memory used.

## Sound and volume

Windows 95 lists a second sound device, "BlueSCSI dock sound", beside the sound card. It plays on the dock's speakers
or a Bluetooth headset, and Windows' own Volume Control sets its level, with mute ([README](../dist/docksnd/README.md)).

- Formats up to 22,050 bytes/s; Windows converts others. Suits playback, not lip sync.
- Starting a program does not break the sound: up to 32 KB is held on the BlueSCSI.
- With sound playing the dock network runs at 138 / 87 KB/s (from / to the 5160), against 154 / 90
  ([results](../docs/dock_sound_plan.md)).
- While a page prints on the dock, 96.5 % of sound packets arrive
  ([capture](../docs/captures/2026-12-24_print_with_sound/README.md)).

## Bluetooth headset

Uses the Pico 2 W's own radio; no dock and no extra hardware. Off until switched on from the tray.

- Heard a floor away from the 5160. A headset starts at 50 % volume.
- The one headset tried plays nothing for its first 8-9 s after connecting; the sound card plays meanwhile.
- Without a cable, the headset and Wi-Fi share one radio: sound may skip during downloads, and downloads slow to
  44 KB/s to the 5160 and 86 from it ([listening tests](../docs/captures/2026-12-23_headset/README.md)).

## Printing

[README](../dist/bsmon/README.md) · two ports in Windows 95.

- `BLUESCSI:` prints to a network printer with Windows' own HP DeskJet 500C driver; the board converts the page and
  sends it over IPPS, A4 at 360 dpi. A printer whose address changed is found again. A page that cannot be printed
  brings one message (printer off: after 15 s). Tested with one printer, an Epson ET-2850.
- `DOCK:` prints to a printer on the dock's parallel port with any Windows driver. With no paper the page waits; with
  no dock you get one message.
- DOS: `COPY file LPT2` with `DOCKDOS.COM`.

## Dock ports

The BlueSCSI's USB port runs laptop docks. "Works" means shown on the 5160.

| Function | Targus PAEPR090 | Targus ACP45EUZ | Targus PA075 port replicator |
|---|---|---|---|
| Ethernet | ADMtek ADM8515: works | ASIX AX88772A: works | none |
| Sound | C-Media 0D8C:0001: works | C-Media 0D8C:0105: works | none |
| Serial | MCT U232: works | Prolific PL2303: driver in the firmware, no data test passed | MCT U232: works |
| Printer (parallel) | USS720: works | Prolific PL2305: works | USS720: works |
| PS/2 keyboard and mouse | none | does not start | no driver |

- Serial under DOS is `COM2` through `DOCKDOS.COM`. The Windows 95 `COM2` driver (`DOCKCOM.VXD`) is in
  [source](../drivers/daynaport/), not yet in `dist/`; [`COMTEST.EXE`](../dist/comtest/README.md) tests it.
- **Pull the dock or switch it off while Windows runs** and it comes back by itself, 6 to 10 s after it is plugged in: seven of
  seven on the 5160 ([capture](../docs/captures/2026-12-27_dock_tests/README.md)). "Reset USB dock" in the tray does the same by hand.
- **Started without the dock,** Windows uses Wi-Fi and the sound card, and a page sent to the dock's printer brings one message.

## Firmware updates

- Windows: the tray's "Update BlueSCSI...", or `TBGET 1 5 -flash` then `-reboot`. DOS: `TBGETD`
  ([steps](../dist/daynaport/README.md#install)). `1 5` is our adapter number and SCSI ID.
- The BlueSCSI checks the file (whole, right board) before it will flash it.
- The restart takes the BlueSCSI's drives and network away for about half a minute. If Windows runs from one of those
  drives, shut down and switch off and on instead.
- Recovery: hold BOOTSEL and copy a `.uf2` over USB.

## Clock and web proxy

[Guide](../docs/bluescsi_extras_guide.md). Both need Wi-Fi or a wired link.

- **Clock:** the board fetches internet time about 25 s after power-up; `TBGET 1 5 -settime` sets the Windows clock.
  For a PC with no battery clock. Any host that can send a SCSI command can read it.
- **Proxy:** the board answers at `172.31.86.1:8080` and fetches `https://` pages, doing the encryption (TLS 1.2)
  itself. Type `http://172.31.86.1:8080/https://example.com/`. It needs `cacerts.pem` on the SD card. An ordinary
  browser's proxy setting works for `http://` only. Pages are cut down for the MicroWeb browser.
- **Upstream's TLS device** ([BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464), by jcs) is in the
  build; we have no 5160 program that uses it yet.

## Not tested, and known limits

- Real hardware: only the T130B, the 5160 and the Pico 2 W. In the emulator the network adapter also ran through `N53CX.MPD`
  ([result](../docs/captures/2026-12-30_n53c_drivers/README.md)); nothing else here was tried on another card. No stock BlueSCSI or ZuluSCSI firmware
  under our drivers. On another card the network driver asks instead of being signalled, and runs slower.
- The network driver was installed by a registry route; Add New Hardware and Update Driver were not tried.
- Restarting the BlueSCSI under Windows has hung the 5160 once.
- Dock serial: bursts over about 1 KB have lost bytes; not retested since the send fix, and speeds other than 115200
  are untested.
- DOS sound player (`DOCKWAV.COM`): built, not run. Microphone input: unused.
- Headset: real stereo material and a BlueSCSI with no Wi-Fi configured are untested.
- A paper jam after the printer has accepted a page is not reported.
- If you built firmware from patches 0051-0082, update: sending over 1 KB at once to the dock's serial port
  overwrote the BlueSCSI's memory.

## Planned

In [the work list](../docs/worklist.md):

- USB cards from plain DOS, plain USB sticks tried ([plan](../docs/usb_storage_plan.md)).
- A light browser, MicroWeb+, with smaller images and TLS 1.3.
- Printing to any wireless printer.
- Keyboard and mouse on dock ports, Bluetooth gamepad.
- Offering the firmware patches to BlueSCSI ([upstream](upstream.md#bluescsi-v2)).

### Firmware patches ([`bluescsi/firmware/`](../bluescsi/firmware/))

Against [BlueSCSI v2](https://github.com/BlueSCSI/BlueSCSI-v2). The published build holds 0001-0102.

| Patches | Cover |
|---|---|
| 0001-0008, 0010 | Several devices behind one SCSI ID, faster network transfers, doorbell, remote restart |
| 0011-0024 | Wi-Fi handling, internet clock, web proxy |
| 0025, 0032-0035, 0090-0093 | Network printing |
| 0009, 0021-0023, 0026-0031, 0036-0050 | USB host, dock Ethernet, ports and first sound |
| 0051-0089 | Second dock, Bluetooth headset, sound, tray support, update checks, guards, memory |
| 0094-0095 | Dock comes back after unplugging, a silent dock is reset |
| 0096-0101 | USB cards as drives, less memory held |
| 0102 | A disk read no longer loses a byte now and then |

Patch by patch: [history](../docs/bluescsi_history.md#firmware-patches-bluescsifirmware). Apply order and builds:
[firmware README](../bluescsi/firmware/README.md).

## How it was done

- Measured what the real SCSI chip does with short reads, and fixed the emulator's model before trusting a driver there
  ([plan](../docs/t130b_miniport_plan.md)).
- Counted bytes on the real machine, then removed what cost
  ([capture](../docs/captures/2026-12-05_blockwrite_card/README.md)).
- Checked what the board cannot do first: it never reselects, so the doorbell selects the host instead
  ([analysis](../bluescsi/RESELECT_PINS.md)).
- Confirmed from the BlueSCSI's log that the new firmware loaded before reading any result.
- Dated accounts and earlier measurements: [history](../docs/bluescsi_history.md).

## Links and credits

- [BlueSCSI v2](https://github.com/BlueSCSI/BlueSCSI-v2): the board and firmware this builds on.
- The tray icon follows Joshua Stein's [BlueSCSI Wi-Fi Desk Accessory](https://jcs.org/bluescsi) for the classic Mac
  ([source](https://amendhub.com/jcs/wifi_da)); no code was taken from it.
- Andrei Kazialetski's [daynaport-scsilink-windows-driver](https://github.com/avkghost/daynaport-scsilink-windows-driver):
  the one other Windows driver project found; its Windows 9x part was not ready for hardware tests when we read it.
- Chris Lenderman (@cml37), [DaynaPORT DOS packet driver](https://github.com/cml37/daynaport-dos-packet-driver)
  ([notes](../bluescsi/LENDERMAN.md)).
- Mike Brutman, [`DP.COM`](https://github.com/mbbrutman/daynaport-dos-packet-driver-asm), the DOS packet driver used
  here.
- @andrew-hoffman: the idea of doing the encryption on the board, and the browser.
- Source: [`bluescsi/`](../bluescsi/), [`dist/daynaport/`](../dist/daynaport/), [`drivers/daynaport/`](../drivers/daynaport/), [`drivers/t130b_mpd/`](../drivers/t130b_mpd/README.md)
- Issues: [#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50), [#61](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61)
- Docs: [network writeup](../docs/daynaport_network_writeup.md), [design](../bluescsi/DESIGN.md)
