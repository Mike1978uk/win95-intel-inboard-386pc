# Painted desktop

A small Windows 95 program that paints a pattern, a title and a subtitle behind the desktop icons, instead of a wallpaper picture.
It uses ordinary Windows drawing, so it is not tied to one graphics card.

**State: emulator only.** Run in 86Box with ATI's Mach8 driver at 256 colours and ATI's Mach32 driver at 65,536. Not yet run on a real PC
or with another maker's driver. The last change (256 colours only) has not been re-run at 65,536.

The icons are drawn into each strip in memory with their background, so they stay in place during a repaint
([before and after](../../docs/captures/2026-12-28_paintdesk/icons_during_repaint_before_after.png)). Dragging icons was not tested.

## Use

Put `PAINTDSK.EXE`, `PAINTDSK.DLL` and `PAINTDSK.INI` in one folder. `PAINTDSK` paints, `PAINTDSK off` puts the plain desktop back.
Title, subtitle, font and colours are in `PAINTDSK.INI`; run `PAINTDSK` again after a change.

## Cost

- Repainting the whole 800x600 screen takes about 3.8 s in the emulator at 256 colours; a wallpaper bitmap took about 0.4 s there earlier the
  same day. It repaints only what a window uncovers ([times](../../docs/captures/2026-12-28_paintdesk/times_old_and_new_route.txt)).
- About 100 KB while it paints, freed afterwards.

## 256 colours and other programs

A program that takes the 256 colours for itself leaves the desktop with the nearest colours it can get. When it closes, the desktop returns to
the right ones: checked pixel for pixel ([during](../../docs/captures/2026-12-28_paintdesk/fixed_while_another_program_owns_the_palette.png),
[after](../../docs/captures/2026-12-28_paintdesk/fixed_after_it_closed.png)). Drawn straight to the screen they
[stayed wrong](../../docs/captures/2026-12-28_paintdesk/wrong_colours_direct_to_screen.png), so the picture goes by way of a bitmap of the card's own kind.

## Build

`build.ps1`, with MSYS2 mingw32 gcc. The programs in `test/` are for testing and are not needed to use it.
