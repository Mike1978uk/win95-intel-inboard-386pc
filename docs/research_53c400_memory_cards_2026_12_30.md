# Memory-mapped 53C400 cards: Rancho, Longshine, Corel, T130 (2026-12-30)

Follows [research_isa_scsi_cards_2026_12_30.md](research_isa_scsi_cards_2026_12_30.md).

Marks: **R** read (page, photo or local file; web pages mostly through a fetch summary), **S** search extract only, **I** my inference.

## One-screen answer

- **Rancho RT1000B and Longshine LCS-6821N carry a real NCR 53C400** (board photos, R). One memory driver fits both.
- **Corel LS2000: chip not seen.** Its BIOS uses the 53C400 addresses 3880h/3900h/3980h (R, local ROM), so the same driver should fit (I).
- **Trantor T130 (not B) is probably I/O-mapped, not memory-mapped.** The manual extract says I/O data transfer (S). Then our T130B driver is the route and 86Box's T130 model is wrong (I). Read MAN-30 before building for it.
- **DOS drivers already exist:** `RTASPI10.SYS` (needs a 286), Corel `ASPILS_D.SYS` (runs on 8088), Longshine `6821N.EXE`. Our DOS value is 8088 use of Rancho and one driver for all (I).
- **No Windows 95 or NT driver found** for Rancho, Longshine or Corel. Rancho's 3.08 package has one for OS/2 2.0 (`rt1000.add`) and NetWare.
- **Settled 12-30 by its manual (MAN-30): the original Trantor T130 uses I/O ports**, one of four addresses, like the T130B.
- **Interrupt is optional** on these cards; poll by default (I).
- 86Box [PR 9117](https://github.com/86Box/86Box/pull/9117) (merged 2026-11-25, R) reworks 53C400 IRQ handling. Check our bed has it before testing.
- No ownership numbers found.

## 1. Drivers and utilities

| Card | DOS | Windows 3.x / 95 / NT / OS/2 | Source |
|---|---|---|---|
| Rancho RT1000B | v3.01; v3.08 with ASPI (needs BIOS 8.20R) | none found | [minuszerodegrees manuals](https://www.minuszerodegrees.net/manuals.htm) R |
| Rancho, Longshine | 12 MB mixed pack, listed as incomplete | contents not seen | [vogonsdrivers 1836](https://vogonsdrivers.com/getfile.php?fileid=1836&menustate=0) R |
| Longshine | `6821N.EXE` (MO and ASPI), `6821-CD.EXE`, `6821C200.EXE`, `MODD.EXE` | none found | [Longshine list](http://manual.longshine.de/5_Old_Product_Drivers/CONTROL/1st-readme.txt), [c't list](http://edv-janssen.synology.me/ct_treiber_service/html/longshin/controll/files.htm) R |
| Corel LS2000 | `ASPILS_D.SYS`, `/LS2000,d800,3` | CorelSCSI tools; no 32-bit driver found | [MS KB Q101566](https://jeffpar.github.io/kbarchive/kb/101/Q101566/) R, [86Box discussion 2695](https://github.com/86Box/86Box/discussions/2695) R |
| Trantor T130 | SCSIWorks (`MA130.SYS`) | `T130.MPD` (Win95, held), `T13B.SYS` (NT, held), OS/2 in SCSIWorks | [vogonsdrivers 1761](https://vogonsdrivers.com/getfile.php?fileid=1761&menustate=0) R |

## 2. Manuals, jumpers, BIOS

| Card | Memory address | IRQ | 0WS | Connectors | BIOS |
|---|---|---|---|---|---|
| RT1000B | J1-J3: C800, CC00, D000, D400, D800, DC00, E000, E400 ([th99](https://th99.infania.net/c/P-R/20578.htm) R) | J6-J9: 3, 4, 5, 7 | none listed | J10 internal, J5 DB-25; J4 = floptical as A: | 8.10R, 8.20R, 8 KB ([rom page](https://minuszerodegrees.net/rom/rom.htm) R) |
| LCS-6821N | J3: same eight ([stason](https://stason.org/TULARC/pc/hard-disk-floppy-controllers/I-L/LONGSHINE-MICROSYSTEM-INC-Two-SCSI-drives-up-to-5.html) R) | not listed; J2 likely (I) | not listed | J4 internal, J5 DB-25; J1 3-5 = SCSI ID | 1.04, 8 KB |
| LS2000 | J8-J10: same eight ([stason](https://stason.org/TULARC/pc/hard-disk-floppy-controllers/C-D/COREL-CORPORATION-Two-SCSI-drives-LS2000.html) R) | J11-J16: 2, 6, 7, 5, 4, 3, or none | J17 closed = 0WS | J1 internal, J2 external 50-pin; J7 term power | 1.65, 8 KB |
| T130 | BIOS CA00, CE00, DA00, DE00; I/O 240, 250, 340, 350 ([th99](https://th99.bl4ckb0x.de/c/S-T/20318.htm) R) | JP3: 3, 5, 7, none | JP2 closed = on | J2 internal, J1 DB-25 | 86Box gives it no ROM |

The th99 T130 table matches the silk screen of a **T130B** board, so it may not describe the older T130 (I).
[TheRetroWeb's "T130"](https://theretroweb.com/expansioncards/114) second photo is a T130B (R).

## 3. Chip on each board

| Card | Chip | Evidence | Differs from 86Box? |
|---|---|---|---|
| RT1000B (rev B-6) | NCR 53C400 | [photo](https://minuszerodegrees.net/rom/photo/Rancho%20RT1000B-6.jpg) R; no PAL visible | no |
| LCS-6821N (rev B2) | NCR 53C400 | [photo](https://minuszerodegrees.net/rom/photo/Longshine%20LCS-6821N%20of%20revision%20B2.jpg) R; one small part labelled P6821N-H, likely a PAL (I) | no |
| LS2000 | unknown; 53C400 likely | BIOS addresses (R); [replica author](https://github.com/roberto314/Rancho-RT1000-SCSI-8-Bit) finds Corel and Rancho BIOS and drivers interchange (R); a forum reply calls it a DTC-made card (S) | not proven |
| T130 | 53C400 per [TheRetroWeb](https://theretroweb.com/expansioncards/114) | text only, photos not of a plain T130 | **probably I/O, 86Box maps memory** (S, I) |

## 4. Chip documents and open source

Datasheets are already held: `references/scsi_53c400/` (53C400, 53C80, SP-1051). No 53C400A datasheet exists in any search.

| Fact (53C400, memory mode) | Source |
|---|---|
| 16 KB window: ROM 0000-37FF, scratch RAM 3800-383F, 53C80 3880-3887, buffer 3900-397F, control 3980, count 3981, switches/resume 3982 | datasheet R |
| Two 128-byte buffers. Any address in 3900-397F is the buffer, so block moves work | datasheet p. 13 R |
| 8-bit data only; word moves become two bytes on an 8-bit slot | datasheet R; second half I |
| Chip asserts 0WS for 3800-39FF only; not advised above 10 MHz. The board must wire it | datasheet R; last part I |
| Quoted burst 1.2 MB/s on a 6 MHz AT with 0WS | datasheet R |
| Eight base addresses; interrupt level set by the switch register | datasheet R |
| Lengths not divisible by 128 go by PIO | datasheet p. 7 R |

| Code | What it shows |
|---|---|
| Linux [g_NCR5380.c](https://github.com/torvalds/linux/blob/master/drivers/scsi/g_NCR5380.c) (held copy) | `generic_NCR5380_init_one`: MMIO origin 3880h, control +100h, count +101h. `generic_NCR5380_precv` / `_psend`: copy 128 bytes at 3900h. `_dma_xfer_len`: whole blocks only. `wait_for_53c80_access`: poll control bit 7. Receive ignores the IRQ on the last block; a short transfer resets the 53C400. No Corel, Rancho or Longshine names |
| Linux [kernel doc](https://www.kernel.org/doc/html/v7.0/scsi/g_NCR5380.html) R | memory example: `card=1 base=0xc8000 irq=255` (no IRQ) |
| NetBSD [nca_isa.c](https://raw.githubusercontent.com/NetBSD/src/trunk/sys/dev/isa/nca_isa.c) R | `nca_isa_match` scans a 16 KB window for the registers; PIO only, block mode unused |

Note: `references/scsi_53c400/README.md` says the memory variant uses 3980/3981/**3984**. Linux copies through 3900h; 3984h is not used in memory mode. Not edited.

## 5. Limits, faults, users

| Item | Fact | Source |
|---|---|---|
| Rancho disk size | about 1 GB (6-byte commands) | [VCF thread](https://forum.vcfed.org/index.php?threads/rancho-rt1000-8-bit-isa-scsi-controller-drivers-firmware.38039/) R, forum opinion |
| Rancho BIOS, 8088/V20 | 8.10R and 8.20R do not boot | [replica author](https://github.com/roberto314/Rancho-RT1000-SCSI-8-Bit) R; thread says 8.20R is AT-only |
| `RTASPI10.SYS` | needs a 286 | both above R |
| Corel BIOS 1.65 | not on 8088; boots on V20; two disks without ASPI; tested to about 1020 MB | replica author R |
| Corel `ASPILS_D.SYS` | runs on 8088 and V20 | replica author, 86Box discussion R |
| Corel `ASPIDISK.SYS` | fails on 8088 | replica author R |
| 8088 with BIOS fitted | his replica hangs on floppy boot; disable BIOS | replica author R |
| Longshine BIOS | no disks over 512 MB | [rom page](https://minuszerodegrees.net/rom/rom.htm) R |
| Corel on DOS 6 | tools need the address given by hand | MS KB R |
| CD-ROM | ASPI CD drivers exist for Longshine and Corel | lists above R |
| MO | 540 MB MO booted with Rancho 8.20R on a Tandy 1000A | VCF thread R |
| Users | a few forum threads and one replica project; no counts | I |

## 6. Close relatives

| Card | Layout | Use | Source |
|---|---|---|---|
| Rancho RT1000A, RT1000-MC | named with RT1000B in the vendor package; MC is MCA, no jumpers | same driver (I); MC needs MCA | S |
| Rancho RT1000C | J8 picks I/O or memory; same memory addresses; I/O 280-350; J14 = 0WS; IRQ J4-J7: 7, 5, 4, 3 | memory mode likely fits (I). I/O list equals Linux's 53C400A ports, so it may be a 400A (I) | [stason](https://stason.org/TULARC/pc/hard-disk-floppy-controllers/P-R/RANCHO-TECHNOLOGY-INC-Up-to-seven-SCSI-devices-RT1-212.html) R |
| Freeport 50-400 | memory-mapped, like the datasheet design | likely fits (I) | VCF thread R |
| Not relatives | T128 (other layout), T130B, DTC3181E, HP C2502, scanner cards (I/O) | - | Linux R |

## Download list (nothing downloaded; owner to approve)

| # | File | URL | Size | Why |
|---|---|---|---|---|
| 1 | `Rancho_RT1000_v308_drivers_and_utilities_and_ASPI.zip` | https://www.minuszerodegrees.net/software/Rancho_RT1000_v308_drivers_and_utilities_and_ASPI.zip | not shown | vendor ASPI, baseline |
| 2 | `Rancho_RT1000_v301_drivers_and_utilities.zip` | https://www.minuszerodegrees.net/software/Rancho_RT1000_v301_drivers_and_utilities.zip | not shown | BIOS 8.10R set |
| 3 | `Rancho RT1000B User Manual (June 1992).pdf` | https://www.minuszerodegrees.net/manuals/Rancho%20RT1000B%20User%20Manual%20(June%201992).pdf | not shown | jumpers |
| 4 | `rancho_rt1000_8bit_scsi.zip` | https://vogonsdrivers.com/getfile.php?fileid=1836 | 12,233,309 | Longshine and Rancho pack |
| 5 | `6821N.EXE` | http://edv-janssen.synology.me/ct_treiber_service/treiber/longshin/controll/6821n.exe | 176,234 | Longshine ASPI (URL built from a relative link) |
| 6 | `6821-CD.EXE` | same folder, `6821-cd.exe` | 48,392 | Longshine CD |
| 7 | `corelscsi.zip` (holds `ASPILS_D.SYS`) | link on https://storagedrivers.com/drivers/33/33593.htm (third-party host, low trust) | 188,057 unpacked | Corel ASPI, 8088; try #4 first |
| 8 | `COREL SCSI CD-ROM Driver.zip` | https://archive.org/download/corelscsicdromdriver/COREL%20SCSI%20CD-ROM%20Driver.zip | 1,084,832 | Corel tools |
| 9 | MAN-30, T130 hardware guide | https://minuszerodegrees.net/manuals/Trantor/Trantor%20-%20T130%20SCSI%20Host%20Adapter%20-%20Hardware%20Installation%20Guide%20-%20MAN-30%201.1%20-%20July%201992.pdf | not shown | **settles I/O or memory** |
| 10 | `trantor_scsi_works_v1_2.zip` | https://vogonsdrivers.com/getfile.php?fileid=1761 | 1,625,677 | `MA130.SYS`, OS/2 |
| 11 | Jumper sheets (Longshine, Corel, RT1000B, T130) | https://theretroweb.com/expansioncard/documentation/20131.pdf , `20052.pdf` , `20578.pdf` , `20318.pdf` | not shown | optional |

Already held: Rancho, Longshine and Corel ROMs (`roms/scsi/ncr5380/`), datasheets, `T130.EXE`, `NT_130.ZIP`.

## Searched and not found

- Windows 95, NT, OS/2 driver for Rancho, Longshine, Corel.
- A 53C400A datasheet.
- Corel LS2000 board photo (only a line drawing, which did not render).
- Photo or jumper source proving the original T130's layout.
- Longshine IRQ and 0WS jumpers.
- Contents of the v3.08 and vogonsdrivers packages (not opened).
- Ownership or sales numbers.
- FreeBSD's old 53C400 driver (URL 404). Minix: not searched.
- Scanner-card "53C400 Windows 95" files ([storagedrivers NCR list](https://storagedrivers.com/companies/713.htm)): names only, likely I/O cards (I); left off the list.
- Refused (403), not retried: one VOGONS thread ([SCSI BIOS for 53C400](https://www.vogons.org/viewtopic.php?t=60146)), ibm-pc.org, symphoniae.com.
