# DaynaPORT+ for Windows: network over SCSI (`DAYNANET.VXD`)

Gives Windows 95 a network connection through a BlueSCSI board on the SCSI card, so no ISA slot or
interrupt is used.

**Made by:** Ours, except the BlueSCSI firmware (`.uf2`, `.bin`): BlueSCSI v2 firmware with our patches.
**Status:** Preview. The drivers, `DNTRAY.EXE` and `DNTEST.EXE` are the exact files on the project's 5160 (SHA-256 in `SHA256.TXT`). The firmware is the build the tray was tested on; the 5160 has since moved to a later test build (patch 0016, not released).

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

- Requirements below apply first (BlueSCSI settings, an empty `NE<id><lun>.hda` image, the T130B at 0x340 on
  IRQ 3, `INBRDPC.SYS` in `[SafeList]`).
- The `ConfigFlags` route in step 4 is the one tested on the card; the card's key is in
  `docs/captures/2026-12-05_daynanet_card/reinstall.reg` and the device name differs per machine. Add New
  Hardware or Update Driver were not tried. Details: `docs/captures/2026-12-05_daynanet_card/README.md`.
- Firmware from the 5160 instead of USB, with the Toolbox enabled:
  `TBGET 1 5 -put C:\FW.BIN BlueSCSI_Pico_2_DaynaPORT_o.bin`, read it back and compare (`FC /B`), then
  `TBGET 1 5 -reboot`. About 109 s to put, 87 s to read back. `log.txt` shows "Firmware update successful!".
  Details: `bluescsi/REMOTE_ACCESS.md`, "Firmware update from the 5160".

## Remove

1. Switch the T130B node's `PortDriver` back to `T130.MPD` (`drivers/trantor_t130b/`).
2. Restore the registry export taken before the install (the card's was `C:\DAYNA\BEFORE.REG`), then delete the
   `Net\0000` key.
3. Re-enable the 3C509B.
4. A BlueSCSI running stock firmware needs no rollback; BOOTSEL flashes anything back.

A network card with no ISA slot and no IRQ: a BlueSCSI v2 (Pico 2 W) answering as a DaynaPORT SCSI/Link on
the Future Domain/Trantor T130B card, with WiFi to the LAN. Written for an IBM 5160 with an Intel Inboard
386/PC, where the 3C509B it replaces held an ISA slot and IRQ 9.

Write-up: [daynaport_network_writeup.md](../../docs/daynaport_network_writeup.md).

## Files

| File | What it is |
|---|---|
| `BlueSCSI_Pico_2_DaynaPORT.bin`, `.uf2` | BlueSCSI v2 firmware with patches `0001`-`0015` (`bluescsi/firmware/`). `.bin` CRC32 `042FC075`, 772,356 B |
| `T130X.MPD`, `T130X.INF` | our T130B miniport: block-mode transfers, doorbell wake-up (`drivers/t130b_mpd/`) |
| `DAYNAIOS.VXD` | SCSI command layer, goes in `IOSUBSYS` |
| `DAYNANET.VXD`, `DAYNANET.INF` | the NDIS 3.0 network driver |
| `DNTRAY.EXE` | tray icon: WiFi network and signal, pause/resume, scan and join; says when a join, pause, resume or key fails; one copy runs |
| `DNTEST.EXE` | diagnostics; refuses an unknown word |

Sources: `drivers/t130b_mpd/`, `drivers/daynaport/`, `bluescsi/firmware/`.

## Requirements

- BlueSCSI v2 on a Pico 2 W. Other boards were not built.
- `bluescsi.ini`, `[SCSI]`: `EnableLUNs = 1`, `WiFiSSID`, `WiFiPassword`. Template:
  `bluescsi/sdcard/bluescsi.ini`. `EnableToolbox = 1` and `ToolBoxSharedDir = /` allow the update from the 5160.
- An empty image on the SD root, named `NE<id><lun>.hda`: the third character is the SCSI ID, the fourth the LUN
  (`NE51.hda` = ID 5 LUN 1, as on the card). The ID must be free on the chain.
- A T130B at 0x340, IRQ 3. `INBRDPC.SYS` in `[SafeList]` in `WINDOWS\IOS.INI`, or Windows declines every miniport
  (issue #17).

## Check it works

- `DNTEST net`: stage 17, NDIS status 0, block mode 1, and the MAC.
- `DNTEST bell`: the firmware answers; `features 01` means it takes padded WRITEs.
- `DNTEST t130x 5 0`: the last line counts DaynaPORT bytes sent and received by block and by PIO. A healthy run
  shows block transfers and next to no PIO on sends.
- `ping` the gateway, then copy a file each way.

## Measured

On one 5160 (486 Blue Lightning at 83 MHz, T130B on the 8-bit bus), 3C509B disabled for every DaynaPORT figure:
1 MB PC to 5160 89-100 KB/s, 5160 to PC 117-127 KB/s, files identical, 0 retransmits; ping 1472 B mean 21 ms;
six clean shutdowns. Boots 626-631 in `docs/captures/2026-12-05_blockwrite_card/`.

## What was not tested

- **Any SCSI adapter other than the T130B under T130X.** DAYNANET's code asks for the doorbell only behind T130X;
  elsewhere it polls the queue at 4 to 32 ms steps. That path ran on the card only before T130X block mode
  (ping 73-237 ms, mean 128 ms) and has not been run on another adapter.
- **Stock BlueSCSI or ZuluSCSI firmware.** DAYNANET then sees no block-mode READs: it sends one frame per WRITE
  by PIO and polls, with no doorbell. Block-mode READs, batched WRITEs and the doorbell need patches 0002-0006; the
  padded WRITE also needs 0008, which DAYNANET finds through the `1C 7F` feature bit. Not run on the card.
- Boards other than the Pico 2 W; any PC other than the 5160.
- The `DNTEST.EXE` and `DNTRAY.EXE` here are the card's copies, identical to those in `drivers/daynaport/`.
