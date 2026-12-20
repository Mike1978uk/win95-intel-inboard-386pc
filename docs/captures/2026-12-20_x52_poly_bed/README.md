# X52 open probe: polygon and ellipse fills over fine pieces, 16 bpp, bed (2026-12-20)

Bed `vm_5160_dbg` (unpriced `86box_auto\build` exe), 800x600x16, driver built from `d4fdece3`
(M8DISP.DRV 93,232 B, md5 e57d0b89) installed as `M8X49.DRV`. Image restored from the pre-run copy after.

`tools/fb16test/M8X4.C` gains: `refine()` (escape 4D42h until a pass finds nothing, so fine pieces do not
depend on M8FINE's timing), a solid-fill control after it, then `Polygon` and `Ellipse` (NULL pen, grey
brush, odd edges) at 481-663 x 23-241. `M8X4D.TXT` is the same probe with a diagnostic-only driver
(not kept): per-style counts in `m8_fb16_output`, and FB16CHK's check run before the screen is repainted.

| case | sends | pixels | note |
|---|---|---|---|
| fill after refine (control) | 2 | 7,680 | edge path works, as on the card 12-03 |
| polygon odd edges | 0 | 0 | 6 OS_POLYSCANLINE calls; scan path (`m8_fb16_scan_sent`) never reached |
| ellipse odd edges | 0 | 0 | 4 OS_POLYSCANLINE calls; same |
| FB16CHK before repaint | - | **22,978 differ** in 481,24 - 662,240 | the same 2 s later |

**Finding: at 16 bpp, polygon and ellipse fills are drawn in RAM and never sent to the card.** The last
style seen is 81 (OS_ENDNSCAN): GDI brackets the fill in BEGINNSCAN/ENDNSCAN. Likely cause, not yet
proven: inside the bracket `m8_fb16_depth` is non-zero, so `m8_fb16_output` skips the scan path and takes
the general one, which builds its mark limit (`m8_fb16_lim`) from `lpPoints` as if they were points -
for OS_POLYSCANLINE they are records - so nothing in the shape is marked or sent. The usual FB16CHK
after M8X4 reads 0 only because M8X4 ends by repainting the whole screen.
Next: one diagnostic count of `m8_fb16_depth` on those calls, then the general path's limit from the
records' box (as `m8_scan_bound`); card check that the same happens there.
