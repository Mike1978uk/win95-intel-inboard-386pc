# More speed for the boot drive: where it is, 2026-12-31

5160, idle first (`M8IDLE`), CF card on the XT-IDE card, `XTIDEMP.MPD` `de0af89a`. One change per start of Windows, two or three runs each.

**Result: nothing left worth having in the driver, no setting kept. The next gain is in the folders: opening a file near the end of a big one takes 50-80 ms.**

## The driver

| 64 KB read | ms |
|---|---|
| Measured | 140-144 |
| Moving the data over the bus, 16 bits at a time | 126 |
| Our driver around it, estimated (128 sectors, about 18 us each) | 2 |
| Windows, the rest | about 13 |

- SET MULTIPLE (several sectors for one wait) is no use: this CF card takes one sector per block (IDENTIFY word 47 = 1, `docs/bus_optimisation_plan.md` A4).
- 32 bits at a time is not possible: the third and fourth address are another register.

## What a file call costs without the disk ([`calls.c`](calls.c))

About 0.6 ms for any small read already in the cache, 1.65 ms for 4 KB, 13.7 ms for 64 KB. The machine copies memory at about 6 MB/s (64 KB in 11.3 ms), which is
most of the larger ones.

## Two settings tried, both put back

`HKLM\System\CurrentControlSet\Control\FileSystem`:

| Per file ([`heads.c`](heads.c)) | As it was | `ReadAheadThreshold` 64 KB (was 1 byte) | Name and path cache sizes corrected |
|---|---|---|---|
| Header only: open + read | 17-19 ms | 37 ms | 16-17 ms |
| First 16 KB in 4 KB pieces: open + read | 69 ms | 97-99 ms | 73-77 ms |
| One 4 MB file in 4 KB pieces | 338-351 KB/s | 356-369 KB/s | not run |

- Read-ahead gains 5% on one long file and loses much more on many small reads, which is what starting programs and Explorer do.
- The name and path cache sizes were swapped, a Windows 95 bug in the "Network server" setting ([Microsoft Q138012](https://infania.net/misc/kbarchive/kb/138/Q138012/index.html)).
  Correcting it gained nothing here and opens further down the folder were slower (33 to 38-42 ms).

## Opening files ([`opens.c`](opens.c), [run 1](opens_names_1.txt), [run 2](opens_names_2.txt))

Measured with the corrected cache sizes in place.

| Folder | Files | First open, top | First open, bottom | A file that is not there |
|---|---|---|---|---|
| `C:\WINDOWS\COMMAND` | 40 | 11 ms | 14 ms | 5 ms |
| `C:\WINDOWS` | 245 | 11-31 ms | 46-54 ms | 19-20 ms |
| `C:\WINDOWS\SYSTEM` | 814 | 11 ms | 60-82 ms | 48-49 ms |

- Opening the same file again takes 3-5 ms. A missing file costs the whole folder every time: about 60 us per file in it.
- Not tried: often-used files first, empty places removed, fewer files in the folder. It rewrites folders on the boot drive, so: a full copy first, on a bed first.
- Not known: how many of these first opens a program start makes.
