# X4: exact-colour copies at any offset - bed `vm_5160_dbg`, 800x600x16, 2026-12-02

`tools/fb16test/M8X4.EXE` copies a Win95-coloured panel and a gradient screen to screen at offsets that
are not a multiple of 4, and logs what each copy sends; FB16CHK then compares card and RAM.

Run 1 (driver with the flat check in `m8_fb16_copy_rect` only): FB16CHK 0 differ, but every odd-offset
flat copy still sent its rectangle (14,132-24,240 pixels), 4,4 sent 0. Cause: `m8_fb16_bitblt` only
called `m8_fb16_copy_rect` for multiples of 4, so the flat check was never reached. Gate removed.

Run 2 (gate removed, `M8X4.TXT`): every flat copy at 1,0 / 3,1 / 5,7 / 2,2 / 4,4 and the overlapping 3,1
move sends 0 pixels, one engine copy each (was 14,132-24,240 pixels); the gradient is still sent
(24,000-25,168). FB16CHK 0 differ. Card run: `card/` (one `m8_card_cycle`, then M8X4, FB16CHK, M8VBT).

Card (`card/`, label `card_x41`): M8BENCH against `card_x45i_1,card_x45i_2` pixels same in all tests,
0.971x (one run). FB16CHK 0 differ. X4 only partly on the card: flat copies at 2,2 and 4,4 are engine
copies (0 sent), but at odd x (1,0 / 3,1 / 5,7 and the 3,1 overlap) the card still sends (19,392-26,880
pixels), where the bed sent 0. Not explained yet; the card runs M8FINE (fine-dither pieces refuse a copy),
the bed does not - check first. M8VBT: BLOCKBEGIN 68.8 Hz, BLOCKEND 72.0 Hz, calls 11.0-16.6 ms (two-read
fix: shortest call 8.4 -> 11.0 ms; 72.0 Hz is one blank a call, short calls are timeslice jitter, `worklist_done.md:72`).

Cause of the odd-x sends (12-03): M8FINE had refined the desktop, and the destination's edges cut refined
32-px pieces (`m8_fb16_edge_fine`), so the copy was refused; 2,2 passed only because earlier copies had
cleared those pieces. The bed runs no M8FINE. Fix: copy anyway, then send the two cut edge pieces whole.
Card (`card_x4e`, boot 566): odd-offset flat copies 1 engine copy + 6,912-7,680 pixels (was 19,392-26,880);
FB16CHK 0 differ; M8BENCH vs `card_x45i_1,2` pixels same in 36, 0.971x (cursor_move 316 = its slow mode).

Solid fills (12-03, `card_edge`, boot 569): `m8_fb16_solid` fills and resends only cut edge pieces (was: whole
rectangle as pixels). New M8X4 case "fill odd edges" (200x120 at 501,403 over refined desktop): 7,680 pixels
(was ~26,880). FB16CHK 0; bench vs `card_x45i_1,2` pixels same in 36; geomean 0.942 from mem_to_mem 104 and
cursor_move 319 (both in their slow modes), the rest 0.96-1.07. Same build has GDI strokes off.

## X52 scanline fills (card, 12-03, `M8X52.DRV`, bench `card_x521`)

Scanline fills no longer flush their whole box when a span end cuts a fine piece: the engine fills and
only the cut pieces go out. Card: pixels same in all M8BENCH tests, FB16CHK 0, geomean 0.993 (one bench;
mem_to_mem 0.34 / cursor_move 3.48 are the known bimodal pair). M8X4 never reached the path: `Ellipse`
sent nothing before the change, and `FillRgn` goes as 80 rectangles (162 -> 160 sends, 7,552 -> 7,488
pixels). A probe that drives OS_POLYSCANLINE over fine pieces is still owed.
