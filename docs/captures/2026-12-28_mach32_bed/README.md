# ATI's `atim32.drv` on an emulated 8-bit Mach32 (bed, 2026-12-28)

**It reaches a desktop.** RTM `atim32.drv`, installed through Display Properties, ran at 640x480x8, 800x600x8 and
800x600x16. No `vga.drv` load in those starts.

Bed `vm_mach32b`: `vm_5160_now/default` with `gfxcard = mach32_isa`. Set-up added offline: `C:\M32`, the V9x agent
from `vm_x41` (`run=` in `WIN.INI`, `allowed_client=10.0.2.2`, SLiRP 9873), and a DHCP `.REG` run from `AUTOEXEC.BAT`.

| Step | Change | Seen |
|---|---|---|
| 1 | ATI `INSTALL.EXE` 2.3 in DOS (`build_gdb`) | Found: VGA 60Hz 640x480, ROM 8 bits, VGA I/O 8 bits, mouse disabled, coprocessor I/O Auto ([png](s1_install_found.png)). Set: ALR FlexVIEW2X 56Hz 800x600, coprocessor I/O 8 bits ([png](s1_install_set.png)). No memory aperture entry. `nvr/mach32.nvr` written (512 bytes) |
| 2a | First Windows start on `build` | Stops at a Daylight Saving dialog; `build` has no input socket ([png](s2_build_dst_dialog.png)). Stopped the process |
| 2b | Same on `build_gdb` | Card image's ATI Mach8 driver refused, VGA fallback, "problem with your display settings" ([png](s2_card_driver_refused.png)) |
| 2c | Standard Display Adapter (VGA), restart | Clean 640x480x4 desktop ([png](s2_standard_vga.png)) |
| 3a | Change Display Type | Compatible list still offers Mach8 models only ([png](s3_compatible_list_mach8.png)) |
| 3b | Have Disk `C:\M32\RTM`, "ATI Graphics Ultra Pro (mach32)" | Asks for `atim8.drv` (given `C:\WINDOWS\SYSTEM`), then `supervga.drv` (given `C:\WIN95` cabs) ([png](s3_installed.png)) |
| 3c | Restart | Desktop, 640x480x8. `display.drv=pnpdrvr.drv`, registry `drv=atim32.drv`, `minivdd=ati.vxd`, `BOOTLOG` loads `atim32.drv`, no `vga.drv` ([png](s3_640x480x8.png)) |
| 4a | 800x600, live resize | Works ([png](s4_800x600x8.png)) |
| 4b | High Color, shut down, start on `build` | 800x600x16 desktop ([png](s4_800x600x16_build.png)) |
| 4c | `M8BENCH M32BED16` | 36/36 finished (`M8BENCH.TXT`) |
| A/B | 640x480x8, `mach32.nvr` removed, `build` | Desktop as before, `atim32.drv`, no `vga.drv`; `M8BENCH BLANKNVR` 36/36; no `.nvr` recreated ([png](ab_blank_eeprom.png)) |

## Suspects from 2026-12-26

- **1, only the file was swapped: confirmed.** A proper install works, with or without EEPROM contents. Which part of
  the install matters was not isolated.
- **2, blank EEPROM: ruled out at 640x480x8.** Not tried blank at 800x600.

## Figures

`M8BENCH.TXT` holds emulator figures only; the bed does not charge real video bus time. Its pixel hashes were not
compared with anything, and many tests share one hash.

## Also seen

- `build_gdb` starts paused until its GDB stub is detached (`$D`); `-Automation` alone does not release it. This may be
  why it "did not reach the desktop" on 12-26; not proven.
- The agent's `screenshot` verb fails in this bed ("screenshot helper failed"); window grabs used instead.
- Blue screen reported by the owner about 13:02: none seen in this bed. My `build` process was stopped at about 13:02
  to relaunch; its last picture, taken about a minute earlier, is the Daylight Saving dialog, and none was taken at
  the moment of stopping. The "problem with your display settings" box in step 2b is from this bed.
- Window scale: runs up to 4b used `scale = 3`; later ones `-Scale 1`.

## Not tested

DirectX (1997) and OSR2 driver sets (not needed for a desktop), DirectDraw, 1024x768, 24 bpp, DOS box switching,
`M32DAY1`, the real card.

## Next step

On fitting day install through Have Disk and have `atim8.drv` and `supervga.drv` ready. In the bed, `M8DDB` on the
RTM set, then the DirectX set.
