# DirectDraw samples on the Mach8 bed, with pictures, 2026-11-15

Bed `vm_5160_mcp`, boot 236, 800x600x16 desktop, driver `33b1104` (8 bpp full screen from a 16 bpp
desktop, 8 bpp shadow freed on return). DX 6.1 SDK binaries (`references/dx61samples/ddraw/bin`),
`.bmp`/`.wav` from `src\<sample>` beside each. `tools\m8cardscripts\sample.ps1`, 25 s, picture,
census, Alt+F4. Pictures from 86Box's automation socket (`tools\bed_shot.ps1`; bed started with
`tools\bed_launch.ps1 -Automation 9890`): the agent's own screenshot fails at 16 bpp.

| sample | picture | reading |
|---|---|---|
| wormhole | tunnel, 640x480x8 full screen | **works** (11-14: page fault, no 8 bpp mode) |
| switcher | 640x480 full screen, text and ball | **works** |
| font | windowed, text drawn | works |
| stretch | windowed, donut drawn | works; white is the window past the image |
| memtime | windowed, waiting for "Time All" | not exercised (needs a menu click) |
| mosquito, ddovrly | "needs overlays" box | fail cleanly, as required |
| flip2d | 800x600, black, hourglass | **nothing drawn after 25 s**: open |
| donuts | 640x480 window, black, hourglass | **nothing drawn after 25 s**: open (loads 12 .wav: DirectSound or load time) |
| fswindow | 640x480, white, dialog frame with an empty grey body | **dialog controls not drawn**; did not close on Alt+F4 (as 11-14): open |

Agent answered after every sample; desktop clean at the end (`desktop_after.png`), fswindow's
taskbar entry left.

Next: flip2d first (no sound, no input), then fswindow (GDI over an exclusive 8 bpp mode), then
donuts with sound off.

## fswindow cause (2026-12-02, bed vm_5160_dbg, M8X49)

Re-run: 640x480x16 flip chain; F1 dialog area shows black, the bouncing ball is clipped at the dialog's edge
(the clipper is right), a Tab afterwards draws the focus rectangle and it stays. fswindow takes the "GDI
hardware" branch: FlipToGDISurface, then each frame `Blt(front, back)` clipped to its own window.

Cause, read from `drivers/mach8_display/src/m8dd32.c` `m8dd_blt16_do`: a Blt to the shown buffer first calls
`m8dd_ready_all(dk)`, which writes that buffer's pending description (a colour fill and boxes, never written to
RAM by the fast Flip) into RAM. GDI drew the dialog into that RAM (fb16 page 0, `deBitsSelector` = `msel`)
before, so the write covers it. GDI drawing invalidates only the card's state (`gdi_lin` check in Flip), never
the buffer's description. Later GDI drawing survives because the buffer is then fully written.

Fix options, not built: (a) a HAL FlipToGDISurface callback (`DDHAL_CB32_FLIPTOGDISURFACE`, none today) that
writes page 0 out and drops its description - covers the body, not a frame painted before the call;
(b) M8DD32 keeps page 0's pending description (colour, boxes) in shared memory and fb16's deBeginAccess writes
it out itself before GDI's first draw (a flag alone is too late: M8DD32 acts only at its next call) - covers all,
keeps the fast Flip; recommended; (c) materialise page 0 at each Flip to it - simplest, loses the
fast Flip on every other frame. Owner to choose.

## Fix (b) built (2026-12-02, bed)

Owner chose (b). The descriptions now live in dd16.c's shared block (m8.h `M8_DDDESC`); fb16's deBeginAccess
writes the colour into RAM over GDI's rectangle, outside the boxes RAM holds, and adds the rectangle as a box
(the whole buffer once the boxes run out). Bed: the F1 dialog draws in full over the running animation; M8BENCH
pixels match `bed_x48_1` in all 36 tests. Card (boot 554, `card_x14b`, untraced build) vs `card_x45i_1,2`: pixels same in all 36, geomean 0.968; the moved tests are today's noise ones (mem_to_mem slow mode 79, text_sys 1.30, bmp_card/bmp_large within 12%). Desktop icons came back after quit
(slow repaint on the bed, not a fault).

## Foxbear (2026-12-02, bed, `FOXBEAR.EXE -S`, 640x480x8)

Stayed on its loading screen ~6 min; Esc returned to the desktop cleanly. M8DD run record: 10 flips,
1,143 Lock/Unlock, 3,627 Blts, unlock gaps 345 s: the art load is Lock-bound and slow on the bed, not a
frozen flip. The loading screen showed yellow and blue bands and a black square where the hourglass had
been; not judged against a reference. Next: the same run on the card, owner watching, then the bands.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **X18 + X31 flip2d Lock read-back and GetDC rows** *card trip* (#58) - 28 of 55 Locks read back. X31 not reproduced 12-02: bed flip2d counter advances (frame 92 -> 100), bed flips 8 bpp (model `26fd9ec4c`). `M8EPOCH.EXE 30`, owner present.
