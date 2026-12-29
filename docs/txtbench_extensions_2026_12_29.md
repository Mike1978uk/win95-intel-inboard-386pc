# TXTBENCH extensions (D1) and the runs for C4

Built. Not run on the card or a bed; a hidden-window run on the PC finishes.
## Tests
| n | field | what |
|---|---|---|
| 1-5 | `text_sys`, `text_sys_same`, `text_fixed`, `blit`, `fill` | unchanged, first output line unchanged |
| 6 | `bitmap` | `SetDIBitsToDevice`, 300x200 8 bpp from RAM, x20 (1.2 MB) |
| 7 | `longfill` | solid brush `PatBlt`, screen width x height-20, two colours, x200 |
| 8 | `palette` | `AnimatePalette` of 236 entries, x500; 0 with `pal_entries=0` if not a palette screen |

The new figures are a second line: `<label> d1 bitmap= longfill= palette= pal_entries= ms`.
A 20-pixel strip at the bottom shows `TXTBENCH test n of 8`. The screen mode is never changed.
No PIT use (`GetTickCount`, 55 ms steps). It is 32-bit code, so `check_reg32.ps1` does not apply.

## Build and run
    cd tools\txtbench      (VC++ 4.2 from ..\MSVC420: PATH=bin, INCLUDE=include, LIB=lib)
    cl /nologo /O2 /W3 TXTBENCH.C user32.lib gdi32.lib

    Card:  C:\TXTBENCH.EXE <label>           result appended to C:\TXTBENCH.TXT
    Bed:   C:\TXTBENCH.EXE <label>_census    86Box from auto-irq9, started with IO_CENSUS=1

Runtime on the 5160, estimated: about 30 s (old tests 18 s measured 10-04, new ones about 10 s).

## Port writes
Counted by the bed, not the program: a `census` label writes C5h to port 80h around every test, as
M8BENCH does, and 86Box logs `IOC` blocks. Test n is block 2n (odd blocks are the gaps).
Writes to the card's ports per test, from the 86Box log:

    awk '/IOC total/{b++; next} $1=="IOC" && $2 ~ /([26ae]e[89]|2e[a-d]|e[ef]|3c[6-9]|1c[ef])$/ {w[b]+=$6}
         END{for(n=1;n<=8;n++) print n, w[2*n]+0}' 86box.log

A word or dword write counts once. The bed's milliseconds do not count.

## C4: what is being chosen
As written 10-10, C4 picked among ways of using both halves at once. C2 (alternate frames) and C3
(raster split) were dropped: a switch blanks the monitor for over 1 s. No memory path joins the halves.
What is left is one half per mode:

| | candidate | state |
|---|---|---|
| A | 8514 half, engine draws | the desktop driver, M8DD32, the demo scenes |
| B | VGA half, mode 13h 320x200, CPU writes | built (X1), DirectDraw only; 13.4 fps full frame |
| C | VGA half, unchained Mode X: 4 pixels a byte, start-address flips | not built (X50) |

For the driver, A has no rival: B and C give no desktop. The choice still open is the demo's.

Runs, all on the card, `M8IDLE.EXE 10 10 600` first:

1. A, per operation: `TXTBENCH.EXE c4_a` twice, plus one bed `c4_a_census` for the port writes.
2. B: `M8DDB.EXE modex c4_b` twice (`mx_fill`, `mx_frame`, `mx_flip`).
3. A against B on equal pixels: bytes per second from `bitmap` (1.2 MB / ms) and from `mx_frame`
   (64,000 x fps); fills from `longfill` and `mx_fill`.
4. C: needs X50 first; then the same `mx_*` set. Until then A against B cannot settle a flat-shaded
   demo, because C's 4-pixels-a-byte fill is the only VGA case that could beat the engine.

Known already: a VGA write is about 1.07 us, an 8514 port word 7.64 us
(`docs/captures/2026-11-06_probes/README.md`).
