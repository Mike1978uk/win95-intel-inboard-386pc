# DOS SCSI driver for the TMC-850 and ST01: tests in 86Box (2026-12-28)

`TMCASPI.SYS` 3,008 bytes, md5 `97448eff6270eab4b03f8257987c4c4e`; `TMCTEST.EXE` md5 `ff312127cd073e216bfed4d826d703f2`.
86Box with the three merged offers (`86box_tmcmrg`), IBM XT, 8088 at 10 MHz, 256 KB, DOS 6.22; SCSI disk on ID 1, CD-ROM drive on ID 3.
Each run: `TMCTEST 1 /WRITE`, `ASPITST`, `MEM /C`.

**Newer build, same evening** (3,018 bytes, md5 `e97e7e18da454ed2033ed0cc90367302`; one change, the answer to long messages): PASS on the ST01, on the
TMC-850M and with long messages. The lost-byte test was not repeated with it.

| Machine | Result |
|---|---|
| ST01 at DC00, card BIOS off | [PASS](st01.txt) |
| TMC-850M at CE00, card BIOS off | [PASS](tmc.txt) |
| TMC-850M, BIOS on, DOS started from its SCSI disk | [PASS](bios.txt) |
| TMC-850M that hands over a wrong byte on every 1,009th unchecked read ([change to 86Box, test only](faulty_card.diff)) | [PASS](stall.txt), at the slow speed |

`ASPITST` notes that the CD-ROM drive returns more than its INQUIRY header says; the bytes are zeros, from 86Box's drive.

**The test program hung at first, not the driver.** It used `_fmalloc` without its header, so the buffer addresses were wrong. The build now stops on
any warning. Running the driver alone in a CPU simulator (Unicorn, with a small SCSI target written for it) showed which of the two it was.
