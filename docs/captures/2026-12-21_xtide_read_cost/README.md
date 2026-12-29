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

Every read SRB is 8 sectors. Lifting the cap is worth an estimated 15-25% on
reads (~2.8 ms of each 10.8 ms request is fixed, outside the transfer).

`NumberOfPhysicalBreaks` is **not** the cap (section 6). SCSIPORT's own code
is (section 9).

## 6. `-PhysBreaks 17`: harmless, and no gain

Correction: the start-up hang on boot 727 was not caused by 17 breaks. Boot
729 hung the same way on the shipped w35, both after DOS/DOSNET use with the
network dropping first. Suspects (not tested): startup programs (DNTRAY,
TIMESYNC) or BlueSCSI state after DOSNET.

Test 1 on the card, boot 731: shipped options minus `-YieldCommit`, plus
`-Stats -PhysBreaks 17` (code `44d06c51`). Booted and ran clean. Reads still
3,533 of 3,533 at 8 sectors; RDTIME 345 KB/s (4 KB) and 394 KB/s (64 KB),
XTSWEEP 64 sectors 88.7 ms - all the same as w35. The card stays on this
build until the next swap; rollback `C:\WINDOWS\TEMP\XTBACK.BAT` (w35).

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

## 9. The real cap: SCSIPORT's scatter/gather emulation (bed bisect)

DDK `NEW95DOC/FAQ/FAQ1004.DOC` 2.5: without scatter/gather a miniport "will
only see read requests for one block at a time"; for PIO the fix is
`BufferAccessScsiPortControlled = TRUE` (BAC), data moved only through
`ScsiPort{Read,Write}PortBuffer*`. Our comment and
`docs/scsi_miniport_costing.md` had recorded BAC as "miniport will not touch
the buffer, so FALSE" - the misreading behind the 09-21 conclusion.

SCSIPORT.PDR (disassembled with `tools/vxddis.py`, from the bed image):

- Port-buffer routines (object 1, 0x100019-0x1002f6): walk the SRB chain
  (`[0x101324+0x48]`, link `+0x48`), match the pointer against DataBuffer
  (`+0x18`) / DataTransferLength (`+0x10`); if the request's IOR
  (`[srb+0x40]`) has flag bit 2 (scatter/gather), walk the descriptors at
  IOR `+0x80` using the offset; otherwise use the pointer as is. No match:
  flat. The register variants (`ReadRegisterBufferUchar`, handler 0x10022f)
  are the same with `rep movsb` from memory - a scatter-safe memcpy.
- DCB setup (0x201a0b): `DCB_max_sg_elements` (DCB+0x77) is 1 unless an
  adapter flag in 0x101 AND flag 0x2 are set; then NumberOfPhysicalBreaks,
  capped at 17. `DCB_max_xfer_len` (DCB+0x50) = MaximumTransferLength.
- Init (0x20114d-0x2011ca): BAC sets adapter flag 0x100, forces 17 breaks
  when ScatterGather is off, and sets SCSIPORT's global emulation bit.

So BAC is required to exceed 4 KB.

Driver option `build.ps1 -SpcSg` (uncommitted): SRB data through
`ScsiPortRead/WritePortBufferUshort` (`XTIDE_SpcBuf` set only while an SRB
moves), INQUIRY/MODE SENSE/READ CAPACITY/C0h replies through
`ScsiPortReadRegisterBufferUchar`, ScatterGather and BAC TRUE.
`-SpcCallsOnly`, `-SpcFlag sg|bac`, `-SpcNoMap` isolate parts. Without
`-SpcSg` the build is byte-identical to w35 (code `cea9be2f`).

Bed `vm_5160_dbg` (agent on 127.0.0.1:9869), all with `-Stats -PhysBreaks 17`:

| build | code | result |
|---|---|---|
| calls only, no flags | 7ce8951c | desktop; reads 8 sectors |
| ScatterGather only | 96b26586 | desktop; reads 8 sectors, also 64 KB file reads |
| BAC only | c3f59949 | Windows protection error |
| both flags, direct reply copies | 9b181c5c | protection error |
| both, replies via SCSIPORT | 768b3401 | protection error |
| both, MapBuffers FALSE | e36cd102 | protection error |

Every protection error: BOOTLOG ends at `Init Success t130x.mpd`, before
`INITCOMPLETE = VMM` - IOS taking over the boot disk through our driver.

Not the cause: our direct buffer copies, MapBuffers. Unproven guess: the
port routine dereferences `[srb+0x40]` for an SRB SCSIPORT built itself.

Next: log ring-0 faults (vector, CS:EIP, CR2, bytes at EIP) from the
emulator's exception path (`x86_doabrt`, `src/cpu/x86seg.c`, 86box_auto) and
match the bytes against XTIDEMP.MPD and SCSIPORT.PDR.

Bed housekeeping: the dbg image's original driver is
`drivers/xtide_mpd/build/dbg_orig.MPD` (md5 a67fefc4), restored after every
run; its MSDOS.SYS `BootMenuDelay` was raised from 5 to 30 so the Startup
Menu after a failed boot can be answered (it falls to Safe Mode, which skips
HIMEM.SYS).

## 10. On the 5160: requests up to 64 KB (boots 733-735)

`-SpcSg` on the card, XT-CF stride 2 (`ScsiPortRead/WritePortBufferUshort`).

- Stats build f92bcaea (md5 2c1ffd37), boot 733: read requests at boot
  reach 64-127 (45) and 128+ (2) sectors. Nine system files (4.5 MB:
  USER32, KERNEL32, GDI32, SHELL32, COMCTL32, VMM32.VXD, EXPLORER.EXE,
  MFC42, OLE32) read back SHA-256-equal to the CF image of 2026-12-21.
- Settled (M8IDLE exit 0). RDTIME: 336/349 KB/s (4 KB), 454 KB/s (64 KB).
  Requests: 2,205 at 8 sectors, 56 at 128+; writes 28.6 sectors per request
  (9.6 at boot under test 1). XTSWEEP min: 16 sectors 27.8 ms, 32 44.4,
  64 80.7; reads 24.8 sectors per request.
- Ship build 068c72b2 (md5 de0af89a, shipped options + `-PhysBreaks 17
  -SpcSg`, no `-Stats`; XTSTATS refused, so this driver was loaded), boot
  734: RDTIME 338/351 KB/s (4 KB), 457 KB/s (64 KB); XTSWEEP min 1: 10.3,
  8: 19.4, 16: 27.6, 32: 44.2, 64: 80.3 ms.
- Writes: 2 MB of random data put over the agent, reboot, read back from
  disk SHA-256-equal (boot 735). Three clean shutdowns on the new code.

| | w35 | 068c72b2 |
|---|---|---|
| RDTIME 4 KB | 345 KB/s | 338 / 351 |
| RDTIME 64 KB | 394 KB/s | 457 (+16%) |
| XTSWEEP 64 sectors | 86.5 ms | 80.3 (-7%) |

Short reads gain nothing: a 4 KB ReadFile is still one 4 KB request. The
64-sector sweep saves 6 ms, not the ~20 ms (7 x 2.8) estimated: most of
the fixed cost is per call, not per request. w35 figures are from boots 725 and
731, not re-run today. Not tested on the card: the XT-IDE compatibility map
(bed only); the bed's one shutdown blue screen (section 9 handoff) did not
recur.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#57 xtide_mpd (was #52)** - Write waits halved 12-21 (published): write rate 299 -> 314 KB/s (docs/captures/2026-12-21_xtide_w35/). WINDISK ideas: retry + soft reset, media-change counter, real sense; X4(E) wedged-drive recovery; review finding 1. Ceiling (12-20, corrected timer): word I/O 1.916 us/B = ~510 KB/s per sector on the bus; measure the driver's read rate against it - the gap is driver overhead.
