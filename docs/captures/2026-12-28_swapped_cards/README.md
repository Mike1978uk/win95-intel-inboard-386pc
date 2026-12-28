# TMC-840, 841, 880 and 881: cards that swap two signals, 2026-12-28

These cards have the Seagate ST01's addresses but report the SCSI signals MSG and C/D in each other's place. Vortex286 pointed it out for the
840 and 841 ([post](https://www.vogons.org/viewtopic.php?t=112093&start=100)); [NetBSD's driver](https://github.com/NetBSD/src/blob/trunk/sys/dev/isa/seagate.c)
has it for all four. Our page listed them as supported; the first drivers could not have run them. Our own research note already had the swap in its table:
the page was not checked against it.

**The fix:** SCSI has no phase with MSG and without C/D, so the first status that shows only one of the two tells how the card is wired. Decided once per start.

Tested on an emulated ST01 with the two signals swapped ([change](swapped_card.diff), test only). **Not tested on one of the real cards.**

| Driver | Card | Result |
|---|---|---|
| DOS, published (`e97e7e18`) | swapped | [no drives found](dos_swapped_published.txt) |
| DOS, new (3,053 bytes, `1f014038`) | swapped | [PASS](dos_swapped_new.txt), 245 KB/s reading |
| DOS, new | ST01, TMC-850M | [PASS](dos_st01.txt), [PASS](dos_tmc850m.txt) |
| Windows 95, new (8,192 bytes, `9d12fae6`) | swapped | [PASS](windows_swapped.txt), CD file identical |
| Windows 95, new | ST01 | [PASS](windows_st01.txt) |
| Windows 95, new | TMC-850M | [PASS](windows_tmc850m.txt), CD file identical |
| Windows 95, new | TMC-850M, CD drive that takes 3 s per read and keeps the bus | [PASS](windows_tmc850m_slow_cd.txt), CD file identical, longest freeze [0.64 s](windows_tmc850m_slow_cd_freeze.txt) |
| Windows 95, new | TMC-850M that loses bytes while reading | every byte right, 27-46 KB/s; the run was [stopped before its end](windows_tmc850m_loses_reads.txt) |

## Speed

The first version of the fix wrote 20 % slower: it added a step for each of the 32 bytes per block that wait for the drive. Those bytes now compare the
status directly first. ST01, one machine, settled, two runs each:

| Windows driver | Write | Read, 64 KB pieces |
|---|---|---|
| published (`e0bef030`) | 960-977 KB/s | 889-949 KB/s |
| first try (`8039a468`) | 750-810 | 849-925 |
| new (`9d12fae6`) | 1,178-1,292 | 846-979 |

## One slow test machine

One of the two TMC-850M machines was slow with every driver, and Windows on it stood still for seconds with the CD drive that keeps the bus. It looked like
a fault of the new driver until the drivers changed places:

| | Machine A (`vm_tmcslow`) | Machine B (`vm_tmcw`) |
|---|---|---|
| New driver, disk alone: write, 4 KB reads | 186, 83 KB/s | 667-747, 577-579 |
| Published driver, disk alone | 201, 84 | - |
| New driver, slow CD drive, longest freeze | 3.7 and 6.2 s | 0.54 and 0.64 s |
| Published driver, slow CD drive | 0.5 and 3.3 s | 0.38 s |

Changing the card's address (CE000, DE000) moved nothing. The cause is in machine A's own disk images and was not looked for further; do not measure on it.
