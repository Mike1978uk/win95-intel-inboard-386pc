# Dawicontrol ISA SCSI cards: DC-93 MACH 1 and MACH 2 (2027-01-01)

Raised by Vortex286, [VOGONS t=112093](https://www.vogons.org/viewtopic.php?t=112093&start=120) (he does not own one). The maker's packages and manuals were downloaded the same day at the owner's request; they are not in git.
Sources: [page] [maker's download page](http://www.dawicontrol.de/html/scsi.php) (answers plain http only; also [.com](http://www.dawicontrol.com/html/scsi.php));
[card manual] [dc-93mach1.pdf](http://www.dawicontrol.de/manuals/dc-93mach1.pdf); [software manual] [software-uk.pdf](http://www.dawicontrol.de/manuals/software-uk.pdf);
[photo] [computer-retro.de](https://computer-retro.de/Multi-IO.html), [the picture](https://computer-retro.de/Bilder/Multi-IO/DC93-MACH1-DawiControl-1994-AMD-AM33C93A-16PC-1989-ISA-SCSCI-Controller.jpg).

**Short answer:** the maker still serves DOS ASPI and Windows 95 drivers, so writing our own is not the first job. Nobody publishes the port map, but the BIOS gives it (below), so an 86Box model is possible.

## The cards

| Card | SCSI chip | Floppy controller | Notes |
|---|---|---|---|
| DC-193 MACH 1 | AMD AM33C93A-16PC (stated by photo) | no (stated by card manual) | one board, "DC-93 MACH1", 1994 (photo) |
| DC-293 MACH 1 | same (inferred) | yes; GM82C765B, unfitted on the photographed board (photo) | |
| DC-393 MACH 2 | WD33C93 family, by its BIOS (below); which one not found | no (card manual) | "Fast SCSI" is stated by Vortex286; jumper J7 selects bus timing (card manual) |
| DC-493 MACH 2 | as the DC-393 | yes (card manual) | |

## The board (stated by photo unless marked)

- 16-bit ISA edge. The card manual says "any free 16-bit slot". Use in an 8-bit slot: not stated.
- AM33C93A, BIOS EPROM (28 pins), three programmed 20-pin parts (IC1, IC8, IC9), two 74LS245, 74LS373, 74F04, 16.000 MHz crystal.
- No RAM or FIFO chip visible (inferred). Vortex286: CPU-only transfers, BIOS uses 286 instructions.
- Inferred: one 74LS245 sits over each half of the connector, so data may be 16-bit. Not established.

## Jumpers (stated by card manual)

- I/O: 300h, 310h, 320h, 340h (default). ROM: C800h, CC00h, D800h (default), DC00h; ROM can be disabled.
- IRQ: 3, 5, 7, 12, 15. The manual gives both 3 and 5 as the default. No DMA setting.
- The French text prints CC00h twice; English and German give DC00h for the fourth.

## Files

| File | Size, date | Holds | Where |
|---|---|---|---|
| DC93M1.ZIP, v5.11 | 165,708 B, 2017-08-02 (server header) | MACH 1: BIOS `dos\M1BIOS.BIN` (Vortex286), drivers below | [link](http://www.dawicontrol.de/software/DC93M1.ZIP) |
| DC93M2.ZIP, v5.11 | 171,778 B, 2017-08-02 | MACH 2, BIOS differs (Vortex286) | [link](http://www.dawicontrol.de/software/DC93M2.ZIP) |
| v4.33 (2003), v4.40 (2003) | about 132-136 KB | older packages, seen listed for OS/2 | [ecsoft2](https://ecsoft2.org/dawicontrol-scsi-host-adapters), [os2site](https://www.os2site.com/sw/MARTIN/drivers/scsi/index.html) |
| v3.41 (1996) | 82,476 / 85,289 B | DOS, Win 3.1x, 95, NT, OS/2 | [c't driver CD list](http://www.edv-janssen.synology.me/html/ct_treiber_service/html/dawicont/scsi/files.htm) |
| card manual | 437,624 B, 2007 | jumpers, connectors | above |
| software manual, 14th ed. | 258,299 B, 2007 | driver switches | above |

Drivers (stated by page and software manual): `DC93Mx.SYS` for DOS and Windows 3.1 (ASPI and CAM), `DC93Mx.MPD` for Windows 95/98 (in `\WIN95`), `.SYS` for NT and 2000,
`.ADD` for OS/2, `.DSK` for NetWare; `DISKDRV.SYS`, `CDROM.SYS`, `SCSIFMT`. Switches include `/PORT=`, `/ID=`, `/LUN`, `/SN=`, `/!SN=`.

## Emulators and other drivers

- 86Box: no ISA Dawicontrol. `86box_next/src/scsi/scsi_pcscsi.c:2627-2654` has only Dawicontrol BIOSes for a PCI AM53C974 card.
- 86Box already has the chip core (`scsi_wd33c93.c`); only the board layer would be new (inferred).
- PCem, MAME, Linux, BSD: web searches found no driver or model for these cards. Their sources were not searched directly.
- A 2002 [openSUSE list thread](https://lists.opensuse.org/archives/list/users-de@lists.opensuse.org/thread/SP7WL7ZG3X54COR3XY2BJAQMVDEKVUA4) asks for a Linux module for a DC-93 MACH1 (search summary only; the page refused the fetch).

## Who has one

- computer-retro.de photographed a DC-93 MACH1. Whether the owner would test: unknown.
- The 2002 list poster (old, weak). No other owner found. Used cards appear on eBay (search summary).

## What the sources did NOT contain

- Page: chip names, ports, XT or 8-bit support. Card manual: chips, registers, transfer method, slot alternatives.
- Software manual: registers, DMA, any statement about 8088 or 8-bit slots. Photo: back of board, logic equations, any MACH 2.
- Total Hardware 99, stason.org, theretroweb, arvutimuuseum: no entry turned up in searches. web.archive.org refused us (429, and the fetch tool blocks it).

## Port map, from `M1BIOS.BIN` version 5.11

Read from the BIOS code (ours; offsets in the file). Base is the jumpered port.

| Port | Use | Where |
|---|---|---|
| +0 | chip register number | 6F7h, 701h |
| +1 | chip register data; status read through register 1Fh | 6F7h, 70Dh, 82Bh |
| +2 | bit 0 = 1 then 0: reset | 690h |
| +3 | data, a byte at a time | 32Bh, 3D3h |

- Data moves with `REP INSB`/`OUTSB`, 511 bytes after one look at the chip's data-ready bit, then one more look and the last byte. So the card must hold the
  processor until each byte is ready (inferred).
- Byte-wide data, so an 8-bit slot may work (inferred; needs a card).
- Copyright line: "1992 Advanced Micro Devices" for MACH 1, Dawicontrol for MACH 2.

## MACH 2 port map, from `M2BIOS.BIN` version 5.11

Same chip interface as MACH 1 (+0 number, +1 data, status through register 1Fh, count at 12h-14h), different data path. First look, not a full reading.

| Port | Use | Where |
|---|---|---|
| +0, +1 | chip register number, data | 796h, 7ADh |
| +2 | data, a word at a time, 257 words or fewer in one go (`REP INSW`/`OUTSW`) | 3E6h, 484h, 104Ah |
| +4 | read while data moves, probably a buffer's status | 1058h |
| +5 | bit 0 = 1 then 0: reset | 731h |

Word moves in blocks point to a buffer on the card (inferred). Word-wide data: 16-bit slot only. Its Windows 95 install file claims six ports from the base.

## Still missing

**For an 86Box model of MACH 1:** the BIOS window size, the interrupt's enable if it has one, what +2 reads back. The rest is above, and the chip is already in 86Box.
**For MACH 2:** the meaning of +4, the buffer's size, which chip of the family.
**A tester:** none known.

**Verdict:** MACH 1 model **go**. Maker's DOS and Windows 95 drivers exist, so ours are extended only if they fail on an 8088 or in an 8-bit slot.
