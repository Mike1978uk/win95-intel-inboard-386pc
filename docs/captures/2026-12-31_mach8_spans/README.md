# Mach8 driver at 16-bit colour: shapes and flood fill - 2026-12-31

At 16-bit colour Windows draws in RAM and our driver sends the result to the card. Fewer pixels sent is faster, because the bus is
the slow part. Drivers `M8X62` to `M8X64`, 800x600x16, on the 5160 (starts 838 to 840).

| Test (`M8BENCH`, a second) | Before (`M8X61`) | Now (`M8X64`) | |
|---|---|---|---|
| polygon | 7.8 | 13.8 | 1.8x |
| ellipse | 9.4 | 20.6 | 2.2x |
| flood fill | 1.5 | 7.5 to 7.7 | 5x |

The other tests stay within their usual spread, and all 36 give the same picture as before ([runs](bench_5160.txt)).

| Pixels sent (`M8X4`) | Before | Now |
|---|---|---|
| polygon, plain colour | 13,708 (bed) | 7,136 |
| ellipse, plain colour | 14,944 (bed) | 5,568 |
| polygon, dithered from two colours | not measured | 0 |
| flood fill of 160x160 | 129,924 | 0 |

At the end of the run the card's picture equals the one in RAM: 0 pixels differ ([log](m8x4_5160.txt)).

## What changed

- **Shapes:** Windows opens a polygon or ellipse once and sends its rows inside. The rows are now drawn by the card's engine there too.
- **Two-colour dithers:** a colour made from two palette colours goes as an engine pattern. A colour that needs three or more still goes as pixels.
- **Flood fill:** Windows looks for the edges by reading rows. The DIB Engine opens the whole row for a read, so the driver sent
  every row looked at: 162 rows of 800 pixels. A read now marks nothing.

## Found in 86Box

The bed drew two-colour shapes wrongly (2,530 pixels) where the 5160 is right.

- Our October fix for patterns (`c69bfbc3d`, in 86Box as #8289) was lost in upstream `f5cd25425`.
- It was also wrong: it took the high byte of each word first. ATI's test, which it came from, writes only `AAAAh` and `5555h`, so it
  cannot tell. The card takes the low byte first (`M8PATT`, 2026-10-22, and this triangle).
- Block fills had the same fault: 432 pixels wrong with six more colours ([`M8COL`](M8COL.C)), 0 on the 5160.
