# GlidePoint keypad driver for Windows 95 (`GPKEY.VXD`)

Makes the numeric keypad of the ALPS GlidePoint Keypad type digits in Windows 95.

**Made by:** Ours.
**Status:** Shipped. Tested on the real 5160, 2026-12-04, all 17 keys. md5 below.

## Install

1. Copy `GPKEY.VXD` to `C:\WINDOWS\SYSTEM`.
2. Open `C:\WINDOWS\SYSTEM.INI` and, under `[386Enh]`, add the line `device=gpkey.vxd`.
3. For COM2, also add `GPKeyBase=2F8` under `[386Enh]` (the default is 3F8, COM1).
4. Restart Windows.

Notes: keys reach Windows and DOS boxes as ordinary keypad keys; a held key repeats after 500 ms. While
idle it reads one serial-port status register every 50 ms.

## Remove

1. Delete the `device=gpkey.vxd` line (and `GPKeyBase`, if you added it) from `SYSTEM.INI`.
2. Restart.

Makes the numeric keypad of the ALPS GlidePoint Keypad (a serial touchpad with a keypad, made by
Genovation) work in Windows 95, without the vendor's DOS programs or its replacement mouse driver.
The touchpad keeps using Windows' own serial mouse driver.

## Requirements

- Windows 95, and the GlidePoint Keypad on COM1 or COM2.

## Files

| File | Size | md5 |
|---|---|---|
| `GPKEY.VXD` | 5,217 | `2e34a9fc82cc936efba7ca3ccb68a481` |

Built from commit `e461675c` with `drivers/gpkey/build.ps1`.

## How it was tested

On the 5160, every key pressed and seen in Windows. **Not tested:** COM2, any machine other than the 5160.

## Source and history

Source [`drivers/gpkey/`](../../drivers/gpkey/); how the keypad talks, measured on the machine:
[`docs/glidepoint_keypad.md`](../../docs/glidepoint_keypad.md).
