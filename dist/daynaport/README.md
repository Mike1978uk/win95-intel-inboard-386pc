# DaynaPORT+ for Windows: network over SCSI (`DAYNANET.VXD`)

Gives Windows 95 a network connection through a BlueSCSI board on the SCSI card, so no ISA slot or
interrupt is used.

**Made by:** Ours, except the BlueSCSI firmware (`.uf2`, `.bin`): BlueSCSI v2 firmware with our patches.
**Status:** Shipped; in daily use on the 5160. These are the files on the project's 5160 on 2026-12-29. SHA-256 in `SHA256.TXT`. Use the firmware, `DNTRAY.EXE`
and [`dist/docksnd/`](../docksnd/) as one set. What the firmware adds (proxy, printing, USB dock, Bluetooth): [`features/bluescsi.md`](../../features/bluescsi.md).
If you built firmware from our patches 0051-0082, update: sending more than 1 KB at once to the dock's serial port overwrote the BlueSCSI's memory.

A network card with no ISA slot and no IRQ: a BlueSCSI v2 (Pico 2 W) answering as a DaynaPORT SCSI/Link on
the Future Domain/Trantor T130B card, with WiFi to the LAN. Written for an IBM 5160 with an Intel Inboard
386/PC, where the 3C509B it replaces held an ISA slot and IRQ 9.

Only here for the SCSI card? The Windows 95 and DOS drivers for the T130B have [their own page](../t130b/README.md).

Write-up: [daynaport_network_writeup.md](../../docs/daynaport_network_writeup.md).

## Licence and Source

The firmware (`.uf2`, `.bin`) is [BlueSCSI v2](https://github.com/BlueSCSI/BlueSCSI-v2), GPL-3, with our changes:
[`COPYING-GPL3.txt`](COPYING-GPL3.txt). The libraries built into it keep their own licences:
[`THIRD-PARTY-NOTICES.txt`](THIRD-PARTY-NOTICES.txt).

Source: upstream `main` at `14cf3498`, the merge of [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464)
(`22c061d2`) and patches 0001-0102 in [`bluescsi/firmware/`](../../bluescsi/firmware/). Build recipe, with the SDK,
compiler, options and TinyUSB patches: [`BUILDING.md`](../../bluescsi/firmware/BUILDING.md).

## Requirements

- BlueSCSI v2 on a Pico 2 W. Other boards were not built.
- `bluescsi.ini`, `[SCSI]`: `EnableLUNs = 1`, `WiFiSSID`, `WiFiPassword`. Template:
  `bluescsi/sdcard/bluescsi.ini`. `EnableToolbox = 1` and `ToolBoxSharedDir = /` allow the update from the 5160.
- An empty image on the SD root, named `NE<id><lun>.hda`: the third character is the SCSI ID, the fourth the LUN
  (`NE51.hda` = ID 5 LUN 1, as on the card). The ID must be free on the chain.
- A T130B at 0x340, IRQ 3. `INBRDPC.SYS` in `[SafeList]` in `WINDOWS\IOS.INI`, or Windows declines every miniport
  (issue #17).

## Install

1. Put the firmware on the BlueSCSI: hold BOOTSEL, connect it over USB and copy
   `BlueSCSI_Pico_2_DaynaPORT.uf2` to it.
2. Control Panel, Add New Hardware, decline the search, SCSI controllers, Have Disk, point it at this folder
   and pick `T130X.INF`. Restart.
3. Put `DAYNANET.INF`, `DAYNANET.VXD` and `DAYNAIOS.VXD` in `C:\WINDOWS\INF`.
4. Set the DaynaPORT SCSI device's `ConfigFlags` to `20` (reinstall it), then restart. Windows installs the
   network driver silently and binds TCP/IP.
5. Delete the two `.VXD` files from `C:\WINDOWS\INF`.
6. Optional: put `DNTRAY.EXE` in `C:\DAYNA` and add the string value `DNTRAY` = `C:\DAYNA\DNTRAY.EXE` under
   `HKLM\Software\Microsoft\Windows\CurrentVersion\Run`.

Notes:

- [Requirements](#requirements) apply first (BlueSCSI settings, an empty `NE<id><lun>.hda` image, the T130B at 0x340 on
  IRQ 3, `INBRDPC.SYS` in `[SafeList]`).
- The `ConfigFlags` route in step 4 is the one tested on the card; the card's key is in
  `docs/captures/2026-12-05_daynanet_card/reinstall.reg` and the device name differs per machine. Add New
  Hardware or Update Driver were not tried. Details: `docs/captures/2026-12-05_daynanet_card/README.md`.
- **Next updates from Windows:** the tray icon's "Update BlueSCSI..." picks a firmware file, shows the version you have and the one
  in the file, sends it, and the BlueSCSI checks it before anything changes (`TBGET -flash` sends the same way and took 11 s for 997,240 bytes
  on 2026-12-24, [capture](../../docs/captures/2026-12-24_dock_sound_4k/README.md); the tray was not timed). Then it asks to restart the BlueSCSI: about half a
  minute without its drives and network. If Windows runs from a BlueSCSI drive, choose No, shut down and switch off and on.
- By command, with the Toolbox enabled: `TBGET 1 5 -flash C:\FW.BIN`, then `TBGET 1 5 -reboot`; from DOS, `TBGETD`
  ([`dist/tbget/`](../tbget/)).
- Firmware before `btui16`:
  `TBGET 1 5 -put C:\FW.BIN BlueSCSI_Pico_2_DaynaPORT_o.bin`, read it back and compare (`FC /B`), then
  `TBGET 1 5 -reboot`. About 109 s to put, 87 s to read back. `log.txt` shows "Firmware update successful!".
  Details: `bluescsi/REMOTE_ACCESS.md`, "Firmware update from the 5160".

## Remove

1. Switch the T130B node's `PortDriver` back to `T130.MPD` (`drivers/trantor_t130b/`).
2. Restore the registry export taken before the install (the card's was `C:\DAYNA\BEFORE.REG`), then delete the
   `Net\0000` key.
3. Re-enable the 3C509B.
4. If you added the tray icon: delete the `DNTRAY` value under
   `HKLM\Software\Microsoft\Windows\CurrentVersion\Run`, restart, then delete `C:\DAYNA\DNTRAY.EXE`. (Not tested.)
5. A BlueSCSI running stock firmware needs no rollback; BOOTSEL flashes anything back.

## Keeping another network card

Two cards on one subnet, each with a default gateway, dropped TCP connections intermittently (a 3C509B at
192.168.68.62 and the DaynaPORT at .71, both /22, gateway 192.168.68.1). As understood, Windows 95 uses one
default route and can answer out of the other card.

What worked: the other card keeps its fixed address and mask but has **no default gateway**; the DaynaPORT keeps
the gateway. Six 256 KB copies, both directions, three rounds alternating between the two addresses, were all
byte-identical with no failures. One boot, one short test.

- Each card needs its own I/O address and IRQ. Ours: 3C509B at 320h IRQ 9, T130B at 340h IRQ 3. No clash seen.
- Control Panel, Network, TCP/IP -> (the other card), Properties, Gateway tab: remove the gateway.
- Or by `.REG`. Each card's TCP/IP binding is `HKLM\System\CurrentControlSet\Services\Class\NetTrans\000n`. To
  tell which is which, the card's key under `HKLM\Enum\...\Bindings` names an `MSTCP\000n`, and
  `HKLM\Enum\Network\MSTCP\000n` has `"Driver"="NetTrans\\000x"`. Numbers differ per machine; ours were
  `NetTrans\0003` (3Com) and `NetTrans\0000` (DaynaPORT).

```
REGEDIT4

[HKEY_LOCAL_MACHINE\System\CurrentControlSet\Services\Class\NetTrans\000x]
"DefaultGateway"=""
```

- To disable a card instead, set `ConfigFlags` on its `Enum` key: `hex:05,00,00,00` disables, `hex:04,00,00,00`
  enables (the values on our 3Com).

Rollback that needs no network: write a second `.REG` that sets the old gateway back (Windows 95 `REGEDIT`
cannot delete values, so set, do not delete). Save both with CRLF line endings. Copy `SYSTEM.DAT` from DOS first.
Boot to a command prompt and import:

```
REGEDIT /L:C:\WINDOWS\SYSTEM.DAT /R:C:\WINDOWS\USER.DAT C:\UNDO.REG
```

Not tested: a separate subnet for the second card; DHCP on both; any card other than the 3C509B; long-running use.

## Files

| File | What it is |
|---|---|
| `BlueSCSI_Pico_2_DaynaPORT.bin`, `.uf2` | BlueSCSI v2 firmware with patches `0001`-`0102` (`bluescsi/firmware/`), USB host build `files11`: disk reads no longer lose a byte now and then ([tests](../../docs/captures/2026-12-31_lost_byte/README.md)); cards in a USB reader as drives ([`usbcards/`](../usbcards/)); a dock unplugged or switched off comes back by itself ([seven pulls](../../docs/captures/2026-12-27_dock_tests/README.md)). With USB host on, its USB port runs the dock: use BOOTSEL to copy a `.uf2` |
| `T130X.MPD`, `T130X.INF` | our T130B SCSI driver: block transfers, wake by interrupt, 64 KB disk requests, and the network gets a turn during long reads of the BlueSCSI's disk ([figures](../../docs/captures/2026-12-28_t130x_network_first/README.md)) (`drivers/t130b_mpd/`). Published build 2026-12-28, md5 `81ac0137`: it now also copes with devices that open with a long SCSI message ([tests](../../docs/captures/2026-12-28_t130b_long_message/README.md)) ([earlier builds](../../docs/t130x_published_builds_history.md)). A CD-RW went missing on two starts, both after driver trials with heavy disk use, cause unknown; if a drive goes missing, power it off and on |
| `DAYNAIOS.VXD` | SCSI command layer, goes in `IOSUBSYS` |
| `DAYNANET.VXD`, `DAYNANET.INF` | the NDIS 3.0 network driver |
| `DNTRAY.EXE` | tray icon: network, sound, headset and updates in one menu (below) |
| `DNTEST.EXE` | diagnostics; refuses an unknown word |

Sources: `drivers/t130b_mpd/`, `drivers/daynaport/`, `bluescsi/firmware/`.

## The tray icon

- **Icon:** Wi-Fi bars or wired; a dot for the USB dock (green up, amber attached but not up); blue while a headset is connected.
- **Network:** pause and resume, wired and Wi-Fi switches, scan and join. A dot per network: green connected, amber key refused, red
  could not join. The key is saved on the BlueSCSI once it connects; the PC keeps none.
- **Select sound device:** sound card, dock or a paired headset. While a chosen headset is off, or in the first seconds after it connects,
  sound plays on the sound card.
- **Bluetooth headset:** on or off, search, pair, forget, signal. Choosing another sound output switches it off. Volume is Windows' own Volume Control ([`../docksnd/`](../docksnd/)). **If the headset and the network both use the BlueSCSI's radio
  (no wired network), sound may skip during downloads and downloads are slower.** The menu says so while it applies.
- **Reset USB dock:** restarts the dock's devices, about 7 s. Needs firmware 0094 or later.
- **Update BlueSCSI:** see Install.
- It reads the BlueSCSI only when something changes. One copy runs.

`Debug = 1` in `bluescsi.ini` writes every command to the SD card and slows everything: only for finding faults.

## Check it works

- `DNTEST net`: stage 17, NDIS status 0, block mode 1, and the MAC.
- `DNTEST bell`: the firmware answers; `features 01` means it takes padded WRITEs.
- `DNTEST t130x 5 0`: the last line counts DaynaPORT bytes sent and received by block and by PIO. A healthy run
  shows block transfers and next to no PIO on sends.
- `ping` the gateway, then copy a file each way.

## Measured

On one 5160 (486 Blue Lightning at 83 MHz, T130B on the 8-bit bus), 3C509B disabled for every DaynaPORT figure:
1 MB PC to 5160 89-100 KB/s, 5160 to PC 117-127 KB/s (2026-12-05; on 2026-12-23, 92-94 and 119-122, [capture](../../docs/captures/2026-12-23_headset/README.md)), files identical, 0 retransmits; ping 1472 B mean 21 ms;
six clean shutdowns. Boots 626-631 in `docs/captures/2026-12-05_blockwrite_card/`.

## What was not tested

- **Any SCSI adapter other than the T130B under T130X.** DAYNANET's code asks for the doorbell only behind T130X;
  elsewhere it polls the queue at 4 to 32 ms steps. That path ran on the card only before T130X block mode
  (ping 73-237 ms, mean 128 ms) and has not been run on another adapter.
- **Stock BlueSCSI or ZuluSCSI firmware.** DAYNANET then sees no block-mode READs: it sends one frame per WRITE
  by PIO and polls, with no doorbell. Block-mode READs, batched WRITEs and the doorbell need patches 0002-0006; the
  padded WRITE also needs 0008, which DAYNANET finds through the `1C 7F` feature bit. Not run on the card.
- Boards other than the Pico 2 W; any PC other than the 5160.
- A PC with no sound card. (A headset was heard by ear on 2026-12-27: [capture](../../docs/captures/2026-12-27_headset/README.md), [volume sliders](../../docs/captures/2026-12-27_dock_tests/README.md).)
- The dock's serial port sending more than 1 KB since the fix.
