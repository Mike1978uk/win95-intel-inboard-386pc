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

## Fix attempt: limit from the records' box (uncommitted `m8_fb16_scan_box`) - fails

Driver M8DISP.DRV 93,552 B, md5 43e00517 (build 21:59:46), installed as `M8X49.DRV`, md5 checked on read-back.
M8X4D (`M8X4D_fix.TXT`): polygon and ellipse still send 0 pixels; FB16CHK before repaint **22,978 differ**
in 481,24 - 662,240, the same as before the change. Fill control 7,680 px, unchanged. M8BENCH not run.
So a wrong `m8_fb16_lim` is not the whole cause: marking happens only in `m8_fb16_begin` (DIB BeginAccess),
and the limit only narrows what that marks. Next: count `m8_fb16_begin` calls, with their rectangles and
`m8_fb16_depth`, between BEGINNSCAN and ENDNSCAN. If the DIB Engine opens access once at BEGINNSCAN
(while `lim_on` is 0) or not at all, the bracket must be marked and sent at ENDNSCAN from the records' box.

## Measured: what the bracket does (diagnostic build, not kept; `M8X4G_diag.TXT`)

| call | depth | ndirty | note |
|---|---|---|---|
| Output 80 (BEGINNSCAN) | 0 -> 1 | 0 -> 1 | its BeginAccess asks for 0,0-7FFF,7FFF; `+ 1` wraps right/bottom to -32768: an empty entry |
| Output 5 (POLYSCANLINE) x6 (polygon), x4 (ellipse) | 1 -> 1 | 1 -> 1 | no BeginAccess inside: nothing marked |
| EndAccess | 1 -> 0 | 1 | sel == msel; flushes the one empty entry, so nothing is sent |
| Output 81 (ENDNSCAN) | 1 -> 0 | 1 -> 0 | |

## Fix: mark the spans inside the bracket - passes

`m8_fb16_output`: a scanline list on the screen while an access is open (depth > 0) is drawn by the DIB Engine,
then its spans' box, clipped to the screen, is added to the dirty list (`m8_fb16_scan_mark`); the bracket's
EndAccess sends it. Build M8DISP.DRV 93,648 B, md5 33682374 97dc98c6 20ede7c9 1727de07 (also carries an
unrelated comment-only change in m8hw.c).
- M8X4 (`M8X4G_fix.TXT`): polygon 1 send 13,708 px, ellipse 1 send 14,944 px; FB16CHK before the repaint
  **0 differ**, 2 s later 0; fill control 7,680 px, unchanged.
- M8BENCH `x52h` vs `bed_after8d` (`bench_vs_after8d.txt`): pixels same in all 36; FB16CHK after it 0.
  polygon 0.48x and ellipse 0.45x on the bed: they now send their box, where before they sent nothing.
  Bed speeds do not rank; the card decides.
- Lever left: inside the bracket the box goes as pixels. In one colour, spans by the engine plus cut edge
  pieces (as `m8_fb16_scan_sent`) would send far less; the records would have to be kept until ENDNSCAN.
