# VideoWin (Roy Longbottom) on the bed, 800x600x16 (2026-12-01)

`OneWin.exe RUNSECS 5`, run by the agent with its window shown, current mode, on `vm_5160_dbg` realigned to
the card (`captures/2026-12-01_pg640_bed/`). Source and downloads:
`http://www.roylongbottom.org.uk/Graphics%20Benchmarks.htm` (plain http only), files in
`Downloads\test_titles\longbottom\`. Took ~25 min (header 0:19:39, end 0:44:44). The first header in
`VideoLog.txt` is a run started hidden by the agent and killed at its 10 min limit: start it with
`show_window`.

| | BitBlt1 | Ellipse | Rectfill | SetPixel | DrawLine | BitBlt2 | Lines10K fps | Ellips1K fps |
|---|---|---|---|---|---|---|---|---|
| Bed, ours, 800x600x16 | 0.15 | 0.025 | 0.12 | 0.003 | 0.05 | 0.19 | 0.00 | 0.01 |
| 486/66 S3 VLB, 1024x768 16K (Longbottom) | 6 | 0.07 | 13 | 0.014 | 0.98 | 11 | 1.36 | 0.19 |
| ratio | 40x | 2.8x | 108x | 4.7x | 20x | 58x | - | 19x |

MP/s unless marked. Bed speeds do not rank work (the bed misprices port I/O); this run proves the bench runs
unattended and exits. What its shape says:

- CPU-bound tests (Ellipse, SetPixel) sit 3-5x behind a 486/66 VLB; bus-bound ones (fills, blits) 40-100x.
- Rectfill 0.12 MP/s = ~0.24 MB/s: the 16 bpp fill is sent to the card as pixels, at bus speed. Worklist
  X34 (A) (solid 16 bpp fills by the pattern registers) is the direct lever.
- BitBlt2 (screen to screen) 0.19 MP/s: also pixels over the bus, not an engine copy. Worklist X4 (exact-colour
  copies as engine copies).
- Not checked: whether the bench's `GdiFlush` + `GetPixel` end point waits for fb16's send.

Next: the card, ours at 16 and 8 bpp and ATIM8 at 8 bpp, twice each.
