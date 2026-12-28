# Cache and double clock for an IBM Blue Lightning CPU, from `CONFIG.SYS` (`BLCPU.SYS`)

**Made by:** Ours; the idea of a driver instead of a batch file is the owner's. The settings come from [feipoa's notes](https://www.vogons.org/viewtopic.php?t=45756) and
[our cache write-up](../../docs/cpu_cache_cmlr_2026_09_12.md).
**Status:** In use on the real 5160 since 2026-12-28, for Windows 95 and DOS.

IBM's Blue Lightning (486BL) upgrade CPUs start with their cache off and the clock at 1x. This switches both on early in the start-up, so the rest of it runs
faster too, and EMM386 can be used after it.

**Only for an Inboard 386/PC with 5 MB:** it caches 0-640 KB and 1-16 MB, and leaves A0000-FFFFF alone. In another PC those settings may be wrong.

## Install

1. Copy `BLCPU.SYS` to `C:\`.
2. In `CONFIG.SYS`, after HIMEM and before EMM386 if you use it:
   ```
   DEVICE=C:\WINDOWS\HIMEM.SYS
   DEVICE=C:\BLCPU.SYS
   ```
3. Take out any other program that sets the CPU, such as `CTCHIP34`, and restart. It says `BLCPU: cache on, clock 2x`.

`BLCHECK`, from plain DOS, shows the CPU's settings and whether they are right. It changes nothing. Run it only on a PC with this CPU.

It uses no memory after start-up. Hold **Shift** at start-up to skip it. On a 386DX it says so and changes nothing. Not tested: other 486-class upgrades.

## Remove

Take the line out of `CONFIG.SYS`.

| File | Bytes | md5 |
|---|---|---|
| `BLCPU.SYS` | 625 | `c7d475ebfb0775ee38c057a1ef273835` |
| `BLCHECK.COM` | 408 | `a39152db2606568e9590e2b37278ce23` |

## Tested

- The 5160, IBM 486BL3 at 2x: Windows at full speed on two starts (11,900-12,150 `SPIN` passes per 10 s, as with `CTCHIP34`). In DOS, `BLCHECK` found every
  setting right, twice in a row ([report](../../docs/captures/2026-12-28_dos_visit/README.md)). One earlier read, the same day, showed one value differently (90 for F0);
  it has not come back and is not explained.
- [Five checks in 86Box](../../docs/captures/2026-12-28_blcpu_bed/README.md): with and without EMM386, in the wrong order, skipped with Shift, and on a 386DX.

Source: [`tools/blcpu/`](../../tools/blcpu/README.md).
