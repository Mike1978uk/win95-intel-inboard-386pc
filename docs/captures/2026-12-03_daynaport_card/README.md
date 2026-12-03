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

## Later runs, WiFi joined (corrected password)

- `DAYNAPRB_marker.TXT` (buffer filled with A5h before each READ): one read carried a real frame (DaynaPORT header
  length 64, flags 10h, broadcast ARP `08 06 00 01 08 00`), so WiFi -> BlueSCSI -> T130B -> Win95 receive works at
  least sometimes. Correction to the line above: the host buffer *is* written past the data; T130.MPD always takes the
  full 4,096 bytes, and what follows the target's bytes is junk.
- `DAYNAPRB_src64.TXT` (`-src 192.168.68.64`, checked free from the host first): every READ came back as the same
  stale bytes (`FF 11 7E DB C0 A8 44 41 FF FF 69 42 00 00 55 AA`), while the BlueSCSI log for the same run shows it
  sent 6 bytes x 65, 70 x 4, 240 x 2 and 100 x 1. **A READ shorter than its allocation length reaches Windows as junk
  through T130.MPD.** Disk reads always fill their allocation, which is why storage is unaffected. Transmit still
  unproven: no ARP reply seen, but replies could not have been read.
