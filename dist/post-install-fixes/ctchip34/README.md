# Blue Lightning CPU setup at boot (`CPUSET.BAT`)

Sets the Inboard's Blue Lightning CPU to its 2x clock with the cache on, every time the machine boots.
Without it Windows 95 runs at half clock speed with nothing cached.

**Made by:** `CTCHIP34.EXE` and `IBM486.CFG`: third-party, unchanged. `CPUSET.BAT` and `CPUCHK.COM` are ours.
**Status:** Confirmed on the real 5160 (closed issue #9, 2026-08-25). `CPUSET.BAT` is the file the 5160 runs (2026-12-27). `CPUCHK.COM` tested 2026-11-19.

## Install

1. Copy `CTCHIP34.EXE`, `IBM486.CFG`, `CPUSET.BAT` and `CPUCHK.COM` into `C:\CTCHIP`.
2. Add the line `CALL C:\CTCHIP\CPUSET.BAT` to `AUTOEXEC.BAT` (the project's is
   `tools/bootmenu/AUTOEXEC.BAT`).
3. Restart, then run `C:\CTCHIP\CPUCHK.COM` from DOS once. It prints `CPU OK: 2x, L1 on, 1-16 MB cached`.

Notes: run it from real-mode DOS, not a Windows DOS box.

## Remove

1. Delete the `CALL C:\CTCHIP\CPUSET.BAT` line from `AUTOEXEC.BAT` and restart. The CPU then runs as at
   power-on, at half clock speed. (Not tested.)

## The files

Held here because `CPUSET.BAT` is useless without the tool it calls, and the
tool lived only in one Downloads folder. Restoring an older card image now
costs a file copy, not the CPU configuration.

| File | |
|---|---|
| `CTCHIP34.EXE` | the register editor, 61,762 bytes, md5 `309464710e1b3a7a58d11ce6e9776586` |
| `IBM486.CFG` | its register map for this CPU — `486DLC3 (oder 486SLC2) IBMs Blue Lightning`, dated 1993-12-07; md5 `3a816b519479b7323877e61532ae3118` as downloaded (LF), `d491140bc7b2c9e4b6112339148d9236` in a Windows checkout |
| `CPUSET.BAT` | this project's applied set, as on the 5160 2026-12-27, md5 `998e43bc691576a17ebfee23caf335ee` |
| `CPUCHK.ASM` | source for the check |
| `CPUCHK.COM` | checks the settings, run by hand, 270 bytes, md5 `1588a17de770bd2aac1612fbd554a487` |

## Provenance

`CPU_Register_Control_Apps.rar`, attached by **feipoa** to
*"Register settings for various CPUs"*,
<https://www.vogons.org/viewtopic.php?t=45756>. Not this project's work.

## Why this and not `REVTO486.SYS`

The Inboard's accelerator is an **IBM Blue Lightning BL3**, so Cyrix tools do
not apply — `CXID.EXE` returns errorlevel 255 on anything that is not a
Cx486DRx/SRx. The obvious alternative, `REVTO486.SYS`, is a `CONFIG.SYS`
resident that halts under Windows 95.

`CTCHIP34` is a real-mode EXE that runs from `AUTOEXEC.BAT` and exits, so it
sets the same silicon without a resident driver. That is what closed #9 on
2026-08-25, confirmed on the real 5160.

## The applied set

```
1000h:0 = 92    1000h:1 = 8C    1001h:0 = FF    1001h:1 = 03    1001h:4 = F0    1002h:3 = 03
```

The REVTO486 set read off this machine, with two changes measured on the real
5160: `1001h:4 = F0` makes 1-16 MB cacheable (Windows 95 lives there), and
`1000h:1 = 8C` clears XTOUT so the CPU does not wait for READY after every OUT
(FastDoom 1.1% faster, #40). Do not set SNP (`1000h:0` bit 3): it hangs the 5160. **Windows 95 runs at 1:1 with the cache
off and nothing cacheable until this executes**, i.e. half clock speed.

## Two traps, both paid for

- **`CTCHIP34` looks for its `.CFG` in the CURRENT directory**, not beside the
  EXE. `CPUSET.BAT` does the `CD` for this reason; without it you get
  "file not found" with the `.CFG` sitting next to the executable.
- **Never put a bare angle bracket in a `.BAT`, even inside a `REM`.**
  `COMMAND.COM` honours redirection inside a remark: an arrow in a comment
  wrote a junk file named `ONLY` and printed "File not found" on every boot
  from 2026-08-24 until it was found on 2026-09-07. The register writes were
  always fine; only the comments were wrong.

Run it from real-mode DOS, not a Windows DOS box — ports `22h`/`23h` are
V86-trapped there.

## CPUCHK.COM - the check

Run by hand from real-mode DOS; `CPUSET.BAT` does not call it. It reads the six register values `CPUSET.BAT` writes (RDMSR,
real mode) and prints one line:

- `CPU OK: 2x, L1 on, 1-16 MB cached`, or
- `CPU NOT SET: 1000h:0=xx want 92 - run C:\CTCHIP\CPUSET.BAT`, naming the
  first value that differs, with exit code 1.

`CPUSET.BAT` ends by naming `CPUSHOW.BAT`, a full register listing on the 5160 that is
not in this folder: use `CPUCHK.COM`.

Tested on the 5160 2026-11-19: "CPU OK" on a real boot, and a copy with one
wanted value changed reported the mismatch with exit code 1.

Copy `CPUCHK.COM` to `C:\CTCHIP` beside `CPUSET.BAT`.
