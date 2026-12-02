# X4: exact-colour copies at any offset - bed `vm_5160_dbg`, 800x600x16, 2026-12-02

`tools/fb16test/M8X4.EXE` copies a Win95-coloured panel and a gradient screen to screen at offsets that
are not a multiple of 4, and logs what each copy sends; FB16CHK then compares card and RAM.

Run 1 (driver with the flat check in `m8_fb16_copy_rect` only): FB16CHK 0 differ, but every odd-offset
flat copy still sent its rectangle (14,132-24,240 pixels), 4,4 sent 0. Cause: `m8_fb16_bitblt` only
called `m8_fb16_copy_rect` for multiples of 4, so the flat check was never reached. Gate removed.

Run 2 (gate removed, `M8X4.TXT`): every flat copy at 1,0 / 3,1 / 5,7 / 2,2 / 4,4 and the overlapping 3,1
move sends 0 pixels, one engine copy each (was 14,132-24,240 pixels); the gradient is still sent
(24,000-25,168). FB16CHK 0 differ. Card run: `card/` (one `m8_card_cycle`, then M8X4, FB16CHK, M8VBT).
