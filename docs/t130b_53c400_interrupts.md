# T130B: what the 53C400 can interrupt on

Research note for replacing polling with IRQ 3 in `drivers/t130b_mpd/src/t130x.c`. Static reading only; one
card result from our own captures is included and marked. "Inferred" marks anything the sources do not say.

Sources, all under `references/scsi_53c400/`:
- **DS** = `datasheets/ncr53c400/NCR_53C400.txt` (OCR; "p." is the printed page, "l." the line in the .txt).
- **SP** = `datasheets/ncr5380_sp1051/SP-1051_..._Mar86_djvu.txt` (53C80 core manual, "l." = line).
- **G** = `linux_current/g_NCR5380.c`, **N** = `linux_current/NCR5380.c`, **H** = `linux_current/NCR5380.h`.
- **LK** = `lkml_2017/2017_06_30_249.txt`; **MPD** = `bluescsi/T130MPD.md`.

## Interrupt sources

| Source (plain name) | Enable | Raised when | Cleared by | Cite |
|---|---|---|---|---|
| SCSI buffer ready (CSR bit 5 enables, bit 1 reports) | CSR 0x20 | Read: SCSI-side buffer full, ready to swap in the empty one. Write: buffer drained to SCSI, ready to swap in the host-filled one. One per 128-byte buffer swap. | Reading the CSR (bit 1 is latched, cleared on read) | DS p.7 l.277-292; p.12 l.633-637, 660-668 |
| 53C80 interrupt (CSR bit 4 enables, bit 0 reports "gated 53C80 IRQ") | CSR 0x10 | Any enabled 53C80 condition (next table). Initiator read: bit 0 is held back until the last block has been read out by the host | Reading 53C80 register 7 (base+F), or chip reset | DS p.7 l.294-309; p.12 l.639-643; p.13 l.676-682 |
| Shared interrupt (CSR bit 3) | CSR 0x08 | Open-drain line for PS/2 style sharing; re-armed by an I/O write to 02Fx | Write to 02Fx | DS p.7 l.330-337; p.12 l.645-650 |
| Interrupt level (switch register bits 2-0) | Strobed in at reset from external switches: 2,3,4,5,6,7 | Chooses the line only | n/a | DS p.13 l.696-722 |

Line: the IRQ pin is an active-high output, active pull-up in normal mode, open-drain in shared mode (DS p.5
l.141-145). The datasheet never says level or edge. Inferred: level, held until the cause is cleared, because every
source is described as "cleared by reading". Nothing says what the T130B does between pin and ISA line.

53C80 conditions behind CSR 0x10 (DS p.7 l.296-309; SP l.2067-2120, 2227-2245, 3005-3043, 3280-3287):

| Condition | Enable (53C80 mode register / select enable) | Notes |
|---|---|---|
| Selection / reselection | Select Enable register nonzero; no mode bit | BSY false, SEL true, our ID bit on the bus for 400 ns; I/O true = reselect |
| End of DMA (EOP) | Mode bit 3 | EOP is raised by the 53C400 when the block counter reaches zero. Mode bit 1 (DMA) stays set after it (SP l.1606) |
| Phase mismatch | Mode bit 1 (DMA mode) only | On REQ going false to true while the bus phase differs from the target command register. Initiator only |
| Loss of BSY | Mode bit 2 | Clears initiator command bits 0-5 and DMA mode |
| Parity error | Mode bits 5 and 4 | |
| SCSI bus reset | none | Resets the 53C80 registers; RST is not latched |

## 1. Sources, enables, clearing

Bit names confirmed against DS p.12-13 (l.609-682): 0x80 reset (w) / 53C80 registers accessible (r), 0x40 direction
(1 = SCSI to host), 0x20 buffer interrupt enable, 0x10 53C80 interrupt enable, 0x08 shared, 0x04 host buffer not
ready, 0x02 SCSI buffer ready, 0x01 gated 53C80 IRQ. All match Linux (H l.159-170). The Linux name
`CSR_SCSI_BUF_RDY` for 0x02 is "SCSI buffer ready"; the datasheet says it is latched and cleared by reading the CSR.

Bit 7 reads 0 while the 53C400 moves data between the 53C80 and the SCSI buffer; the 53C80 registers must not be
touched until it is 1 (DS p.12 l.615-625, p.8 l.350-352). A 53C80 interrupt during the data phase sets bit 7
itself, so the host can read the cause (DS p.8 l.314-319).

Block counter: 8 bits, 0 = 256 blocks, decrements per buffer swap, writing it starts the SCSI-side transfer, zero
raises EOP to the 53C80 (DS p.6-7 l.240-251; p.13 l.684-693).

## 2. 53C80 conditions with block transfer

- Block counter zero gives EOP, hence "end of DMA" in the bus and status register bit 7 and, with mode bit 3, an
  IRQ. The datasheet's own read-out of the flow: confirm with bus and status bit 7 (DS p.8 l.323-328; flow chart
  p.29).
- A phase mismatch ends a DMA cycle early, with an IRQ if DMA mode is set (DS p.7 l.253-255; SP l.3016-3043).
  The datasheet states DRQ does not clear on a phase mismatch (DS p.11 l.543-544).
- Block counter and early termination: Linux's author concluded the counter counts buffer swaps remaining, so it
  cannot give a byte residual (LK l.36-40 and the summary in `references/scsi_53c400/README.md` section c).
  Short transfers need a 53C400 reset (G l.559-562).
- SP l.3740-3745: resetting DMA mode after an EOP or phase mismatch interrupt is recommended; set it again
  before starting DMA for the next phase.
- Receive quirk: in DMA receive the 5380 latches and ACKs one more byte after the DMA side has finished; leaving
  DMA mode loses it (N l.1575-1594).

## 3. Cheapest interrupt-driven READ and WRITE

Answer: the datasheet gives no per-command recipe. What it gives:

- **First block ready:** only CSR 0x20, and that fires per buffer, not once. Getting "first block only" means
  enabling 0x20, taking the first interrupt, then writing the CSR again without 0x20. Inferred; not in any source.
- **Target entered STATUS (command finished):** the phase-mismatch interrupt, which needs DMA mode still on and a
  fresh REQ edge in STATUS. Because EOP does not clear DMA mode (SP l.1606), the mismatch is armable after the last
  block. Inferred; whether REQ rises after the EOP interrupt was serviced is not documented.
- **Whole read in one interrupt:** CSR 0x10 with mode bit 3 gives EOP at block counter zero, and for an initiator
  read that IRQ is held until the host has taken the last block (DS p.13 l.679-682). That is one interrupt per
  READ of N blocks, with no per-block interrupt, if the host reads each block in the meantime.

READ of N blocks (inferred sequence, from DS p.29 flow chart and G l.526-571):
1. TCR = DATA IN, mode = DMA + EOP interrupt, write start-DMA-initiator-receive (base+F), CSR = 0x50 (+0x20 if the
   first-block wait should sleep), write block counter = N.
2. Sleep. First interrupt (0x20) or the first host-buffer-ready.
3. For each block: host buffer not ready (bit 2) must be false before reading the port; a read while not ready
   returns stale data (`t130x.c` header comment; G l.529-549). The datasheet offers no interrupt that says the
   next block is ready except 0x20 per block, so blocks 2..N cost a CSR read each or an interrupt each.
4. Gated IRQ after the last block read: read register 7, read bus and status for end of DMA, clear DMA mode, then
   STATUS and MESSAGE IN by PIO (G l.564-571; N l.793-795).

WRITE of N blocks (inferred): same setup with direction bit clear and assert data bus set; the first block can be
written at once because the host buffer starts ready. After the last block the host must also see Last Byte Sent
(target command bit 7, DS p.10 l.467-478) and end of DMA before leaving DMA mode (G l.645-655). Datasheet gives
no "last buffer drained" interrupt other than 0x20 and the 53C80 EOP IRQ.

Card result (our capture, not the datasheet): `docs/captures/2026-12-05_daynanet_card/HOLDTST_3.TXT` l.15-19 and
`tools/c400prb/holdtst.c` l.154-205: one-block read with CSR = 0x70, a block became ready (CSR read back 0xF2) and
no IRQ 3 arrived in 61 ticks. So on the T130B the 0x20 interrupt did not reach IRQ 3 in that test. Cause not
established (gate on the board, a chip behaviour, or the test). The 53C80 interrupt through bit 4 does reach IRQ 3
(`docs/t130b_miniport_plan.md` l.80-82). Plan l.126-128 records the phase-mismatch interrupt not latching either, but
that run held REQ off, so it did not test a real REQ edge in a different phase.

## 4. What the existing code does

- **Linux g_NCR5380 (53C400):** writes `CSR_BASE` = 0x10 only (G l.386, H l.170); never enables 0x20 or 0x08
  (grep: those names appear only in H). The 53C80 IRQ serves reselection and DMA end in `NCR5380_intr`
  (N l.850-925). Block transfers busy-poll CSR bit 2 and bit 0 (G l.529-555, 598-621); no sleeping on a block.
  Gated IRQ bit 0 is ignored for the final block, "Ignore End of DMA interrupt for the final buffer" (G l.530-533).
  Disconnect needs an IRQ (`can_disconnect = irq != NO_IRQ`, N l.973-975).
- **Chip caveats in Linux and the thread:** DTC436 (53C400A): "CSR_GATED_53C80_IRQ and BASR_END_DMA_TRANSFER can't
  be trusted on this board" (LK l.92-93); host-buffer index corrupted mid-transfer (`2017_06_27_872.txt` l.23); on a
  write, a target that disconnects stops the transfer with an IRQ after the counter already moved, so the last
  block may be unwritten (LK l.28-40). These are about the DTC3181E/53C400A, not the T130B; no T130B report found.
  Linux polls CSR up to 10000 times, then resets the chip if bit 7 never sets (G l.490-510).
  DTC436 also hangs without a 4 us delay between CSR reads (G l.497-498). The 5380 itself can lose interrupts
  (DP5380) (N l.850-860).
- **Linux t128:** a different board, memory mapped, 5380 only, no 53C400 buffer. IRQ is autoprobe only
  (`linux_t128/t128.c` l.59, 108). Nothing for our questions.
- **T130.MPD (Trantor's Win95 driver, static):** never writes Select Enable and sends no IDENTIFY (MPD findings 1-2).
  HwInterrupt `0x109a4` completes the request in progress; a 2 ms `RequestTimerCall` finishes it when no
  interrupt comes (MPD finding 4). Data goes through base+4 in 128-byte blocks with word I/O, remainder by PIO
  (MPD "Data-out not a multiple of 128"). The interrupt does not drive data.
- **T13B.SYS (NT):** the README has no code. Strings show probe by I/O base and "TrantorHwInitialize: Do Nothing"
  (`ddk_trantor/README.md` l.39-47). IRQ use and block method are unanswered there.
- **Trantor NT docs:** `t130b_docs/archive_org_NT_130_ZIP/NT_130.ZIP` WINNT.DOC says jumper IRQ 5 by default and 3 or 7
  allowed.

## 5. T130B board facts

- IRQ choices 3, 5 or 7 by jumper: WINNT.DOC above; `t130b_docs/minuszerodegrees_MAN35/MAN-35.txt` l.2444-2446
  ("/In sets the interrupt channel, for example 3, 5, or 7... set the jumpers on the adapter to match"); our own
  `docs/t130_mpd_review_2026_09_26.md` l.182.
- Our card runs IRQ 3 (CLAUDE.md hardware list). The 53C80 interrupt gated by CSR 0x10 reaches it
  (`docs/t130b_miniport_plan.md` l.80-82).
- Not established: whether the board wires the 53C400 IRQ pin straight to the jumper or through glue; whether CSR
  0x20 reaches it (see card result above); whether the board uses the chip's switch register for the level.
  The datasheet describes the memory-mapped chip, not this I/O-mapped board (`references/scsi_53c400/README.md` l.26).

## Not found in the sources

- Any T130B schematic, jumper sheet or register document.
- Level versus edge of the IRQ output.
- A statement that CSR 0x20 fires once, or only at the first buffer, or on the final buffer.
- Whether bit 1 / 0x20 interrupts assert when the block counter reaches zero.
- What the 53C400 does with a phase mismatch REQ edge after EOP in an initiator read (timing of the gated IRQ
  against a STATUS-phase REQ).
- Any Linux or vendor driver that enables 0x20.
- 53C400 errata other than the DTC436 reports above; no NCR 53C400 errata sheet.
- Source for T13B.SYS or the real T130.MPD interrupt logic beyond MPD's static notes.
