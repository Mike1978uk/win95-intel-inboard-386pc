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

**Bed realigned to the card** (owner, 12-01: the bed must match the system). The bed had drifted: it loaded
the retired SWAPCOMP and VFLATD, lacked `MinTimeSlice=54`, and ran a 512/1024 cache. The card already had
128/256 and SWAPCOMP commented out (`card_SYSTEM.INI`). The card's `SYSTEM.INI` is now on the bed:

| Config | Hog KB | fps | Page-ins | Per Lock |
|---|---|---|---|---|
| card parity (128/256, no SWAPCOMP) | 0   | 2.38 | 192 | 1.1 |
| card parity                        | 512 | 1.77 | 494 | 3.7 |

File parity after the change (`DIR` lists and content diffs of CONFIG.SYS, AUTOEXEC.BAT, WIN.INI, display
key): the same except the card's DOSNET boot entry (DOS agent, not on the Windows path) and the driver under
test (bed `M8DD32.DLL` `caff87ef`, card the M8CW build's). Bed `m8pcl.drv` = card `m8cw.drv` code, different
version stamp (11-25 handoff). Unloaded leftovers on the bed: `SWAPCOMP.VXD`, `VFLATD.VXD`, `BPCDDRV.SYS`.
So the old-cache rows above measured a drifted bed; the 11-26 Doom bed run did too.

- The 640x480 path pages with no program heap at all: the system is already at the edge.
- Doom's 11-26 figure (4.5-17.6 page-ins a Lock) sits between hog 0 and 512 on the old cache.
- The smaller disk cache moves the cliff by about 512 KB; it does not remove it. Runs at the edge are
  noisy (1.44 vs 1.97).
- `GlobalMemoryStatus` reported 0 KB free in every run; not usable as a free-memory reading.

Bed left with the card's `SYSTEM.INI`; its drifted one is in the guest as `C:\WINDOWS\SYSTEM.VC1` and here
as `SYSTEM.INI.before`. The card is unchanged.

Raw: `M8DDB_vcache512_1024.txt`, `M8DDB_vcache128_256.txt`. Tool: `tools/m8ddbench/M8DDB.C` `pg640`.

## Same test on the I/O-priced bed (12-01 afternoon)

The runs above predate the bed pricing I/O as the 5160 (`86box_auto` `0e06740ab`); they flatter paging.
Priced, one run each, card `SYSTEM.INI`, 16 bpp desktop:

| Driver | Hog KB | fps | Page-ins | Per Lock |
|---|---|---|---|---|
| M8FP code (HEAD `7488946`) | 0   | 0.19 | 292 | 19.5 |
| M8FP code                  | 512 | 0.28 | 349 | 14.0 |
| shadow, strips, VGA copy pageable | 0   | 0.06 | 288 | 57.6 |
| shadow, strips, VGA copy pageable | 512 | 0.05 | 389 | 77.8 |

Pageable lost: the shadow is written on every Lock, so it was paged back in each frame. Reverted. 1-5 frames
a run, so fps is coarse; page-ins a Lock agree. Raw: `M8DDB_iopriced_ab.txt`, `M8MEM_iopriced_ab.txt`.
