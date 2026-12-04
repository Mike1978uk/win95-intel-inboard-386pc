# DaynaPORT SCSI/Link command spec (BlueSCSI v2 behaviour)

Target: the emulated device in the 86Box fork. Sources, cited as tags:

- **BASE** = BlueSCSI-v2 at `5e64e3b`, the base our patches apply to.
  https://github.com/BlueSCSI/BlueSCSI-v2/blob/5e64e3b/lib/SCSI2SD/src/firmware/network.c
- **MAIN** = BlueSCSI-v2 `main` fetched 2026-12-04. `network.c` there is BASE without the
  CDB[5] bit-6 gate (upstream commit 259a4fa8 reverted it).
  https://github.com/BlueSCSI/BlueSCSI-v2/blob/main/lib/SCSI2SD/src/firmware/network.c
- **P2 / P4** = `cloud/bluescsi/firmware/0002-*.patch`, `0004-*.patch`. "PATCHED" line numbers
  are from BASE with P2+P4 applied (`git apply` checked clean).
- **INQ** = `lib/SCSI2SD/src/firmware/inquiry.c`, **SCSI** = `.../scsi.c`, **CFG** =
  `src/BlueSCSI_config.h` (all `main`, same repo).
- **PCE** = https://github.com/jcs/pce `src/arch/macplus/scsi_daynaport.c`, `scsi.c`.
- **LNX** = https://github.com/jflitton/daynaport-scsilink-linux-driver `reference/daynaport.md`,
  `lib/daynaport.h`.

All commands are 6-byte CDBs. Length = CDB[3]<<8 | CDB[4] (BASE network.c:221). CDB[1..2] are never read.

## Dispatch and status

- `scsiNetworkCommand()` always returns 1 (BASE network.c:461), so the generic disk path never runs
  for a network device (SCSI:716-726). INQUIRY (0x12) and REQUEST SENSE (0x03) are caught earlier
  (SCSI:660-668). Opcodes not in the switch, including 0x00, fall out with status GOOD
  (SCSI:774-778). There is no ILLEGAL REQUEST for unknown opcodes.
- Unit attention, reserve/release and LUN != 0 (CHECK CONDITION, LOGICAL UNIT NOT SUPPORTED) are
  tested before the network handler (SCSI:673-697).
- Only error path inside the handler: READ(6) with length 1 returns CHECK CONDITION with no sense
  set (BASE network.c:237-242); a following REQUEST SENSE returns whatever sense is stale.

## Command table

| Op | Name | Dir | CDB used | Behaviour |
|---|---|---|---|---|
| 00 | TEST UNIT READY | none | - | GOOD (SCSI:757-761; not in network.c). |
| 03 | REQUEST SENSE | in | CDB[4]=alloc | Generic. 18-byte fixed format: [0]=0x70, [2]=sense key, [7]=10, [12..13]=ASC (SCSI:400-427). Truncated to alloc; 0 means 4 (SCSI:389). Clears sense after (SCSI:440). |
| 08 | READ(6) | in | [3..4], [5] | See below. |
| 09 | Read MAC + stats | in | - | 18 bytes, see below. Length in CDB ignored. |
| 0A | WRITE(6) | out | [3..4], [5] | See below. |
| 0C | Set interface mode | none | - | No case in the switch: GOOD, no data phase. CDB[4]/[5] ignored (BASE:407-410). |
| 0D | Add multicast | out | [4] | Reads CDB[4] bytes DATA-OUT, forwards first 6 as a multicast MAC to the Wi-Fi chip, GOOD (BASE:412-427). Length 0 is not rejected. |
| 0E | Enable/disable | none | [5] bit 7 | Bit 7 set: enabled, **inbound queue zeroed** (BASE:429-442 region; MAIN:408-421). Clear: disabled. Always GOOD. |
| 12 | INQUIRY | in | [1] EVPD, [2], [4] | See below. |
| 1A | MODE SENSE | - | - | No data, GOOD ("ignored", BASE:444-446). |
| 40 | Set MAC | out | - | `dataLen=6, phase=DATA_OUT`, bytes discarded (BASE:448-452). |
| 80 | Set mode | none | - | Ignored, GOOD (BASE:454-456). |
| 1C | Wi-Fi control | in/out | [1] sub-cmd | BlueSCSI extension (scan/complete/results/info/join). Not needed for an emulated NIC. network.h:63-68. |

Opcodes 0x40 and 0x80 are standalone opcodes here; SLINKCMD/PiSCSI/PCE instead fold them into
0x0C as CDB[5] values (PCE scsi_daynaport.c:199-233; LNX daynaport.md:130-135).

## INQUIRY (INQ:99-131, 248-314; CFG:110)

Standard INQUIRY returns 36 bytes (5 + 0x1f), then zero-padded or cut to CDB[4] (INQ:184-198).

| Byte | Value | Source |
|---|---|---|
| 0 | 0x03 processor device (0x7F if LUN != 0) | INQ:339-342, 241-245 |
| 1 | deviceTypeModifier, 0 by default | INQ:257 |
| 2 | 0x01 (forced for network type, overrides the SCSI-2 value) | INQ:221-223 |
| 3 | 0x02 if compat mode SCSI-2, else 0x01 | INQ:264-266 |
| 4 | 0x1f. Network skips the BlueSCSI vendor tail (INQ:306), so total is 36, not 37 | INQ:37, 306 |
| 5-6 | 0 | INQ:38 |
| 7 | 0x18 (sync+linked), `\|=0x20` if bus width 1 | INQ:39, 280-283 |
| 8-15 | `"Dayna   "` | CFG:110 |
| 16-31 | `"SCSI/Link       "` | CFG:110 |
| 32-35 | `"2.0f"` | CFG:110 |

EVPD pages 0x00/0x80/0x81/0x82 are the generic SCSI2SD ones; any other page: CHECK CONDITION,
ILLEGAL REQUEST, INVALID FIELD IN CDB (INQ:165-171). Non-zero page code with EVPD clear: same error.
PCE returns the same identity with byte 2 = 0x01, byte 4 = 32, 36 bytes (PCE scsi.c:827-851).
The Mac driver reportedly wants 37 bytes (LNX daynaport.md:71-74); BlueSCSI sends 36.

## READ(6) 0x08 (PATCHED network.c:227-375)

CDB `08 00 00 LL LL XX`. Size = LLLL. XX bits:

| CDB[5] | Meaning | Source |
|---|---|---|
| 0x80 (bit 6 clear) | polled: one packet per READ | BASE:230-235, 284-289 |
| 0xC0 (bit 6 set) | blind: several packets per READ | BASE:235 |
| bit 5 (0x20), **ours** | block mode: padded records, implies multi-packet | P2, PATCHED:243-248 |

Upstream tests only bit 6; other values are not rejected. MAIN has no gate: it always batches.
PCE ignores CDB[5] on READ and returns at most one packet (PCE scsi.c:506-535).

**Record**: 6-byte header + frame, back to back. Header: [0..1] length big-endian, [2..4] 0, [5] flag.
The length **includes the 4-byte FCS** (queued size = len + 4, BASE:510) and excludes the header.
Flag = 0x10 if another record follows in this same transfer, else 0x00 (BASE:308). It is not a
"queue non-empty" signal: the last record is always 0x00 even with packets still queued.
Frame bytes are the received Ethernet frame, runts padded with zeros to 60, then CRC-32 appended
little-endian (BASE:498-510): minimum 64 bytes on the wire, 1518 maximum.

**Empty queue** (read == write index): 6 zero bytes, GOOD (BASE:245-263). Size is not consulted.
With CDB[5] bit 5 (P4): 128 zero bytes instead (PATCHED:267-269).

**Stop conditions** (the next packet is not sent when any holds):

| Condition | BASE/MAIN | PATCHED |
|---|---|---|
| queue empty | yes | yes |
| bit 6 clear and not block mode | stop after one (BASE:286) | same |
| `total + 1530 > size` | BASE:292 (MAIN: absent) | `total + slot > size`, slot = 1536 in block mode (P4, PATCHED:244-246, 308) |
| `total >= 3060` (2 max records) | BASE:298 / MAIN:278 | skipped in block mode (PATCHED:314) |

The first packet is always sent even if it exceeds `size`.

**Block mode (P2+P4)**: each record (header + frame) is followed by zero bytes to a multiple of 128:
`pad = (-(len+6)) & 127` (PATCHED:286). The header length field is the unpadded frame length. A
second record starts at the next 128-byte boundary. The Mac delays are skipped (PATCHED:335, 356).

**Mac timing (upstream, non-block)**: `sleep_us(75)` between header and frame, `sleep_us(300)` between
records (BASE:317-333). Comments say they match a real SCSI/Link-3 on a bus analyser; no further source.

## WRITE(6) 0x0A (BASE:352-405)

CDB `0A 00 00 LL LL XX`.

- XX == 0x00: single packet, LLLL bytes of raw frame, no header or FCS. Sent as-is, then GOOD.
- XX != 0x00 (0x80 in practice): loop. Read 4 bytes; length = first two bytes big-endian (bytes 2-3 are
  ignored); length 0 ends the loop; else read `length` frame bytes and send; repeat. Frame layout for
  one packet: `LL LL 00 00 <frame> 00 00 00 00` (the trailing 4 zeros are the terminator). CDB length is
  not used in this form. (LNX daynaport.md:285-317 says LLLL = frame + 8.)
- Length clamped to 1520 (BASE:382-386). No FCS expected; no padding done by the device model.
- PCE for 0x80: buffer = LLLL + 8, parses PPPP at [0..1], frame at [4..], then the next-length at
  `buf[cnt+4..5]` (PCE scsi.c:709-716, 618-651). For other XX it writes the raw buffer.
- Parity errors are logged only; status is still GOOD.

## 0x09 stats (BASE:341-350)

18 bytes DATA-IN: [0..5] MAC (`boardCfg.wifiMACAddress`), [6..17] three 32-bit counters, all zero.
Default MAC 00:80:19:c0:ff:ee with bytes 3-5 replaced by the board id (BlueSCSI_platform_network.cpp:43,
127-147, `main`). PCE: same layout, MAC from config (PCE scsi_daynaport.c:177-197).

## Queue

| | Upstream | With P2 |
|---|---|---|
| Slots (`NETWORK_PACKET_QUEUE_SIZE`) | 20 (network.h:27) | 64 (P2) |
| Usable | 19 (ring: full when write+1 == read) | 63 |
| Slot size | 1520 bytes; packet + 4 FCS must fit (network.h:30, BASE:490) | same |
| Full | write index wraps onto read index, so the ring then reads as **empty**; all queued packets are lost (BASE:512-520) | new packet dropped, queue kept (P2, PATCHED:520-534) |
| Disabled | `scsiNetworkEnqueue` returns 0 | same |

## What the sources do not say

- No source states the real SCSI/Link INQUIRY byte 2/3 or length; BlueSCSI sends 0x01/0x02 and 36.
- No REQUEST SENSE content for the network device beyond the generic path; no ASC set by network.c.
- Frame size limits on RX beyond `len + 4 <= 1520` (BASE:490); no stated behaviour for oversize.
- Whether the Mac delays matter to any non-Mac host: the comments say Mac only.
- 0x0D multicast: the table is not filtered in the model; only the first 6 bytes are used.
- Order the Linux driver uses: INQUIRY, TUR, 0x09, 0x0E 0x80, wait 0.5 s, READ polling (LNX
  daynaport.md:412-420, 369-373). PCE gives no ordering.
- PCE's READ builds one packet from a tap; its flag 0x10 means "more data on the tap", not a transfer
  continuation (PCE scsi.c:526-528). Different meaning from BlueSCSI.
- LNX says the 0xFFFFFFFF "dropped" flag exists on real hardware; BlueSCSI never sets it.
