# `TMCX.MPD`, our Windows 95 driver for the TMC-850 and ST01, tested in 86Box, 2026-12-28

Windows 95 on the emulated XT with an Inboard 386/PC; card at CA000; a 2 GB SCSI disk on ID 0; `SGTEST D:\SGTEST.TMP 1 keep` (writes 1 MB, reads it
back six ways, compares every byte). Driver 6,656 bytes, md5 `e7770420b6f4a4afd27714ca3a27f5d9`. **Not tried on a real card.**

| Test | Result |
|---|---|
| Seagate ST01 | PASS, twice ([1](st01_ours_1.txt), [2](st01_ours_2.txt)) |
| Future Domain TMC-850M | PASS ([report](tmc850m_ours.txt)) |
| TMC-850M made to lose bytes while reading ([change](faulty_card.diff), `TMC_STALL=4999`) | PASS, 74-111 KB/s ([report](tmc850m_loses_reads.txt)) |
| TMC-850M made to lose bytes while writing (`TMC_STALLW=4999`) | PASS, 58-97 KB/s ([report](tmc850m_loses_writes.txt)) |
| Installed with `TMCX.INF` through Have Disk, Windows' suggested address DE000 left as it was | PASS; the driver found the card at CA000 by itself ([report](st01_installed.txt)) |
| CD-ROM drive on ID 2 of the ST01 | 4,195,081-byte file read back identical (md5 `82ed5227c8b3107b85df0a4a1f6dbf7f`) |
| Removed in Device Manager while running | Gone without a restart |

## Speed against Microsoft's driver, ST01, KB/s

| | Ours | [Microsoft's](../2026-12-28_st01_bed/win95_sgtest_2gb.txt) |
|---|---|---|
| Write, 64 KB pieces | 916-919 | 751 |
| Read, 64 KB pieces | 893-1010 | 1022-1033 |
| Read, 4 KB pieces | 619-654 | 632 |

86Box does not charge for bus width, so the gain of 32-bit moves (9 % less time on Simon's card, in a DOS test) does not show here.

A drive that loses a byte once stays on the careful way until the next start: right data, about a tenth of the speed. If a real card shows that, the next
step is a middle way (more waiting points inside a block) and not a faster careful one.
