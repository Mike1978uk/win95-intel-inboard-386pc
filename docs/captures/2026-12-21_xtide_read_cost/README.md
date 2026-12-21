# XT-IDE read cost: where the time goes (#57), card, 2026-12-21

Question: do reads have a win like the write-wait halving (`bac05b2e`, w35, +5%)?
Bus figures are the corrected 12-20 ones: word I/O 1.916 us/byte (0.98 ms per
512-byte sector), byte 2.750 us/byte. All runs on the real 5160. Raw outputs
are in the session, not in the repo.

## 1. XTSECT floor

`tools/xtsect` (INT 25h through VWIN32): ~10 ms per single-sector read on C:
(XT-CF, XTIDEMP.MPD), ~12.5 ms on F: (BlueSCSI, T130X.MPD). An 8-sector read
costs only ~0.8 ms more than 1 sector, so the floor is a wait, not work.

## 2. RDTIME

New, `tools/xtsect/rdtime.c`. ReadFile on a 4 MB file, boot 725, settled
(M8IDLE exit 0).

| | 4 KB reads | 64 KB reads |
|---|---|---|
| default tick | 347 KB/s, 78% of reads in the 10 ms bin | 397 KB/s |
| `timeBeginPeriod(1)` | 291 KB/s | 345 KB/s |

A 1 ms timer tick costs 13-16%: do not use it.

## 3. XTSWEEP

`xtsect.c` built `-DSWEEP`. One request of each size, fastest of 60, ms.

| sectors | C: | F: |
|---|---|---|
| 1 | 10.0 | 12.5 |
| 4 | 19.0 | 24.6 |
| 8 | 19.5 | 25.0 |
| 16 | 28.9 | 37.3 |
| 32 | 47.8 | 62.4 |
| 64 | 86.5 | 114.4 |

## 4. Counter build

XTIDEMP.MPD built `-Stats` (commit `12df3ca0`, code hash `7319e368`). Counters
read over ASPI by `tools/xtsect/XTSTATS` via vendor CDB C0h. Boot 726.

- Every read request reaching the driver is exactly 8 sectors (4 KB): 3,509 of
  3,509 during RDTIME, 1,613 of 1,613 during XTSWEEP (its 32- and 64-sector
  reads arrive as 4 and 8 requests).
- Sectors after the first: data ready on the first status read every time
  (1.00 reads per sector, 36,000+ sectors, no paced waits). No per-sector
  overhead in the driver.
- First sector of a read: 3.5-7 status reads after the ~100 us blind wait,
  ~110-120 us in all. Writes: first sector ~22-26 status reads plus ~2 paced
  (~0.4 ms); later sectors 1.00.
- Each 4 KB request costs ~10.8 ms: 7.85 ms data, ~0.12 ms first-sector wait,
  ~2.8 ms outside our driver. 64 sectors = 8 requests x 10.8 = 86.5 ms,
  matching the sweep.

## 5. The cap

`NumberOfPhysicalBreaks = 0` (`build.ps1 -PhysBreaks`, default) limits a
request to one 4 KB page. Lifting it is worth an estimated 15-25% on reads
(~42 ms per 64 KB if a 64 KB read became one request).

## 6. `-PhysBreaks 17` hangs the card

Shipped options plus `-Stats` (code hash `d593441e`) hangs at start-up:
wallpaper and cursor, no taskbar, keyboard and mouse dead. Two boots (727 and
after a power cycle). Rolled back from DOS; the card is on the shipped w35
again (boot 728, sha256 `b6fbdf70...`). On the bed (`vm_5160_now`) the same
build drew the desktop icons but did not answer the scripted shutdown in 600 s;
the run had no automation socket, so whether it was hung is unknown. Repeat it
with `-Automation` and a key press before bisecting on the card.

On 2026-09-21 `-PhysBreaks 17` booted on the card with only `-PollBackoff
-FastXfer` (`docs/captures/xtide_request_merging_result_2026_09_21.md`). Added
since: `-WaitFirst`, `-YieldCommit`, `-TightTaskfile` (and `-Stats`).

Suspect, not tested: `-YieldCommit`, the only option that leaves a request
open across a timer.

Next: bisect those options on the card, one per boot, with a rollback batch
file staged on the card first.

## 7. Correction to 2026-09-21

That result ("XT-IDE is closed, bus-bound per byte") used the old bus table,
2x out. With the corrected word figure the 36.7 MB copy's bus floor is ~70 s
against 93 s measured: ~32% headroom then too. It also did not check whether
requests actually grew. The conclusion is withdrawn.

## 8. Side findings

- The V9x agent's `shell` command can leave DOS sessions (WINOA386.MOD) that
  cannot be killed from Win32, hold the CPU at 100% and stop Windows shutting
  down (stuck at "Please wait"). Likely cause of the morning's hang after
  `bs_flash.ps1` (which uses `shell start`). Use `exec` only during
  measurement sessions.
- F: (BlueSCSI) already reads the T130B buffer as words (`t130x.c`
  `ScsiPortReadPortBufferUshort`) and allows 64 KB requests (16 breaks), yet
  costs 1.62 ms per sector against a 0.98 ms word floor. Dword access to the
  53C400 buffer port is unproven (needs base+6/+7 to alias the buffer; test
  build with CRC check).
