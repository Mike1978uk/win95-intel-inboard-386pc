# Disconnect and reselection: bed model works, BlueSCSI does not disconnect (2026-12-04, #61 stage 2)

`tools/c400prb/RESELTST.EXE target lun` (DOS box) runs READ(6) of one sector twice by hand: IDENTIFY 80h (control),
then C0h (disconnect allowed). On DISCONNECT it frees the bus, arms select enable and the 53C400 gate, waits for the
reselection, answers it with BSY and finishes the command; then compares the two sectors.

- **Card** (`RESELTST_card.TXT`, BlueSCSI ID 5 LUN 0): no DISCONNECT with C0h either; both reads identical. The
  firmware never disconnects (`cloud/bluescsi/REPORT.md` finding 2), measured now. Reselection on the card needs the
  firmware's commented-out `scsiDisconnect()`/`scsiReconnect()` brought back (`cloud/bluescsi/DESIGN.md` B.3).
- **Bed** (`RESELTST_bed.TXT`, `vm_5160_dbg`, disk ID 6, T130B `disconnect = 1`, fork `auto-irq9` model): DISCONNECT
  before data, reselection with C0h on the bus, IRQ 3 fires (BAS 10h in the handler), IDENTIFY 80h back, 512 bytes
  same as the control.
- **Bed/card gap** (`PRBIRQ_bed.TXT` vs `../2026-12-03_irq3_card/PRBIRQ.TXT`): with the gate on, the bed's handler runs
  twice, the card's once. The model raises the IRQ when 53C400 control bit 4 is set even with nothing pending
  (upstream code, `scsi_ncr53c400.c`, gate write); not changed. The driver must treat an interrupt with BAS bit 4
  clear as spurious.
