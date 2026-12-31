# DOS SCSI driver for Future Domain TMC-840, 841, 850, 880, 881 and Seagate ST01/ST02 cards (`TMCASPI.SYS`)

**Made by:** Ours, 8086 assembly. Facts about the chips come from [our notes on the TMC-950](../../docs/future_domain_tmc950_2026_12_24.md) and
[on the ST01](../../docs/seagate_st01_research_2026_12_28.md), which list their sources, and from @Vortex286 and @Disruptor on
[VOGONS](https://www.vogons.org/viewtopic.php?p=1465088#p1465088).
**Status:** Works on a real TMC-950 card (Simon's, 12-28) and in 86Box with both cards on an 8088 PC. Not tried on a real ST01 or ST02.

The BIOS on these cards runs hard disks. This adds everything else: CD-ROM drives, network adapters and other devices, for DOS programs that use
the standard ASPI interface. It runs on an 8088 and takes 2.4 KB of memory.

[TMCASPI.SYS](TMCASPI.SYS) · [TMCTEST.EXE](TMCTEST.EXE)

## Install

1. Copy `TMCASPI.SYS` to `C:\`.
2. In `CONFIG.SYS`:
   ```
   DEVICE=C:\TMCASPI.SYS             finds the card itself
   DEVICE=C:\TMCASPI.SYS /S:CA00     or: the card's address
   ```
   If EMM386 is used, exclude the card's memory there (`X=CA00-CBFF`).
3. Restart. It names the card it found and its address.

**Not for a start that goes on to Windows 95**: Windows then runs its SCSI disks through DOS. Load it in a DOS-only entry of the start-up menu.
For Windows use [our Windows driver](../../dist/tmc850_st01/README.md).

## Try it

`TMCTEST 1` lists the devices, then reads 512 KB from the disk on ID 1 two ways and compares them. It writes nothing.
`TMCTEST 1 /WRITE` also writes to the last 256 KB of that disk, checks it, and puts back what was there: use it only on a disk you can lose.

## How it works

- Every byte waits for the drive, except in the middle of each 512-byte block of a disk read, where the card itself holds the PC until the byte is there.
- The card does that for about 13 us only. If a drive pauses longer, bytes are left over at the end: the driver then reads again, waiting for every byte,
  and does so for that drive from then on.
- Writes always wait, as a slip there would reach the disk.
- While the card's BIOS is in a disk call, ASPI calls are refused as "busy", so a program running from the timer cannot disturb it.
- No interrupt or DMA is used.

## Tested

**On a real card:** Simon's IBM 5150 with an Inboard 386/PC, a TMC-950 card and a 36 GB IBM disk, 2026-12-28: reads very roughly 582-716 KB/s, writes 245 KB/s
(`TMCTEST` timed too coarsely then, corrected 12-31), every byte right ([results](../../docs/captures/2026-12-28_simon_tmcaspi/README.md)). That was the build before the last change (below).

**Version 5, 12-31:** 32-bit moves when reading on a 386 or better; 86Box only ([tests](../../docs/captures/2026-12-31_wide_dos_cards/README.md)).

Two changes since, 12-28, tested in 86Box only: a device that opens with a long SCSI message gets its answer in time; the TMC-840, 841, 880 and 881,
which report two bus signals in each other's place, are recognised ([tests](../../docs/captures/2026-12-28_swapped_cards/README.md)).

86Box, IBM XT with a 10 MHz 8088, DOS 6.22, one SCSI disk and one CD-ROM drive ([results](../../docs/captures/2026-12-28_tmcaspi/README.md)):

| Card | Read | Read, waiting for every byte | Write | Data |
|---|---|---|---|---|
| Seagate ST01 | 245 KB/s | 32 KB/s | 62 KB/s | right |
| TMC-850M | 238 KB/s | 32 KB/s | 64 KB/s | right |
| TMC-850M, PC started from its own SCSI disk | 238 KB/s | 32 KB/s | 63 KB/s | right |
| TMC-850M made to lose bytes on purpose | 31 KB/s | 32 KB/s | 63 KB/s | right |

The last row is the driver finding lost bytes and reading again. A real card and drive will give other speeds.
Not tested: a real ST01 or ST02, a 4.77 MHz PC, a network adapter, a CD-ROM driver on top, EMM386.

Build: [`build.ps1`](build.ps1) (Open Watcom). Source: [driver](TMCASPI.ASM), [test program](TMCTEST.C).
