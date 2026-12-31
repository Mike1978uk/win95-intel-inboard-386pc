# `TMCASPI.SYS` on a real TMC-850 card: Simon's 5150, 2026-12-28

IBM 5150 with an Intel Inboard 386/PC, Simon's TMC-950 card, IBM MAP3367NP disk (36 GB) on ID 1; DOS with the Inboard's driver and `HIMEM.SYS`.
Driver of the morning of 12-28: 3,008 bytes, md5 `97448eff6270eab4b03f8257987c4c4e`. Simon ran `TMCTEST` twice and sent both reports.

| Test | [`TMCTEST 1`](read.txt) | [with `/WRITE`](write.txt) |
|---|---|---|
| Read, normal | 716 KB/s | 582 KB/s |
| Read, waiting for every byte | 232 KB/s | 245 KB/s |
| Write | - | 245 KB/s |
| Data | PASS | PASS |

- **Reads vary, 5xx to 7xx KB/s (Simon).** Most likely the test's clock: it reads 512 KB and DOS counts time in steps of 55 ms, so 716 is 13 steps and 582 is 16.
  It is not the driver's slow way after a lost byte, which would stay at about 240 until the next start.
- **Writes are as slow as careful reads because the DOS driver always waits for every byte of a write**: a slip there would reach the disk.
- Not covered: a CD-ROM drive, the Windows driver, the newer DOS driver (3,018 bytes; one change, to the answer to long messages).

**Correction 12-31:** this `TMCTEST` added up single commands timed with the PC's 55 ms clock; each took about one tick, so the speeds here are rough. The byte comparison is not
affected. The new `TMCTEST` times three seconds at a time.
