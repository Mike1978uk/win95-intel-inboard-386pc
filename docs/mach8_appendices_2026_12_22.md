# Mach8 guide appendices against the 86Box model (A4)

Desk comparison, 2026-12-22. Nothing measured. Guide: `references/ati_mach32/guide.txt` and its PDF
(REG688000-15, a Mach32 manual). Model: fork `a44428fbc` (`auto-irq9`), `src/video/vid_ati_mach8.c`
unless named. Card ROM: `roms/video/mach8/BIOS.BIN`, which the model also loads (`:52`).
Appendix A (register list) is not covered.

## B. BIOS interface (pages B-1..B-5)

Matches: the model runs the card's ROM, so it has whatever the card has. ROM segment from SCRATCH_PAD_0
bits 6:0 (52EEh). Entry 64h AL 1, 2 (800x600) and 11h, 12h (1280x1024) fit the guide's codes; AL 0
loads the default pair.

Guide against the card ROM (`docs/mach8_levers.md`, `docs/l3_desk_leftovers.md`):

| entry | guide | this ROM |
|---|---|---|
| 64h load shadow set | AL 00, 01, 02, 11h, 12h, 21h, 22h, 41h, 42h, 81h, 82h; AH pixel depth; BX pitch | AL 0, 1, 2, 11h, 12h only, others return carry; AH and BX not read |
| 68h set mode | AL 0 VGA pass-through, 1 lores, 2 hires | AL 0 is described as engine bring-up (DISP_CNTL, ADVFUNC, EXT_GE_CONFIG, pitch); AL 1, 2 not checked |
| 6Ch query | device table and mode tables | `stc; retf` |
| 70h services | reset, default colours, EEPROM read and write | `stc; retf` |

So a driver cannot use the guide's query or EEPROM services on this card.

## C. EEPROM map (pages C-1..C-6)

The guide's map is 128 words with a checksum at 7Fh; the card has 64 (93C46). Words 00h-0Ch fit the
card's values, and the CRT records fit the guide's table offsets 0-10. This names words
`l3_desk_leftovers.md` had as unknown. No ROM reader was found for them, so the names are the guide's only.

| word | guide | card (`eeprom_card_5160_2026_10_07.nvr`) |
|---|---|---|
| 00 | write counter | 0007 |
| 01 | mouse address, IRQ | 0000: mouse off |
| 02 | 15:8 power-up mode, 7:6 mono colour, 5 dual monitor, 4 font, 3 VGA I/O 16-bit, 2:1 zero wait, 0 ROM 16-bit | 0919: VGA hires colour, 8x16, bits 3 and 0 set. Card is in an 8-bit slot: effect not checked |
| 03 | scrolling fix, Korean BIOS, table revision | 0000 |
| 04 | custom monitor indices | 1221 |
| 05 | host width, monitor code, VGA boundary, alias | 020A: auto, code 2, shared, alias 2 on |
| 06 | aperture location, size | 0000: none |
| 07 | 640x480: table offset, use stored, 72 Hz | 0001: 72 Hz |
| 08 | 800x600: 5 72 Hz, 4 70, 3 60, 2 56, 1 89i, 0 95i | 0020: 72 Hz |
| 09 | 1024x768: 4 66 Hz, 3 72, 2 70, 1 60, 0 87i | 0008: 72 Hz |
| 0A | 1280x1024: use stored, 1 95i, 0 87i | 0081: stored, 87i |
| 0B, 0C | alternate mode table, reserved | 0000 |
| tables | 15 words each at 0D, 1C, 2B, 3A, 49, 58, 67; offsets 11-14 are overscan | 11 words each at 0D, 18, 23, 2E: no overscan |

CRT record offsets (page C-5), for the records `l3_desk_leftovers.md` had not decoded: 0 flags
(15 V polarity, 14 H polarity, 13 interlace, 12 mux, 11:9 depth, 8 = 8514 record, 6 use all CRTC values,
5:4 clock divide, 3:0 clock), 1-2 four video mode numbers, 3 H_TOTAL and V_TOTAL (VGA) or H_DISP (8514),
4 H retrace, 5 V retrace or V_TOTAL, 6-7 blanking or V_DISP and V_SYNC_STRT, 8 overflow and max scan line
or V_SYNC_WID and DISP_CNTL, 9 V displayed and CRT mode, or CLOCK_SEL, 10 PCLK/2, mux, table size,
alternate offset.

Model:

- Matches: 93C46 protocol (`vid_ati_eeprom.c`); words 07, 09, 0A low bytes pick the refresh rate when
  the CRT registers are empty (`:3403`, `:3483`, `:3528`).
- **Differs: word 08.** The model tests whole byte values (`:3429`-`:3473`): 01, 02, 04, 0C, 14, 34, A0.
  A single-bit 60 Hz (08h, the model's own default image) or 72 Hz (20h, our card) matches none and
  gives 56 Hz.
- Differs: model default image is 60 Hz, `vid_ati_eeprom.c`; the card holds 72 Hz. Intended there.
- Not checked: the `ATI_8514A_ULTRA` path (`:3329`) reads words 04, 08-11h as raw timings. Not our card.

## D. CRT parameters (pages D-2..D-23)

The model holds its own copy, used only when CLOCK_SEL bits 7:1 are zero (`:3401`-`:3562`). It stores
H_TOTAL, V_TOTAL, V_SYNC_STRT (each guide value + 1) and CLOCK_SEL.

Matches: every CLOCK_SEL, H_TOTAL, V_TOTAL and V_SYNC_STRT except these.

| mode | value | guide + 1 | model | line |
|---|---|---|---|---|
| 640x480 72 Hz alternate | V_TOTAL | 4CBh | 4CAh | `:3419` |
| 1024x768 66 Hz | H_TOTAL | AEh | ACh | `:3517` |
| 1024x768 66 Hz | V_SYNC_STRT | 60Ch | 60Bh | `:3519` |
| 1280x1024 60 Hz | V_TOTAL | 853h | 852h | `:3546` |

Also: V_SYNC_WID is discarded and sync polarity has no effect (coverage doc, chapter 8).
The card's own 1280x1024 87 Hz record has H_SYNC_STRT A0h; the guide's table has A9h.

## E. Clocks (page E-1)

Matches: the model's `ati18811_1` table (`clockgen/vid_clockgen_ics2494.c`, case 102) equals the guide's
18811-1 table at all 16 selects (select 6, "External", is 14.318 MHz).

Differs: the card's clock chip is marked ATI18810-2 / ICS1394 (board photo, coverage doc). The guide has
no 18810 table. Whether its frequencies equal 18811-1 is not checked. 18811-0 would differ at selects
0, 1 and 8 (42.95, 48.77, 30.24 against 100, 126, 135 MHz).

## F. RAMDAC (pages F-1..F-23)

The card has an INMOS IMSG176 (board photo). Guide: type 3, VGA-compatible, no initialisation, 6-bit.

Matches: for the Mach8 the model sends 02EA-02EDh and 3C6-3C9h to the plain VGA palette (`:2878`); it
does not change DAC width or pixel width from EXT_GE_CONFIG (`:5449`, EEPROM lines only).

Differs: none found. `ati68875_ramdac_device` is added only inside the Mach32 branch (`:9447`), so the
coverage doc's "86Box models an ATI 68875 here" was wrong and is corrected. Not checked: whether the
VGA palette path behaves as a G176 in every respect (the worklist's "A7 follow-up" IMSG176 model).
