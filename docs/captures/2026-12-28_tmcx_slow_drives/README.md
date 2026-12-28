# `TMCX.MPD` with slow drives and long messages, tested in 86Box, 2026-12-28

Windows 95 on the emulated XT with an Inboard 386/PC. SCSI disk on ID 0, CD-ROM drive on ID 2. Driver 8,192 bytes, md5 `e0bef030a841d310523fb9cbc3713c4b`.
**Not tried on a real card.** 86Box was changed for these tests only ([change](slow_and_long_message.diff)): every CD read takes 3 or 12 seconds, either with
the drive off the bus or with the drive keeping it. `SGTEST` writes and reads 1 MB on the disk and compares every byte; a 60 KB file is copied from the CD
and compared; [`GAPS`](../../../tools/xtsect/README.md) notes how long Windows stands still.

| TMC-850M, final driver | Disk | CD file | Longest freeze |
|---|---|---|---|
| CD at normal speed | PASS | identical | 0.9 s |
| 3 s per read, drive lets go of the bus | [PASS](vm_tmcw-letgo3-S.txt) | identical | 0.5 s |
| 3 s per read, drive keeps the bus | [PASS](vm_tmcw-hold3-S.txt) | identical | [0.45 s](vm_tmcw-hold3-G.txt) |
| 12 s per read, drive lets go | - | identical | [0.5 s](vm_tmcw-letgo12-G.txt) |
| 12 s per read, drive keeps the bus | - | **not finished in 150 s** | not measured: the meter could not write its report |
| The same start, CD back to normal speed | [PASS](vm_tmcw-after-S.txt) | identical | 0.4 s |
| Card loses bytes while reading | [PASS](vm_tmcw-losereads-S.txt), 70-94 KB/s | - | - |
| Drives send a long message before every answer | [PASS](longmsg_disk.txt) | identical | 0.6 s |
| Long messages, and the card loses bytes while writing | [PASS](vm_tmcslow-longmsg_losewrites-S.txt), 71-117 KB/s | - | - |

Seagate ST01, stock 86Box, disk and CD together: [PASS](vm_st01w-st01_both-S.txt), CD file identical.

## Against the first version and Microsoft's driver

CD reads of 3 s, drive keeps the bus:

| Driver | Longest freeze |
|---|---|
| First version, 6,656 bytes | [27.6 s](first_version_hold3_G.txt) |
| This version | 0.45 s |
| Microsoft's `FD8XX.MPD` | [0.7 s](microsoft_hold3_G.txt) |

The first version's figure is from another CD file (196 KB) and a 55 s measurement; the others from a 60 KB file and 25 s.

## Found on the way

- **A drive that keeps the bus longer than Windows allows (12 s here) stopped the card for good.** Windows resets the bus, and the driver did not ask for the
  next request afterwards. Fixed; the card now works on. While the drive stays that slow, its reads are tried again and again, and work on other drives waits.
  Microsoft's driver does the same with such a drive: the copy did not finish in 150 s either. The limit is Windows'.
- **The refusal of a long message came one byte late**, after the drive had finished the message. Now it is raised before the last byte is taken, as the SCSI
  standard asks. The same is fixed in the DOS driver `TMCASPI.SYS` (3,018 bytes, md5 `e97e7e18da454ed2033ed0cc90367302`): `TMCTEST` and `ASPITST` pass on both
  cards, and with long messages.

The speeds in these reports are lower than in the [first tests](../2026-12-28_tmcx/README.md): up to four emulators ran at once.
Alone, on the ST01, this version [writes 914 KB/s and reads 904-993](st01_alone.txt) in 64 KB pieces, as the first one did; 4 KB reads 549 (one run; first version
619-654). A run straight after start-up gave 545 for the write: wait until Windows has settled.
