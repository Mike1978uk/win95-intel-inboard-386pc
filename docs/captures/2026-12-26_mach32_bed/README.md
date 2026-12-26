# Windows 95 on an emulated Mach32 (bed, 2026-12-26)

Bed `vm_mach32`: a copy of `vm_5160_now/default` with `gfxcard = mach32_isa`. Emulator: `86box_auto/build` (12-21).

| Run | Result |
|---|---|
| Disk as it was (`atim8.drv`) | Windows starts on a fallback display |
| `M32DAY1` from AUTOEXEC | finds the Mach32, 2 MB, 8-bit bus; every test finishes (`M32DAY1.TXT`) |
| ATI's `atim32.drv` (RTM), 16-bit, 640x480 | loads, then Windows falls back to `vga.drv`: "There is a problem with your display settings" |
| The same at 256 colours | the same |

A good Mach8 start never loads `vga.drv`, so the fallback is real. **Not a working baseline yet.** The message (owner's
grab, `atim32_refuses_8bpp.png`): "The adapter type is incorrect, or the current settings do not work with your hardware."
Two suspects, both untested:

1. Only the driver file was swapped. Windows still lists the card as "ATI Graphics Ultra (mach8)", `*PNP090B`.
   Next: choose "ATI Graphics Ultra Pro (mach32)" in Display Properties.
2. The emulated card's settings chip is blank (no `mach32.nvr` exists); a blank one stopped ATI's Mach8 driver
   (technique 145). Then: run ATI's `INSTALL.EXE` (`mach32.zip` 2.60) in the bed.

The driver was set with `REGEDIT M32.REG` from DOS, plus `ATIM32.DRV` copied to `WINDOWS\SYSTEM` and `ATIM8.DRV` removed.
The remote-control build (`build_gdb`, 12-01) did not reach the desktop in either of two starts on this bed, with or without the DOS test: use `build`.
