# Explorer page, display driver's share (emulator, 2026-12-24)

`EXPTIME /n,/e,C:\WINDOWS\SYSTEM` on bed `vm_5160_mcp`, 800x600, 16-bit colour, with a profiling build of the
Mach8 driver (`build.ps1 -Prof -ExtraCflags @('-os')`; without `-os` it does not fit its 64 KB segment).

One page, 27 files, drawn again unchanged:

| Part | Calls | ms |
|---|---|---|
| Whole page | | 2,038 |
| Display driver | | 1,451 |
| - text (ExtTextOut) | 108 | 922 |
| - icons (DibToDevice) | 36 | 463 |
| - BitBlt | 13 | 63 |
| of the driver's time: checking and sending to the card (part 45) | 120 | 858 |

Part 45 lies inside the calls above it. A first run without part 45 gave 2,029 ms and 1,425 ms.
The 5160 took 1,735 ms for the same redraw; its split is not measured yet, and the emulator prices port
writes wrongly, so the split has to be repeated there. Output: `bed_run2.txt`.

The next build of `EXPTIME` also reads the driver's counters: 144 sends and 52,352 pixels to the card for each redraw,
although the finished page is identical. Likely reading, not proven: the background is drawn and sent, then the
text or icon over it is drawn and sent, so each piece changes twice and the "nothing changed" check cannot help.
Idea to test: hold the sends until an item is finished. Cost to settle first: when to let the last one go,
without a timer polling the bus.

## On the 5160 (start 782, same driver build, two runs)

| Part of one redraw, page unchanged | Run 1 ms | Run 2 ms |
|---|---|---|
| Whole page | 2,448 | 2,180 |
| Display driver | 1,757 | 1,752 |
| - text, 108 calls | 1,049 | 1,073 |
| - icons, 27 calls | 262 | 311 |
| - BitBlt, 1 call | 445 | 367 |
| of the driver's time: checking and sending (part 45) | 879 | 834 |

262-286 sends and 65,949-75,626 pixels a redraw. The split matches the emulator's. So about half the driver's time is
sending and checking, the rest drawing in RAM. The earlier 1,735 ms was the normal driver; this build is compiled for size and
timed, so compare splits, not totals. Output: `5160_runs.txt`.

The restart into this build ended in a blue screen on the way down: fatal exception 0D at 033F:000004F8, after the agent's own
`reboot`. The next start with the same driver was normal. Restart the 5160 with `tools/m8cardscripts/card_restart.ps1`.

## Tried and dropped: holding large blank fills (emulator)

A trial build held fills of 32,768 pixels or more until the drawing over them was done, sending what was drawn every 4 ticks.

| Driver, same compiler flags | ms a redraw | Pixels sent |
|---|---|---|
| Unchanged | 1,934 | 54,675 |
| Holding | 2,620 | 138,844 |

Worse. Likely because what goes out every 4 ticks is one box around everything drawn, with blank parts still in it.

Correction to the reading above: ~70,000 pixels are ~70,000 bytes, about 130 ms at the measured 1.9 us a byte, not the
~850 ms of part 45. The rest is overhead: 262-286 sends a redraw, so about 2.5 ms each. Next: time the
parts of one small send (one-colour scan, fingerprints, pointer lift, engine set-up). Output: `bed_hold_trial.txt`.

## Where a send's time goes (emulator, timing builds, `bed_send_parts.txt`)

- One-colour scan 27 ms a page; storing the background and putting the pointer back ~125 ms; dithering rows ~160 ms
  (timer included).
- Text-sized sends (up to 20 rows, 128 pixels wide): 91 a page, 607 of the 856 ms.
- Most of that is the check for what changed: about 5,000 row checks a page.

| Trial, one run each | ms a redraw | Pixels sent |
|---|---|---|
| Timing build for comparison | 2,056 | 54,956 |
| A line of text sent as one box, not one box per changed width | 2,085 | 55,315 |
| No check on sends under 2,600 pixels | 1,820 | 226,631 |

- One box: no gain, dropped.
- No check: 235 ms less here, but 172,000 more pixels are ~330 ms on the 5160's bus, which the emulator prices at about
  half. Little or nothing left on the 5160, and the bus is busier: dropped.
- The builds use the compiler's small-code setting to fit the timers, so C code is slower in them than in the shipped driver.

Next: make the check itself cheaper. A text row is four pieces or fewer, so most of the ~150 us a row is likely the
C code around the hash, not the hash.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **Explorer scrolling is slow (owner, 12-23)** *local* - 12-24: about 70% of a repeat page in `SYSTEM` is drawing (1.7 of 2.4 s), 0.45 s the list's own work. 5160: the driver takes 1.75 of 2.2-2.4 s, 0.85 s of it checking and sending ~70,000 pixels of a page that did not change. Pixels are only ~130 ms of that; ~270 small sends at ~2.5 ms each are the cost. Holding the blank fills was worse (bed). Most of it is checking text rows for changes (bed). One box per text line: no gain; no check: 4x the pixels. Both dropped. Next: a cheaper check for short rows. -> docs/captures/2026-12-24_explorer_profile/README.md
