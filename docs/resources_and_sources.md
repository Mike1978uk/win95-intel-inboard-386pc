# Resources and sources

One page for everything this project has been given or has found: the software, the datasheets,
the forum threads, the source trees. Collected here because until now it was scattered across
twenty documents and a hundred issue comments, and a link buried in comment 31 of a closed issue
helps nobody.

Two standing rules, from `CLAUDE.md`:

- **Name plus URL plus one line on what it actually gave us.** The link *is* the credit, and it
  points the next person at something real.
- **Record what a source did not contain.** That saves the next reader a dead end. Those notes are
  marked ❌ below and they are the most useful lines on the page.

People, as distinct from sources, are tracked in
[`contributor_input_ledger.md`](contributor_input_ledger.md) — who gave what, whether it was
verified or disproved, and whether they have been told. This page does not duplicate it.

---

## 1. Software held in this repository

Kept here so a clone is enough. Everything below carries its original licence and provenance in
the directory's own `README.md`.

| What | Where | Provenance | What it is for |
|---|---|---|---|
| **XT-IDE ATAPI CD-ROM driver** (DOS) | [`drivers/xtide_cdrom/`](../drivers/xtide_cdrom/) | `patacd.asm`, sava (t.ebisawa) / lpproj, 2016, ZLIB. **XT-IDE port by [Miran Grča (@OBattler)](https://github.com/OBattler)**, 86Box's developer, posted to the 86Box Discord. Via @andrew-hoffman, issue #21 | The only known working code that drives the XT-IDE 8-bit data latch. Reference for the 32-bit driver (#21). ⚠️ Use `xtidecd(1).sys`; `xtidecd.sys` and the `.asm` are a broken build |
| **Trantor T130B miniport** | [`drivers/trantor_t130b/`](../drivers/trantor_t130b/) | Adaptec `T130.EXE` self-extractor, [archive.org](https://archive.org/details/T130_EXE) | `T130.MPD` — a vendor 32-bit PIO SCSI miniport. `T130-XT.INF` adds `Polling=1` and this machine's I/O base |
| **Imation LS-120 miniport** | [`drivers/imation_ls120/`](../drivers/imation_ls120/) | Imation `SD120PPD.MPD` plus five patch attempts | Issue #22. Parked: six patches, six null results. The real-mode driver works and is what the machine runs |
| **Custom `VKD.VXD`** | [`custom_vkd/`](../custom_vkd/) | Built from the 1995 Win95 DDK source | Fixes `VKD_Int_09`'s AT-only port-0x64 check. First working Win95 keyboard input on real Inboard hardware |
| **`IVT68FIX.COM`** | [`ivt68fix/`](../ivt68fix/) | This project | `INT 68h` / segment-650B fix for OSR1 |
| **Patched VxDs and `.PDR`s** | [`vxd-patches/`](../vxd-patches/), [`dist/post-install-fixes/`](../dist/post-install-fixes/) | This project | The shipped fix set. `FIXES.md` is the index |
| **Sound Blaster Pro Have Disk set** | [`dist/havedisk-sbpro/`](../dist/havedisk-sbpro/) | This project | Issue #5's fix, installable without a working floppy |
| **DMA / port audit tooling** | [`dist/post-install-fixes/scripts/`](../dist/post-install-fixes/scripts/) | This project | `vxd_dma_audit.py`, `sweep_image_dma.py`, `xt_port_audit.py` — find drivers whose DMA buffer exceeds this machine's reach, and probe I/O aliasing |
| **Peripheral and system ROMs** | [`roms/`](../roms/) | Various | Mach8, T130B, Sergey's floppy card, the IBM 5160 BIOS tree, `roms/hdd/xtide/` |

## 2. Software *not* held here, and why

| What | Where | Why not held | Note |
|---|---|---|---|
| **Windows 95 DDK** (`BLOCK/SAMPLES/PORT/`, MASM 6.11) | Microsoft, 1995 | Not redistributable | The sample IOS port driver is the starting skeleton for #21 |
| **[zikolas/cfu1-win9x](https://github.com/zikolas/cfu1-win9x)** | GitHub, MIT | Upstream is maintained; clone it | Nick (@zikolas)'s from-scratch Win9x IOS port driver plus a free toolchain recipe (JWasm + Open Watcom v2). The proof that #21 is buildable |
| **[COMrade](https://github.com/yyzkevin/COMrade)** / COMR95 | GitHub | Upstream | Kevin Moonlight's serial bridge; the [Open-Source-PC110](https://github.com/ahmadexp/Open-Source-PC110/tree/main/Software/COMrade) fork by Ahmad Byagowi is the build used. **This is the measurement path for the real machine** |
| **[386MAX](https://github.com/sudleyplace/386MAX)** | GitHub | Upstream, and large | Bob Smith (Qualitas), open-sourced ([sudleyplace.com](http://www.sudleyplace.com)). Source of the Inboard's real memory-manager behaviour; `ILIM386.SYS` turned out to be 386MAX |
| **[XTIDE Universal BIOS](https://www.xtideuniversalbios.org/)** | Project site | Upstream | The real-mode side of the card, and the 386 build |
| **[FastDoom](https://github.com/viti95/FastDoom)** (viti95) | GitHub | Upstream | Real-hardware-validated XT timing and video code |
| **[itsmattkc/MSVC420](https://github.com/itsmattkc/MSVC420)** | GitHub, no licence (Microsoft binaries) | Redistributed Microsoft code; clone beside the repo, never into it | Portable Visual C++ 4.2 command-line tools with the Win32 import libraries and C runtime; the compiler generation the Win95 DDK expects for C VxDs and Win32 tools. Came up in the owner's conversation with Kevin, Nick and Matt, 2026-09-26. Cloned to `..\MSVC420`; `CL.EXE` 10.20 runs on Windows 11 |
| **[JHRobotics/patcher9x](https://github.com/JHRobotics/patcher9x)** - VxDLIB ([doc](https://github.com/JHRobotics/patcher9x/blob/main/doc/VXDLIB_UTF8.txt)) | GitHub, MIT (VxDLIB itself freeware, non-commercial) | Upstream | Clive Turvey's VxDLIB unpacks a W4 `VMM32.VXD` to W3, lists, extracts and repacks the bundled VxDs; patcher9x uses it to patch VMM after Setup. The route to a post-monolith install such as the real CF. From @andrew-hoffman on #5, 2026-08-29; not recorded until 2026-09-26. Untested here |
| **Adaptec `T128.EXE` / `T338.EXE`** | [T128](https://archive.org/details/T128_EXE), [T338](https://archive.org/details/T338_EXE) | Not needed yet | Siblings of T130. `T128.INF` is where the `Polling=1` precedent came from |
| **Andrew's booting 86Box T130B image** | [Google Drive](https://drive.google.com/file/d/1h0UwPHDcNkupqkuVRaeIFZg6AosWrQp9/view?usp=sharing) | Far too large for git | Win95 booting from emulated T130B SCSI with 32-bit disk access and paging. Needs 86Box build 9812 or newer. Issue #19 |
| **This project's disk images** | [archive.org](https://archive.org/details/win95-intel-inboard-386pc), and GitHub Releases | Size | v1 on archive.org; v2 on Releases |

## 3. Hardware references

- **[IBM PC/XT 5155 & 5160 Technical Reference, March 1986](https://archive.org/details/IBMPCXTIBM51555160TechnicalReference6280089MAR86)**
  — the system board I/O address map. This is what backs the 8259 aliasing across `0x20-0x3F`:
  IBM decoded the PIC on a partial address range, so it answers at sixteen addresses, not two.
  Authoritative, and the reason that claim can go upstream.
- **[`measured_system_map_2026_08_30.md`](measured_system_map_2026_08_30.md)** — what the real
  machine actually answers, read with COMrade at a DOS prompt: PIC mask, the 8259 alias, the
  XT-IDE base, the Mach8 accelerator's `SUBSYS_STAT`, the T130B. Two readings in it are recorded as
  **unexplained** rather than fitted to a story; that is deliberate.
- **Wim Osterholt, [XT, AT and PS/2 I/O port addresses](https://wiki.preterhuman.net/XT,_AT_and_PS/2_I/O_port_addresses)** (1994)
  — the `(XT)` / `(XT only)` markings are what distinguish this machine from an AT, port by port.
  Curated for this project in [`xt_io_port_reference_annotated.md`](xt_io_port_reference_annotated.md).
- **[monotech/NuXT](https://github.com/monotech/NuXT)** and **[spencer-uk/DubaiXTClone](https://github.com/spencer-uk/DubaiXTClone/)**
  — full KiCAD schematics for XT recreations, suggested by @andrew-hoffman. Both leads paid off.
  ❌ Neither is an *IBM* board, so decoding differences must be checked against the IBM tech ref
  above before being treated as original behaviour.
- **XT-IDE / XT-CF card variations**, suggested by @andrew-hoffman 2026-09-06:
  [card variations](https://minuszerodegrees.net/xtide/variations/XT-IDE%20and%20XT-CF%20variations.htm),
  [XT-IDE Rev 3 general](https://minuszerodegrees.net/xtide/rev_3/XT-IDE%20Rev%203%20-%20general.htm),
  and the one that matters:
  **[XT-IDE register map](https://minuszerodegrees.net/xtide/XT-IDE%20-%20Register%20map.jpg)**.
  ❌ The two HTML pages carry **no register-level detail at all** — no stride, no bus width, no
  latch. Do not send anyone to them for that; the JPG is the whole answer. It gives two maps:
  *Compatibility* (XT-IDE Rev 1, and Rev 2/3/4 switched into it) and *Hi-Speed* (modified Rev 1,
  and the default on Rev 2/3/4). See [`xtide_register_maps.md`](xtide_register_maps.md) for what
  they mean for our driver — the Hi-Speed map is **not** a stride and we do not implement it.
- **[Bluelavasystems/XT-IDE-CF-MINI](https://github.com/Bluelavasystems/XT-IDE-CF-MINI)** — design
  files for the card @andrew-hoffman has, and therefore the card most likely to produce the first
  independent test result.
- **[Dallas DS1315 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1315.pdf)**
  — phantom clock, for the RTC on the XT-IDE card.
- **[skiselev/isa-fdc](https://github.com/skiselev/isa-fdc)** — Sergey Kiselev's floppy controller.
  ❌ Its option ROM at `0xC8000` hangs POST on this machine; deliberately not loaded.
- **Intel Inboard 386/PC**: [US Patent 5,307,459](https://patentimages.storage.googleapis.com/58/f6/19/fb9a77033128bd/US5307459.pdf),
  and Al Williams' 1990 *Dr. Dobb's* article ([archive.org](https://archive.org/details/dr_dobbs_journal_vol_15/page/613/mode/2up)).
  Al's real `a20()` code and correspondence: [`al_williams_inboard_a20_correspondence_2023.md`](al_williams_inboard_a20_correspondence_2023.md).
- **[VCFed: Inboard 386/PC 2 MB expansion clone](https://forum.vcfed.org/index.php?threads/inboard-386-pc-2mb-expansion-clone.78562/)**
  — Stynx and Harrison Frazier's daughterboard. Valid board sizes are **1024 / 3072 / 5120 KB only**.
- **[ronnyroy111/inboard386](https://github.com/ronnyroy111/inboard386)** — RonnyRoy reproducing the
  Inboard as cloned hardware.
- **IEEE 1284 and ECP**, for the LS-120's parallel bridge (#22). Found 2026-09-18 while chasing
  why an ECP build fails to enumerate where SPP mounts:
  - **[National Instruments AN062, *IEEE 1284 — Updating the PC Parallel Port*, Heidi Frock,
    October 1995](https://www.ardent-tool.com/comms/an062_Updating_the_parallel_port.pdf)** — the
    only source found that says how ECP mode *ends*. Two lines carry it: `AckReverse*` is driven
    "to follow the level of the `ReverseRequest*` line", and `SelectIn*` — "1284 Active" in ECP
    naming — is driven "high while in ECP mode, and low to terminate ECP mode". So the host must
    wait for the peripheral to follow `ReverseRequest*` back high before dropping 1284 Active.
    That is the handshake `LS_EcpLeave` was missing. Also fixes `AckReverse*` as SPP `PError`,
    status bit 5, and confirms extensibility byte `10h` is ECP-without-RLE, which is what our
    negotiate already sends.
    ❌ **No numbered 1284 events** — "Event 47/49" is Linux `parport` naming and stays out of our
    source. ❌ Its ECP register table and extensibility-byte table are **scrambled by PDF column
    extraction**; do not cite either from this document. It is a text PDF, not a scan — read it
    with `pdftotext -layout`, which is in the MSYS2 tree here.
  - **[Beyond Logic, *Interfacing the Extended Capabilities Parallel Port*](http://wearcam.org/seatsale/programs/www.beyondlogic.org/ecp/ecp.htm)**
    (WearCam mirror) — ECR modes and bits: 011 ECP FIFO, 001 Byte, bit 0 FIFO empty, bit 1 FIFO
    full, bit 2 service. Confirms our `ECR_MODE_ECP` = `74h` and `ECR_MODE_PARK` = `34h`.
    ❌ "Does not explicitly specify how to terminate ECP transfers or return to forward phase" —
    the exact gap AN062 fills. ⚠ It describes bit 2 as "an interrupt request has been initiated",
    weaker than our source comment's "a byte has arrived"; the vendor binary waits on bit 2
    (`SD120PPD.SYS` `48B2h`) and outranks it, so we did not change on this.
  - **[IEEE 1284 ECP Mode, hallikainen.org](https://pic.hallikainen.org/techref/io/parallel/1284/ecpmode.htm)**
    — forward and reverse transfer handshakes signal by signal. ❌ Same gap: "omits return
    procedures". Useful only as corroboration of the signal naming.

## 4. Video — ATI Mach8 / 8514-A

- **[Ardent Tool: ATI 8514 Ultra](https://www.ardent-tool.com/video/ATI_8514_Ultra.html)** and
  **[Mach8 drivers](https://www.ardent-tool.com/video/ATI_mach8_Drivers.html)** — card hardware, jumpers,
  TEST.COM error codes and test sequences (1 MB boards run 1, 2, 3), the drivers, and both 8514/Ultra User's Guides
  (v1.0, v2.1). Local copies `references/8514a_docs/ardent/`, not vendored. The guides are scans with no text
  layer (no OCR here yet); the page already quotes their diagnostics. Does not contain: register semantics.
- **[8514/A register reference (PDF)](https://www.ardent-tool.com/video/8514A_Registers.pdf)** - two pages from
  "Harnessing the 8514/A" (MIPS, January 1990): port list, GP_STAT and CMD bits, columns misaligned. Adds nothing
  the Mach32 guide does not have.
- **Michal Necasek, [*The 8514/A Graphics Accelerator*](https://www.os2museum.com/wp/the-8514a-graphics-accelerator/)**
  — reframed issue #8. **[PRIMARY]**
- **[DOSDays: ATI Mach8](https://www.dosdays.co.uk/topics/Manufacturers/ati/ati_mach8.php)** — the
  real card's jumper block.
- **Christian Holzapfel (@holzachr), [`xga-win9x`](https://github.com/holzachr/xga-win9x)** - the Win95 DDK XGA
  mini-driver sample, extended for XGA-2 and built; local copy `references/xga-win9x/`, not vendored. Gave:
  a working 16-bit display-driver build (`buildall.bat`: MASM 6.11 with its 16-bit `LINK`, MSVC 1.5x `RC`,
  MSVC 2.0 for the VxD, DDK headers and libs) - which names the two tools we lack - and a known-good layout
  for a DIB Engine mini-driver. Does not contain: anything on the Mach8/8514, or a glyph cache. No licence
  on the repo; **he has given permission to use it as a source** (owner, 2026-10-12). The owner knows him; credited in the README.
- **ATI, *Programmer's Guide to the mach32 Registers* (REG688000-15, 1993)** - local `references/ati_mach32/`
  (`guide.txt` is the text), not vendored. **Source URL not recorded - owner to supply.** Marks each register
  "8514/A | Mach 8 | Mach 32". Gave, 2026-10-06, without a measurement: polygon fill types A/B/C (section 7,
  "Polygon Fills"), CMD bit names (9 = 16-bit data, 12 = LSB_FIRST), PATT_DATA/PATT_INDEX/PATT_LENGTH,
  EXT_SHORT_STROKE, DP_CONFIG, BRES_COUNT, and the warning that the first short stroke of a pair mishandles
  host data. Mach8 differences are flagged inline only sometimes: the 18-register pattern layout is the
  guide's ATI68800-3 one, assumed for the Mach8, unverified. Possible disagreement with the card: polygon
  type A right edge (open in `docs/ati_test_com_notes.md`).
- **XFree86 3.3.6 `XF86_Mach8` server** - http://ftp.xfree86.org/pub/XFree86/3.3.6/source/X336src-1.tgz,
  `xc/programs/Xserver/hw/xfree86/accel/{mach8,ibm8514,cache}`; local copy `references/xfree86_336_mach8/`,
  not vendored. Kevin E. Martin's Mach8/8514 servers, MIT-style licence. Gave: a working off-screen glyph
  cache for the Mach8 (`mach8fcach.c`, `mach8fc.c`) - answers #49 questions 1-2. Does not contain: anything
  on Windows' GDI or the DIB engine. Lead from an AI answer the owner pasted, 2026-10-05; the source was checked.
  Authors' later work, searched on GitHub 2026-10-05: nothing on 8514/Mach8. `jprichter` (Jake Richter) and
  `scottlaird` (Scott Laird) match by name only - not confirmed as the same people, no graphics repos.
  Nothing found for Kevin E. Martin, Rickard E. Faith or Tiago Gons. Unchecked lead: Jake Richter's 1990
  book on 8514/A programming (Richter and Smith, *Graphics Programming for the 8514/A*) - now checked, below.
- **Jake Richter and Bud Smith, *Graphics Programming for the 8514/A* (1990)** -
  https://archive.org/details/graphics-programming-for-the-8514-a ; local `references/8514a_docs/`, not vendored.
  Gave: the register reference, including the rotated `RD_MASK` plane mapping (matches XFree86), and
  confirmation that off-screen memory is meant for "bit-map or font storage". Mostly about IBM's Adapter
  Interface (AI); does not contain an off-screen glyph cache - its multiplane font support is "left as an exercise".
- **IBM, *Display Adapter 8514/A Technical Reference* (S68X-2248-0, April 1987)** -
  https://archive.org/details/bitsavers_ibmpccardsyAdapter8514ATechnicalReference198704_6282463 ; local copy as above.
  Read 2026-10-06 (text extracted to `ibm_8514a_techref_198704.txt`): it documents only the Adapter Interface
  (AI) API - no register-level content at all. Do not search it for register behaviour.
- Not fetched: Richter's *Power Programming: the IBM XGA* (1992) - https://archive.org/details/powerprogramming0000rich ,
  borrow-only, and XGA rather than 8514. Both leads came from an AI answer the owner pasted, 2026-10-05; items checked.
- ❌ The "28800 VGA core + 38800 coprocessor" description circulating in AI-sourced notes is
  **unverified** — check it against Ardent Tool before relying on it.

- **Henry Worth, Usenet thread "ATI Ultra specs", 20 Aug 1993** -
  https://web.archive.org/web/20210206145516/http://www.verycomputer.com/275_d9993695f1cc42c3_1.htm#p4 (the
  original verycomputer.com address now redirects to a parked domain). Gave us: the Ultra is two adapters
  (VGAWONDER with 512 KB DRAM, MACH8 with up to 1 MB VRAM) sharing only the video output; the Mach8's
  features are reachable only through its 8514/A-style registers or the AI TSR; the 8514/A books "don't
  cover the MACH8's extensions". Also names Sanchez and Canton, *Graphics Programming Solutions*
  (McGraw-Hill, ISBN 0-07-911465-2) for 8514/A AI. No register detail. Found by the owner, 2026-10-07.
- **Julio Sanchez and Maria P. Canton, *Graphics Programming Solutions* (McGraw-Hill), chapter 6 "The XGA and
  8514/A Adapter Interface", pp. 152-193** - borrowed on the Internet Archive by the owner, 2026-10-07; AI-level
  only, no register detail, nothing on Mach8 extensions. Kept: p. 153 (IBM published 8514/A registers only after
  pressure from developers; one transfer register, no DMA); p. 163 (short-stroke byte: direction bits 7-5 in
  45-degree steps counter-clockwise, draw/move bit 4, length bits 3-0, current point ends one pixel past the
  length); p. 175 (destination colour compare: TRUE leaves the pixel unchanged - the Mach8 source compare at
  92EEh does not: a true result writes the background, M8SCMP); p. 176 (plane masking happens before compares
  and mixes).
- **[AI-SOURCED] Google AI answer on the VGA Wonder+/XL/GT (28800), pasted by the owner 2026-10-09** - for the
  Graphics Ultra's VGA half (Henry Worth above: a VGA Wonder; our card's VGA chip is a 28800-6, the same pair
  as dosdays' VGA Wonder GT). Checked the same day: (1) BIOS signature "761295520" - **holds**, at C000:0031
  in our card's ROM (`roms/video/ATI_MACH8.bin`) and in 113-01113-140; (2) extended registers through
  1CEh/1CFh - **holds** (the card's EEPROM is read through index B3h there; M8REGS dumps A0h-BFh);
  (3) bank select B2h "read bits 1-0, write bits 4-3" and its sample code - **does not match** 86Box
  (`vid_ati28800.c`: write bank bits 4-1; with dual paging, read bank bit 0 + bits 7-5), so unverified
  either way until measured on the card; (4) chip variants "-2, -4, -5" - omits our -6; B0h/B8h/BEh
  descriptions too thin to use. Worth following: Sutty and Blair, *Advanced Programmer's Guide to
  SuperVGAs* (the book it names); VGADOC4B's ATI section; the full XFree86 3.3.6 `vga256/drivers/ati/`
  (we hold only its Mach8 part).
- **XFree86 3.3.6 `vga256/drivers/ati/`** - same archive as the Mach8 server above (`X336src-1.tgz`), extracted
  2026-10-09 to `references/xfree86_336_ati/` (59 files, not vendored). Gave: the 28800's B2h page register,
  from `atibanks.s` - D7-D5 read page bits 2-0, D4 page bit 3, D3-D1 page bits 2-0, D0 read page bit 3; dual
  paging via BEh bit 3 (`atiwonder.c` sets BEh |= 09h); AEh carries page bits 5-4 on cards over 1 MB. Agrees
  with 86Box's model and refutes the AI answer above. Lists the 28800-6 as a known chip (`atichip.c`).
  **Measured on the card 2026-10-09 (M8BANK, `docs/captures/2026-10-09_m8probes/M8BANK_5160.BIN`): exactly
  this layout in both modes, and page 8 aliases page 0 (512 KB on the VGA half).**
  Not yet read in full: clocks (`aticlock.c`), CRTC (`aticrtc.c`), DAC, probe and identification.
- **George Sutty and Steve Blair, *Advanced Programmer's Guide to SuperVGAs* (Brady, 1990)** -
  owner's PDF at `XT_project/ATI/Advanced_Programmers_Guide_to_SuperVGAs.pdf` (copyrighted, not in the
  repo). Chapter 11 covers the ATI **18800** VGAWONDER only - no 28800. Gave: every extended register
  B0h-BEh with bit names (rev 1 vs rev 2), e.g. B2h rev 2 = read page D7-D5, page D3-D1; BEh D3 dual page;
  B3h EEPROM lines D3/D1/D0 (match the card's EEPROM path); B6h D5 vertical interrupt enable; B5h D4 eight
  simultaneous fonts; B1h double / 3-of-4 scanning; B4h/B8h register locks; BBh memory size and monitor
  type latch; extended BIOS (INT 10h 12h/6 parameter table). The 28800's additions are not in it.
- **Richard F. Ferraro, *Programmer's Guide to the EGA, VGA and Super VGA Cards*, 3rd edition** - owner's text
  capture (from a text stream, so OCR-grade: read field text, not columns) at `XT_project/ATI/Programmers Guide
  to the EGA VGA and Super VGA Cards 3rd Edition by Richard F Ferraro.txt` (copyrighted, not in the repo).
  Chapter 19 covers the 18800, the 28800 revisions 1-6, the Mach8 (38800) and the Mach32 (68800): detection,
  modes, single/dual banking with separate code for 28800 rev 1 and rev 2+ (listings 19.10-19.13), CRT start and
  cursor addressing, BIOS extensions, then the Mach8/Mach32 engines (19.7-19.24: data path, LINEDRAW_OPT,
  scissors, pre-clip, direct and Bresenham lines, short strokes, BitBlt, patterns, pixel transfer, compare,
  masks, status). Table 19.46/47 ("Mach-32 extended VGA registers", ATIxx = index 80h+xx): B2h paging as the
  card measures; BEh bit 3 dual paging, bit 2 a 128 KB window at A0000-BFFFF; B6h bit 5 vertical interrupt,
  bits 2/6 linear addressing; B0h memory size and 8-bit DAC; AEh page bits 5-4. Mach32 VGA tables - check each
  against the 28800 (XFree86, the card) before use. Read 2026-10-09 (chapter map and tables 19.46-19.47 only).
- **ATI VGAWONDER XL24 driver diskette (`ativtool.zip`, VOGONS drivers archive, ATI Technical Note #079,
  1994-02-18)** - owner's copy at `XT_project/ATI/ativtool/`. Covers all 18800/28800 VGAWONDER cards. Holds
  VINSTALL (+ .HLP), RAMBIOS.SYS, VANSI.SYS, VVESA.COM, L43/CLR/PRTSCRN, mouse drivers, README (21 KB, read
  2026-10-23: `docs/ati_readme_findings_2026_10_23.md`). **VVESA.COM (13,548 bytes) is the same size as `C:\VVESA.COM` on the bed image** - ATI's own VESA
  driver for the 28800 is already on the machine: a working implementation of banking, modes and clocks to
  disassemble (technique 112) before trusting any summary.
- **[AI-SOURCED] second Google AI answer on the 28800, pasted by the owner 2026-10-09.** Right: Ferraro ch. 19
  is the reference; Tech Note #079 is in ativtool.zip. Wrong or unverified: (a) "B2h bits 0-1 read, 3-4 write" -
  refuted on the card (M8BANK); (b) an unlock sequence (XOR BEh with 55h, set B0h bit 2) without which 1CEh
  writes are "ignored" - M8BANK wrote B2h and BEh with no unlock and they took effect, so not needed for those;
  (c) "86Box engineers flagged" a GR05/chain-4 page-mirroring pitfall - no source given, treat as invented until
  shown; (d) clock select = 3C2h bits 2-3 + B8h bit 4 + B8h bit 6 - check against XFree86 `aticlock.c` and the
  card before use (Sutty and Blair give B8h bits 7-6 as a clock divider and bit 4 as an H-sync lock).
- **[AI-SOURCED] third Google AI answer (dithering, dirty rectangles, DirectDraw, "3D"), pasted by the owner
  2026-10-11.** Right, and already in `mach8_graphics_vision.md`: dirty rectangles, on-card blits from spare
  memory, page flip via CRT_OFFSET with both pages kept in step, line and fill engines for wireframe and
  raycaster columns, ordered dither (fits PATTERN_L/H and PATT_DATA). Its sources (Ferraro, mach32 guide,
  Ardent, VGADOC, XFree86) are all local already. Wrong against `mach8_card_coverage.md`: 22E8 is DISP_CNTL,
  not a draw port (commands go to CMD 9AE8 W); 4AE8 is ADVFUNC_CNTL, scissors are BEE8 idx 1-4 or
  EXT_SCISSOR; BKGD_MIX is B6E8; no FIFO_STAT register (GE_STAT 9AE8 bits 7:0, EXT_FIFO_STATUS 9AEE); a
  full FIFO does not lock the bus (A14 / FIFO_OPT give wait states); 8AE8 is not a line start and 8CE8 is
  not a register; a short stroke is one direction per byte, not eight at once; the Mach8 has no linear
  aperture for a DirectDraw lock (only the 28800's A000 window); "mach32 is a pure superset" is false
  (`mach8_guide_audit.md`). New lead: JHRobotics' DirectDraw HAL, entry below.
- **JHRobotics (Jaroslav Hensl), [vmhal9x](https://github.com/JHRobotics/vmhal9x),
  [vmdisp9x](https://github.com/JHRobotics/vmdisp9x), [softgpu](https://github.com/JHRobotics/softgpu),
  [fixlink](https://github.com/JHRobotics/fixlink)** - MIT, shallow clones 2026-10-11 in
  `references/jhrobotics/` (not vendored; patcher9x is in section 2). Pointed out by the owner. Gave:
  vmhal9x is a working Win9x DirectDraw HAL (`ddraw.c`, `flip32.c`, `fill.c`, `rop3.c`, `transblt.c`) and
  states what DirectDraw needs from hardware: a linear frame buffer, HW cursor, a movable display start
  (flip), beam position. The Mach8 has the flip (CRT_OFFSET) and vblank, but no linear frame buffer: a
  DirectDraw surface Lock needs one, so a HAL here would expose only the 28800's A000 window or blits.
  `ddrawi_ddk.h`/`d3dhal_ddk.h` fill gaps in MinGW's `ddrawi.h`. The HAL DLL must sit above 2 GB with shared
  sections; vmhal9x's `makeshared` and fixlink do that with GCC/Watcom linkers. vmdisp9x (`dddrv.c`,
  `palette.c`, `vxd_fbhda_dd.c`) shows the 16-bit display driver side; velocity9x already cites it.
  softgpu is an installer bundle - nothing for this card. Did not contain: anything banked, 8-bit-bus or
  accelerator-specific.
- **Ardent Tool's diagnostic code list** (page above): 14201-14215. 14204 Graphics Subsystem, 14205 RAMDAC,
  14206 RAM match TEST.COM's messages in 86Box; TEST.COM's TS1 code 14216 is not listed.
- **[VOGONS, *ATi Mach8 Graphics Ultra ISA VGA card, quick test*, page 2](https://www.vogons.org/viewtopic.php?t=28392&start=20)**
  (owner, 2026-10-10). User reports, unmeasured: the VGA half is slow with no 16-bit gain over 8-bit; the
  accelerator has an 8-bit bus jumper; one card ran at a 20.8 MHz ISA clock. Anonymous Coward: Mach8 Win 3.1
  drivers v1.3 run on a 286, later sets do not. dr.zeissler (2022-12-23) only *plans* to use the engine in
  8514 demos. ❌ No demo names, no register use, no code. (WebFetch gets 403; curl with a browser UA works.)
  Saved: `references/web_captures/vogons_t28392_p2_mach8_graphics_ultra.txt`.

- **vgadoc `ATI.TXT`** (Finn Thoegersen's VGADOC), <https://pdos.csail.mit.edu/6.828/2018/readings/hardware/vgadoc/ATI.TXT>,
  local copy `references/vgadoc/` (not vendored). Gave the bit meanings of the 28800's extended registers
  A0h-BFh: **AB bits 0/1/5 = zero-wait-state enables, off on our card** (worklist B2), AC bit 0 linear
  addressing, A8/A9 vertical line counter, B7 bus and memory straps. ❌ Silent on A0 bits 0-3 for the 28800,
  AD bit 4, and on how many wait states each AB bit saves.

## 5. DMA, memory and the 8237

- **Michal Necasek (OS/2 Museum)**: [386MAX and EISA DMA](https://www.os2museum.com/wp/386max-and-eisa-dma/),
  [8237A DMA page fun](https://www.os2museum.com/wp/8237a-dma-page-fun/) — why the page register
  on an XT is 4 bits, and what that does to every driver that assumes 24-bit reach. **[PRIMARY]**
- **[MartyPC book: the 8237 DMA controller](https://book.martypc.net/support-chips/dma-8237)** —
  a clear modern write-up of the same part.
- The consequence for this project is written up in
  [`xt_dma_20bit_audit_2026_08_24.md`](xt_dma_20bit_audit_2026_08_24.md) and enforced by the
  `win9x-dma-driver-audit` skill.

## 6. Writing a Win9x driver (issue #21)

- **[zikolas/cfu1-win9x](https://github.com/zikolas/cfu1-win9x)** — MIT. `win/vxd/CFU1.ASM` is a
  complete IOS port driver and TSD; `win/build.sh` is a working JWasm + Open Watcom v2 recipe;
  `win/get-ddk.sh` fetches the DDK pieces. **The MIT notice must travel with anything adapted.**
  Also by Nick: [vsbpcmcia](https://github.com/zikolas/vsbpcmcia), Sound Blaster emulation for
  DMA-less machines via PIO passthrough — directly relevant to this bus.
- **Windows 95 DDK, `BLOCK/SAMPLES/PORT/SAMPLE/`** — `PORT.ASM`, `PORTAER.ASM`, `PORTISR.ASM`,
  `PORTREQ.ASM`. The AEP surface is only five function codes. Its DRP declaration matches
  `CFU1.ASM` line for line, which cross-checks both readings.
  ❌ `PORTISR.ASM` is probably not needed — the XT-IDE card is jumpered without an interrupt, so
  the driver polls and the whole VPICD interaction disappears.
- **[`drivers/xtide_cdrom/`](../drivers/xtide_cdrom/)** — the register-level transport, and
  master/slave via the DEV read-back. See §1.
  ❌ It does **not** independently confirm 86Box's register map: the emulator and this driver's
  XT-IDE port are by the same author (@OBattler).
- **Future Domain TMC-950 / Seagate ST01** (Vortex, VOGONS, 2026-12-24): `DDK\SRC\STORAGE\MINIPORT\FD8XX` in the
  [NT 3.51 DDK](https://archive.org/details/ntddk-351) (Microsoft/Future Domain copyright: read, not copied) and the
  [TMC-900 design manual](https://archive.org/details/bitsavers_futureDomaDomainTMC900SCSIHostInterfaceICDesignMan_1329921) (not read yet).
  Notes: [`future_domain_tmc950_2026_12_24.md`](future_domain_tmc950_2026_12_24.md).
- **MS KB [Q132061](https://jeffpar.github.io/kbarchive/kb/132/Q132061/)** — behind `fd8xx.mpd`,
  the in-box protected-mode miniport for an 8-bit ISA SCSI card. Proof that Microsoft shipped
  32-bit storage for 8-bit cards.
  ❌ Windows 95 does **not** ship a T128/T130 miniport; that is why `T130.MPD` had to be found.
- **[VCFed, "XTIDE and Windows 95 issues"](https://forum.vcfed.org/index.php?threads/xtide-and-windows-95-issues.52115/)**
  (3 pages, read 2026-09-01) and **[VOGONS t=80163](https://www.vogons.org/viewtopic.php?t=80163&start=20)**.
  Sent by the project owner after a search for prior attempts. Useful for `0040:0075` — post #10
  quotes the BIOS Boot Specification's controller rules, which is the same BDA count this project
  already verified.
  ❌ **Neither contains a 32-bit XT-IDE driver, and the "CMOS 0x12 dummy drive" trick does not
  apply here.** That trick makes Windows' *own* `ESDI_506.PDR` take over a real AT IDE controller
  at `0x1F0` that the system BIOS had been told to hide; the XT-IDE ROM only supplies the
  translated geometry. A 5160 has no CMOS, no `0x1F0` controller, and an 8-bit card on a 2-byte
  register stride at `0x300` that `ESDI_506.PDR` could not drive if it were enabled. The VOGONS
  thread is Windows 3.1 FastDisk (`WDCTRL`/MicroHouse/Ontrack), a different subsystem entirely.
  ⚠ The covering summary was **[AI-SOURCED]** (Google AI Overview text, citation markers intact);
  the CMOS claim is real but its applicability here is not — Technique 58.
- **[BetaArchive: slipstreaming patched files into a Win95 install](https://www.betaarchive.com/forum/viewtopic.php?t=29398)**
  — the harder of the two routes; rewriting an INF to reference patched copies is easier.
- **Microsoft's own IOS port drivers, from the machine itself** — `ESDI_506.PDR`, `SCSIPORT.PDR`
  and `HSFLOP.PDR` in `D:\WINDOWS\SYSTEM\IOSUBSYS`, copied to
  [`roms/xtcf_card/`](../roms/xtcf_card/) as `*_reference.PDR`. The best available documentation
  of the polling contract, because they implement it. All three call `Set_Global_Time_Out`; our
  `PORT.PDR` calls no VMM service at all. `HSFLOP` is the closest model — it is the only one that
  must survive a device that may not answer. Scan them with
  [`tools/pdr_vxd_services.py`](../tools/pdr_vxd_services.py); see technique 88.
  ❌ `ESDI_506.PDR` is the *weaker* reference despite being the obvious one: IDE has IRQ 14, so it
  completes from an interrupt rather than from a timeout handler.
- **Rudolph R. Loew's Win9x patches** —
  [rloewelectronics.com](https://rloewelectronics.com/) (certificate expired),
  [Phil's Computer Lab](https://www.philscomputerlab.com/rudolph-r-loew-patches.html),
  [bundle mirror](https://retrosystemsrevival.blogspot.com/2020/06/rloew-9598me-patches-bundle.html).
  Thirty-odd binary patches including several to `ESDI_506.PDR`, plus an "IO8 Decompresser".
  ❌ **Nothing here documents port-driver structure.** The patches are capacity/RAM limit fixes
  shipped as binaries; the bundle carries no disassembler and no structural notes. The
  decompressor is not needed for this work — the stock `.PDR` files are not compressed.
- **[MSFN, "137GB limit - ESDI_506.PDR and other limits"](https://msfn.org/board/topic/46752-137gb-limit-esdi_506pdr-and-other-limits/)**
  ❌ Read 2026-09-04. Spec-level LBA48 discussion only; the author states he worked from the
  ATA/ATAPI-7 specification, **not** from the binary. No entry points, no request flow, no
  timeout handling. Save the next reader the click.
- Full assessment: [`win9x_port_driver_feasibility.md`](win9x_port_driver_feasibility.md).

## 7. Emulator and upstream

- **[86Box](https://github.com/86Box/86Box)** — the base emulator. Everything this project fixed is
  now merged; the README's upstream section carries the PR list.
- **[86Box discussion #6447](https://github.com/86Box/86Box/discussions/6447)** — an existing
  request for 3C509B emulation, which is issue #20's blocker.
- **[cyberkinetica QEMU patches](https://cyberkinetica.homeunix.net/qemu/)** — a 1,126-line
  `hw/3c509b.c`. The source for [`3C509B_PORT_SPEC.md`](archive/3C509B_PORT_SPEC.md).
  Card reference: [TheRetroWeb](https://theretroweb.com/expansioncards/s/3com-etherlink-iii-3c509b-tpo),
  ROM dump thread: [VCFed](https://forum.vcfed.org/index.php?threads/dump-rom-for-network-card-3c509b-tpo.1244293/#post-1413897).
- **[SuperFury / UniPCemu](https://superfury.itch.io/unipcemu)** — this project's entire Inboard
  model is a port of SuperFury's work.
  ❌ The port omitted the port-0xA0 remap gating and the `MMU.maxsize` recompute; that omission
  was the `bad extended memory` bug, not a regression.
- **[86Box#7805](https://github.com/86Box/86Box/issues/7805)** — @Fenix770's report that the Machine
  settings dialog snapped RAM to a wrong value. Fixed upstream by OBattler; may also explain #14.
- **[Michal Necasek / OS/2 Museum](https://www.os2museum.com/)** — architectural confirmation
  throughout, including the verified `F000:FF53` improvement. **[PRIMARY]**
    - **[*The IHC Damage*](https://www.os2museum.com/wp/the-ihc-damage/)** — Windows 9x stamps
      **"IHC"** (CHICAGO reversed) into the boot sector's **OEM ID field** on any access, for
      Volume Tracker. Named by @andrew-hoffman on #22, 2026-09-13, and it retracted a warning
      we were carrying: 8 changed bytes at offset 3 of the LS-120's boot sector were read as
      ECP write corruption. They are Windows' own signature. The real fault was elsewhere —
      86Box's ECP FIFO dropping 145 bytes of every 512. Read this before calling any 8-byte
      change at offset 3 of a FAT volume corruption. **[PRIMARY]**
      ❌ Does not cover the LS-120, ATAPI or parallel-port bridges — it is about the signature
      only, and its examples are floppies.
- **[AMIBIOS 98 Technical Reference](https://bitsavers.org/pdf/americanMegatrends/MAN-BIOS98-TR_AMBIOS_98_Technical_Reference_19980501.pdf)**
  (bitsavers; also on the trailing-edge mirror) — named by Michal Necasek 2026-09-07 for the
  `FFF53` question, then found independently by the project owner the same day. It has paid off
  **three** times, so it is worth opening for any BIOS-convention question here. **[PRIMARY]**
    - p.22 BIOS entry-point map: `FFF53h IRET Instruction for Dummy Interrupt Handler`, which is
      Michal's point — `IVT68FIX`'s target is an architectural fixture, not a quirk of our two
      1986 ROMs. Same table gives `INT 11h` at `FF84D`, `INT 15h` at `FF859`, `INT 08h` at
      `FFEA5`, and `FFEF3h Initial Interrupt Vector offsets loaded by POST`.
    - p.138 **INT 40h Revector for Floppy Functions**: when a hard disk is present the floppy
      service resides at `INT 40h`, and **all** BIOS floppy functions are revectored there. This
      is the primary source behind #25 — it makes forwarding `AH=08h` to `INT 40h` the
      *documented* behaviour rather than a workaround.
    - p.144 **INT 13h Function 08h (floppy)** drive-type table: `01h` 360K, `02h` 1.2M 5.25",
      `03h` 720K 3.5", `04h` 1.44M 3.5", `05h`/`06h` 2.88M. Confirms our decode of Sergey's ROM.
      ⚠ Its output table names **BH** for the drive type while its own description text says
      **BL**; our measurements and Sergey's ROM both use **BL**. Trust the measurement.

- **[minuszerodegrees ROM archive](https://minuszerodegrees.net/rom/rom.htm)** - IBM and
  third-party ROM images. Confirmed provenance of the Sergey Multi-Floppy BIOS **v2.7** image the
  owner holds (owner, 2026-09-07). Same site as the XT-IDE register map that produced technique 100.
- **Sergey Kiselev, Multi-Floppy BIOS** - **v2.2** is the chip fitted (owner's programmer dump
  `AT28C64B.bin` is byte-identical to `roms/floppy/sergey/Sergey_FDD.bin`). **v2.7** exists and is
  **not** an answer to #25 - identical `INT 13h`/`INT 40h` install rule, verified by
  disassembly.

## 8. Everything else

- **Fabien Sanglard, [`agent.md`](https://fabiensanglard.net/agent.md/index.html)** — the writing
  rules in `CLAUDE.md` and the `repo-hygiene` skill are adapted from it. Suggested by
  @andrew-hoffman on issue #3.
- **@andrew-hoffman's [`.gitattributes`](https://github.com/andrew-hoffman/WDMHDA/blob/main/.gitattributes)**
  — adopted here, and it caught a live latent bug in the deploy scripts' line endings.
- **[Feipoa, CTCHIP/KTCHIP34](https://www.vogons.org/viewtopic.php?t=45756)** (Vogons) — driving 486
  upgrade-chip registers directly. Closed issue #9.
- **[Vogons thread on Inboard behaviour](https://www.vogons.org/viewtopic.php?p=1392798#p1392798)**.
- **[PCjs: Windows 95 startup and processor checks](https://www.pcjs.org/blog/2015/10/27/)**.
- **[Dynabook support: LS-120 and compatibility mode](https://support.dynabook.com/support/viewContentDetail?contentId=108303)**
  — found by @andrew-hoffman; the first partial escape from MS-DOS compatibility mode.
- **[MSYS2](https://www.msys2.org/)** and **[vcpkg](https://github.com/Microsoft/vcpkg.git)** —
  the 86Box build toolchain. See [`BUILD_SETUP.md`](archive/BUILD_SETUP.md).
  ⚠️ `PATH=/c/msys64/mingw64/bin` must be set or the build fails silently, with no message.
- **[The project video](https://youtu.be/KxuKTNQyBKE?is=OkK0_sxReKwSKeK6)**.

## 8c. The CPU upgrade module (added 2026-09-21)

- **[cpu-world forum, IBM 486BL3 / I-O Data PK-A486BL75 upgrade module](https://www.cpu-world.com/forum/viewtopic.php?t=33652&view=previous&)**
  — supplied by the owner. ⚠ It had been shared in an earlier session and **never recorded**,
  the second such gap found the same day after Trixter. The module: **IBM 486BL3**, 16 KB
  **write-back** cache, Cyrix 87DLC 33 MHz coprocessor.

  **Four DIP switches:**

  | | |
  |---|---|
  | **SW1** | cache flush trigger — ON: **"DMA + I/O read/write"** (IBM PC mode) · OFF: "DMA only" (PC-98 mode) |
  | **SW2** | bus multiplier — ON: **2x** (turbo) · OFF: 1x |
  | **SW3** | coprocessor — ON: disabled · OFF: enabled |
  | **SW4** | unused |

  Also `PK486BL.COM`, a driver offering **1x / 2x / 3x** on the CPU itself, up to 100 MHz.

  **The switch table is ph4nt0m's**, the thread's author — corrected 2026-09-27; this entry
  previously credited it to feipoa. The compatibility warning below is feipoa's, the same
  person behind CTCHIP/KTCHIP34 (section 8), which closed issue #9.

  ⚠ **SW1 is a test with a correctness gate, not a free lever.** feipoa, in the same thread:

  > *"I have found the IODATA unit not very forgiving for IBM-based systems without SW1 set to
  > ON. **Cannot even run DOOM.**"*

  But feipoa's 2025 VOGONS post (below) calls SW1 OFF *"optimal"*. The two are reconciled only
  by trying it here: `BUSFLUSH`, then floppy copy + FC, sound, network, Zip copy + FC (#40).

  **The owner's module, as set (2026-09-27):** the switches *appear* as 1 OFF, 2 OFF, 3 ON, 4 ON
  (photo: `XT_project\photos\blue_lightning_switches.jpeg`, owner's OneDrive). ⚠ **Read them
  transposed: effectively 1 ON, 2 ON, 3 OFF, 4 OFF.** Two independent tables say SW3 ON
  *disables* the coprocessor, and the FPU works; SW1 ON agrees with the measured flush on every
  I/O access ([`io_cache_flush_2026_09_21.md`](captures/io_cache_flush_2026_09_21.md)). Likely
  rocker switches, where the pressed-down side is the setting — owner's inference, not yet
  confirmed by hand. Confirm with a press the next time the case is open.

  ⭐ **What that implies, and it strengthens the plan rather than undermining it.** If every
  port access flushes the L1, then the true cost of an I/O access is the **5.55 us of bus plus a
  cache refill afterwards** — so avoiding a transaction saves more than the bus time alone, and
  *"spend CPU to avoid transactions"* is a better trade than it already looked.

  ⚠ **One measured claim needs narrowing, not retracting.** Technique 109 says a paced-polling
  delay loop *"runs from L1 and costs NO bus cycle"*. The **bus** half stands — the loop lives in
  Inboard-local RAM and never crosses ISA either way, which is the claim that matters for
  occupancy. The **L1** half does not survive a preceding I/O access. Our 0.201 us/iteration
  baseline was measured with no I/O in the loop, so it does not capture this.
  ➡ **Testable with `tools/gen_busload_com.py`**: a pure cached loop against one with an I/O
  access in it. If the mixed loop costs far more than the sum of its parts, flushing is real and
  measurable.

  ⛔ **There is no multiplier lead — corrected by the owner, 2026-09-21, and I had it wrong.**
  An earlier draft of this entry said *"3x is available where we run 2x ... on a 16 MHz Inboard
  that is 48 MHz against a 75 MHz-rated part."* Every number in that sentence was wrong:

  **The clock chain, owner-stated — and it explains why "16 MHz Inboard" is both in the
  literature and wrong for this machine:**

  | stage | |
  |---|---|
  | original crystal | **32 MHz** |
  | Intel 386 on the Inboard | **divides by 2** → **16 MHz** — this is where the published figure comes from |
  | **IBM 486BL3** | **uses the base clock, no divide** |
  | crystal now | **swapped to 40 MHz** → 40 MHz base |
  | BL3 internal multiplier | **2x** → **80 MHz** core |
  | part rating | **60 MHz** — already **33% over** |
  | 3x | **tried, does not work** |
  | 100 MHz | **does not power on** |
  | cooling | a **fan has been fitted** |

  ⛔ **32 MHz crystal at 3x (= 96 MHz) considered and rejected, 2026-09-21 — the owner's
  reasoning, and it is better than the risk argument.** The crystal does not only set the CPU
  core: **it clocks the Inboard card.** So it is a trade, not an upgrade:

  | | |
  |---|---|
  | CPU core | 80 → **96 MHz** (+20%) |
  | **Inboard card clock** | 40 → **32 MHz** (−20%) |

  The card side is where this machine lives — it serves **576 KB** of conventional memory, and
  with SW1 forcing a cache flush on **every I/O access**, refills out of Inboard RAM are
  constant. Giving up 20% there to gain 20% on a core already ~17x faster than the bus is a bad
  trade **before** the risk of a 60 MHz-rated part at 96 MHz is counted.

  **What was actually tried** (owner, 2026-09-21 — replacing a guess of mine that it was
  33.3 x 3): **3x at the 40 MHz base = 120 MHz, and that is too high.** 100 MHz also does not
  power on. So the tested ceiling sits between 80 and 100 MHz.

  ⛔ **And the owner's judgement, which settles it**: a lower crystal with 3x is possible but
  **not worth doing**. Every version of it either lands above the tested ceiling or buys core
  speed by giving up card speed. **The clock is done.**

  ⭐ **The free experiment that would settle the whole question**: the machine already has 1x/2x
  (SW2 and the software multiplier). Benchmark a real storage workload at **40** and at **80 MHz**.
  If halving the core barely hurts, the machine is bus-bound as measured and no overclock will
  help. Reversible, zero risk, and it needs no new hardware.

  ⭐ **The crystal swap is only worth anything because the BL3 stopped dividing.** On the Intel
  part a 40 MHz crystal would have given 20 MHz; on the BL3 it gives 40 at the base and 80 at the
  core.

  ⚠ **The ISA bus is untouched by any of this.** It is clocked from the system board, not the
  Inboard's crystal, so every bus figure in this project (5.55 us per 8-bit I/O access and the
  width table) stands regardless — and the CPU-to-bus asymmetry is **80 MHz against 4.77 MHz**,
  far wider than the plan's prose implies.

  ➡ **The clock is not a lever: it is already past the part's rating and at the limit of what
  powers on.** Do not re-propose a multiplier or crystal change.

  ⭐ **The lesson is the recurring one.** I inferred a stock 16 MHz Inboard from the card's
  nominal spec and a rating from a forum thread about a *different variant*, and wrote both down
  as fact. The owner's machine is not the reference machine in the thread. **Ask what the
  hardware is; do not derive it.**

  ❌ **This thread documents the PC-98 variant.** Whether the owner's module is this exact
  board is **unconfirmed** — the register map we hold (`1000h`/`1001h`/`1002h` via `CTCHIP34
  IBM486`) is consistent with an IBM 486BL3, but consistency is not identification. **Confirm
  the board before trusting a switch table against it.**
  ➡ **Moved to [#40](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/40).** The cheapest test is reading the markings on the module.

- **[VOGONS, "Evergreen revto486.sys parameters and manual", page 3](https://www.vogons.org/viewtopic.php?t=66242&start=40)**
  — feipoa, 2025-09-09, replying to alsgeeklab. A second switch table for the I-O Data module:
  SW1 ON = flush on DMA & I/O, **OFF = flush on DMA only ("optimal")**; SW2 ON = I-O Data turbo,
  *"an extra 2x multiplier on the I/O Data's PCB ... unrelated to the IBM BL3's internal CPU
  multipliers"*, OFF = 1x; **SW3 ON = coprocessor disabled**, OFF = enabled. Agrees with
  ph4nt0m on SW1 and SW3; differs on what SW2 multiplies. Page 1 of the same thread has feipoa's
  *"flushing the cache on I/O read/writes ... solved a lot of the issues, but at speed penalty"*.
  ❌ No register values for the BL3.

- **The owner's set-up note, 2025-03-03** — kept from when the module was fitted; cites the
  VOGONS thread above. Its table matches the box on SW2 (ON = turbo, 2x/4x; OFF = normal,
  1x/2x/3x, chosen with `PK486BL.COM`) and gives factory default all OFF. ⚠ **Its SW3 reads
  ON = use coprocessor, the opposite of both forum tables.** Treat SW3 in this note as a
  translation slip.

- **I-O Data PK-A486BL60/75 box, back panel** (Japanese) — `XT_project\photos\IO_DATA_PK-A486BL_box_2.jpg`,
  owner's OneDrive. Gives: BL60 = 3x up to 20 MHz, BL75 = 4x at 16 MHz (turbo is BL75-only; a
  BL60 in turbo runs 2x); a clock-selector table (normal 3x/2x/1x, default 3x; turbo 4x/2x,
  default 4x); and a **reset-control table** where the number of reset presses picks both the
  mode and the flush source — hardware DMA only, or **DMA + I/O port**. So on the PC-98 the
  flush mode is also chosen at reset, not only by SW1. Benchmark panel is PC-9801DA / Windows
  3.1. ❌ No DIP-switch table.

- **Frank van Gilluwe, *The Undocumented PC*, pp. 111–115** — scanned pages, owner's copy:
  `Downloads\Undocumented_register_settings_for_IBM_Blue_Lightning.pdf` (image-only; render
  with PyMuPDF, `pdftotext` returns nothing). Not committed: copyrighted. The bit map behind the
  #40 registers:

  | MSR | bit | meaning (book) | ours |
  |---|---|---|---|
  | `1000h` | 3 | Snoop input: invalidate on bus writes while in HOLD | `0` |
  | `1000h` | 4 | Flush snooping: flush the L1 in HOLD when a CPU line is driven. *"It can be used when bit 3 is zero"* | `1` |
  | `1000h` | 7 | Internal cache enabled | `1` |
  | `1000h` | 10 | Cache enable from the `1001h` limits, not the pin; settable once per reset | `1` |
  | `1000h` | 12 | **Wait for Ready after Output** — the CPU stalls after every OUT until READY | `1` (**XTOUT**) |
  | `1000h` | 15 | FP operand reads cacheable; set for a Cyrix FPU | `1` |
  | `1000h` | 16–18 | parity test, force external reads (factory test), low-power PLA | `0` — so `1000h:2 = 00` is correct |
  | `1001h` | 16–31 | ROM blocks in the first MB: writes there skip the cache | `0000` (LMROR) |
  | `1001h` | 32–39 | 64 KB blocks above 1 MB that are cacheable | `F0` (CMLR) |
  | `1002h` | 24–26 | clock mode: /2, 1:1 (doubling), 3:1 (unconfirmed) | 1:1 |
  | `1004h` | 20 | cache off when idle (low power) | `0` |

  What it gives us: **XTOUT is why feipoa recommends `0`** — clearing it lets the CPU run on
  during an OUT's ~5.7 us bus cycle; a correctness gate is still needed for code that relies on
  an OUT having landed. **SNP and flush snooping are alternatives, not a pair.** `1000h:2` needs
  no test. LMROR only affects writes to ROM, so expect no speed from it. `1004h` is marked
  *"unconfirmed"* in the book.

- **[OS/2 Museum, "IBM Blue Lightning: World's Fastest 386?"](http://www.os2museum.com/wp/ibm-blue-lightning-worlds-fastest-386/)**
  — Michal Necasek. The BL has no built-in FPU and most software reports it as a 486SX; the
  reviewed board paired it with a Cyrix FasMath. ❌ Nothing on the MSRs, cache flushing,
  snooping or upgrade modules.

- **[VOGONS, "Register settings for various CPUs"](https://www.vogons.org/viewtopic.php?t=45756)**
  — feipoa's thread covering the BL3 among others; he points to it from t=66242. ❌ Page 3 is
  Cyrix SXL2 / TI486SXLC2 material; nothing on the I-O Data switches there.

## 8d. Early BIOS revisions and the 5150 (added 2026-09-27, #10)

- **[VCFed, "Windows 3.1 w/ Intel Inboard 386/PC - VxD Issue"](https://forum.vcfed.org/index.php?threads/windows-3-1-w-intel-inboard-386-pc-vxd-issue.79730/)**
  - Harrison's Windows 3.1 CF image (post 1304483) ran on Cimon's 5160 and failed on his 5150,
  March 2023; modem7 on 5150 vs 5160 planar RAM, with IBM schematics. Summary in
  `docs/issue10_old_bios_2026_09_27.md`.
- **[VCFed, "Inboard 386/PC 2mb expansion CLONE"](https://forum.vcfed.org/index.php?threads/inboard-386-pc-2mb-expansion-clone.78562/)**
  - mtrahms: a 5150 with the Inboard needs Sergey's Multi-Floppy BIOS 2.4. ❌ Nothing on BIOS
  services or Windows.
- **Cimon's VCFed conversation "Inboard 386 experiments", page 10** (private messages, owner's
  account) - Win95 on his 5160 with a 16 MHz Intel 386, Mach32 and Future Domain SCSI;
  `HIMEM.SYS` halts his machine; the same install crashes on his 5150.
- **[minuszerodegrees, IBM BIOS versions](https://minuszerodegrees.net/bios/bios.htm)** - all
  5150/5160 ROMs needed are already in `roms/machines/`.

## 8b. Bus timing and the demoscene (added to this page 2026-09-21)

⚠ **These were cited only inside `.claude/skills/inboard-hw-debug` (technique 128a) and had
never reached this page** - so nobody reading the repo's own sources list could find them.
Recorded here properly, with what each does **not** contain, which is the more useful half.

- **[Trixter, *Optimizing for the 8088*](https://trixter.oldskool.org/2013/01/10/optimizing-for-the-8088-and-8086-cpu-part-1/)** —
  *"it takes 4 cycles to read a byte, and because the prefetch queue is so tiny, smaller code is
  usually better"*, and string instructions are *"ludicrously powerful"* because they are one byte
  and self-repeating. ⭐ **The method transfers; the content does not.** The Inboard's 386 runs
  cached out of card-local RAM, so code size is free here. What survives is the shape of the
  argument — **rank by bus transactions, not by clock tables** — and that is the principle the
  whole optimisation plan is built on.
  ❌ **Nothing on ISA I/O timing.** Every bus number this project uses was measured here, not
  taken from it: 5.55 us per 8-bit I/O cycle (technique 109), and the byte/word/dword table in
  `docs/iowidth_measured_2026_09_20.md`.
- **[reenigne, *ISA bus sniffer*](https://www.reenigne.org/blog/isa-bus-sniffer/)** and its
  **[update](https://www.reenigne.org/blog/isa-bus-sniffer-update/)** — the useful idea is the
  **instrument**: he built a card to watch every bus cycle because the timing could not be reasoned
  out of datasheets. That is the same conclusion this project reached independently, and our
  equivalent instrument is the emulator plus a PIT-timed probe, which cost nothing.
  ❌ **Neither post gives ISA I/O cycle lengths, T-states or IOCHRDY behaviour.** Do not send the
  next reader there for numbers.
- **[reenigne, *The CGA wait states*](https://www.reenigne.org/blog/the-cga-wait-states/)** —
  *"you can get an extra NOP per word for free because it fits into the wait states"*. The
  transferable form is **dead time inside a transaction is usable time**.
  ❌ Not directly ours: the 386 is hard-stalled during an ISA cycle here. The gap that *is* ours
  is the drive's nWAIT and write latency, when the bus is idle.

⚠ **And a caveat on a source already listed above**: Ardent Tool's *parallel port* pages are
**MCA** and mostly do not apply to an XT bus (technique 128b). The AN062 IEEE 1284 application
note listed in section 3 is a different document and does apply.

**Owner's demoscene links, 2026-10-10** - given as a **method** for the Mach8 driver, not for their
subject: measure the hardware to the cycle, build the instrument to see it, use behaviour nobody used.
Same 4.77 MHz XT bus, so their limits are ours. None covers the Mach8 itself:
- [dbalsom/martypc](https://github.com/dbalsom/martypc) - cycle-accurate 8088 PC emulator (its book is
  already cited in section 5). [dbalsom/XTCE-Blue](https://github.com/dbalsom/XTCE-Blue) - cycle-exact
  XT hardware reference tests. [dbalsom/cga_sim](https://github.com/dbalsom/cga_sim) - CGA composite simulation.
- [reenigne](https://github.com/reenigne) (8088 MPH author) and [crtc-demos](https://github.com/crtc-demos)
  - demo source using CRTC tricks; the method (reprogram the CRTC mid-frame) may apply to the Mach8's CRT
  registers later.
- [sqpat/RealDOOM](https://github.com/sqpat/RealDOOM) and its
  [VCFed thread p.10](https://forum.vcfed.org/index.php?threads/realdoom-a-port-of-doom-to-real-mode.1244730/page-10) -
  real-mode Doom, the project @andrew-hoffman mentioned. Renderer split into column/span/masked drawers with
  quality variants - a template for the 3D plan (`docs/mach8_graphics_vision.md`). That forum page is 286
  chipset/EMS hardware talk. ❌ No accelerator or Mach8 content anywhere yet.
- Plasma's [Super PC/Turbo XT BIOS](https://www.phatcode.net/downloads.php?id=101) v2.5, Cimon's 5150 BIOS (#10):
  `roms/machines/pcxtbios_25/` (source and images, gitignored: licence unclear). Gave: refresh divisor 12h, the same as IBM's, so refresh is not a
  5150 difference. RealDOOM README and the VCFed page are in `references/web_captures/`.
- [VOGONS t=101489 p.2](https://www.vogons.org/viewtopic.php?t=101489&start=20) - "How to add more memory to a
  286?"; Win3.x/NT on 286 discussion. ❌ Nothing for this project.
- [morluto/rea](https://github.com/morluto/rea) - MCP server (MIT, npm `rea-agents`) that drives Ghidra, IDA
  or Hopper for an agent. None is installed here; our DOS/VxD disassembly is Capstone plus
  `tools/*dis*.py` (`docs/host_tools.md`). Not adopted: its value is Ghidra's decompiler and cross-references,
  worth it only if a target outgrows Capstone (VxD LE is not listed as supported).

## 9. Modern cards on an 8-bit ISA bus (read 2026-09-21)

Suggested by the owner: four projects that put new silicon on an old bus. All of them
**build a card to impersonate a peripheral**, which is the opposite of this project's
problem - we have real cards and the cost is in the host driver. Read for what transfers,
which is less than it looks, but not nothing.

- **[ISA-PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM)** (FreddyVRetro) - ⭐ the
  useful one. Moves disk data through a **memory aperture, not I/O ports**: *"PicoMEM Disks
  data transfer done via the emulated Memory"*, 16 KB address granularity, and IOCHRDY
  generation tightened *"from 120ns to 40ns"*. It independently reproduces our #30 result -
  *"single sector read is slower than multiple sector read"*. Relevant to
  [#35](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35) as a worked
  design for memory-mapped storage, and it **corrects our own record**: technique 128d's
  "nothing can use the cheaper memory path because no card has a data aperture" is true of
  *this machine's* cards, not of ISA cards generally.
  ❌ No figures for an **8-bit XT** bus specifically, and no comparison of aperture vs port
  cost on a 4.77 MHz machine - the thing we would actually need to rank the lever.
- **[PicoGUS](https://github.com/polpo/picogus)** (polpo) - the ISA deadline from the card's
  side: *"the Pico runs at 125MHz, while the ISA bus runs at 8MHz, so to respond within half
  a clock period, the Pico can use at most 6 cycles"*, and the caution that holding IOCHRDY
  low *"effectively halt[s] ISA bus"*. Same currency as our bus-occupancy metric. Raises one
  question worth asking of 86Box: does it model an IOCHRDY stall at all, or is every device
  infinitely fast once addressed? ✅ **Answered, and it is the latter** — `grep -ri iochrdy` over
  the 86Box tree returns nothing, and the only wait-state mechanism is video-specific
  (`video_wait_states_cb_t`). Moved to [#43](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/43) with the cost figures.
  ❌ The repository README carries **none** of this - it is in the HN and Hackaday write-ups
  ([HN](https://news.ycombinator.com/item?id=36061326),
  [Hackaday](https://hackaday.com/2023/11/21/picogus-for-all-your-isa-sound-card-needs/)).
  Do not fetch the repo root expecting timing detail; read `sw/` or the wiki.
- **[BlueSCSI v2](https://github.com/BlueSCSI/BlueSCSI-v2)** - on point for
  [#31](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/31). Synchronous
  transfer is a setting of 10 MHz / 5 MHz / **0 = asynchronous**, and their guidance is that
  on old or slow hosts **async is often faster and more reliable than sync** - an Amiga A2091
  benchmarked better in async. Also: fragmented images cost throughput, and *"the SCSI drivers
  can make a huge difference"*. The warning to carry: **the fastest negotiated mode is not the
  fastest real mode.** Settings: [bluescsi.ini](https://bluescsi.com/docs/bluescsi.ini),
  [Performance](https://bluescsi.com/docs/Performance).
  ❌ Nothing on **target-side caching** or disconnect/reconnect policy, which is half of what
  #31 asks. That still has to be measured on our own chain.
- **PicoPCMCIA** (Kevin Moonlight) - ❌ no *bus* learning transferred; PCMCIA is a different
  bus and the problem shape does not match.

⭐ **Two of these are not outside work.** Kevin Moonlight contributed the **CD-ROM emulation**
and the **WiFi code** to **PicoMEM and PicoGUS**, among others, and wrote PicoPCMCIA (owner,
2026-09-21). He also wrote [COMrade](https://github.com/yyzkevin/COMrade) - the tool this
project uses for live introspection on the real 5160, credited in the README since the start.
So the reading above is not a cold survey: it overlaps a contributor to this project.

⚠ **He is not a BlueSCSI contributor** - corrected by the owner the same day, after this page
first said he was. The link originally cited here was his fork, not his work.

⭐ Worth noting for our own CD-ROM work: the PicoMEM CD-ROM emulation is **his**, and we have
just modelled a parallel-port CD-ROM ([86Box#8012](https://github.com/86Box/86Box/pull/8012)).
Different bus, same problem shape.

Two questions the PicoMEM/PicoGUS repositories did **not** answer, both the kind a person
answers in a sentence and a document does not answer at all:

1. Is there an **8-bit XT** aperture-vs-port figure anywhere, or is PicoMEM's memory path
   only ever characterised on faster buses? Ours is the 4.77 MHz case, and it is the one
   that decides whether
   [#35](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35) is worth anything.
   ✅ **No published figure exists, and we no longer need one** — `isa_memory_vs_io_2026_09_20.md`
   measures it here: 2.861 µs/byte for the best real ISA memory window against 5.695 for the port
   path. Ranking the lever is [#35](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35)'s job now, not this page's.
2. How much does holding **IOCHRDY** actually cost a period machine in practice? The PicoGUS
   caution is qualitative, and we have a measured bus-occupancy model to put a number against
   it.
   ➡ **Moved to [#43](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/43) to be measured.** Still the only question on this page that is
   outstanding *and* answerable here.

⚠ The **BlueSCSI** question - does it do target-side caching or disconnect/reconnect, and what
did enabling them do on a slow host, which is half of
[#31](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/31) - is **not** his, and
has no contact attached to it. It still has to be measured on our own chain.
➡ **Stays on [#31](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/31)**, which is where the measurement belongs; an AI-sourced pass at it
is assessed below and changed nothing.

⛔ **Nothing has been sent.** Contact is the owner's to make, in his own words.

### An AI-sourced pass at all three, 2026-09-21 — and what survives measurement

The owner put the three questions above to Google's AI and brought the answer back **explicitly
"with a pinch of salt"**. It is recorded here because two of the three are now partly answered and
one of its claims is flatly contradicted by our own measurements — which is worth more than the
answer was.

⚠ **Tag: `[AI-SOURCED]`, no primary citation attached.** Nothing below is a measurement by anyone.
Treat every unmarked claim as unverified.

**Q1 — the 8-bit XT aperture-vs-port figure.** It agrees no such published figure exists, which
matches the ❌ above. But the *reason* it gives — that a memory aperture is "an illusion of speed"
on a 4.77 MHz bus, because every memory cycle costs at least four clocks, so `REP MOVSB` loses to
`REP INSB` — is **wrong on this machine, and we measured it**
([`isa_memory_vs_io_2026_09_20.md`](isa_memory_vs_io_2026_09_20.md)):

| path | µs/byte |
|---|---|
| best real ISA memory window (XT-CF ROM, `0xD8000`) | **2.861** |
| 8-bit I/O port path | **5.695** |

Memory is roughly **2× cheaper** here, and it is *linear in width* where I/O is not. The AI has
the direction backwards. What it does get at, without knowing it, is the real caveat we already
recorded: the margin belongs to the **card's wait states**, not to being memory-mapped. A window
with Mach8-like wait states costs 4.714 µs/byte — barely better than the port path. PicoMEM's
QSPI PSRAM is exactly that case, so its *conclusion* may hold for that card while its mechanism
does not. **Do not carry the "memory mapping is an illusion" line into
[#35](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35).**

**Q2 — the cost of holding IOCHRDY.** Qualitatively right and still unquantified: the card
deasserts READY, the CPU inserts wait states and executes nothing. Two corrections before this is
repeated anywhere:

- **Interrupts are delayed, not lost.** The PIT runs off its own clock and keeps counting through
  the stall, and the 8259 latches the request. The keyboard-drops-characters story needs a longer
  stall than the mechanism alone implies.
- **The XT-specific hazard it misses is DRAM refresh.** On a 5160 refresh is 8237 channel 0,
  driven by PIT channel 1, and it cannot run while the bus is held. That is a data-integrity
  failure, not a responsiveness one, and it is the sharp end of this question here.
- ❌ Its claim that *"early PicoGUS firmware variants routinely froze keyboard vector registers"*
  carries no citation and should not be repeated as fact.

**Q3 — BlueSCSI caching and disconnect/reconnect.** It asserts target-side read-ahead caching into
the RP2040's RAM, and recommends **caching ON, disconnect/reconnect OFF** for a polled host. That
is a restatement of what [#31](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/31)
and `A15` already expect, not a new fact, and it is asserted with no measurement. ⚠ It also
assumes the host stays polled — see
[#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42), which asks whether the
T130B should take IRQ 2, in which case the recommendation inverts. **Still to be measured on our
own chain.**

❌ **One factual error, worth naming so it is not quoted back.** It twice describes the CPU as an
"83.5 MHz Blue Lightning core". This machine runs a **40 MHz crystal at 2× = 80 MHz**. The number
was invented.


---

*Adding to this page: put the software in the repository if the licence allows and it is small
enough, give it a directory `README.md` with its provenance, and add a row above. If it cannot be
hosted, say where it lives and why it is not here. If a source turned out not to contain what was
hoped, add it anyway with a ❌ — that is worth as much as a hit.*

## zikolas/cfu1-win9x - Nick (@zikolas), MIT

<https://github.com/zikolas/cfu1-win9x>

A working Windows 9x IOS port driver for the RATOC REX-CFU1 (USB host CF+ PC Card). Load-bearing for
issue #21 twice over:

- **`win/vxd/CFU1.ASM`** - never fails `AEP_INITIALIZE` ("stay resident either way"), and fetches
  resources from CONFIGMG's `CONFIG_START` callback via `_CONFIGMG_Get_Alloc_Log_Conf`, not during
  initialisation. That is what our phase-1 driver got wrong; see `docs/archive/xtide_pdr_retired/source/README.md` (that line is **retired** - superseded by
  the miniport, `drivers/xtide_mpd/`).
- **`PROBE-NOTES.md` / `README.md`** - documents the IOS AEP sequence and function/result numbers,
  and the finding that `DISKTSD` never configures a dynamically registered port driver's DCB.

What it does **not** contain: anything about 8-bit ATA task-file addressing or the XT-CF register
stride. It is a PC Card/USB device; the value is the IOS-side contract, not the transport.

Not vendored - it is a live MIT upstream. Clone it beside this repo to read it.

## Undocumented DOS commands — MULTITRACK and DRIVPARM (added 2026-09-11)

<https://viric.name/oldcomps/files/DOS-undoc.txt> — supplied by the owner. An **undocumented
commands** reference for DOS 2.x-7.x, not an internals reference.

**What it does NOT contain**, recorded so nobody re-reads it hoping: nothing on disk BUFFERS
or HMA placement, `DOS=HIGH`, the Current Directory Structure / `LASTDRIVE`, the List of
Lists, or `FILES`/SFT. It is a command list.

**Two entries land on open work here.**

### `DRIVPARM` — NOT needed. The floppy geometry problem is already solved

> *"Documented in DOS 4.0 through 6.x; undocumented in DOS 3.2, 3.3, PC DOS 7, and PC DOS
> 2000."*

A `CONFIG.SYS` directive that overrides the drive parameters DOS takes from the BIOS.

⚠ **Recorded here only so nobody reaches for it.** When this reference was first read on
2026-09-11 it was written up as a candidate fix for the floppy geometry problem. **That
problem was closed on 2026-09-07** and the note was made by reading issue #25's comment
thread - which ends before the fix - instead of the issue's own CLOSED state or
`docs/next_session_2026_09_08.md`.

**The actual fix was hardware:** Sergey's Multi-Floppy BIOS claims `INT 13h` only when the
vector is still the stock `F000:EC59`. Trantor at `CA000` was scanned first and took it, so
Sergey settled for `INT 40h` and the 1986 system BIOS answered `AH=08h` from its own 720K
table. Moving Trantor's ROM to `DA000` (`SW3 OFF, SW4 ON, SW5 ON`) puts Sergey first.
Verified on DOS 6.22 and Windows 95, both drives reading real media.
Evidence: `docs/evidence/int13_ah08_ROOT_CAUSE_2026-09-07.md`.

### `MULTITRACK` — already ON, but a candidate variable for #18

> *"Default: MULTITRACK=ON. Starting with DOS 4.0 [...] reading and writing of more than one
> track with a single BIOS call has been implemented. But some problems have been observed
> with hard disk drives of some manufacturers. So the MULTITRACK=OFF option limits disk
> access to a single track."*

Not present in this machine's `CONFIG.SYS`, so it is at the default **ON**. Nothing to change
- and worth knowing it is the DOS-side form of the command-merging lever
(`docs/bus_optimisation_plan.md` B1): fewer, larger BIOS calls.

⚠ **But it changes how reads are issued across track boundaries, which makes it a variable
worth holding constant - or deliberately toggling - in the #18 floppy-corruption bed.** That
issue's recorded trigger is a media change flushing a stale cache page to the wrong disk, and
multi-track requests are exactly the shape of access that spans what a cache page covers.
➡ **Moved to [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18)** as a variable for that bed.

Also in the file, not relevant here: `AVAILDEV` (removed after DOS 3.0), `SWITCHAR`
(gone after DOS 3.0, still reachable via INT 21h AH=37h).

## 10. @andrew-hoffman's links, swept 2026-09-26

A sweep of every link posted on this repo's issues found these never recorded here. Each line says
what Andrew offered it for. **Unread** means exactly that: listed, not yet evaluated.

**VxD and Win9x driver work**
- [patcher9x VxDLIB](https://github.com/JHRobotics/patcher9x/blob/main/doc/VXDLIB_UTF8.txt) (#5) - unpack/repack `VMM32.VXD` after Setup. Entry in section 2.
- [sym2map](https://github.com/ExplodingBottle/sym2map) (#21) - converts `.SYM` to a parseable symbol list. Directly usable on the DDK's `DEBUG/*.SYM` (`VPICD.SYM`, `IOS.SYM`, `SCSIPORT.SYM`). Unread.
- [Hazzah, *Writing Windows VxDs and Device Drivers*, 2nd ed. 1997](http://bitsavers.informatik.uni-stuttgart.de/pdf/microsoft/windows_95/Hazzah_-_Writing_Windows_VxDs_and_Device_Drivers_2ed_1997.pdf) (#3) - recommended reading for building a VxD from scratch. Unread.
- [Walter Oney, *Systems Programming for Windows 95*](https://archive.org/details/systemsprogrammi00oney/) (#21) - borrowable only; also named: Pietrek, *Windows 95 System Programming Secrets*. Unread.
- [*Inside the Windows 95 File System*, 1997](https://archive.org/details/bitsavers_microsoftwidetheWindows95FileSystem1997_40878940/page/29/mode/2up) (#3) - IFS/IOS layering. Unread.
- [I/O Supervisor Guide, docshare copy](https://web.archive.org/web/20200427173941/http://docshare01.docshare.tips/files/5609/56093391.pdf) and [Microsoft's original download page](https://web.archive.org/web/20060428220240/http://www.microsoft.com/downloads/details.aspx?FamilyID=7528EDD4-ED43-4498-B0A9-B484F8FAB50A&displaylang=en) (#21) - the Guide itself is already used; these are its provenance.
- [NVME2k](https://github.com/techomancer/nvme2k) and [SweetLow's nvme9x backport](https://github.com/LordOfMice/Tools/blob/master/nvme9x.zip) (#21) - a modern SCSIPORT miniport with source, and its 9x port (binary only). Unread.

**Hardware references**
- [IBM 5160 Technical Reference, APR83](https://minuszerodegrees.net/manuals/IBM/IBM_5160_Technical_Reference_APR83.pdf) and [retroarchive copy](http://www.retroarchive.org/dos/docs/ibm5160techref.pdf) (#22) - schematics and logic diagrams; the MAR86 revision we cite is the third link he gave.
- [Intel, *Installing the Inboard 386/PC* (1987)](https://minuszerodegrees.net/manuals/Intel/Intel%20-%20Installing%20the%20Inboard%20386_PC%20Personal%20Computer%20Enhancement%20(1987).pdf) (#5) - the card can map a 64 KB EMS page frame; relevant to DMA buffers between 640 KB and 1 MB.
- [Lo-tech XT-CF-lite rev.2](https://www.lo-tech.co.uk/wiki/XT-CF-lite_rev.2) and [ISA CompactFlash rev.2b](https://www.lo-tech.co.uk/wiki/Lo-tech_ISA_CompactFlash_Adapter_revision_2b) (#21) - schematics showing D8-D15 unconnected; since confirmed by the owner's photograph (technique 95).
- [OS/2 Museum, *More Fun with ISA DMA*](https://www.os2museum.com/wp/more-fun-with-isa-dma/) (#23) - a technique for timing ISA DMA; relevant to #29. Unread.

**86Box**
- [`net_3c59x_eisa.c`](https://github.com/86Box/86Box/blob/master/src/network/net_3c59x_eisa.c) (#42) - upstream's EISA EtherLink III, flagged before we built the ISA model (#8076).
- [86Box#7944, commit `c54d36c`](https://github.com/86Box/86Box/pull/7944/changes/c54d36cffe9253ececebc7f4ea6ea7358e09256a) (#8) - the upstream change he expected to fix the Mach8 issue.

**Background**
- [Computer Ads from the Past: Intel's Inboard 386/PC](https://computeradsfromthepast.substack.com/p/intels-inboard-386pc), and two videos on the card's inherent limits ([1](https://m.youtube.com/watch?v=jYY8SIWAeuc), [2](https://m.youtube.com/watch?v=4JdaklvI81o)) (#23) - context: the card predates integrated chipsets and was built for business upgrades, so not everything is fixable.
- https://www.ardent-tool.com/video/ATI_8514_Ultra.html - ATI 8514 Ultra page with three more option ROM
  versions (owner, 2026-10-07). Downloaded to `XT_project/ATI/Ardent roms/`: 113-01113-131 (1991/5/12),
  -140 (1991/11/11, same code as our `11301113140_4k.BIN`, 2 KB blocks in a different order) and -15
  (1990/12/25). These are the Mach8-only 8514/Ultra ROMs (2 KB option ROM); 131 and 140 write GE_PITCH = A0h
  (word `out 76EEh`, after 7AEEh), the 1990 ROM has no 26EEh/76EEh/7AEEh write. Our card: 113-11504-002,
  byte write of A0h at 70B4h, same as 113-01115-150. ROM list by part number:
  https://www.dosdays.co.uk/topics/Manufacturers/ati/ati_mach8.php#B
  Same page: a 1993 VGA Wonder GT (109-00115-40) with our chips (38800-1, 28800-6) but an unlabelled 27C256,
  and a Graphics Vantage chip labelled 113-01115-140. dosdays offers no ROM dumps. Not yet compared:
  113-11800 to 11802 (the latest Mach8+VGA range) and any 01115 other than -150.
- https://theretroweb.com/expansioncards/s/ati-ac-vga-v-vram - Graphics Ultra 109-00115-50 (owner, 2026-10-07):
  ROM 113-11503-004 (1992/5/12), saved as `XT_project/ATI/ati-graphics-ultra-mach-8-no-mouse-vm1.BIN`. It has no 26EEh/76EEh A0h write at
  all; the block in our 11504-002 at 70A4h is new in that ROM (see next_session_2026_10_08.md).
- ATI software set (owner, 2026-10-07), `XT_project/ATI/`: HDILOAD 2.21a (ATI's 8514/A Adapter Interface
  TSR) + DEMOAI.EXE, which exercises the AI calls - a second conformance test beside TEST.COM, unrun; 8514/Ultra
  INSTALL/TEST.COM (8514ut, ati8tool), M8UTL, Win 3.1 mach8 drivers v1-v3 / M8W20 / M8W23 / m8wr30,
  GFXULTRA, ATIDESK, VGA Wonder utilities, VVESA 2.22, NT driver M93NT1. Every README, TXT, WRI and
  INF read 2026-10-23 (`docs/ati_readme_findings_2026_10_23.md`): the Win 3.1 MACH.DRV (v2.0, v2.3) reads
  an undocumented `VGAShared` key and its docs say the driver's aperture is the VGA A000h area
  (`ATIDESK/MACH8.WRI:140`); Win95 ATIM8.DRV has no such key. Not found: MemMapRegs, BlockWrite, engine ports.
  `M8W23/MACHW.LZH` is not extracted.
  Owner unpacked the LH1 packs (7-Zip cannot). Drivers that write GE_PITCH 76EEh: MACHW3.DRV (ATIMACH8, 1994,
  9 sites), MACH.DRV (M8W20 = ATIMACH8/V2; M8W23 newer, ~75 sites), MACHVDD.386, VDDULTRA.386, HDILOAD.EXE,
  ATI.SYS (NT). TEST.COM is one file in all four copies.
- Windows 2.x 8514/A driver set, `references/win2_8514/` (gitignored, Microsoft's): 8514.DRV 37,328 bytes (= the
  driver in 86Box#6695 and in `vm_6695_w2*`), 8514.386/.3EX/.GRB and fonts, from `vm_6695_w2/floppies/W2_7 Additional
  Drivers.img`. NE exports include SCANLR, PIXEL, BITBLT, OUTPUT; read it with `tools/nedis.py`. A reference for our
  own driver work: how Microsoft drove the 8514 engine (row reads by CMD 3318h, software cursor by BitBLT).
- ZSoft PC Paintbrush for Windows 1.05 (owner download, `Downloads/`): the program 86Box#6695 is about -
  Andrew, #49, corrected "Paint" to this. Retest 6695 with it, not Windows Paint.
- https://github.com/skiretic/86Box/issues/23 - skiretic's fork, an earlier 86Box#6695 investigation (Andrew,
  #49, 2026-10-12). Traces the roller fill to the Win 2.x 8514 driver wrapping a write pointer on an
  uninitialised frame slot (FFFE) and overwriting the mask bitmap header. Not yet read against our PR.

## 11. Where this project's work is used (added 2026-10-11)

- **maniek86, [M8SBC-486: Windows 95](https://maniek86.xyz/projects/m8sbc_486_win95.php)** - a homebrew 486
  single-board computer with no second PIC and no DMA. Started from our published 2 GB image
  ([win95-desktop-v1](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/win95-desktop-v1)),
  shrunk to 500 MB, Inboard-specific parts removed; credits the single-PIC changes as "the final unexpected
  piece". Disk in legacy (INT 13h) mode, so our XT-CF miniport is not in use there. Not a contact yet - ask
  before treating it as one.
  - Sources: [maniekx86/M8SBC-486](https://github.com/maniekx86/M8SBC-486) (schematics, FPGA chipset, BIOS; the BIOS
    folder is MIT). Page and code read 2027-01-02, newest commit 2026-10-11.
  - What it shows: a third machine, neither an XT nor an Inboard, runs the single-interrupt-controller Windows 95
    with 4 MB, no DMA, a serial mouse, Trident graphics, NE2000 and TCP/IP, Office 95 and an LPT printer.
  - Same lessons as ours: their Windows crashes were a BIOS disk routine that did not keep the caller's registers;
    `HIMEM` corrupted memory on the board and QEMM does not; their BIOS says "no second interrupt controller" in the
    INT 15h AH=C0h table, and unpatched Windows 95 still crashed.
  - Read in their disk BIOS, not run: `ide_send_chs` saves 16-bit AX-DX but works in EAX-EDX, so the upper halves are
    lost; and a drive still showing the last error is refused before the next command, which is the only thing that
    clears it (`ide_setup_lba`). The second may be part of "some CF cards still refuse to work".
- **Reddit, r/vintagecomputing, [comment pf8a52u](https://www.reddit.com/r/vintagecomputing/comments/1vg70dt/comment/pf8a52u/?context=1)**
  on our "Windows 95 finally running on an Intel Inboard" post - owner-reported as another use of the code.
  Reddit blocks fetching from here; content not read.

- 86Box `tests/video/rage128/` (skiretic, https://github.com/86Box/86Box/tree/master/tests/video/rage128, from PR #8292; pointed out
  on the 86Box Discord 2026-10-12): `reg-harness/` (device register handlers, no VM, with `host_stubs.c`)
  and `replay-harness/` (record a guest command stream once, replay against the device sources). Template for
  a Mach8/8514 harness - worklist A10. Not yet adapted.

## 12. Leads from the owner, not yet used (added 2026-10-16)

- **xms0g/3Dos** - https://github.com/xms0g/3Dos , BSD-3, Turbo C++ 3.0 + asm. Low-poly software renderer, VGA
  mode 13h: triangle rasteriser, LUT trig, backface culling, 4x4 Bayer dither, `REP MOVSW` frame copy. Kept as
  a candidate workload: a fixed scene to time on the 8-bit bus and, ported, against Mach8 line/fill commands.
  Does not contain: anything accelerated or Windows-side.
- **daxx2k/atari-portfolio-ai** - https://github.com/daxx2k/atari-portfolio-ai . The Portfolio runs a small DOS
  client (`AI.COM`) over its serial interface; an ESP32-S3 does camera, Wi-Fi and the AI, and sends a reduced
  monochrome preview ("coarse mode trades detail for speed"). Idea worth keeping for the parked WebCam II item:
  reduce the image before the slow link. Only the README was read, not the preview encoding.
- **Windows 95 DDK, `DISPLAY/SAMPLES/VDD/ATI/ATI.ASM`** (4,646 lines, local `XT_project/Windows95_ddk`, not vendored;
  Microsoft sample licence). Microsoft's ATI mini-VDD: detects Mach8 vs Mach32 vs Mach64 (42E8h, 52EEh, R_SRC_X absent
  on Mach8), VGA passthrough switching, a Mach8 bank path (`MGVBGetMach8Bank`: "the Mach8 has a full VGA on board").
  The template for build-order step 2, our own VxD. Found 2026-10-16, not yet read in full.
- **VFLATD in the DDK:** binary only - `DEBUG/VFLATD.VXD` + `.SYM` (debug build); no source. Interface: the
  FRAMEBUF sample (`GetScreenSelector`, bank-switch template copied inline at ring 0) and `DOCS/DESGUIDE/DISPLAY.DOC`.
  Retail copy: `XT_project/golden_win95_installed/Inboard/vmm32/VFLATD.VXD`.

## Contributor links recorded 2026-10-21 (hygiene sweep)

From @andrew-hoffman's issue comments, not recorded before:

- https://github.com/user-attachments/files/31559205/corrupt.img.zip (#18, 2026-08-28) - the floppy image showing the media-change corruption; analysed in the 2026-08-29 comment.
- https://glabios.org/ (#35, 2026-09-29) - GLaBIOS home page; the source is already listed as https://github.com/640-KB/GLaBIOS. Its longer DRAM refresh is used as REFR64 (#33), IBM BIOS kept; running GLaBIOS itself is an optional VM experiment.
- https://github.com/user-attachments/files/33041761/m8utl.zip (#49, 2026-10-05) - ATI's M8UTL utilities (see docs/ati_test_com_notes.md).
- https://www.dosdays.co.uk/topics/Manufacturers/ati/ati_graphics_ultra.php (#49, 2026-10-05) - Graphics Ultra page: the two video-memory pools (Mach8 and VGA).
- https://theretroweb.com/expansioncards/s/ati-graphics-ultra (#49, 2026-10-05) - board photos and chip list.

## USB on the XT bus (@andrew-hoffman, #50, 2026-10-22 and 2026-10-23)

Earlier leads, already recorded above and in #53: https://github.com/FreddyVRetro/CH375-USB-DRIVER (CH375 driver "modified for speed (XT/286)"; pacing not described, read the source) and https://github.com/ronnyroy111/inboard386 (section 3). Andrew's constraint: USB polling costs bus time on the 5160; WDM USB is not viable here.

- https://github.com/dfmcwhir/CH376DOS_driver - DOS block driver (`.SYS`, NASM) for a CH376 module on an ISA card; reads and writes FAT12/FAT16 on the first partition of one removable drive, polled or IRQ 3-7, has a `%n` delay for 4.77 MHz XTs. Its own README says it was made with AI, may corrupt a drive, and had no speed testing. Not in it: FAT32, a Windows driver, any timing numbers. Andrew: file-level FAT access on the chip may pay off on Windows; FAT32 is not usable by DOS as-is.
- https://github.com/dfmcwhir/ISA_CH37X_XTIDE_DoC_combo_card - ISA PCB: CH375/CH376, XTIDE ROM socket, Disk on Chip. README gives switches and ROM/DoC address jumpers; the USB-disable switch is "not currently implemented". Not in it: any driver, or bus-timing data.
- https://github.com/ages2001/WINDISK - IDE/AHCI/NVMe/SD driver for DOS, Win3.x and Win9x. Needs a Pentium and PCI, so it does not run here; its value is as an exemplar. #52 lists what `xtide_mpd` can take from it (retry with soft reset, media change by a generation counter, real sense data); the media-change handling is also the model for BlueSCSI hot-swap (#50).
- https://github.com/ages2001/WINUSB - from-scratch USB stack for DOS and Windows 1.0 to ME (UHCI/OHCI/EHCI/xHCI, mass storage, HID, audio, cameras). Needs a PCI host controller, so it does not run here; very new, wide scope (Andrew: not to rely on). Worth reading for how it presents USB mass storage and HID to Windows 9x: the same question as what the BlueSCSI Pi should present on the SCSI side. Source not yet read.

## DaynaPORT DOS packet drivers and mTCP (owner's leads, read 2026-12-04, #50)

Read by Sonnet agents; details and line references in `docs/t130b_miniport_plan.md`, "Network drivers".

- https://forum.vcfed.org/index.php?threads/zuluscsi-and-bluescsi-a-dos-daynaport-packet-driver-is-available.1255245/ -
  Mike Brutman's announcement thread (Nov 2025 - Jul 2026). Gave: ASPI-only design, timer polling, Adaptec/ZuluSCSI
  speeds, and parallel-port SCSI adapters (one a Trantor) garbling received data - a lead to our short-read fault.
  Not in it: any 5380-family card, XT figures, READ length, licence. Read as a fetched summary, not verbatim.
- https://github.com/mbbrutman/daynaport-dos-packet-driver-asm - DP.COM, GPL-3.0, 4 KB resident; the current driver.
  Gave, from the source: LUN 0 only, first ASPI adapter only, 1,524-byte READ with one packet each, unpadded WRITE,
  50 ms command wait, BlueSCSI firmware v2026.04.27+. Not in it: LUN selection, T130B/5380 support, XT numbers.
- https://github.com/mbbrutman/daynaport-dos-packet-driver - the older C version (MIT), a fork of
  https://github.com/cml37/daynaport-dos-packet-driver (Chris Lenderman, "Retrotech Chris" in the thread); superseded.
- https://github.com/mbbrutman/mTCP - mTCP, GPL-3.0. `SPDTEST` and `PKTTOOL` are the tools for the DaynaPORT vs 3C509B
  measurement; `src/TCPLIB/PACKET.CPP` is the packet-driver interface. Not yet read.

**Giving back (owner, 12-04):** anything of ours DP.COM or mTCP can use goes to Mike Brutman as a pull request on his
repo, as with our upstream 86Box work: first a LUN option for DP.COM (DaynaPORT behind a hosted LUN), with the
5380-family / XT-class results and the short-read finding in the PR text. Only once it works on the card; the owner
approves the PR wording before it is opened, and it gets a README row the same session.

## Trantor T130B sources checked 2026-12-04

An AI-generated list, no URLs. Each item searched and fetched where possible (Sonnet agent). "Held" = in `references/scsi_53c400/`.

1. Trantor SCSI Software & Utilities User Guide, Oct 1992 (MAN-35 1.0) - real (owner, 12-04): https://www.minuszerodegrees.net/manuals/Trantor/Trantor%20-%20SCSI%20Software%20and%20Utilities%20-%20User%20Guide%20-%20MAN-35%201.0%20-%20October%201992.pdf (missed by the agent's search). Text layer extracts (`references/scsi_53c400/t130b_docs/minuszerodegrees_MAN35/`, local). p. 51, ASPI manager `MAxxx.SYS` switches: `/In` IRQ (3, 5, 7; match the jumper), `/Mn` handshake mode 0-3 (full/blind, bidirectional sense), `/Wn` pause mode. No disconnect, LUN or polling switch; the CD/disk drivers have `/R` bus reset and `/Un` LUN limit. The software is real and held by the owner: SCSIworks! 1.3 (Trantor, Aug 1994), `C:\Users\lycet\OneDrive\Desktop\XT_project\Trantor\SCSI13\` - `DISK1\MA13B.SYS` (9,988 B, 1994-08-16, the T130B DOS ASPI manager), `ASPI2DOS.SYS`, `SCSITEST.EXE`, `TFORMAT.EXE`, `T13BSCSI.DDP`, `READ.ME`; `DISK2\NLM\MA13B.NLM`. MA13B.SYS ("TRANTOR ASPI MANAGER FOR MS-DOS, version 1.16"), static read 12-04: its one selection (0x16B5) writes ICR 05h, SEL + data, never ATN, so no IDENTIFY: no disconnect, LUN only through CDB byte 1. Short-read handling not yet read. The owner's Windows 3.11 install runs it on this card. Also: https://www.ardent-tool.com/SCSI/Trantor_Errors.html (troubleshooting; `MA358.SYS /Mnn`, TFORMAT).
2. T130 hardware jumper sheet (SW1, JP3, terminators), "The Retro Web" - Retro Web page not found. The real document is "Trantor T130 Hardware Installation Guide", 7-page scan: https://discmaster.textfiles.com/file/18117/win311aps.iso/IDEAL/IDWIDT.EXE/TRAT130.IDT/TRAT130.pdf (LibreOffice-made PDF; text not extractable by the fetch tool). Transcription of the same table: https://th99.classic-computing.de/c/S-T/20318.htm - SW1 1-2 I/O 350/340/250/240h, SW1 3-5 ROM CA00/CE00/DA00/DE00h or off, SW1 6 BIOS enable, 7-8 factory, JP3 1-3 IRQ off/3/5/7, JP2 zero wait state, J4 LED. Not held. Does not give terminators (page says nothing on them), a revision or a date. Sources disagree on the SW1 3-5 ROM code.
3. Microsoft KB Q107209 "Trantor 128B and 130B settings" - real: https://techshelps.github.io/MSDN/KB/Source/winnt/q107209.htm (mirror https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/107/209.HTM). Same SW1/JP3 table as item 2, plus T128 memory-mapped settings. Not held (we had only a 404 from support.microsoft.com). Not in it: registers or timing. Related, not held: KB 104561 "IRQ Not Defined on Trantor 130B" (https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/104/561.HTM, NT default IRQ 5, interrupts optional) and KB Q126038 (https://jeffpar.github.io/kbarchive/kb/126/Q126038, Windows 95 detects the T130B).
4. NCR 53C400 datasheet - real and held (`datasheets/ncr53c400/`, https://archive.org/download/bitsavers_ncrscsiNCR_1404289/NCR_53C400.pdf). The "Sept 1989" date is not checked. Does not describe the I/O-mapped T130B. Read for interrupts, see below.
5. NCR Standard Products Data Book 1988 - real: https://bitsavers.mirrorservice.org/components/ncr_symbios/1988_NCR_Standard_Products_Data_Book.pdf (about 23 MB, SCSI section from p. 21). Not held, not downloaded (over the size limit), not opened; whether it has the 53C400 at all is unknown (it names the 53C90). Also in that folder: NCR SCSI Engineering Notebook 1985.
6. NCR 5380/53C80 Design Manual, March 1986 - real and held (`datasheets/ncr5380_sp1051/`, SP-1051, archive.org URL in the local README). A May 1985 edition exists: https://cdn.hackaday.io/files/18974811783616/NCR_5380_SCSI_Interface_Chip_Design_Manual_May85.pdf (not held; earlier revision, nothing we need).
7. T130B boot ROM dump v2.14 - real: https://minuszerodegrees.net/rom/rom.htm (owner, 12-04). Held: `roms/scsi/trantor_t130b_bios_v2.14.bin` (also `roms/scsi/ncr5380/`).
8. U6 memory-decode PAL, VCFed "Part 12/13" - real, by Chuck(G), Oct 2011. Part 13: https://forum.vcfed.org/index.php?threads/cloning-a-pal-hal-part-13.1069777/ ; Part 12 "The Trantor T130B memory PAL": https://forum.vcfed.org/index.php?threads/1069776/ . Both concern the T130B U6 PAL, which maps the memory-mapped 53C400 into I/O space and enables the boot ROM (a retail-card part; CD-ROM/tape bundle cards lack it). Part 12 has Espresso output from a 16L8 with a 14-term output that cannot fit; Part 13 has the final GAL16V8 equations (Pin18 feeds back into Pin12/Pin19; Pin13 tri-state) and T130B.ZIP (525 bytes, the JED). NEC CD-XT003 not seen in either page as fetched. Not held (the ZIP is 525 bytes, not downloaded: forum attachment needs login, unchecked). `hardware/` holds no PAL or GAL analysis for the T130B (grep: only a "T130b" line in `5160_deep_dive_config.txt`), so this is new to us: the exact I/O decode of base+0..+15 is the thing our register notes infer from Linux. Equations read through a summarising fetch, not verbatim: transcribe from the page before relying on them. Not in it: anything about interrupts.
9. Linux g_NCR5380 - real and held (`linux_current/`, URL in the local README).

### 53C400 datasheet: interrupt findings (held copy `NCR_53C400.txt`, PDF pages as cited in the local README)

- Control/status bit 4 (enable 53C80 interrupt): "enable an interrupt (IRQ) to occur when the 53C80 function block asserts its IRQ signal, i.e. bit 0 of this register is asserted" (p. 12). p. 7: it enables the hardware interrupt for selection/reselection, EOP during DMA (maskable), SCSI reset, parity error (maskable), phase mismatch and bus disconnection.
- Bit 3 (shared interrupt): "allows multiple adapters to share an interrupt level as implemented in the IBM PS/2 model 30" (p. 12). p. 8: in shared systems the interrupt is cleared by an I/O write to 02Fx, x = level in switch-register bits 2-0, "the only instance where the IOW/ input is used". Pin 4 is open-drain in shared mode (pin table). PS/2-specific; T130B use not documented.
- Bit 5 (enable SCSI-buffer interrupt): IRQ when a buffer is ready; cleared by reading the control/status register (p. 7, p. 12). 53C80 core interrupts are cleared by reading 53C80 register 7 or by hard reset (p. 7). A 53C80 IRQ during a transfer unlocks the core (bit 7 set) (p. 8).
- Reselection (p. 8): write our SCSI ID to the select enable register, enable parity checking against false selections; to return control to the OS while disconnected, enable the hardware interrupt (bit 4) "so the 53C400 will generate an interrupt during the selection and an interrupt service routine can reestablish the logical thread".
- Resume after a data-phase disconnect (p. 8, p. 13): if the same LUN reconnects and the data phase is re-established, a dummy write to the switch register (3982H) resumes the transfer from the point of disconnect.
- Not in the datasheet: how the T130B glue wires IRQ (JP3 jumper only), whether switch-register/IRQ-sharing hardware is present on the T130B, or any Trantor ASPI behaviour.

- https://github.com/Baron-von-Riedesel/Deb386 - a ring-0 debugger for the Windows 9x VMM. Offered to catch
  the DirectDraw mode-change blue screen (#58) where it happens; not yet used. Moved from a #58 comment, 2026-12-06.
- https://jcs.org/bluescsi - Joshua Stein's BlueSCSI Wi-Fi Desk Accessory for the classic Mac (source
  https://amendhub.com/jcs/wifi_da, ISC). The idea for the DaynaPORT+ tray icon (`DNTRAY`): signal, scan and
  join from the desktop.

## Browser and page simplifiers (owner's links, 2026-12-06)

Details and comparison table in `docs/browser_tls_options_2026_12_06.md`, "Simplifiers".

- FrogFind-ng, https://github.com/RayTrunk/FrogFind-ng - Python/FastAPI rewrite of FrogFind (readability-lxml, Pillow, 300x200 JPEG q80). Gave: the extraction and image rules, rate limits. Not in it: a LICENSE file, gzip or MCU notes. (owner, 2026-12-06)
- retroweb, http://retroweb.bjrno.com (source https://github.com/BjornB2/retroweb, MIT, PHP) - per-browser profiles (incl. 800x600 IE98), custom DOM extractor, GD to GIF images, HTTP-only forwarding proxy. Gave: the nearest portable heuristics. (owner, 2026-12-06)
- oldbeige, http://oldbeige.net - archive.org download proxy in HTML 2.0, 128x128 GIF screenshots, plain HTTP only. Gave: a use case, not an algorithm; no source published. (owner, 2026-12-06)

## Game sound through the BlueSCSI: code to borrow (owner's leads, read 2026-12-28)

READMEs, file lists and some headers read; nothing built or run.

- **[zikolas/vsbpcmcia](https://github.com/zikolas/vsbpcmcia)** (Nick, GPL-2.0) - the PC side. Emulates a Sound Blaster for
  DOS games on sound hardware with no DMA. Two backends match our shape: the IBM PCMCIA adapter (a WAV player with a
  sample ring and no Sound Blaster logic) and `/LPT` (forwards AdLib register writes to an external chip). Lowest machine listed:
  486SLC/25, where Doom's sound took 43% of the CPU in mono and 62% in stereo. Needs Jemm and HDPMI32i. ❌ No Windows
  DOS-box support described, no SCSI backend. A fork of [VSBHDA](https://github.com/Baron-von-Riedesel/VSBHDA), from
  [SBEMU](https://github.com/crazii/SBEMU).
- **[polpo/picogus](https://github.com/polpo/picogus)** (software GPL-2) - the synth side: AdLib on a Pico, with emu8950 (MIT) plus
  Pico assembly from [rp2040-doom](https://github.com/kilograham/rp2040-doom), and ymfm as an alternative. ❌ Its bus code does not
  apply to a SCSI device. ❌ No General MIDI synth: it sends MIDI out of a connector.
- **[FreddyVRetro/ISA-PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM)** (GPL-2.0) - same AdLib code, and General MIDI by
  [TinySoundFont](https://github.com/schellingb/TinySoundFont) (MIT) on PicoMEM 2. Also a small 16-voice synth (`ardsynth`),
  its licence not checked.
- **[PicoPCMCIA](https://www.yyzkevin.com/picopcmcia/)** (Kevin Moonlight) - AdLib and the Sound Blaster core are shared with PicoGUS;
  General MIDI is a separate chip (SAM2695). Bluetooth "proof of concept". ❌ The GitHub repository is empty, the page
  links no source or firmware, and only the breakout board is published.
- **Licences:** BlueSCSI is GPL-3. MIT parts can go in; GPL-2 files need "or any later version", checked file by file.
- **Risk on the 5160:** Jemm is untried here, and EMM386 halts at `0128:009B` (docs/issue_tiered_action_plan.md).

## NCR 53C90 family, the "ESP" (rasz_pl's question, read 2026-12-31)

- [NCR 53C94/95/96 data sheet, Feb 1990](https://cdn.hackaday.io/files/18974811783616/NCR_53C94_53C95_53C96_Data_Sheet_Feb90.pdf): registers, commands and set-up values; named the chip from a
  BIOS listing. Does not explain a read-back of DFh from configuration 2.
- [NetBSD esp(4)](https://man.netbsd.org/esp.4) and Linux `esp_scsi`: drivers for the same family. Neither names rasz_pl's board.

## Niklas Richardson's projects (owner's friend, read 2027-01-01)

- [ai-tooling](https://github.com/niklasrichardson/ai-tooling) (MIT): we borrowed the handover under 250 words and the read-only plan check before a risky build.
- [PS/2 Toolbox](https://niklasrichardson.github.io/ps2-toolbox/): IBM part numbers, memory and Micro Channel adapters, works offline. For the owner's PS/2s; nothing for the 5160. No licence stated.
- [session-queue](https://github.com/niklasrichardson/session-queue) (MIT): passes work between AI sessions. Not used: agents inside one session cover it.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **Game sound without a sound card (owner, 12-28)** *local* - after the BlueSCSI memory work. Jemm 5.87 loads and runs in the bed, before or in place of HIMEM (12-28, docs/captures/2026-12-28_jemm_bed/); on the 5160 exclude C000-DFFF. Windows' own EMM386 traps the AdLib port as well, and Windows starts with it, which it did not with Jemm (2 tries): use EMM386. It needs the CPU driver above. Next: can the Pico run an AdLib synth and a headset beside disk and network. Then Windows games on `DOCKSND.DRV`, a Windows MIDI driver, AdLib in DOS games; Sound Blaster effects decided after those. -> docs/resources_and_sources.md, "Game sound through the BlueSCSI"
