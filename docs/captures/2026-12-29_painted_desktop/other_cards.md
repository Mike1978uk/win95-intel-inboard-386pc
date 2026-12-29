# Painted Desktop on other 8-bit cards (86Box XT + Inboard, 2026-12-29)

`PAINTDSK.EXE` md5 90a7e73b2c62d76118f573a267842501, beds copied from `vm_5160_mcp`, 640x480,
Windows 95's own drivers. The published build (`036bda4f`) differs in one line, what `back` does when the old wallpaper's
file is gone; that line was not run here. "Before" = `C:\WINDOWS\DXTWALL.BMP` (1,440,054 bytes), centred.
Figures are PDTIME "whole screen", second repaint, ms; emulator figures, not real hardware.

## Plain VGA (16 colours)

| | |
|---|---|
| Works | Yes: set, window, Use, Previous |
| Driver | Windows' standard VGA fallback; not installed through Change Display Type |
| Before | 103 (94 on a first run) |
| After | Penrose, large text 138; Cubes, no text 157; Clouds, small text 88 |
| Faults | Clouds (pattern 2) visibly repeat across the width; preview subtitle unreadable |
| Start | XT BIOS stops at POST with "RESUME = F1"; cause not looked at |

![VGA](other_cards_vga.png)

## Tseng ET4000AX, 1 MB (256 colours)

| | |
|---|---|
| Works | Yes |
| Driver | Tseng Labs ET4000 (`framebuf.drv`, `tseng.vxd`) |
| Before | 108 |
| After | Lattice, large text 74; Cubes, no text 111; Clouds, small text 75 |
| Faults | None seen in icons, title bars, seams or desktop text; preview subtitle unreadable |

![ET4000](other_cards_et4000.png)

## Trident TVGA 8900D, 1 MB (256 colours)

| | |
|---|---|
| Works | Yes |
| Driver | Trident Super VGA |
| Before | 147 |
| After | Lattice, large text 67; Cubes, no text 70; Clouds, small text 118 |
| Faults | As ET4000 |

![Trident](other_cards_trident.png)

## Western Digital WD90C30 (not tested)

Two starts stopped during the CTCHIP CPU setup in `AUTOEXEC.BAT`, before Windows. Cause not diagnosed.

## Oak OTI-067

| | |
|---|---|
| Works | Loads at 256 colours; one wallpaper only, Lattice with large text (stopped at the time limit) |
| Driver | Oak Technology Super VGA (`framebuf.drv`, `oak.vxd`) |
| Before | 118 |
| After | Lattice, large text 92 |
| Not tested | other patterns, window, Use, Previous |

![Oak](other_cards_oak.png)

## "Duplicated device: vflatd"

The bed image has a leftover `device=vflatd.vxd` in `SYSTEM.INI` [386Enh]; Windows' SVGA drivers
also load VFLATD from the registry. Removing the line (ET4000; also done on Trident
before its restart) cleared it.

Display lines in `SYSTEM.INI` on the ET4000 bed before removal: [boot] `display.drv=pnpdrvr.drv`,
`*DisplayFallback=0`; [boot.description] `display.drv=Tseng Labs ET4000`; [386Enh]
`device=vflatd.vxd`, `display=*vdd,*vflatd`; no `minivdd=` line. Registry
`Services\Class\Display\0000\DEFAULT`: `drv=framebuf.drv`, `vdd=*vdd,*vflatd`, `minivdd=tseng.vxd`.

## Notes

- At 256 colours the V9x agent's `screenshot` returns a black wallpaper; the pictures are window captures.
- The colour scheme was changed with the pattern on the first pass; the pictured pass changes only the pattern.
- A second `PAINTDSK` can be opened while one is running (seen on VGA).
