# A write with too little data must not spoil the next sector, 2027-01-02

**The fault.** When a drive asked for more data than the program had supplied, the T130B drivers sent made-up bytes to keep the SCSI bus moving. The drive wrote them: the next
sector was lost. Windows and DOS were told the write had gone wrong, but not that a neighbouring sector had changed. Found by [comparing our drivers](../../published_drivers_side_by_side_2027_01_02.md):
the WD33C93 drivers already refused, and the TMC Windows driver does in most cases. It needs a program and a drive that disagree about the length, which is rare; no loss is known.

**The fix.** The driver resets the SCSI bus and reports the error. Nothing more is written.

**Test:** write two sectors, then a two-sector write with data for one, then read the second sector back. 86Box, T130B, disk on ID 6.

| Driver | Bytes of the next sector kept |
|---|---|
| `T130X.MPD` 9, `c5143a99` (published 12-31) | 2 of 512 |
| `T130X.MPD` 10, `399ab310` | 512 of 512 |
| `T130ASPI.SYS` 4, `8d6dc092` (published 12-31) | 2 of 512 |
| `T130ASPI.SYS` 5, `9ae5631a` | 512 of 512 |

The 2 that were kept are bytes that happened to be zero. Every other check in the same runs passed, old and new: [DOS output](dos_old_then_new.txt).

**Second change, Windows only.** If Windows resets the bus while the BlueSCSI's network holds it, the driver now asks Windows for the next request. Before, it never did, and all SCSI
could have stopped until a restart. Made from reading the code and the TMC driver, which does the same; the case itself has not been made to happen.

**Not done:** the 5160 has not been made to fail this way on purpose. `N53CX.MPD` and `N53CASPI.SYS` come from the same source and have the fault; the fixed builds are not tested or published yet.

Tests: `tools/c400prb/wrtest.c` (`WRTEST ha id lun lba over`), `drivers/wd33_aspi/WD33TEST.C` (`/WRITE`). Both save the sectors first and put them back.
