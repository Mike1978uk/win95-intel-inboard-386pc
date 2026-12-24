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
