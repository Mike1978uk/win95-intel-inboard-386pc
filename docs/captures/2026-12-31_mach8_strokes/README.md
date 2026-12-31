# Mach8 short strokes: why the 12-29 check failed - 2026-12-31

The third Mach8 fix for 86Box makes `EXT_SHORT_STROKE` follow the direction setting (LINEDRAW_OPT bit 3). On 12-29 its check
(`M8SSV4`, 36 cases) did not match the real card. **The fix is right; the test order was wrong.**

`M8SSV4` never sets the line slope registers (92E8h, 8AE8h, 8EE8h). On the 5160 it ran on its own after a DOS start. On 12-29 it ran
straight after `M8A2`, which leaves a slope behind (AXSTP +10, DIASTP -30), and with bit 3 clear the model's strokes follow it.

Against the card (`../2026-12-02_d3_ssv4/5160_M8SSV4.BIN`), bed `vm_6695_w2`, `mach8_vga_isa`:

| 86Box | Run before it | Bit 3 clear | Bit 3 set |
|---|---|---|---|
| base `7ab894126` | nothing | 5 of 18 | 18 of 18 |
| `mach8-graphics-ultra` | nothing | **18 of 18** | 18 of 18 |
| same | `M8LINE` | 18 of 18 | 18 of 18 |
| same | `M8LINE M8POLY M8PL2 M8LOPT M8LEND M8PF` | 18 of 18 | 18 of 18 |
| same | `M8A2` | 1 of 18 | 18 of 18 |

The last row is byte for byte the 12-29 result.

Not measured: what the real card draws with bit 3 clear and a slope left behind.
The fix also reaches the Mach32 and the 8514/ULTRA add-on. The guide that describes the setting is the Mach32's; neither card has been measured.

Compare: `python tools/m8seq/m8ssv4_cmp.py <file.BIN> ...`
