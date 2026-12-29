# WD33C93 cards: what software and documents survive (2026-12-29)

Adds to `research_wd33c93_cards.md`. "S" = stated by the linked source, "I" = inferred. Nothing new was downloaded as an archive or ROM.
`DM` = https://discmaster.textfiles.com. `TR` = https://theretroweb.com. `BS` = https://bitsavers.trailing-edge.com/components/westernDigital.

## Answer in five lines

1. WDATXT: SST IV (1993) has ATXT modules, `WDCATXT.HAC` and `WDCATXT.DSK`, beside an ASPI manager (S).
2. WDATXT: the SST 3.36 owner's manual is on archive.org and has an ATXT chapter (S).
3. CEI: the maker is CE Infosys (also sold as Toolmaker); only OS/2 drivers were read; a DOS set, `5630-116.ZIP`, is listed on a dead FTP host.
4. CEI: our 3Plus is probably a relative of the C5630 / C5635 / C5610 boards (I).
5. The cards the ATXT BIOS probes at 350h and 360h are still unnamed. No Windows 9x driver found for either card.

## WDATXT-FASST

| Item | URL | Size | What it gives |
|---|---|---|---|
| SST IV release 1.0, 93 files, 1993 (S) | DM/browse/30027/wbiz0430-0439/wbiz0437.tar/wbiz0437/SSTIVREL.ZIP | parts below | `WDCATXT.HAC` 8.4 KiB, `WDCATXT.DSK` 13.3 KiB, `SSTASPI.SYS` 4.8 KiB, `SSTCDROM.SYS`, OS/2 files, `NT_BETA.EXE` |
| Same set, second copy (S) | DM/view/29631/ibm0130-0139/ibm0131.tar/ibm0131/SSTIVREL.ZIP/SSTASPI.SYS | 4.8 KiB | fallback |
| SST IV 1.1 update (S) | DM/browse/30057/wbiz0730-0739/wbiz0733.tar/wbiz0733/SST-4-11.ZIP | 11 files | newer ASPI and channel manager; `PARMS.TXT` gives `/PORT /IRQ /DMA /SYNC /NOPAR`; no ATXT module |
| SST 3.36 owner's manual, Jul 1990 (S) | https://archive.org/details/bitsavers_westernDigrWD7000SSTOwnersManualFASST3.36Jul90_5407528 | 5.4 MB PDF | ATXT setup, jumpers, switches (below) |
| SST 3.36.3, 1991 (S) | DM/browse/29630/ibm0120-0129/ibm0121.tar/ibm0121/WD7000.ZIP | 518 KiB | later DOS drivers; its notes name only the 7000-FASST |
| SST 3.3, 1989 disc copy (S) | DM/browse/2433/1st_Canadian_Shareware_Disc_1991.ISO/utils/columbia | 12 files | same names as our 3.33 zip (I); not needed |
| SST 3.36, 3.34 BIOS, NT 3.1 drivers, for WD7000 (S) | https://forum.vcfed.org/index.php?threads/wd7000-asc-dos-drivers-and-tools.1254190/ | 5-25 KB | made for the 7000; ATXT use not stated |
| ATXT card photos `ATXTfront/back.jpg` (S) | same thread | not shown | board layout |

From the manual (S, OCR text, check against the scan):

- Port 340h. BIOS C800h default, up to DC00h. IRQ 2-7. DMA 1, 3 or none. The BIOS takes the top 1 KB of RAM.
- W1: none = programmed I/O; 1 = DMA 1; 2 = blind I/O ("some drives don't support it"); 1+3 = DMA 3.
- No NetWare or UNIX for this card in 3.36. OS/2 in DMA mode only. `/SI` turns on synchronous transfers.

`HARDWARE.TXT` in SST IV lists NT as "under development" (S). Microsoft says a beta NT driver needed WD7000 BIOS 3.36+
([KB Q104604](https://www.infania.net/misc/kbarchive/kb/104/Q104604/index.html)). Whether SST IV runs with our 3.33 ATXT BIOS: not stated.

## CEI 3Plus

| Item | URL | Size | What it gives |
|---|---|---|---|
| `cei5630` OS/2 driver, 1993 (S) | DM/browse/21537/04-Drivers.zip/cei5630.zip | 14.8 KiB | `CEOS2.ADD`; ports 320h-340h; disconnect options; German and English readme |
| Later copy, 8 files (S) | DM/browse/13460/os2_94.zip/os2_94/I07/CEI5630.ZIP | 15.9 KiB | adds `HITLINE.DOC` |
| Unpacked, readme readable (S) | DM/view/41030/TOPOS2Vol3/TOPOS2Vol3.iso/treiber/scsi/cei5630/os2read.me | 4.9 KiB | read |
| `5630-116.ZIP`, "drivers for CE-Infosys SCSI adapter 1.16", Jan 1994 (S, search snippet only) | http://ftp.mpoli.fi/pub/hardware/HDD/OTHER/ | 254 KB | probably DOS and Windows (I). Host did not resolve |
| C5610 page: BIOS 3.11, WD33C93A, 16-bit, photos (S) | TR/expansioncards/s/computer-elektronik-infosys-c5610 | BIOS size not shown | BIOS banner "CE Infosys GmbH 1990-1993"; compare with ours |
| C5610 BIOS (S) | TR/expansioncard/bios/c5610-66ca6551d41d1579946945.bin | not shown | second ROM |
| C5610 jumper sheet, read (S) | TR/expansioncard/documentation/20046.pdf | 342 KB | ports 330/340/370/3E0, IRQ 5/10/11/15, BIOS C000-DC00 |
| C5630 (TIE-200) settings (S) | https://th99.classic-computing.de/c/C-D/20047.htm | page | ports 320/330/340, IRQ 5/10/11/15 |
| C5635 (TIE-250) settings (S) | https://th99.classic-computing.de/c/C-D/20048.htm | page | ports 320-350, same IRQs, adds floppy |
| FCC filing for model 5630, 1990 (S) | https://fccid.io/FPX4YDC5630 | page | maker's US office; no manual |

Our BIOS itself says "3Plus GmbH 1990-1993", "SCSI = CE_Infosys", "ISA Version" (read from the file in the CEI zip).
The C5635 has the same ports and IRQs as the 3Plus; whether it is the same design is not known.

## Chip documents and driver source

| Item | URL | Size | What it gives |
|---|---|---|---|
| WD33C93A data sheet and application notes, 1990 (S) | BS/WD33C93A_Data_Sheet_and_Application_Notes_Nov1990.pdf | 6.4 MB | commands, status codes, reselect |
| WD33C93A data sheet (S) | BS/79_000199_WDC_WD33C93A_SCSI_Bus_Interface_Controller.pdf | 3.4 MB | shorter |
| WD33C93B chapter (S) | https://bitsavers.mirrorservice.org/components/westernDigital/_dataBooks/1993_SystemLogic_Imaging_Storage/24_WD33C93B.pdf | not shown | B additions |
| Linux `in2000.c`, ISA WD33C93 over ports (S) | https://www.kernel.org/pub/linux/kernel/people/marcelo/linux-2.4/drivers/scsi/in2000.c | page | disconnect and reselect on a PC card |
| Linux `wd33c93.c` (S) | https://elixir.bootlin.com/linux/latest/source/drivers/scsi/wd33c93.c | page | chip core |
| NetBSD `wd33c93.c`, BSD licence, handles reselect (S) | https://raw.githubusercontent.com/NetBSD/src/trunk/sys/dev/ic/wd33c93.c | page | licence suits reuse (I) |
| MAME `wd33c9x.cpp`, BSD-3 (S) | https://raw.githubusercontent.com/mamedev/mame/master/src/devices/machine/wd33c9x.cpp | page | A/B differences; reselect not implemented |
| SST IV `IN2000.ADD` (OS/2) and `.HAC` for Always IN-2000 (S) | in SSTIVREL.ZIP above | 7.8-12 KiB | a second WD33C93 card under the same framework |

## Gaps that matter for 86Box

- WD83C580A blind-I/O wait behaviour on this card: the manual names the mode, not the timing.
- 350h and 360h cards: not named anywhere read. VCF post 11 gives only their data paths (jumper DMA; PIO only).
  SST IV's `HACNAMES.TXT` (about two dozen adapters) is the place to look for candidates (I).
- CEI command bits 2, 3, 12 and the 8-bit version: nothing new. No 8-bit 3Plus found.
- Reselect: 86Box lacks it (`research_wd33c93_cards.md`); NetBSD and `in2000.c` show what a driver expects (I).

## Gaps that matter for a Windows 95 or DOS driver

- WDATXT DOS: covered (SST 3.35 we have; SST IV ASPI if it takes this BIOS). Windows 95: nothing native.
  An ASPI or INT 13h DOS driver gives compatibility-mode disks only (I).
- `WDCATXT.HAC` is the smallest complete ATXT driver seen; its copyright is Columbia's, so read it for behaviour only (I).
- CEI DOS: the BIOS covers two disks and asks for the "Infosys device driver" for more. CD-ROM and ASPI: not found.
- CEI Windows: nothing found. A miniport would be written from the port map, `CEOS2.ADD` behaviour and the chip sources (I).

## Searched, nothing found

- DM: "atxt scsi", "3Plus SCSI", "CEASPI.SYS", "CE_Infosys", "infosys aspi", "5630-116": no CE Infosys DOS files.
- archive.org item search: no Infosys or 3Plus software.
- Web search: WDATXT jumper pages on stason/TH99; NT/95 WD33C93 miniport source; 8-bit CEI card; Minix or Xenix ISA driver.
- c't / aminet driver CD, German forums: no Infosys hit from search; their pages were not opened.
- Refused or unreachable: bitsavers.org (403, mirrors work), VCF attachment (403), cd.textfiles.com (timeout), pentadragon.net (bad certificate).
- Not searched: ardent-tool, winworld, driverguide, dosdays, vtda, cdpi.com pages, Wayback (blocked for the tool). vogons not fetched.

## Downloads for the owner to approve, in order of value

1. `SSTIVREL.ZIP`: ATXT driver and ASPI.
2. SST 3.36 manual PDF, archive.org, 5.4 MB.
3. WD33C93A data sheet and application notes, 6.4 MB.
4. `cei5630.zip` (15 KiB): the only CEI driver reachable.
5. C5610 BIOS from The Retro Web: compare with our 3.11.
6. `SST-4-11.ZIP`: newer ASPI.
7. `5630-116.ZIP`: highest value for CEI if a live copy turns up; none has.
8. `WD7000.ZIP` 3.36.3 (518 KiB): only if 3.35 or SST IV misbehaves.
