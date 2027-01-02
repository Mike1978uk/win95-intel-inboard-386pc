# The blue screen on restart: our Mach8 driver drew for a closed screen (2027-01-02)

`0D at 033F:000004F8`, or `:000007EA`, while Windows 95 shuts down or restarts. Seen now and then on the 5160 since December 2026.

## Cause

When Windows closes the screen it calls `Disable` in the display driver. Ours then forgot the address of its screen record, as it should.
But five of its entries still handed that empty address to Windows' drawing library, `DIBENG.DLL`, which reads through it without looking.
Anything that makes a pen, a brush or a bitmap after that point stops Windows. Normally nothing does.
[A DOS session left behind](../2027-01-02_spare_dos_session/README.md) still has a window, so now and then it does.

| Address | `DIBENG.DLL`, segment 3 | Screen |
|---|---|---|
| `033F:0783` | making a pen | [direct call](direct_call_fault.png) |
| `033F:07EA` | making a brush | [restart](restart_07ea.png) |
| `033F:04F8` | making a bitmap | [restart](restart_04f8.png) |

Found with [`SELWHO 33F`](../../../tools/selwho/selwho.c), which reads what a selector points at; the bytes are in `DIBENG.DLL` and no other system file.

## Shown

Waiting for it is slow: 2 blue screens in 29 restarts with a session left open, in 86Box. [`DRVNULL`](../../../tools/drvnull/DRVNULL.C) makes the same calls
at once, on a second copy of the driver that was never switched on and so has no screen either.

| Driver | Result |
|---|---|
| published, `EE30221E` | [stops at the first call](drvnull_published.txt), 0D in `DIBENG.DLL`, `FS=0000` |
| fixed, `470EC52F` | [all seven answered](drvnull_fixed.txt), stack right after each |

## Fix

The five entries (`thunks.asm`) answer 0 when there is no screen. Deleting an object still goes through: that path does not read the record.
They moved to the driver's second code segment, because the first had 23 bytes left.

[Bench in the bed](bench_bed.txt), 256 colours, against the published build: same pixels in all 36 tests, 0.996 times the speed.

## On the 5160

Installed as `M8X65.DRV`, commit `6a8d92c5` (start 849), then shut down and started again with it (850). [Bench](bench_5160.txt), 16-bit colour, two runs each against the published build: same pixels in all 36 tests,
0.999 times the speed. A run straight after the start had two text tests at half speed; the two after it did not.

`SetPalette` had the same fault and was fixed on its own in November (`84be69f1`). The other entries were not looked at then.
