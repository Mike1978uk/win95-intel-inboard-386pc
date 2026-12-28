# BLCPU.SYS - switches on the cache and 2x clock of an IBM Blue Lightning CPU from CONFIG.SYS

**Made by:** Ours. The idea of a driver in place of the batch file is the owner's (12-28). The register values come from `CPUSET.BAT`,
whose sources are [feipoa's notes](https://www.vogons.org/viewtopic.php?t=45756) and [our cache write-up](../../docs/cpu_cache_cmlr_2026_09_12.md).
**Status:** Runs on the 5160 (12-28), in place of `CPUSET.BAT` for every boot menu entry: Windows at full speed, 11,900-12,150 `SPIN` passes per
10 s. DOS checked with `BLCHECK` the same day, twice, all right. To use it: [`dist/blcpu/`](../../dist/blcpu/README.md). Also passes [five checks in 86Box](../../docs/captures/2026-12-28_blcpu_bed/README.md).

These upgrade CPUs start with the cache off and the clock at 1x. `CTCHIP34` in `AUTOEXEC.BAT` sets them, but fails once EMM386 is loaded, which
leaves the PC slow. This does it earlier, so the rest of the start-up is quicker and EMM386 can be used.

```
DEVICE=C:\WINDOWS\HIMEM.SYS
DEVICE=C:\BLCPU.SYS
DEVICE=C:\WINDOWS\EMM386.EXE ...      (if used)
```

- Keep that order. Before HIMEM the cache may upset HIMEM's memory test (reasoned, not tested); after EMM386 it cannot reach the CPU, says so
  and changes nothing.
- Hold **Shift** to skip it. It uses no memory after start-up, and changes nothing on a 386DX. Not tested: other 486-class upgrades.
- The settings are for an Inboard 386/PC: 640 KB and 1-16 MB cached, A0000-FFFFF not.

Build: `nasm -f bin -o BLCPU.SYS BLCPU.ASM`.
