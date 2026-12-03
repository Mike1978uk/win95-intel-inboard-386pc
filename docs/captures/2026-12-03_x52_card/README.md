# X52 + queued styled lines + X23 F2/F3 4 on the card - 2026-12-03, boot 586, 800x600x16

Driver `M8X52.DRV` 92,896 B + `M8DD32.DLL` 128,000 B: commit `7da34bc5` (ESI/EDI fix) plus the tree's
X52 work (rows widened per run, flat-source copies), styled lines queued (`m8hw.c`) and F2 4 / F3 4 (`m8d3d.c`).
Bed run of the same source: `../2026-12-03_x52b_bed/`.

- M8BENCH `card_x521` vs `card_x45i_1,2` (`bench_vs_x45i.txt`): pixels same in all 36; lines_dash 1.05;
  geomean 0.975 from mem_to_mem 0.29 (its known slow mode); the rest 0.93-1.28. One run.
- FB16CHK: 0 pixels differ. M8X4 (`M8X4.TXT`): flat odd-offset copies 1 engine copy + 6,912-7,680 px, as `card_edge`.
  The card's M8X4.EXE predates the tree's "desk" case, so that case did not run.
- M8D3DF `hal` 640x480x16: all 16 HAL tests complete, no hang or fault; lit counts equal the bed's (hal_static 240,
  hal_depth 2841). Open: hal_depth's probe pixel reads 0000 (expects 07e0) on bed and card alike; 11-07 read 07e0
  with a different scene (lit 11,121). Not yet known whether the probe point or the depth test changed.
