# 640x480x8 paging stand-in on the bed (2026-12-01)

Bed `vm_5160_dbg` (5 MB, M8DD32 `caff87ef`, release SBDS, 800x600x16 desktop). `M8DDB pg640 <hogKB>`:
640x480x8 two-page flip chain; each frame drawn into the program's own 300 KB buffer and copied into the
back page through five band Locks (Doom's ~5 Lock/Unlock pairs a Flip); `hog` KB more touched every frame
as a game heap. 15 s a run, page-ins from `VMM\cPageIns`. One run each unless marked.

| VCACHE (Min/Max KB) | Hog KB | fps | Page-ins | Per Lock |
|---|---|---|---|---|
| 512 / 1024 | 0    | 1.79 | 337   | 2.5  |
| 512 / 1024 | 512  | 0.71 | 1,020 | 18.5 |
| 512 / 1024 | 1024 | 0.17 | 1,421 | 94.7 |
| 128 / 256  | 0    | 2.00 | 302   | 1.9  |
| 128 / 256  | 512  | 1.44, 1.97 (two runs) | 603, 456 | 5.5, 3.0 |
| 128 / 256  | 1024 | 0.24 | 1,400 | 70.0 |

- The 640x480 path pages with no program heap at all: the system is already at the edge.
- Doom's 11-26 figure (4.5-17.6 page-ins a Lock) sits between hog 0 and 512 on the old cache.
- The smaller disk cache moves the cliff by about 512 KB; it does not remove it. Runs at the edge are
  noisy (1.44 vs 1.97).
- `GlobalMemoryStatus` reported 0 KB free in every run; not usable as a free-memory reading.

Bed left with `MinFileCache=128`, `MaxFileCache=256`; original `SYSTEM.INI` in the guest as
`C:\WINDOWS\SYSTEM.VC1` and here as `SYSTEM.INI.before`. The card carries 512/1024 (set for disk-copy speed,
`what_worked_and_what_didnt.md`): not changed.

Raw: `M8DDB_vcache512_1024.txt`, `M8DDB_vcache128_256.txt`. Tool: `tools/m8ddbench/M8DDB.C` `pg640`.
