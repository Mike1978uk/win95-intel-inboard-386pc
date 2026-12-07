# Win95 print-to-file captures (2026-12-07, real 5160)

Stage 2 of [printing_via_pico_2026_12_07.md](../../printing_via_pico_2026_12_07.md). In-box drivers installed from
`C:\WIN95` on the card, port `FILE:`, Windows test page only. Driven over the V9x agent.

| File | Driver | Settings | Size | What it sends |
|---|---|---|---|---|
| `LJ4_TEST.PRN` | HP LaserJet 4 (PCL5) | raster graphics, 300 dpi, TrueType as graphics, A4 | 6,118 | PJL header, `&uD600` units, `&lA26` (A4). Raster only for the logo: 272 rows, `*bM` 0/2/3. Text sent as printer fonts (`(sT3` Courier, `(sT16901`) despite "TrueType as graphics" |
| `STY_TEST.PRN` | Epson Stylus COLOR ESC/P 2 | 360 dpi (default), error diffusion, A4 | 144,821 | `ESC @`, `ESC ( G`, `ESC ( U`, `ESC ( i 01` (microweave), `ESC ( C`/`( c` page; raster `ESC . 2` (TIFF mode with in-band commands): needs a proper decoder |
| `DJ_TEST.PRN` | HP DeskJet 500C Printer (PCL3) | defaults (no Paper tab on this driver) | 42,186 | 600 NULs, then `ESC E`, `&lA26` (A4), `*rU1` (one plane), `*tR300`, `*bM9`; 1,176 rows, all raster, no font commands |
| `DJC_TEST.PRN` | HP DeskJet 500C Printer | Printout: Color Graphics (driver default is Black Text), A4 | 86,985 | as above but `*rU-3` (three planes, CMY), planes sent with `*bV`, last with `*bW`; `*bS1`; mode 9 |

Findings:
- DeskJet 500C output is the simplest for the Pico: all raster, one compression mode (9), A4, no fonts.
- The LaserJet test page uses printer-resident fonts; a WordPad page in TrueType is still to be captured to see
  whether ordinary documents come out all raster.
- The Epson file matches the printer's 360 dpi but uses Epson's TIFF mode with embedded moves and colour selects.
- The 500C driver defaults to Printout "Black Text" (one plane); "Color Graphics" gives CMY.
- Not captured yet: a WordPad document on each driver.
