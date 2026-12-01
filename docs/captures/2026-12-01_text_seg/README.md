# Mode-set code out of the locked segment (2026-12-01)

Enable, ReEnable, ValidateMode, the GDIINFO fill, the mode read and the INT 2Fh hook moved from `_TEXT` to
`M8DD_TEXT`; what they call in `_TEXT` became `__far`. Release `_TEXT` 0x10589 -> 0xF669 (2.4 KB free); the trace build links again (it was
1,433 bytes over at `7488946`, so `tools/m8_cycle.ps1` could not run).

| Run | Pixels | Geomean B/A |
|---|---|---|
| Bed `lk_seg1` vs `lk_head1` (I/O-priced bed) | same | 1.048 (text tests swing either way: start-up paging) |
| Card `card_seg1` vs `card_fp1,2` | same | 1.042 |
| Card `card_seg2` vs `card_fp1,2` | same | 1.008 |

**Correction (same day):** no RAM is saved. `M8DD_TEXT` is a FIXED segment like `_TEXT` (`wdump`: segment 2
`CODE | FIXED`), and Windows page-locks a DLL's fixed segments; the commit message's "out of the locked
segment" is wrong. What the move gives is room in `_TEXT` and a trace build that links. Card left on `M8SEG.DRV`.
