# BLCPU.SYS in the bed (2026-12-28)

`tools/blcpu/BLCPU.SYS` (625 bytes, sha256
`c0b5d20558bddf61b9f84c1e063dc012162b3e8f91f020b969be2e380fb91030`; `BLCPU.ASM` assembles to
the same bytes) in `vm_jemm`, a fresh copy of `vm_5160_now/default`. `CALL C:\CTCHIP\CPUSET.BAT`
remarked out in `AUTOEXEC.BAT` for every run, so only the driver sets the CPU. Not run on the
real machine.

"Wanted" registers: 1000h:0=92, 1000h:1=8C, 1001h:0=FF, 1001h:1=03, 1001h:4=F0, 1002h:3=03.
Values read with `C:\CTCHIP\CPUSHOW.BAT` (full pages in `r*_cpushow.txt`).

| Run | Expected | Seen |
|---|---|---|
| 1. After `HIMEM.SYS`, no EMM386 | `cache on, clock 2x`; wanted registers; `MEM /C` without BLCPU | As expected: `BLCPU: cache on, clock 2x`, all six values, BLCPU not listed (`r1_boot.png`, `r1_cpushow_*.png`, `r1_mem_top.png`) |
| 2. Same, then `EMM386.EXE NOEMS X=C000-DFFF` | Message, EMM386 loads, Windows reaches the desktop | As expected: message, EMM386 in `MEM /C` (BLCPU not listed), desktop at 800x600 with the clock dialog (`r2_boot.png`, `r2_mem_top.png`, `r2_win_boot.png`, `r2_win_desktop.png`) |
| 2, CPUSHOW under EMM386 | 00, proving nothing | **Differs:** all six wanted values (`r2_cpushow_*.png`) |
| 3. BLCPU after the EMM386 line | `put this line above EMM386.EXE, nothing changed` | As expected; CPUSHOW reads 00 in all six, clock `1:1` (`r3_*`) |
| 4. Left Shift held during `CONFIG.SYS` | `skipped` | `BLCPU: skipped (Shift held)`; BIOS flag byte 40:17 = `02`; CPUSHOW 00, `1:1` (`r4_*`). Key sent through 86Box automation, not a real keyboard |
| 5. CPU set to `i386dx`, 33 MHz | `not a Blue Lightning CPU, nothing changed`; DOS starts | As expected; DOS prompt and `VER` work (`r5_*`). A plain 486DX is not offered for this machine type, so it was not tried |

Run 2 shows that CPUSHOW under EMM386 does return the registers when they were set
beforehand. The 00 readings in `../2026-12-28_jemm_bed/` were therefore probably the real
contents: CPUSET had failed and nothing had set them. Inside Windows the registers were not
read.

The bed cannot show what these settings do for speed.

`vm_jemm` is left with its original `86box.cfg`, `CONFIG.SYS` and `AUTOEXEC.BAT`;
`C:\BLCPU.SYS` stays in the image.
