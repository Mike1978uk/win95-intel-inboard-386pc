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

## Phase-mismatch latch on the Zip (boot 737)

Build `-Waits -Probe 3` (commit `0c1d4890`, md5 `ADEB062D`): after the Zip's CDB, expected phase
COMMAND, DMA mode, start initiator receive (a write to 53C80 register 7); the latch (BAS bit 4) is
watched, the 53C400 gate to IRQ 3 stays shut.

| | armed | Zip already asking | latched | REQ with no latch | status reads to the latch |
|---|---|---|---|---|---|
| boot | 9 | 0 | 9 | 0 | 342 |
| E: sweep 1 | 326 | 0 | 326 | 0 | 495 |
| E: sweep 2 | 288 | 0 | 288 | 0 | 496 |

623 of 623 latched. The 12-05 probe armed DMA mode without start-receive and saw no latch in 5 of 6
runs; its one latch (`HOLDTST_4.TXT`, "DMA mode + start receive") was the same arming as here.
Sweep 2 matches the earlier E: sweep (64 sectors: min 188 ms, was 185); sweep 1's long reads
(up to 0.8 s) came after the Zip had idled.

## The Zip held on IRQ 3 (boots 738-739)

Build `-Waits -Hold 3` (commit `a28ddaf8`, md5 `E201082A`): after the Zip's CDB, ~64 status reads
for REQ; if none, the probe's arming plus the 53C400 gate (CSR 0x10), and StartIo returns without
NextRequest. IRQ 3 (or a 20 ms timer) resumes the command.

- Boot: 5 held, all resumed by IRQ. Two E: sweeps: 315 and 292 held, all resumed by IRQ, none by
  the timer; 3 answered inside the poll. Sweep minimums unchanged (64 sectors 185 ms).
- `E:\VIDEO000.AVI` (888,936 bytes) read through this build and through the shipped T130X:
  SHA-256 equal.
- SPIN (`tools/winlist/spin.c`), 60 s idle then 60 s under back-to-back `XTSWEEP E 10`, each after
  M8IDLE exit 0, 4 sweeps in each load run, one run per driver:

| Driver | Idle passes / 10 s | Under Zip sweeps | Kept |
|---|---|---|---|
| shipped `T130X.MPD` (boot 739) | 12,257 | 6,827 (6,018-7,964) | 55.7% |
| hold build (boot 738) | 12,255 | 7,707 (7,402-8,078) | 62.9% |

13% more CPU left to programs while the Zip works. One run each: repeat three times before shipping.

## Next

Repeat the SPIN comparison three times per driver; then a build without `-Waits` (hold only),
and decide whether other slow targets (CD-RW, scanner) get the same hold.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **T130X: IRQ 3 instead of polling (owner, 12-21)** *local* - Zip (ID 3) held on IRQ 3, published 12-21. BlueSCSI and network stay polled (waits < 100 us). On hold (owner, 12-24): measure the CD-RW and scanner waits (`DNTEST t130w`), hold them too if they hold the bus. -> docs/captures/2026-12-21_t130x_waits/README.md
