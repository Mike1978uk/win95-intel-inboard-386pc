# T130X.MPD stage 2 on the bed (2026-12-04, #61)

Bed `vm_5160_dbg`, ID 6 disk `c400test.img`, fork `auto-irq9` with the 53C400 gate fix (below) and a local
diagnostic (`IO_CENSUS` logs `SCSIC disc`/`SCSIC resel`, not committed). Driver md5 `1D39F14A...`.

- `disconnect = 1`: every command with a data phase disconnects and reconnects through IRQ 3. WRTEST and C400PRB:
  26 disconnects, 26 reselections (`scsic_disc1.log`), WRTEST PASS (`WRTEST_disc1.TXT`), C400PRB matches the stage 1
  table in `../2026-12-03_t130x_bed/README.md`. Boot scan: 7 of 7 (Zip REQUEST SENSE).
- `disconnect = 0`: no disconnects (`scsic_disc0.log`), WRTEST PASS, C400PRB byte-identical to the disconnect run
  (`C400PRB_disc0.TXT` = `C400PRB_disc1.TXT`, CRC32 `6CCEDF63`).
- Model bug found first: setting 53C400 control bit 4 raised IRQ 3 with nothing pending and recorded the line as
  raised, so the real reselection made no new edge and was lost; Windows' device scan then waited out every timeout
  (boot stalled). Fixed in the fork: the line is the gate AND the 53C80 interrupt.
- Not changed, upstream: `ncr5380_irq()` clears with `ncr->irq != 1` (should be -1), so a T130B with no IRQ calls
  `picintc(1 << -1)`.
