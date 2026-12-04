# T130X.MPD stage 2 on the 5160 (2026-12-04, #61)

Driver md5 `1D39F14A...` (CRC32 `C2706629`), IRQ 3, `Polling` deleted (`tools/c400prb/REGDEL.EXE`); stage 1 kept as
`C:\WINDOWS\SYSTEM\IOSUBSYS\T130X1.MPD`, `C:\T130X_S1.REG` restores its `Polling="1"`. Boot 592 clean.

The BlueSCSI never disconnects, so stage 2 must behave as stage 1 here:
- `C400PRB 1 5 0`: `C400PRB_stage2.TXT` byte-identical to `../2026-12-03_t130x_card/C400PRB_t130x.TXT`.
- `WRTEST 1 5 0 2097000`: PASS, saved sectors restored and checked.
- `DAYNAPRB 1 5 1 -arp 192.168.68.1 -src 192.168.68.64 -s 3` (`DAYNAPRB_stdout.txt`): ARP reply in 37.3 ms
  (stage 1: 28.8). Minimum READ 9.5 ms (stage 1: 9.0-9.4); the means are higher because this run received 23 frames
  (stage 1: none).
