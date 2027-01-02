# A write with too little data must not spoil the next sector, 2027-01-02

**The fault.** When a drive asked for more data than the program had supplied, the T130B drivers sent made-up bytes to keep the SCSI bus moving. The drive wrote them: the next
sector was lost. Windows and DOS were told the write had gone wrong, but not that a neighbouring sector had changed. Found by [comparing our drivers](../../published_drivers_side_by_side_2027_01_02.md):
the WD33C93 drivers and the TMC DOS driver already refused. It needs a program and a drive that disagree about the length, which is rare; no loss is known.

**The fix.** The driver resets the SCSI bus and reports the error. Nothing more is written.

**Test:** write two sectors, then a two-sector write with data for one, then read the second sector back. All in 86Box.

| Driver | Bytes of the next sector kept |
|---|---|
| `T130X.MPD` 9, `c5143a99` (published 12-31) | 2 of 512 |
| `T130X.MPD` 10, `399ab310` | 512 of 512 |
| `T130ASPI.SYS` 4, `8d6dc092` (published 12-31) | 2 of 512 |
| `T130ASPI.SYS` 5, `9ae5631a` | 512 of 512 |
| `N53CASPI.SYS` 2, `c2383d32` (published 12-31) | 2 of 512 |
| `N53CASPI.SYS` 3, `a1c3ee4e`, 386 class and 8088 | 512 of 512 |
| `N53CX.MPD` 2, `d3735492` (published 12-31) | 2 of 512 |
| `N53CX.MPD` 3, `075fa127` | 512 of 512 |
| `TMCX.MPD` 4, `8025e375` (published 12-29), Seagate ST01 | 2 of 512 |
| `TMCX.MPD` 5, `93c20103`, Seagate ST01 | 512 of 512 |

The 2 that were kept are bytes that happened to be zero. Every other check in the same runs passed, old and new: [T130B DOS](dos_old_then_new.txt), [Rancho DOS](n53c_dos.txt),
[Rancho Windows](n53c_windows.txt), [ST01 Windows](tmcx_windows.txt).

**Speed is unchanged.** `N53CASPI` 4072 KB/s read, 3977 written, as version 2. `TMCX` 4 and 5 in two beds at once: 64 KB reads 1149 and 1157 KB/s. Its first pass differed (598 against
1528 KB/s written) because the older bed had only just started. With the card made to lose bytes while writing, `TMCX` 5 read every byte back right.

**Second change, T130B and Rancho Windows drivers.** If Windows resets the bus while the BlueSCSI's network holds it, the driver now asks Windows for the next request. Before, it never did, and all SCSI
could have stopped until a restart. Made from reading the code and the TMC driver, which does the same; the case itself has not been made to happen.

**Not done:** the 5160 has not been made to fail this way on purpose. `N53CX`, `N53CASPI` and `TMCX` 5 have not run on a real card.

Tests: `tools/c400prb/wrtest.c` (`WRTEST` alone lists the adapters and disks; `WRTEST ha driver id lun lba over` writes, and refuses if adapter `ha` is another driver), `drivers/wd33_aspi/WD33TEST.C` (`/WRITE`). Both save the sectors first and put them back.
