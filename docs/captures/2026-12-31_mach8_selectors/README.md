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

## On the 5160

Installed as `M8X61.DRV` (start 837, `BOOTLOG.TXT` shows it loaded).

- `SELCHK`: [one round](fixed_5160_1.txt), then [three](fixed_5160_3_rounds.txt), all pass, the limit at 303,999 each time. In two rounds one of the four selectors after the
  driver's was gone; the old driver would have freed all four, so its owner most likely freed it.
- Seven more round trips with `M8DDMODE` alone, another program started after each of the first five: no blue screen. With the old driver it came on the next program, starts 401, 402 and 404.
  A trip takes about 54 s, and three were ended by my own time limit.
- [Bench](bench_5160.txt) against `M8X59`: same pixels in all 36 tests, 0.96 times the speed. `FB16CHK`: 0 pixels differ.
- Polygon and ellipse take twice as long. That is the 12-20 fix, which sends them to the screen: `M8X60.DRV`, which first had it, was never loaded. The bench labelled
  `card_x601` names `m8x59.drv` in its header, and nobody read it.

## Not explained

The 2026-11-15 case in 86Box where 256 colours was refused and the same blue screen came ([table](../../directdraw_raise_bsod_2026_11_15.md)), and the damaged pen of 2026-12-02.
