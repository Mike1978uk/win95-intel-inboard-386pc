# Two WD33C93 cards: WDATXT-FASST and CEI 3Plus (2026-12-29)

## Update, 2026-12-29 evening: Vortex286's files read. This replaces the "not found" lines and the verdicts below

Sources: Vortex286, [VOGONS replies 107 and 108](https://www.vogons.org/viewtopic.php?t=112093&start=100) (three attachments, saved by the owner; not in
this repository) and [VCF, "WD7000-ASC dos drivers and tools?"](https://forum.vcfed.org/index.php?threads/wd7000-asc-dos-drivers-and-tools.1254190/), posts 8, 11, 13.

| | WDATXT-FASST (8-bit) | CEI 3Plus (16-bit) |
|---|---|---|
| Ports | WD33C93 at base+0, +1; WD83C580A at base+8: read = jumpers W1, write = control | WD33C93 at base+0, +1; memory pointer +2; command and switches +4; memory data +6 (words) |
| Base | 200h-3E0h by jumper; the BIOS uses 340h | 320h, 330h, 340h, 350h |
| Control | bit 7 chip reset, 6 IRQ on, 5 SCSI bus reset, 3-2 DMA channel (0 = none) | bit 1 IRQ on, 3 byte order reset, 4 chip-to-memory transfer, 8 chip reset, 9 LED |
| IRQ | 2 to 7 | 5, 10, 11, 15 |
| Data | DMA 1 or 3, polled, or blind | the chip fills 64 KB on the card; the PC reads it through a port. No DMA channel |
| SCSI clock | 10 MHz | 10 MHz |
| BIOS | 3.33 of 1987-1989, have it: `atxtboot.rom`, 8 KB, checksum right, md5 `042f0ce4...` | 3.11 of 1993, have it: 8 KB used, checksum right. Needs a V20 or better |
| Drivers | SST 3.35 for DOS, CD-ROM included, ran on Vortex286's card | none found; the BIOS text names an "Infosys device driver" |
| Real card | works in a real PC, Vortex286's (12-30); our DOS driver runs on it (01-01) | Vortex286's: our DOS driver finds it, commands fail (01-01, [notes](captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)) |
| Slot | 8-bit | 16-bit only: the high memory chip has no path to the low half of the bus (12-30) |

- The WD83C580A datasheet confirms the control bits. Its wait-state output is not connected on this card.
- WDATXT BIOS: looks for the chip at 340h, 350h and 360h, each a different kind of card (post 11). It uses `INS`/`OUTS` if the processor has them.
- CEI command bits, from [Vortex286's replies of 12-30](https://www.vogons.org/viewtopic.php?t=112093&start=100): bit 2 is always clear and, with bit 3, chooses which memory chip starts; bit 12 is set once,
  at 0BFBh of the BIOS; a test with 1234h decides between 8 and 16 bits.
- WDATXT, same replies: BIOS 3.33 loses the high byte of the count in DMA mode (put right in 3.35), so a driver must always set all three. W1 13-14 and 15-16 are
  "reserved" but can be read at base+8, bits 6 and 7. BIOS 3.33 and 3.35 look for this card at 340h and a WD7000 at 350h.
- Third card with this chip: the **Maynard 16-bit SCSI Adapter**, in 86Box already (its model: WNT50). Our drivers cover all three.
- CE-Infosys's own OS/2 driver, `CEOS2.ADD` of 1993, found by [Vortex286](https://www.vogons.org/viewtopic.php?p=1465566#p1465566) and read 12-30 (not run): the same transfer
  method as ours; control word 0Ah idle, 1Ah running; reselection on; a path for an 8-bit variant of the card.
- Chip register 11h, bits 4-6, sets the shortest time per byte without synchronous transfers too. At 10 MHz: 0 = 1.6 us, 40h (WDATXT BIOS) = 0.8, 20h = 0.4
  (the OS/2 driver, and now ours); the 3Plus BIOS and the OS/2 driver's `/SL` use 60h. 86Box ignores it: only a real card shows the difference.
- No zero-wait-state jumper is recorded for any of the three. The WDATXT's wait-state pin is not connected.

**Verdict:** WDATXT-FASST **go** for 86Box, first of the two. CEI 3Plus **go** as the second; everything needed to start is here. Windows 95 drivers
come after each card starts from its own BIOS in the emulator.
**Fetched from the VCF thread, 12-29:** `WD7000 3.33.ZIP` (post 8: BIOS, DOS drivers 3.33) and `SST SCSI Utilities 3.35.zip` (post 4: DOS drivers with CD-ROM,
tape and disk tests). Copyright Columbia Data Products. Release 3.35 needs one of the manual's IRQ settings on this card. Nothing more is needed to start.

## First research, before the files

**Not read:** VOGONS [t=112093](https://www.vogons.org/viewtopic.php?t=112093) refused the fetch (HTTP 403), so neither replies 107/108
nor the two VCF threads or attachments were seen. Vortex286's claims here come from
`docs/next_session_2026_12_30.md:47-55`. Nothing was downloaded from the attachment list.

"Source" is what a source states; "inferred" is mine.

Sources: [book] [PC Engineer's Reference Book vol. 3](https://vtda.org/books/Computing/Hardware/pc_engineers_vol3_misc.pdf);
[cat] [WD product overview, fall 1988](https://www.rsp-italy.it/Electronics/Databooks/Western%20Digital/_contents/Western%20Digital%20Product%20Overview%20fall_1988.pdf);
[list] [WD product list](https://www.minuszerodegrees.net/manuals/Western%20Digital/wdcontr.txt);
[faq] [SCSI FAQ](https://scsifaq.sitemux.net/scsifaq.html).

## What 86Box already has (both cards)

- Chip core, 1290 lines: `86box_next/src/scsi/scsi_wd33c93.c`. Indirect and direct register access (1252-1289), polled
  byte I/O through the data register (1079-1098, 1140-1173), DMA through board callbacks (521-590), IRQ (48-55),
  select, select-and-transfer, transfer info and pad (962-1065).
- Not there: reselect, wait-for-select, set IDI and translate address fall to "not implemented" (1058-1062).
- Board examples: `scsi_maynard.c` (409 lines; ports, IRQ, 8- or 16-bit DMA at 105-180; no BIOS).
  `scsi_pc9801_55.c` loads a BIOS ROM beside this core (447). A second, separate B-chip model is in `scsi_wd33c93b.c`.

## WDATXT-FASST

**What it is.** Source: 8-bit "unintelligent" host adapter for XT and AT, target or initiator, shipped with FASST
software diskettes [list]; [cat] says "with SST software package".

**Addresses and jumpers** (source: [book] p.240)

- W1: all out = single-byte programmed I/O; 1-2 = DMA 1; 3-4 = demand-driven ("blind") I/O; DMA 3 = 1-2 with 5-6
  (my reading of the table layout).
- W2 I/O base: 16 choices, 200h-3E0h. No default marked, "200" is printed twice (second is 2A0h, inferred), and the
  table says "Try reversing the above!".
- W3 BIOS: C800h (default), CC00h, D000h, D400h, D800h (also starred), DC00h.
- W4 IRQ 2-7, each with extra W1 pins; W5 ties W1 to W2.

**Missing:** port layout inside the window, window size, WD83C580A registers, how blind I/O waits, BIOS size, SCSI
clock, which WD33C93 revision. The [book] address table needs checking against the card.

**WD83C580A.** Source: "PC Bus Interface Controller": PC bus interface, software-enabled IRQ, software-selected DMA
channels, handshake for two DMA channels ([datasheet index](https://www.datasheetarchive.com/?q=WD83C580A+), OCR
fragments only). 86Box has no model of it. It is the main unknown.

**BIOS.** `atxtboot.rom` inside `WD7000 3.33.ZIP` on VCF (source: the handoff). Not opened, not found elsewhere.
V20 or 286 needed: **not found**; the dump answers it.

**Drivers.** "No known drivers" is not established: WD shipped software with it [list][cat]. No copy found.

- Columbia Data Products wrote the DOS drivers and BIOS for the WD7000 and licensed SST to WD in 1988 [faq]. That
  `3.33` is an SST release that may drive this card is inferred, from the version numbers
  [Microsoft KB64515](https://ftp.zx.net.nz/pub/Patches/ftp.microsoft.com/MISC/KB/en-us/64/515.HTM) gives (3.3-3.36).
- WD7000-FASST2 is a different card: a Z80 drives its WD33C93
  ([Linux wd7000.c](https://www.kernel.org/pub/linux/kernel/people/marcelo/linux-2.4/drivers/scsi/wd7000.c), which does not
  name WDATXT). Its Linux, NT and SST IV drivers should not be assumed to work here (inferred).
- ASPI for this card: **not found**. SST IV had an ASPI manager, for BIOS 3.36+ FASST2-type cards [faq].
- Windows 3.x: SST drivers for 7000 FASST only (KB64515). Windows 95: none found; Columbia said unsupported except in
  DOS mode [faq]. A working DOS driver would still give 95 compatibility-mode disks (inferred).

**Emulator test from its own BIOS:** yes in principle, once ports and WD83C580A are known. Not possible from public
pages alone.

**Real card:** Vortex286, per the handoff's "Vortex286's two cards". Whether it works and he will test: not stated.
No other owner found.

**Size (inferred):** 86Box board plus glue chip about 400-600 lines on the existing core (TMC-950: 545, whole model).
Windows driver about the TMC-950's 838 or somewhat more: the chip runs the SCSI phases, the glue and DMA add work.
[Linux wd33c93.c](https://elixir.bootlin.com/linux/latest/source/drivers/scsi/wd33c93.c) is a reference for the chip.

## CEI 3Plus

Source (handoff only): 16-bit ISA, WD33C93, files attached but not opened.

- I/O, memory, IRQ, DMA, jumpers: **not found**. Maker, date, other chips: **not found**.
- BIOS: **not found**, including whether it has one.
- Drivers (DOS, ASPI, Windows): **none found**. Absence in searches does not prove none exist. No link to WD7000
  drivers found.
- 86Box: only the chip core applies; the board layer is unknown. Emulator test from its BIOS: cannot say.
- Real card: Vortex286, same caveat. No other owner found.
- Size: cannot estimate. If it resembles the Maynard card, about 400 lines of board code (inferred, weak).

## Files that need the owner's OK

| File | Where | Would answer |
|---|---|---|
| `WDATXT.TXT` | VOGONS t=112093 | port map and behaviour (the "trace") |
| `WD83C580A.pdf` | VOGONS t=112093 | glue chip registers, DMA/IRQ, blind I/O |
| `WD7000 3.33.ZIP` | VCF thread linked in reply 107/108 | BIOS, V20/286 need, whether DOS/ASPI drivers cover WDATXT |
| `CEI 3Plus SCSI.zip` | VOGONS t=112093 | everything about the CEI card |

Attachment and VCF URLs were not obtained (403). The owner can copy them from the thread in a browser.

## Verdicts

- **WDATXT-FASST: ask Vortex286 for** confirmation the card works and he will run test builds, plus a photo showing
  chips and jumpers. With the owner's OK for the three WDATXT files, likely **go** for 86Box if they give the port map.
  Size near TMC-950.
- **CEI 3Plus: ask Vortex286 for** board photos, chip list, jumper settings and what the zip holds (or the owner's OK
  to read it). **No-go** until a port map exists. Size unknown.
