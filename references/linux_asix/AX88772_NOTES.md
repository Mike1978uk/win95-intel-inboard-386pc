# AX88772 host-driver notes (from Linux asix driver)

Files: A = asix.h, C = asix_common.c, D = asix_devices.c. 0B95:772A is
bound to `ax88772_info` (D:1574). Chip variant is read at bind time from
STATMNGSTS bits 6:4 (A:67-71): 0x00 = AX88772, 0x10 = 772A, 0x20 = 772B.
Datasheet not obtained (see SOURCES.md); register meaning is from kernel
names only.

## Control transfers

All are vendor, device-recipient (C:27, C:53). Read = bmRequestType 0xC0,
write = 0x40. wLength is the data size; "none" = 0.

| bRequest | Name (A) | Dir | wValue | wIndex | Data |
|---|---|---|---|---|---|
| 0x06 | SET_SW_MII (A:36) | W | 0 | 0 | none (C:75) |
| 0x07 | READ_MII_REG | R | phy addr | reg | 2 B LE (C:490) |
| 0x08 | WRITE_MII_REG | W | phy addr | reg | 2 B LE value (C:526) |
| 0x09 | STATMNGSTS | R | 0 | 0 | 1 B; bit0 = host enable (A:71), 6:4 chip code (C:102, D:885) |
| 0x0a | SET_HW_MII | W | 0 | 0 | none (C:86) |
| 0x0b | READ_EEPROM | R | word addr | 0 | 2 B (MAC only if FLAG_EEPROM_MAC, D:851-857; not set for ax88772_info) |
| 0x0f | READ_RX_CTL | R | 0 | 0 | 2 B LE (C:363) |
| 0x10 | WRITE_RX_CTL | W | RX_CTL | 0 | none (C:379) |
| 0x12 | WRITE_IPG0 | W | IPG0 \| IPG1 | IPG2 | none (D:421-423) |
| 0x13 | READ_NODE_ID | R | 0 | 0 | 6 B MAC (D:860) |
| 0x14 | WRITE_NODE_ID | W | 0 | 0 | 6 B MAC (D:431) |
| 0x16 | WRITE_MULTI_FILTER | W | 0 | 0 | 8 B hash (C:466) |
| 0x19 | READ_PHY_ID | R | 0 | 0 | 2 B: [0] external, [1] internal PHY addr (C:326-331) |
| 0x1a | READ_MEDIUM_STATUS | R | 0 | 0 | 2 B LE (C:390) |
| 0x1b | WRITE_MEDIUM_MODE | W | mode | 0 | none (C:408) |
| 0x1f | WRITE_GPIOS | W | value | 0 | none (C:422) |
| 0x20 | SW_RESET | W | flags | 0 | none (C:353) |
| 0x22 | SW_PHY_SELECT | W | select | 0 | none (D:374, D:467) |
| 0x2a | QCTCTRL | W | 0x8000 | 0x8001 | none, 772B only (D:504) |

Note on IPG: Linux ORs IPG0 (0x15) and IPG1 (0x0c) into one wValue = 0x1d
and puts IPG2 (0x12) in wIndex (A:105-107, D:421). Reproduced as is; I did
not check it against the datasheet.

### Bit definitions

- SW_RESET flags (A:96-103): RR 0x01, RT 0x02, PRTE 0x04, PRL 0x08,
  BZ 0x10, IPRL 0x20, IPPD 0x40.
- SW_PHY_SELECT: bit0 PSEL = 1 for the embedded PHY (D:374 passes
  `embd_phy`); 772A/B also set SSEN 0x10 (A:73-76, D:467). Embedded PHY is
  at MII address 0x10 (A:160).
- RX_CTL (A:133-144): SO 0x80 (start operation, i.e. RX on), AP 0x20 (all
  physical), AM 0x10 (accept multicast via hash), AB 0x08 (broadcast),
  SEP 0x04, AMALL 0x02 (all multicast), PRO 0x01 (promiscuous). RX buffer
  size field bits 9:8: 0x0000 = 2048, 0x0100 = 4096, 0x0200 = 8192,
  0x0300 = 16384. Default = SO|AB = 0x0088 (2 KB buffer, directed +
  broadcast) (A:145).
- Medium mode (A:110-131): PF 0x0080, JFE 0x0040, TFC 0x0020 (TX flow
  control), RFC 0x0010 (RX flow control), ENCK 0x0008, AC 0x0004 (always
  enabled / "cactus", per D:436 comment), FD 0x0002, GM 0x0001 (gigabit,
  not on 772), PS 0x0200 (100 Mbit), RE 0x0100 (RX enable). AX88772 default
  = FD|PS|AC|RE = 0x0306 (A:128-130). Link-up handler builds
  AC|RE|(FD)|(PS if 100M)|(TFC)|(RFC), 10M = no PS (D:769-789). Link down
  writes 0 (D:758).

### MII access handshake (C:71-113, C:475-536)

Read or write one PHY register:
1. Loop up to 30 times (C:12, C:97): write 0x06 (SET_SW_MII), wait about
   1 ms, read 0x09; stop when bit0 (AX_HOST_EN) is set. Fail otherwise.
2. Read: 0x07 with wValue = PHY addr, wIndex = reg, 2 bytes in. Write:
   0x08 with the same wValue/wIndex and 2 bytes out.
3. Write 0x0a (SET_HW_MII) to hand the MII back to the MAC. Always done,
   also after reads (C:495, C:531).

## Init order (ax88772_bind, D:829-927)

1. Get endpoints (D:841).
2. MAC: read_cmd 0x13, 6 bytes (D:860). If invalid, Linux uses a random one.
3. PHY id: read 0x19, 2 bytes; internal addr = byte 1 (D:878, C:321-347).
   `embd_phy` = (addr & 0x1f) == 0x10 (D:883).
4. Read 0x09, 1 byte; chipcode = & 0x70 (D:885-892).
5. Pick reset: chipcode 0x00 -> ax88772_hw_reset, else ax88772a_hw_reset
   (D:896-899); run it (D:901).
6. rx_urb_size = 2048 (D:908-911).
7. MDIO/PHY setup via phylib (D:917-925). A bare-metal driver instead
   polls the PHY directly (BMCR/BMSR via the MII handshake above).
8. On netdev open, `ax88772_reset` (D:332-360): rewrite MAC (0x14),
   RX_CTL = 0x0088, medium mode = 0x0306, then start phylink.
   Link-up later rewrites the medium mode for the negotiated speed/duplex.

### ax88772_hw_reset, original AX88772 (D:362-454), embedded PHY

1. GPIOS 0x1f = RSE|GPO_2|GPO2EN (A:148-155):
   0x80|0x20|0x10 = 0xB0. Then msleep 5 (C:427).
2. SW_PHY_SELECT = embd_phy (1).
3. SW_RESET IPPD (0x40); sleep 10 ms.
4. SW_RESET CLEAR (0x00); sleep 60 ms.
5. SW_RESET IPRL|PRL (0x28).
6. Sleep 150 ms.
7. RX_CTL = 0x0088; medium = 0x0306; IPG; MAC (0x14); RX_CTL = 0x0088
   again; read RX_CTL and medium status (debug only).
External-PHY variant: SW_RESET IPPD|PRL (0x48) only (D:399).

### ax88772a_hw_reset, 772A/772B (D:456-581)

1. GPIOS = RSE (0x80); sleep 5 ms.
2. SW_PHY_SELECT = embd_phy | SSEN (0x11); sleep 10 ms.
3. SW_RESET IPPD|IPRL (0x60); sleep 10 ms.
4. SW_RESET IPRL (0x20); sleep 160 ms.
5. SW_RESET CLEAR; SW_RESET IPRL; sleep 200 ms.
6. 772B: write 0x2a, wValue 0x8000, wIndex 0x8001. 772A: read PHY regs
   0x14/0x15/0x16, rewrite to 0x442C / 0x03C8 / 0x4044 if different
   (D:26-33, D:511-537).
7. IPG write; MAC write (0x14); RX_CTL 0x0088; medium 0x0306; RX_CTL
   again.

## Bulk framing

RX (C:136-240). Flags: FLAG_FRAMING_AX | FLAG_MULTI_PACKET (D:1372).
- Each frame is preceded by a 32-bit LE header: bits 10:0 = length (mask
  0x7ff), bits 26:16 = one's complement of the length. Valid when
  `len == (~hdr >> 16) & 0x7ff` (C:156-157, C:188-189). Length also must
  be <= MTU + 14 + 4 (C:195).
- Frame data follows, then padding to an even byte count (next header at
  `(len+1) & ~1`, C:229). A bulk IN transfer can hold several
  header+frame pairs back to back.
- A frame can straddle two bulk IN transfers, and a header can itself be
  split after 2 bytes (C:167-181, state: `remaining`, `split_head`). Needs
  state kept across transfers; each transfer ends on a USB short packet or
  full buffer.
- rx_urb_size is 2048 (D:911), matching the RX_CTL 2 KB buffer-size bits.

TX (C:265-319).
- Prepend one 4-byte LE header: `((len ^ 0xffff) << 16) + len` (C:308).
  Frame follows with no inter-frame alignment (one frame per transfer).
- If `(len + 4) % maxpacket == 0`, append 4 bytes 0x00 0x00 0xff 0xff
  (LE word 0xffff0000, C:272-275, C:312-315). This replaces a ZLP; the
  driver does not set FLAG_SEND_ZLP. maxpacket is the bulk OUT endpoint
  wMaxPacketSize: 64 at full speed, 512 at high speed (usbnet sets it from
  the endpoint; `dev->maxpacket` used at C:275).

## Interrupt endpoint

Format (D:35-57, 8 bytes): u16 res1; u8 link; u16 res2; u8 status;
u16 res3. Link is byte 2, bit 0 (1 = up). Note: the `ax88772_info`
driver_info has no `.status` handler (D:1368-1376); Linux derives 772
link from the PHY via phylink. The format above is the one Linux uses for
the AX88172/AX88178 families (D:1329-1359); whether it holds for the 772
interrupt endpoint is not shown in this source. Polling BMSR (MII reg 1,
bit 2) is the path Linux itself takes.

## Full-speed notes

- No full-speed-specific code or quirk in the driver. Differences that
  follow from FS: bulk maxpacket 64 (TX pad rule above uses 64); a 2048-byte
  RX transfer spans 32 packets, so the receive buffer must be at least
  2048 bytes and framing parsed across transfer boundaries.
- Linux reset delays (about 0.4 s total, D:386-405, D:473-495) are
  independent of bus speed.
