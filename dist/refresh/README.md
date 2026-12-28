# Slower DRAM refresh, more free bus (`REFR64.COM`)

Makes the memory refresh timer fire less often, so the bus is free for other work more of the time.

**Made by:** Ours.
**Status:** Measured on the real 5160 (see below).

## Requirements

- An XT-class PC, where DMA channel 0 and timer channel 1 refresh the memory. Tried only on an IBM 5160 with an
  Intel Inboard 386/PC. Do not run it on an AT-class or later PC: not tried.

## Install

1. Copy `REFR64.COM` to `C:\`.
2. Add the line `C:\REFR64.COM` to `AUTOEXEC.BAT`, before Windows starts (the project's example is
   `tools/bootmenu/AUTOEXEC.BAT`).
3. Restart.

## Files

| File | md5 |
|---|---|
| `REFR64.COM` | `760e4a8b5c96d6d8415abeacf6a6d6a3` |
| `REFR18.COM` | `4e3e1ea3114e8aa8d1947813a5fee2ac` |

## Remove

1. Delete the `C:\REFR64.COM` line from `AUTOEXEC.BAT` and restart. (Not tested.)
2. Or run `REFR18.COM`, which puts IBM's value back.

Sets PIT channel 1 (DRAM refresh) to mode 2, divisor 64 (53.6 us between refreshes; IBM's is 18,
15.08 us). The Inboard refreshes every bank on the XT's DMA refresh cycle, so each refresh holds the
bus; fewer of them leave it free for everything else. `REFR18.COM` puts IBM's value back.

Run it from `AUTOEXEC.BAT` before Windows (see `tools/bootmenu/AUTOEXEC.BAT`). Windows does not
reprogram channel 1 (checked in the emulator, not yet on the 5160). Source: `tools/refresh/REFR64.ASM`, `REFR18.ASM` (13 bytes each; the
assemble command is not recorded).

Measured on the real 5160: 3-6% faster bus transfers; dword VGA writes 1.98 -> 1.86 us/byte; a cold
soak clean; a warm soak from a clean boot clean (2026-10-10), and floppy format and compare at divisor
64 clean (2026-10-11). Your DRAM may need refresh more often than ours - if anything misbehaves,
use REFR18. Details: `docs/mach8_card_coverage.md`, "DRAM refresh"; issue #33.
