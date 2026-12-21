# T130X: where the driver waits, card, 2026-12-21

Question (owner): polling has to go now that the T130B has IRQ 3 - which waits are worth it?

## Setup

- `T130X.MPD` built `-Waits` (commit `86187803`, md5 `3BCF3827`): per wait site, calls, status
  reads, 10 us stalls and the longest wait, for DaynaPORT traffic and for all other devices.
  Read and cleared with `DNTEST t130w0` (`drivers/daynaport/dntest.c`). Time is an estimate:
  2.75 us a read, 10 us plus a read a stall. Without `-Waits` the build is byte-identical to
  `dist/daynaport/T130X.MPD` apart from the PE timestamp and checksum.
- Boot 736, FULL, settled (M8IDLE exit 0). Drive letters from the registry
  (`CurrentDriveLetterAssignment`): D: MO (NEC/Fujitsu M2512A, ID 0), E: Zip 100 (ID 3),
  F: BlueSCSI disk (ID 5).

## Results

| Workload | Polling, ms | Largest site |
|---|---|---|
| Boot, disks and others | ~3,700 | after command: 39 calls, 3,668 ms, 94 ms each, 2.2 s longest |
| Idle 60 s (network only) | ~60 | selection 23 ms |
| F: sweep, ~16 s | ~550 + ~50 network | later blocks 112, other phase 111, after command 101 (76 us each) |
| 817 KB upload, 6.7 s | ~220 | selection 84 (85 us each) |
| 2 MB download, 20.1 s | ~860 | selection 346 (89 us each), other phase 200 |
| D: MO sweep (20 reads per size) | ~700 | after command 448 (1.2 ms each, 15 ms longest); 216 reselections |
| E: Zip sweep (20 reads per size) | ~2,400 of ~7.5 s | **after command 2,333 (8.4 ms each, 35 ms longest); no disconnects** |

- BlueSCSI disk and network: every wait averages under 100 us. An interrupt costs more; keep polling.
- MO: disconnects during seeks (mode page 02: buffer full/empty 128/256) and comes back on IRQ 3
  already.
- Zip: holds the bus through each seek; the 5160 spins in StartIo ~31% of the sweep. Mode page 02
  is all zero and only the buffer ratios are changeable, so it cannot be told to disconnect.
- Network sends are not split by SCSIPORT: 173 sends, 5,024 bytes each (817 KB upload).
- Idle: no commands to disks and other devices in 60 s. A powered, idle drive costs nothing.

## Next

Zip: poll ~200 us after the command, then wait for the target's next REQ on IRQ 3 through the
53C80 phase-mismatch interrupt (DMA mode on, expected phase one the target will not enter).
Inferred from the datasheet ([docs/t130b_53c400_interrupts.md](../../t130b_53c400_interrupts.md));
needs a bench probe. The 53C400 buffer interrupt (CSR 0x20) never reached IRQ 3 on this card
(`docs/captures/2026-12-05_daynanet_card/HOLDTST_3.TXT`).
