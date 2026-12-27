# X52b on the bed - 2026-12-03, `vm_5160_dbg`, 800x600x16

Build `%TEMP%\m8x52b`: first run used M8DISP.DRV 92,688 B (md5 d6794a83) + M8DD32.DLL 128,000 B
(0708bd72), installed as `M8X49.DRV` / `M8DD32.DLL`. The tree was rebuilt at 11:07 (styled/dashed lines
queued in m8hw.c), so everything was rerun with M8DISP.DRV 92,768 B (md5 59a5ab48) + M8DD32.DLL
128,000 B (d24799c2). Only the second build is in the files here.

- M8BENCH (`M8BENCH.TXT`, label `x52c`, header driver `m8x49.drv`, 800x600x16) vs `bed_after8d`:
  pixels **same in all 36 tests**, including lines, lines_hv, lines_dash. No hang. The first build
  (label `/?`) was also same in 36. Bed speeds do not rank anything.
- M8D3DF 640x480x16 `hal` (`M8D3DF.TXT`, label `x52c`): 16 HAL tests complete, no hang or fault; 8.3-95 fps
  (hal_tiny 8.3, hal_static 70.6, hal_clip 95.2, hal_depth 41.3). First build ran too.
- Not run: 8 bpp, card.
- Image restored from the pre-run copy.
