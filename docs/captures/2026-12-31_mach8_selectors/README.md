# The blue screen after a full-screen program: our Mach8 driver freed other programs' memory handles (2026-12-31)

`0E at 0137:BFF9A07C`, when the next program starts after a DirectDraw program has changed the colour depth ([earlier work](../../directdraw_raise_bsod_2026_11_15.md)).

## Cause

A selector is Windows' handle on a piece of memory. The driver has three of its own, and raises the limit of two of them past 64 KB so that a small buffer can stand in for any part of the screen.

Windows' `FreeSelector` does not free one selector. It reads the limit and frees one for **every 64 KB it covers** (`KRNL386.EXE` from the 5160's Windows, segment 1, `4C7D`: `lsl`, `shr 16`, `inc`, then a loop).
So each time a 16-bit desktop came back from 256 colours, the driver also freed the selectors after its own. They belong to whoever has them, and the next program to ask for some gets a damaged list. That is where the November fault was: `AllocSelectorArray`.

- Only a change of colour depth does it. With the desktop already at 256 colours nothing is freed, which is why those runs were clean.
- It depends on what was drawn last and on who holds the next selectors, so it came and went.

## Shown

[`SELCHK`](../../../tools/selchk/SELCHK.C) holds about 1,000 selectors while `M8DDMODE` goes to 640x480x8 and back, draws something the driver needs its buffer for, and then looks for them.
Bed `vm_5160_dbg`, 800x600x16:

| Driver | Limit of the driver's selector | Freed with it | Result |
|---|---|---|---|
| before | 303,999 | **3 that belonged to the test program** | [fail](old_driver.txt) |
| fixed | 303,999 | 0 | [pass](fixed_driver.txt) |

303,999 covers five 64 KB pieces: the driver's own and the four after it. Three of those four were in use, and those three went.

The first three versions of the test passed the old driver wrongly: Windows had refused the change of depth, or nothing had been drawn through the buffer. A pass counts only if the depth changed and came back.

## Fix

`m8_sel_free` in `screen.c` sets the limit to 0 before it frees a selector.

