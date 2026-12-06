# L3 desk leftovers: EEPROM map, ROM mode tables, 72DDh

Worklist L3. Static reading of `roms/video/mach8/BIOS.BIN` (113-11504-002, 32 KB, loaded at C000h; file offset =
ROM offset) with a 16-bit linear disassembly, plus the two EEPROM images. Nothing here is measured; each line is what
the code implies. Earlier findings: `docs/mach8_levers.md` (L3 desk, 10-16), `docs/mach8_card_vs_86box.md`.

## 1. EEPROM byte map, card image vs INSTALL image

Images: card `eeprom_card_5160_2026_10_07.nvr` (read by M8EEDUMP) and `eeprom_flexview2x_56hz_800x600.nvr`
(written by ATI INSTALL in the bed). 64 words, little-endian. `docs/rom_and_eeprom_dumps.md` says they differ in 32 of 64
words: **confirmed**, the words are 00 02 04 05 07 08 09 0A 0D 0E 10 11 12 15 1C 1D 23-28 2B 2E 2F 31-37. That file
has no word map; this is it. Reader 3A4Eh bit-bangs 93C46 through 28800 B3h (bit 0 DI, 1 SK, 2 CS, 3 enable), DO = B7h
bit 3, A6h bit 2 held clear.

| Word | Card | INSTALL | Used by (ROM offset) | Meaning |
|---|---|---|---|---|
| 00 | 0007 | 000E | not found | unknown |
| 01 | 0000 | 0000 | not found | unknown |
| 02 | 0919 | 0700 | 04C0h routine gate (bit 0); 026Bh; TEST.COM 7AEEh | bit 0 = run the ROM-from-video-RAM timing routine; bits 7:6 go to 28800 BBh bits 7:6 (026Bh, a mask `C0h` with both set cleared to 0); bits 3:0 into EXT_GE_CONFIG (TEST.COM, `docs/next_session_2026_10_08.md`) |
| 03 | 0000 | 0000 | not found | unknown |
| 04 | 1221 | 0087 | not found | unknown (INSTALL differs) |
| 05 | 020A | 020E | not found | unknown (INSTALL differs) |
| 06 | 0000 | 0000 | not found | unknown |
| 07 | 0001 | 0000 | 0878h | bits 2:0 into 28800 BAh bits 2:0 (delay-chain compensation for TTL monitors) |
| 08, 09 | 0020, 0008 | 0004, 0000 | 0783h | low bytes become ScratchPad1 56EEh/56EFh (card 0820h) |
| 0A | 0081 | 0000 | 7486h (entry 68h) | bit 7 chooses between the 74EEh path (EEPROM record lookup) and the 74CBh default table |
| 0B, 0C | 0000 | 0000 | not found | unknown |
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

Unmapped words: 00, 01, 03, 04, 05, 06, 0Bh, 0Ch (no reader found; the ROM reads by computed word number, so a
miss here is not proof of no use). Tell-tale: INSTALL rewrote 04 and 05 and nothing else of those; they are
probably the monitor/setup codes C-INFO prints (no code found tying them to its text).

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
is read. A mode is chosen by the table keyed on 56EEh/56EFh (ScratchPad1, filled from EEPROM words 8 and 9), not by a
mode number in BX. It writes only the 8514/A timing registers and the shadow set (no 28800 registers, no engine
bring-up; that is entry 68h).

Still open (needs a trace or the card): the meaning of the table entry bytes (15BAh and 088Ah tables), what the
caller's BX does (TEST.COM passes one; the loader ignores it), and a real call from protected mode.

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

The rest (B0, B4, B5, BF, B1 bits 3-7) is OR/AND immediates in routines at 0161h-0400h and 064Eh-0798h; each needs a
per-routine read, not done. A full table needs the routines' call graph from the mode-set entry.

## What cannot be answered from static sources

- Words 00, 01, 03-06, 0Bh, 0Ch: no ROM reader found; C-INFO/INSTALL disassembly could name them (not done).
- Table entry bytes of the 088Ah / 0F4Ah / 138Ah / 144Ah / 15BAh tables, so which VGA mode each 72DDh call loads.
- B0/B1/B4/B5/BF per-mode values (code-driven; see section 3).
- Whether 72DDh works from protected mode (card probe; the loader uses SS as scratch).

## Verdict

EEPROM map: closed except the six unmapped words. 72DDh arguments: closed for the call contract; entry bytes open.
ROM mode tables: partial (BD, BA, BB done). Not complete enough to close L3 as written; split the remainder into
"table entry bytes" and "B0/B1/B4/B5/BF per mode".
