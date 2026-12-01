# Bed alignment, round 1: I/O priced, port census, memory counters (2026-12-01)

Bed `vm_5160_dbg` (card `SYSTEM.INI`, M8FP driver) on `86box_auto` build_gdb with two local changes
(commit on `86box_auto`, not pushed):

- **I/O priced as on the card:** accelerated, each port access costs the measured 5160 time by width (5.695 /
  7.638 / 12.729 us; memory iowidth-measured) in `io.c` (`io_bus_cycles`), set by `inboard386.c`. String I/O
  pays it per element.
- **Port census (diagnostic):** `IO_CENSUS=1` counts accesses per port; the guest writing C5h to port 80h logs
  the top 40 and restarts. `M8BENCH <label containing "census">` marks every test; `IOC.BAT` + `C5.SCR` mark by
  hand. `census_bed.txt` holds all dumps.

## Bed against the card (M8BENCH, `card_fp2`)

| | Bed before | Bed, I/O priced (`census_t`) |
|---|---|---|
| Spread of log(bed/card) | 0.77 | 0.80 |
| Tests within 1.5x | 15 / 36 | 6 / 36 |
| Geomean bed/card | 0.93 | 0.71 |

I/O pricing is measured physics and stays, but it was not the main error. What is left splits in two:
too slow on the driver's CPU loops (text 0.2-0.5, hatch 0.28, stretch_dib 0.14: every memory read costs 14
cycles, no cache model); too fast on engine-bound tests (scr_to_mem 3.8, mem_to_mem 4.7, cursor_move 4.0,
Get/SetPixel ~2: the model's Mach8 engine finishes instantly). Next: a cache-hit memory cost, then engine time.

The run `al_fp` (0.41 geomean) is invalid: its idle wait failed and it ran over the start-up programs.

## The 5160 itself (M8MEM before/after one M8BENCH, `M8MEM_card.txt`, `M8MEM_bed.txt`)

| | Card | Bed |
|---|---|---|
| Page-ins during the bench | 1,337 (~5.3 MB) | 1,198 |
| Page-outs | 461 | 399 |
| Locked | 1.85-1.89 MB | 1.78 MB |
| Swap in use | 6.3-6.5 MB | 6.0 MB |
| Free | 0 | 0 |

Bed memory matches the card within ~10%. **1.8 MB of 5 MB is locked**: the largest RAM lever found; holders
not yet identified.

## Port census findings

- Bench (112 s): XT-CF data ~7 M accesses (5 MB in, 1.8 MB out: paging) ~40 s of bus at card prices; Mach8
  pixel transfer 1.34 M writes ~10 s; engine and FIFO status reads ~76 k ~0.4 s: polling is not where the
  bench's time goes.
- Idle desktop, 60 s: T130B at 340h polled ~110 k times a minute (34Ch, 349h), ~1% of bus time; likely
  Windows' auto-insert check on the SCSI drives. Retrace (3DAh, 3.5 M) and DMA counter (port 0, 2.3 M) polling
  is boot-time only.

Tools: `tools/m8mem/M8MEM.EXE` (VMM counters, `M8MEM <label>`), `MEMBENCH.BAT`.

## SCSI polling: a bed artefact, fixed (12-01 late)

SCSI command log (`IO_CENSUS=1`): every bed CD target got TEST UNIT READY + REQUEST SENSE about once a second,
with or without the V9x agent (agent delayed by `V9XDELAY.BAT`: 92-98 per target per ~99 s). The bed's five
86Box CD-ROMs had their own Enum entries with AutoInsertNotification=01; the card's real CDs (Yamaha, Nakamichi
LUN 0-4) have 00, and the T130 has IRQ 3 allocated on both (`decode_forced.py`). `AIN_OFF_86B.REG` set 00 on
the bed: after a reboot, 0 TURs since. T130.MPD waits for each command with a 500 Hz SCSIPORT timer
(RequestTimerCall 0x7D0 us, HwTimer 0x10857), which is why each poll cost ~330 port accesses.
