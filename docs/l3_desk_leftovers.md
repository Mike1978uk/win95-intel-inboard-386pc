# L3 desk leftovers: EEPROM map, ROM mode tables, 72DDh

Worklist L3. Static reading of `roms/video/mach8/BIOS.BIN` (113-11504-002, 32 KB, loaded at C000h; file offset =
ROM offset) with a 16-bit linear disassembly, plus the two EEPROM images. Apart from the card reads in section 3, nothing here is
measured; each line is what the code implies. Earlier findings: `docs/mach8_levers.md` (L3 desk, 10-16), `docs/mach8_card_vs_86box.md`.

## 1. EEPROM byte map, card image vs INSTALL image

Images: card `eeprom_card_5160_2026_10_07.nvr` (read by M8EEDUMP) and `eeprom_flexview2x_56hz_800x600.nvr`
(written by ATI INSTALL in the bed). 64 words, little-endian. `docs/rom_and_eeprom_dumps.md` says they differ in 32 of 64
words: **confirmed**, the words are 00 02 04 05 07 08 09 0A 0D 0E 10 11 12 15 1C 1D 23-28 2B 2E 2F 31-37. That file
has no word map; this is it. Reader 3A4Eh bit-bangs 93C46 through 28800 B3h (bit 0 DI, 1 SK, 2 CS, 3 enable), DO = B7h
bit 3, A6h bit 2 held clear.

| Word | Card | INSTALL | Used by (ROM offset) | Meaning |
|---|---|---|---|---|
| 00 | 0007 | 000E | INSTALL (section 4) | write counter |
| 01 | 0000 | 0000 | INSTALL, C-INFO | mouse port: high byte address (18h primary, 08h secondary), low byte 20/28/30/38h = IRQ choice; 0 = off |
| 02 | 0919 | 0700 | 04C0h routine gate (bit 0); 026Bh; TEST.COM 7AEEh | bit 0 = run the ROM-from-video-RAM timing routine; bits 7:6 go to 28800 BBh bits 7:6 (026Bh, a mask `C0h` with both set cleared to 0); bits 3:0 into EXT_GE_CONFIG (TEST.COM, `docs/next_session_2026_10_08.md`). INSTALL sets: bit 0 16-bit ROM, 1 ROM zero wait, 2 RAM zero wait, 3 16-bit VGA I/O, 15:8 power-up video mode |
| 03 | 0000 | 0000 | INSTALL, C-INFO read it | INSTALL writes 0; C-INFO ignores it. Mach32 map: table revision (inferred) |
| 04 | 1221 | 0087 | INSTALL | monitor index per resolution: bits 13:11 640x480, 10:7 800x600, 6:3 1024x768, 2:0 1280x1024 |
| 05 | 020A | 020E | INSTALL, C-INFO | bits 2:0 monitor alias, 3 alias on (low nibble goes to 7AEEh), 13:8 monitor code, 15:14 host data width |
| 06 | 0000 | 0000 | INSTALL reads it | stored, never used. Mach32 map: aperture |
| 07 | 0001 | 0000 | 0878h, 744Dh | 640x480 choice: bit 0 = 72 Hz, bit 1 = stored EEPROM timing. ROM copies bits 2:0 into BAh and picks the mode 12h table from them (earlier "delay-chain compensation" reading was wrong) |
| 08, 09 | 0020, 0008 | 0004, 0000 | 0783h | 800x600 / 1024x768 refresh bits (section 2); low bytes become ScratchPad1 56EEh/56EFh (card 0820h) |
| 0A | 0081 | 0000 | 7486h (entry 68h) | bit 7 chooses between the 74EEh path (EEPROM record lookup) and the 74CBh default table |
| 0B, 0C | 0000 | 0000 | no reader found | unknown. Mach32 map: 0Bh = alternate modes, 0Ch nothing |
| 0D-17 | record 0Dh: 0040 1211 0000 6509 559A E80B 0000 0000 3E40 0000 0000 | blank | 7336h/73BDh | monitor record for 28800 modes 12h/11h; word 0 = 0040 (bit 6 set, bit 0 clear) |
| 18-22 | record 18h: 4040 5463 6A00 7E4B 6896 3203 0000 0000 1F00 0000 0000 | 4040 5463 6A00 7E4B 6B9A 3588 ... (1Ch, 1Dh differ) | same | modes 54h/63h/6Ah (800x600) |
| 23-2D | record 23h: 0040 6567 5500 4C24 420B 0208 0000 0000 FD60 0000 0000 | word 23h 0000; only 26h-28h set (4B24 430C 0288); 2Ah-2Dh blank | same | modes 65h/67h/55h (1024x768) |
| 2E-38 | record 2Eh: 0140 6800 0000 C79F A00A 08F8 07FF 0861 0A33 162D 0000 | blank | 73BEh | **Mach8** record (word 0 high byte bit 0): H_TOTAL C7, H_DISP 9F, CRT_PITCH A0, H_SYNC_WID 0A, V_TOTAL 8F8, V_DISP 7FF, V_SYNC_STRT 861, V_SYNC_WID 0A, DISP_CNTL 33, CLOCK_SEL 2D, FIFO 16 = MONITOR.INF 1280x1024 87 Hz interlaced |
| 1D (high byte) | 32h | 35h | TEST.COM | TEST.COM sets a 7AEEh bit when it reads 4Fh; the card holds 32h |
| 39-3F | 0 | 0 | scan stops at 39h | unused |

Record layout (word 0 flags: bit 0 skips the record, bit 6 = custom timing present; words 1-2 mode keys; words 3-9
timing) was in `mach8_levers.md`; **its row for record 0Dh gave word 0 as 0000 and "no custom timing". The dump has
0040, so bit 6 is set and the ROM reads its timing words 10h-16h (6509 559A E80B ...).** Corrected in that file 12-03.
Words 10h-16h are therefore a 640x480 (12h/11h) 28800 timing record, not yet decoded field by field: the 28800 writer
(7341h path, bytes into a 26-byte block) takes bytes from words 3, 4, 5 and 8, whose destinations are the
`[bp+...]` slots of 72DDh below.

## 2. 72DDh and 710Dh: the ROM's accelerator mode loader

Entry 64h (`jmp 7022h` -> `call 702Eh`, `retf`) is a dispatcher on AL, with BX preserved but never read by the loader:

| Entry AL | Calls 72DDh with | Table 744Dh uses |
|---|---|---|
| 0 | AX = 1201h, then AX = 5502h | 12h: 28800 table; 55h: 56EFh-keyed table |
| 1, 2 | AH = 6Ah, AL unchanged | 56EEh-keyed table at 15BAh-15D8h |
| 11h | AX = 6801h | 68h: EEPROM word 0Ah decides |
| 12h | AX = 6802h | same |
| other | carry set | - |

**72DDh (AH = table selector, AL = shadow set 1 or 2):** reserves 1Ah bytes on the stack, calls 710Dh to fill them,
and if that returns BP = 0 returns carry set (no record for this mode). Otherwise writes, in order: 5AEEh = AL
(shadow control), 46EEh = 0, then from the block **02E8h, 06E8h, 0AE8h, 0EE8h** (bytes: H_TOTAL, H_DISP,
H_SYNC_STRT, H_SYNC_WID), **12E8h, 16E8h, 1AE8h** (words: V_TOTAL, V_DISP, V_SYNC_STRT), **1EE8h** (byte: V_SYNC_WID),
**22E8h** (byte: DISP_CNTL), **4AEEh** (word: CLOCK_SEL/ADVFUNC), then 46EEh = 3Fh, 5AEEh = 0, 46EEh = 0 (select shadow
set 0 again). Return carry clear.

**710Dh (the loader's front half):** `call 744Dh` returns the table entry in ES:BX (default entry base 088Ah in 744Dh).
AL non-zero: the entry is the end marker (no entry), BP = 0 if BX = DX. Otherwise it copies bytes 09h, 0Ah, 0Eh, 0Fh,
10h, 11h, 1Ah, 1Bh of the entry into the block, then calls 7336h, which overrides them from an EEPROM record whose
key (words 1-2) matches the requested mode; then derives the block's CLOCK_SEL/DISP_CNTL bytes from entry bytes 5, 7, 8,
9, 37h (bit tests; entry byte 0 = 50h or 80h sets 18h or 80h bits), reads 42E8h bit 7 (monitor/pass-through) and
finishes in 71EBh, which converts timing values to register form (+5, -1, shifts by the interlace/dot-clock bit
6 of entry byte 7 and bit 2 of byte 21h).

**What this settles for D8 (mode set through ROM entry 64h):** arguments are AL = 0, 1, 2, 11h or 12h; no other register
is read. The table is chosen by 56EEh/56EFh (ScratchPad1, filled from EEPROM words 8 and 9), not by a mode number in BX.
It writes only the 8514/A timing registers and the shadow set (no 28800 registers, no engine bring-up; that is entry
68h). TEST.COM passes a BX; the loader ignores it. A call from protected mode is untried.

### Table entry bytes

Each entry is a 64-byte IBM VGA video parameter table: byte 0 columns, 1 rows-1, 2 character height, 3-4 page size,
5-8 sequencer 1-4, 9 Misc Output, 0Ah-22h CRTC 00h-18h, 23h-36h attribute 00h-13h, 37h-3Fh graphics 00h-08h. The
`088Ah` entry is mode 0 (40x25) and serves as the "none" marker. 71EBh derives the 8514 timing from the CRTC bytes
(H_TOTAL = CRTC0+4, H_DISP = CRTC1, V_TOTAL = CRTC6 plus overflow +2). The spare sequencer bits carry ATI flags:
byte 7 bit 6 = interlace; bytes 5 and 8 (bits 7:5) and Misc bits 3:2 make CLOCK_SEL; byte 0 = 80h doubles the
horizontal counts.

| Entry | Picked by | Mode | H/V totals (pixels/lines) | Clock MHz | Refresh Hz |
|---|---|---|---|---|---|
| 0F4Ah | 12h, BAh bit 0 clear | 640x480 | 800 / 525 | 25.175 | 60 |
| 138Ah | 12h, BAh bit 0 set | 640x480 | 848 / 523 | 32 | 72 |
| 130Ah | 56EEh bit 0 | 800x600i | 1064 / 706 | 36 | 95 (interlaced) |
| 120Ah | 56EEh bit 2 | 800x600 | 1024 / 626 | 36 | 56 |
| 12CAh | 56EEh bit 3 | 800x600 | 1056 / 628 | 39.91 | 60 |
| 124Ah | 56EEh bit 4 | 800x600 | 1016 / 630 | 44.9 | 70 |
| 128Ah | 56EEh bit 5 | 800x600 | 1048 / 666 | 50.35 | 72 (card) |
| 144Ah | 56EFh bit 0 | 1024x768i | 1264 / 820 | 44.9 | 87 (interlaced) |
| 148Ah | 56EFh bit 1 | 1024x768 | 1344 / 810 | 65 | 60 |
| 14CAh | 56EFh bit 2 | 1024x768 | 1328 / 806 | 75 | 70 |
| 150Ah | 56EFh bit 3 | 1024x768 | 1280 / 806 | 75 | 72 (card) |

The two index lists are at 15BAh (800x600: mask, mode byte, offset from 088Ah, second word) and 15A2h (1024x768);
the highest bit wins (800x600 bit 1 has no entry). A set bit 7 of 56EEh/56EFh uses the EEPROM record instead. Clocks are the 18811-1 table in
`vid_clockgen_ics2494.c` (case 102); the refresh figures are arithmetic, not measured.

## 3. ROM mode tables for the 28800 registers B0/B1/B4/B5/BA/BB/BD/BF

Not a flat table. The ROM sets these with OR/AND helpers (2536h/254Bh) and read/write (2567h/2572h) from
per-mode code, keyed on the BIOS data area bytes 40:88h and 40:89h. Decoded so far:

| Index | Where | Source of the value |
|---|---|---|
| BD bits 7:4 | 07E4h | table at 0801h, 16 bytes `00 80 40 C0 20 A0 60 E0 10 90 50 D0 30 B0 70 F0`: the nibble in 40:88h with its bits reversed, mask 0Fh (the EGA switch bits) |
| BA bits 2:0 | 0878h | EEPROM word 7 |
| BB bits 7:6 | 026Bh | EEPROM word 2; BB bits 4:0 are read back as the monitor ID (`cmp 6`) |
| B1 bit 0 | 0256h | merged with B4/B6 reads in 024Ah and passed to 01B5h (mode attribute save) |
| B1 bit 2, B1 bits 3-5 | 03BDh, 0380h, 0395h | set (04h) / cleared (DFh, FEh) around the two mode families that call 07E4h |
| B4 bit 1, B8 bit 2 | 038Fh | set after a mode set (OR 02h, OR 04h) |

The rest is OR/AND immediates in routines at 0161h-0400h and 064Eh-0798h. They were not traced, because the card has
already been read in the modes we use (`docs/captures/2026-10-12_m8vga/`, probe `tools/m8seq/M8VGA.ASM`; the bed on the
card's EEPROM reads the same):

| Mode (INT 10h) | B0 | B1 | B4 | B5 | BF |
|---|---|---|---|---|---|
| 03h text | 12 | 00 | 00 | 08 | 88 |
| 13h 320x200x256 | 12 | 00 | 00 | 08 | 88 |
| 63h 800x600x256 | 33 | 40 | 00 | 08 | 88 |

The driver sets only 13h and 03h (`enable.c`, `int_10h`) and never writes 1CEh.

## 4. Vendor programs used for words 00-06

`INSTALL.EXE` and `C-INFO.EXE` from the ATI utility disk (`ATIMACH8/M8UTL`, owner's copy, not in the repo), EXEPACK
unpacked and read with capstone. Offsets are in the unpacked INSTALL image: EEPROM read 0EB80h, write 0D528h; word 00
read, +1, write at 0DD18h; mouse command 0DD46h (word 1); words 4-6 loaded at 3E92h-3F52h; words 7-0Ah written at
2E90h-2F22h. Word names were checked against the Mach32 EEPROM map in VGADOC's
[ATI.TXT](https://pdos.csail.mit.edu/6.828/2018/readings/hardware/vgadoc/ATI.TXT) (local copy `references/vgadoc/ATI.TXT`), which matches for words
1, 2, 4, 5 and 7-0Ah. It does not describe the Mach8. The `V3` INSTALL uses a different 32-word layout with a checksum
at 12h, so it is not this card's and was not used.

## Verdict

| Leftover | Verdict | Why |
|---|---|---|
| Word 00 | known, not needed | INSTALL's write counter |
| Word 01 | known, not needed | mouse port setting; off on this card |
| Word 03 | not needed | INSTALL writes 0, C-INFO reads and drops it; name only from the Mach32 map |
| Word 06 | not needed | read and never used |
| Words 0Bh, 0Ch | cannot be known from the desk; not needed | no reader in ROM, INSTALL or C-INFO; both 0 on the card |
| ROM mode-table entry bytes | known | IBM VGA parameter table plus ATI flag bits |
| B0/B1/B4/B5/BF per mode | known for 03h, 13h, 63h; others not needed | card reads; the ROM sets them, our driver does not |

No file in `drivers/mach8_display/src` reads the EEPROM; only `tools/m8eedump` does. Nothing is left open for L3.
