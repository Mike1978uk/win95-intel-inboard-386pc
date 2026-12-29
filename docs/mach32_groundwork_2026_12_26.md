# Mach32 groundwork (2026-12-26)

The owner has bought an ATI Graphics Ultra+ (Mach32, 1992, 2 MB DRAM, ISA, 102-19310-42, with its mouse). This is what carries over from the Mach8 driver (`drivers/mach8_display/src`), worked out
at the desk. Nothing here is measured on the card. Files: `references/mach32_ultra_plus/SOURCES.md`.
Page numbers: ATI's guide REG688000-15 (`references/ati_mach32/guide.txt`).

## Registers our driver uses

| Register | Mach32 | What our driver needs |
|---|---|---|
| Drawing set (x2E8/xAE8, A2EE-AEEE, BAEE/B6EE, C2EE-E6EE, FEEE) | same | nothing |
| DP_CONFIG CEEE (9-15) | same; byte order bit 12 is honoured in 8-bit transfers too | check each host blit; DATA_WIDTH must be 1 in 16 bpp |
| Pitch and offset (6EEE, 72EE, 76EE, 2AEE, 2EEE) | same; ADVFUNC_CNTL no longer clears the offsets | clear them ourselves |
| EXT_GE_CONFIG 7AEE (9-19) | **different layout**: bits 5:4 = 4/8/16/24 bpp; also the DAC address lines | our 0Ah means 4 bpp there; needs its own values |
| Clock and CRTC (4AEE, 46EE, 5AEE) | same registers, different clock chip and DAC | own mode set, from the card's EEPROM |
| Palette | TLC34076/68875 DAC, 6- or 8-bit | own palette code |
| Source compare 92EE/EAEE | **missing** (92EE reads R_MISC_CNTL) | transparent copies and DirectDraw source keys need another way |
| Destination compare EEEE (9-50) | same in 8 bpp; separate R, G, B functions in 16 bpp | destination keys carry over |
| MAX_WAITSTATES 6AEE (9-11) | different layout | do not write the Mach8 value |

**Source keys** are the one real gap. Candidates, untried: build a mask in video memory and draw through
it (mono source = VRAM, which `m8d3d.c` already uses), or leave keyed copies to the CPU through the window.

## What the Mach32 adds

- **All video memory through the 64 KB VGA window at A0000h**, shared with the drawing engine, by bank.
  On our bus memory writes looked cheaper than port writes, but from separate tests. `M32DAY1` measures both.
- **Hardware pointer** (0AEE-1EEE, 3AEE, 3EEE): no pointer save and restore over the bus.
- **True 16 bpp** to 1024x768 and 24 bpp to 800x600 in ATI's driver. No dithering, but twice the bytes of
  8 bpp for each pixel sent over the bus; fills and screen-to-screen copies stay on the card.
- Only on the -6 and LX chips, so **probably not on this card**: memory-mapped registers, 8x8 mono pattern, compare mask F2EE.
  A later card (chip marked `210688LX20`, 1994: the 68800LX) would add the pattern and 64-bit fills with 2 MB. Not the memory-mapped
  registers here: they sit only in the 4 MB linear aperture (guide p. 7-16), out of reach of an 8-bit slot's 1 MB.

## The owner's card, from the seller's photos

Boxed, with the original mouse. Read off the board:

| Part | Marking | Means |
|---|---|---|
| Chip | mach32 `2200668003` | probably a 68800-**3** (zoomed 12-29 the marking reads 2200**688003**, one digit scratched; date code 9249), so none of the -6 extras above; CHIP_ID (FAEE, read by `M32DAY1`) is documented for the -6 and later only, so test for a -6 feature instead |
| BIOS | 112-19302-100 / 112-19303-100, 1992 | same part numbers as one of the dumps we hold (`card_bios/`) |
| DAC | ATI68875 | the one the emulator models for ISA |
| Clock | ATI18811-1 | the one the emulator uses for both cards |
| Memory | 4 x NEC 424170-80 | 2 MB, fitted in full |
| Settings | 93C56 EEPROM | mode timings and mouse settings live here |
| Board | PN 1090019340 | the board on [The Retro Web](https://theretroweb.com/expansioncards/s/ati-graphics-ultra-plus) |

- **8-bit slot: supported by ATI.** The box says "Requires 8 or 16-bit ISA / EISA bus", and there is no width
  jumper: the card senses the slot. CONFIG_STATUS_2 (16EE) bit 2 reads 0 when it runs as an 8-bit card.
- **JU11 has a cap fitted: check it before the card goes in.** On ATI's EISA version JU11 connects the *video*
  interrupt to IRQ 2, 3, 5 or 10 (`!ATI4400.CFG`), and the factory fits no cap. 2, 3 and 5 are all taken on the
  5160. Which position is which on this ISA board is not documented; unless something needs it, take the cap off.
- **Mouse:** InPort, 9-pin, included. Address 23Ch or 238h and IRQ 2/3/4/5, set by ATI's `INSTALL.EXE`, off
  from the factory. In use on the 5160: 3 T130B, 4 COM1, 5 Sound Blaster, 9 (=2) 3Com. IRQ 4 fits if nothing uses
  COM1; IRQ 2 only without the 3Com, whose boot-ROM socket also holds the floppy BIOS.
- **The GlidePoint cannot move to that port:** it sends serial data and the port takes raw movement pulses, and
  its keypad is read on COM1's control lines (`docs/glidepoint_keypad.md`).

## Windows 95 drivers

ATI's `atim32.drv` is in the box: RTM (1995), OSR2 (1996), and a DirectX one from ATI's CD 5.24 (1997).
All three are held; test the 1997 one first for DirectDraw. The Mach32 ISA entry is "ATI Graphics Ultra Pro
(mach32)", `*PNP090A`; the Ultra+ is not named.
The RTM one loads in the emulator, then falls back to VGA; two suspects, untested:
`docs/captures/2026-12-26_mach32_bed/README.md`.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **Mach32 card: Graphics Ultra+ bought (owner, 12-26)** *local* - an upgrade; the Mach8 gets finished first, starting with items both cards share. Registers compared and a first-day DOS test ready (`tools/m32day1`). Then probe it as we did the Mach8, for anything ATI left unused. Our own driver, to beat ATI's `atim32.drv` (owner, 12-29); it could also keep a whole painted desktop in the card's spare ~1.1 MB (2 MB shared by both halves; 800x600x16 takes 0.96). Next, in the bed: `atim32.drv` falls back to VGA; pick the Mach32 in Display Properties, then ATI's `INSTALL.EXE`. Bus mouse: owner undecided. -> docs/mach32_groundwork_2026_12_26.md
