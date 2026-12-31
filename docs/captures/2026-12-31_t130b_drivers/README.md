# T130B drivers with the fixes from the Rancho drivers, 2026-12-31

| | DOS `T130ASPI.SYS` | Windows 95 `T130X.MPD` |
|---|---|---|
| New | version 3, 3,470 bytes, `d8301ab91056f934653679baf248d0d1` | version 8, 13,312 bytes, `b74328dfec75d76889f13843b3daf72d` |
| Before | version 2, 3,396 bytes, `ef773b4b4a2689c0d7c351ffcb6bbe48` | version 7, 13,312 bytes, `81ac013799fa9cddb70411720953fc5f` |

What changed:

- **DOS:** if a drive still holds the bus after a device reset, the bus is reset.
- **Both:** when the 53C400 says it has handed back to the 53C80 mid-transfer, the driver first checks the drive has left the data phase. Stock 86Box reports that early.
- **Both:** the card is reset after a write only when under 128 bytes are left to send.

## DOS on the emulated machines ([output](dos_beds.txt))

`N53CTEST 2 /WRITE`, then `ASPITST`.

| Machine | 86Box | New | Published |
|---|---|---|---|
| 8088 XT | stock | PASS | FAIL, first write (adapter 13) |
| 8088 XT | ours | PASS | FAIL, wrong data after a device reset |
| Inboard 386 | stock | PASS | FAIL, first read (adapter 13) |
| Inboard 386 | ours | PASS | FAIL, wrong data after a device reset |

## DOS on the 5160 ([output](dos_5160.txt))

All seven devices answer. BlueSCSI disk (ID 5): odd starts, lengths and commands right; 445 KB/s read, 434 KB/s written; the 256 KB written over was put back
and compared. PASS twice. Run from `C:\DPTEST\VISIT.BAT`, which put the Windows start and the old driver back by itself. 190 s from restart to the Windows desktop;
the same drive letters as before.

DOS network over the same card ([output](dos_5160_network.txt)): Mike Brutman's packet driver on LUN 1, address at the first attempt, 10 of 10 pings, 53 ms.

## Windows 95 on the emulated Inboard, our 86Box ([output](windows_beds.txt))

Loaded in all five starts that got to Windows. 4 MB on a SCSI disk, six ways: PASS, none wrong; 1,033 KB/s written and 1,255-1,776 read, against 1,061 and 1,282-1,763 with
version 7's source. One earlier run ended before Windows had started and shows nothing. Stock 86Box closes before this Windows bed's desktop, so version 8 is not proved there.

## Windows 95 on the 5160

2 MB on the BlueSCSI disk (`SGTEST`), idle machine:

| | [Version 7](windows_5160_version7.txt), 2 runs | [Version 8](windows_5160_version8.txt), 4 runs |
|---|---|---|
| Written, 64 KB pieces | 287, 287 KB/s | 258, 280, 289, 293 KB/s |
| Read, 64 KB | 358, 382 KB/s | 393, 374 KB/s (first two) |
| Wrong bytes | 0 | 0 |

- No speed change. One start, roll-back armed and not needed; the 48 inventory records (devices, drives, addresses) are the same before and after.
- The network ran over the same card throughout.
- Not repeated here: Zip, Jaz, MO, CD reads, CD-RW and scanner under Windows. In DOS all seven devices answered.
