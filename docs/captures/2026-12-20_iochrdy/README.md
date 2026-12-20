# #43: what a held bus costs (2026-12-20)

## Already measured on the 5160

- A card's wait states show as the per-bus-cycle term, with the Inboard's fixed term the same for every card
  (`docs/isa_memory_vs_io_2026_09_20.md`): memory reads 1.978 us/cycle (XT-CF ROM), 2.901 (floppy ROM),
  3.805 (Mach8 video RAM). Mach8 video RAM costs ~1.83 us more per byte than the fastest window.
- The Mach8's I/O ports add nothing at idle: 5.690 us/byte against 5.696 for an undecoded port
  (`docs/mach8_card_coverage.md`, 2026-10-10).
- A held bus proper: with port bit A14 the Mach8 holds IOCHRDY once its command FIFO is half full, and each of
  writes 9-17 took ~20 us more, about 3.5 port writes' worth, and the writes past 16 were still dropped
  (`docs/captures/2026-10-10_m8fifo/`). Reading the FIFO count once (EXT_FIFO_STATUS) costs one port read, 5.7 us.

## Today's probe: the access count varied

`IOW278.SCR` (undecoded control port) and `IOW378.SCR` (LPT1 data register), from
`python tools/gen_iowidth_probe.py --port 278 --sizes 64,128,256,512,1024`: 15 timed `rep outs` runs per port,
byte, word and dword at 64-1024 bytes, interrupts off, PIT latched either side. Results at `d 1000 l 1e`,
15 little-endian tick counts (0.8381 us each) in the order size x (b, w, d).

Run in plain DOS, not a Windows DOS box (Windows traps the ports): `DEBUG < IOW278.SCR > IOW278.OUT`.

What it answers: if time = a + n x c at every width, a fixed per-run cost shows as the intercept a and the
per-access cost as c. A bus that stays fast for short bursts and slows on long ones (refresh, a buffer
filling) shows as curvature. 86Box models neither, so the card is the only source.

## Result, 2026-12-20 (DOS boot, DOS agent detached job, interrupts off)

| width | us per byte | us per access | intercept |
|---|---|---|---|
| byte (`outsb`) | 2.750 | 2.750 | ~10 us |
| word (`outsw`) | 1.916 | 3.832 | ~9 us |
| dword (`outsd`) | 1.491 | 5.966 | ~10 us |

Ports 278h and 378h agree to 0.1%. Every width is a straight line from 64 to 1024 bytes (largest miss 2.7 ticks):
no cost per run beyond the ~10 us of reading the timer, and no slowdown on long bursts. Each extra 8-bit bus
cycle costs 1.07 us, five clocks of the 4.77 MHz bus (four plus the XT's built-in I/O wait state); the rest of an
access, ~1.68 us, is the Inboard's. A card that holds IOCHRDY adds to the per-cycle term only: the Mach8's FIFO
wait (A14) measured about 3.5 port writes per held write, and that ratio stands.

## The timer correction (applies to earlier probes)

The IBM BIOS leaves PIT channel 0 in mode 3, where the count falls by 2 per input clock; Watt-32 (inside the DOS
agent) sets mode 2, where it falls by 1. Measured here (`PITMODE.SCR`, counts summed over one BIOS tick): mode 3
131,072, mode 2 65,536. The same port probe in mode 3 (`IOW278M3.OUT`) reads exactly double: 5.500 us/B against
2.750, which is the 09-20 figure (5.695 us/B). So **every PIT-timed probe run in plain DOS, converted at
0.838 us a count, reports twice the real time**. Ratios between such runs stand; absolute times halve. Runs made
under the DOS agent (mode 2) are right. Every PIT probe now has to say which mode it ran in, or set it.
