# T130X.MPD - our Windows 95 SCSI miniport for the Trantor T130B

Issue [#61](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/61), for #50 (BlueSCSI DaynaPORT).
Plan and status: `docs/t130b_miniport_plan.md`.

Why: Trantor's `T130.MPD` reads a 53C400 block the target never finished. The 53C400 hands a block to the host only
when all 128 bytes are in; for a short read it then gives back the previous whole block, and `T130.MPD` copies that
into the caller's buffer. Every DaynaPORT packet arrived as junk. Disks never showed it because sectors fill whole
blocks.

What this driver does differently: block (pseudo-DMA) mode only for READ/WRITE to block devices, where the length is
certain; PIO for everything else; it stops a block loop when the 53C80 is handed back, and resets the 53C400 after a
short transfer.

Build: `build.ps1` (gcc `-mrtd` from MSYS2 mingw32 + the Win95 DDK's LINK and SCSIPORT.LIB). Output `build\T130X.MPD`,
recorded in `build_ledger.tsv`. Install: `T130X.INF`, or switch the existing T130B node's `PortDriver` (keep
`T130.MPD` for rollback).

Tested (2026-12-03): bed and 5160 card, short reads exact (`tools/c400prb/C400PRB`), writes of 1/3/8 sectors read back
exact (`WRTEST`), DaynaPORT ARP answered (`docs/captures/2026-12-03_t130x_card/`). Not yet: interrupts, disconnect /
reselection (stage 2), Zip/Jaz/CD on the card, long soak.
