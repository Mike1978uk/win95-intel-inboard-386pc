# DaynaPORT over the T130B from Windows 95 - 2026-12-03, 5160, BlueSCSI ID 5

Firmware `2026.08.18-dev` (hosted LUNs), `NE51.hda` empty: DaynaPORT as ID 5 LUN 1. `DAYNAPRB 1 5 1 -arp
192.168.68.1 -s 3` (`DAYNAPRB.TXT`, ARP frame padded to 128 bytes). BlueSCSI log with WiFi lines removed: `bluescsi_log.txt`.

- INQUIRY `Dayna SCSI/Link 2.0f`, MAC 00:80:19:8B:9E:8F, enable (0Eh) and a 128-byte WRITE (0Ah) all complete;
  Win95's ASPI puts the LUN in CDB byte 1 (`0x08 0x20 ...`). The padded write did not wedge the adapter.
- No ARP reply: WiFi never joined ("Wi-Fi authentication failure ... check WiFiPassword and WiFiSecurity").
- **An empty poll costs ~139 ms on the host.** Each READ (4,096 requested, multi-frame) gets 6 bytes and STATUS GOOD
  from the target within 1 ms, then MESSAGE IN only ~127 ms later: T130.MPD sits in its 128-byte block loop
  after the target has left DATA IN. At a 55 ms poll interval the probe's own busy figure is 63 %.
- The probe's frames/bytes columns are not valid: it parses the whole 4,096-byte buffer, not the bytes received.
