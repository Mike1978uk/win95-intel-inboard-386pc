# Disk and folder timing tools (`XTSECT`, `SGTEST`, `DRVTIME`, `EXPTIME`, `GAPS`)

| Tool | Measures |
|---|---|
| `XTSECT` | cost per disk command, read only |
| `SGTEST` | large disk requests: bytes right, and KB/s |
| `DRVTIME` | how long each drive takes to answer |
| `EXPTIME` | how long Explorer takes to open and scroll a folder |
| `GAPS` | how long Windows is frozen while something else runs |
| `RDTIME` | reading a file in small, large, scattered and cached pieces |
| `CFCHECK` | whether single writes ever stall |

## XTSECT.EXE - per-command cost of the disk driver (#57)

Used on the 5160 ([example output](../../docs/captures/2026-11-06_noagent/XTSECT.TXT)). Times absolute sector reads through Windows 95's INT 25h service
(VWIN32), which reaches the disk through IOS and the miniport, so two driver builds can be
compared by their cost per command. **Read only: it never writes a sector.**

```
XTSECT <label> [drive] [count] [start] [stride]
```

Defaults: drive C, 500 reads per pass, from logical sector 20000, 37 sectors apart (at least 16).
Each of three passes reads its own range one sector at a time, then eight at a time. Appends to
`C:\XTSECT.TXT`. A line marked `(cached?)` came back faster than 512 bytes can cross the bus
(~2 ms a sector) and does not measure the driver.

Used by `docs/xtcf_taskfile_switches_2026_11_04.md`.

Build (Ubuntu `gcc-mingw-w64-i686`):

```
i686-w64-mingw32-gcc -Os -Wall -Wextra -march=i386 -mno-sse -ffreestanding -fno-builtin \
  -fno-tree-loop-distribute-patterns -fno-stack-protector -fno-asynchronous-unwind-tables \
  -nostdlib -o XTSECT.EXE xtsect.c \
  -Wl,--entry=_entry,--subsystem,console:4.0,--major-os-version,4,--minor-os-version,0,--major-image-version,1,--file-alignment,512,--section-alignment,4096,--disable-dynamicbase,--disable-nxcompat,--disable-reloc-section \
  -lkernel32 -luser32 -lgcc
```

`-march=i386` matters: MinGW's default i686 code uses CMOV, which the 486BL3 does not have.

## SGTEST.EXE - are large disk requests correct, and how fast (#57)

For a driver built with scatter/gather (`-SpcSg`). Writes a file whose every word depends on its
position, then reads it back direct (`FILE_FLAG_NO_BUFFERING`) in 4 KB and 64 KB requests and into
buffers 1, 512 and 2047 bytes off a page, and once through the cache, checking every byte. Prints
KB/s, the slowest read and how many took over half a second.

```
SGTEST <file> [MB] [pairs] [keep|check]
```

`pairs` writes a pattern with `FA 01` every 256 bytes, where a T130B can lose a byte
([why](../../docs/captures/2026-12-31_lost_byte/README.md)). `keep` leaves the file; `check` only reads one left by `keep`, so a restart can come between them.
Exit 0 pass, 1 wrong bytes, 2 could not run. Appends to `C:\WINDOWS\TEMP\SGTEST.TXT`. Built as above,
from `sgtest.c`.

## DRVTIME.EXE - how long each drive takes to answer, and to read a file

`DRVTIME` looks at every drive from C: twice, as Explorer does. `DRVTIME <file> [KB]` reads it past the
cache in 32 KB pieces and prints KB/s, the slowest read and a checksum. Built as above, from `drvtime.c`.

## EXPTIME.EXE - how long Explorer takes to open and scroll a folder

`EXPTIME /n,/e,C:\WINDOWS\SYSTEM` opens it, times the window and the list filling, pages to the end twice
and closes it. The second pass has its files read already. Then it draws one page five times and pages once with
drawing off, which leaves the list's own work. `-v s|l|d` picks small icons, list or details. Built as above, from `exptime.c`, plus `-lgdi32`.
With a profiling build of the Mach8 driver (`build.ps1 -Prof`) it also prints the driver's share of a page.

## GAPS.EXE - how long is Windows frozen

```
GAPS <seconds> <report file>
```

Reads Windows' clock without pause and notes every gap over 100 ms: time in which no program ran. Start it beside the thing under test. A driver that waits
inside itself shows as long gaps; a program that waits for a slow drive does not. Some gaps of 100-500 ms are normal while other programs work.
Below that it counts the stops of 2 ms and more by length, by the performance counter.
The build line is at the top of `gaps.c`. Used for the [slow-drive tests](../../docs/captures/2026-12-28_tmcx_slow_drives/README.md).

## CFCHECK.EXE - do writes ever stall

`CFCHECK <new file> [MB]` writes a new file and then 512 scattered 4 KB pieces in it, past the cache, and prints how long the writes took and
the eight longest. It refuses a file that exists and deletes its own. Built as above, from `cfcheck.c`.
[Result on the 5160](../../docs/captures/2026-12-29_cf_writes/README.md).
