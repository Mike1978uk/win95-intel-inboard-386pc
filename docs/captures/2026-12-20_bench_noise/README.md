# 2026-12-20: bench noise is M8FINE; the 16 bpp read-back is the disk

Card, 800x600x16, M8BENCH through `tools/m8_card_cycle.ps1 -BenchOnly`, each batch after `M8IDLE`.

## Bench noise

| batch | driver | M8FINE | `mem_to_mem` ops/s | `cursor_move` ops/s | file |
|---|---|---|---|---|---|
| `card_noise3_1..3` | `m8x52` | running | 67.6 / 64.2 / 247.3 | 271 / 343 / 349 | `bench_noise3.txt` |
| `card_nofine_1..3` | `m8x52` | stopped | 269.7 / 237.0 / 256.9 | 1,210 / 1,281 / 1,285 | `bench_nofine.txt` |
| `card_x53_1..3` | `m8x53` (activity stamps) | running | 268.2 / 279.7 / 269.3 | 1,248 / 1,102 / 1,223 | `bench_x53.txt` |

`mem_to_mem` draws into memory bitmaps and `cursor_move` only moves the pointer, so the screen stays still and
the driver let M8FINE refine (25 ms of sends a call) during them. The driver now counts every blit, output, pixel
call and pointer move as activity (`m8_fb16_drawn`), not only screen drawing. Pixels same in all 36 tests.
`m8x54` is `m8x53` with an unused read-back path removed (below), built from the commit (`bench_x54.txt`).
`m8x55` adds text, DIB and stretch entries (retro 12-20 W5): against `m8x54` geomean 0.995, pixels same
(`bench_x55.txt`); published.

## Full-screen read-back at 16 bpp (X54)

`SHOT time` (`tools/winlist/shot.c`) times the BitBlt alone, no file: 24 bpp DIB section 7.3, 6.2, 4.0, 3.4,
3.8 s; 16 bpp (5-6-5, no conversion) 4.7, 3.4, 0.9 s. A 1.4 MB copy on the card's disk takes 14.9 s. The 16 s
measured earlier was mostly the BMP write; what is left falls on repeats, as paging of the 1-1.4 MB DIB section
does, and is the same with no conversion. A 24 bpp conversion in the driver's BitBlt gave no speed-up: GDI hands
a DIB-section destination to the DIB Engine, so it was removed. The agent's screenshot helper would need to read
the screen in strips (small DIBs) and send them without a file; that is the agent's code, not this repo's.
