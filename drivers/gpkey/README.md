# GPKEY.VXD - ALPS GlidePoint Keypad for Windows 95

Makes the numeric keypad of the ALPS GlidePoint Keypad (Genovation-made, serial) work under
Windows 95, with no DOS programs and none of the vendor's replacement mouse drivers. The touchpad
keeps using Windows' own serial mouse driver.

Install:

1. Copy `GPKEY.VXD` to `C:\WINDOWS\SYSTEM`.
2. In `C:\WINDOWS\SYSTEM.INI`, under `[386Enh]`, add `device=gpkey.vxd`.
   For COM2 also add `GPKeyBase=2F8` (default 3F8, COM1).
3. Restart Windows.

To remove, delete the line. Keys reach Windows and DOS boxes as keypad scan codes; a held key
repeats after 500 ms. Idle cost: one serial-port status read every 50 ms.

Build: `build.ps1` (Windows 95 DDK MASM 6.11c and LINK). Protocol and key map:
`docs/glidepoint_keypad.md`.
