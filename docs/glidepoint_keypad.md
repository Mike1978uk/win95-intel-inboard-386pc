# ALPS GlidePoint Keypad on the 5160 (owner, 2026-12-04)

Touchpad plus 17-key numeric keypad (Genovation-made), one serial cable, COM1. Under Windows 95 the
touchpad works through `MSMOUSE.VXD`; the keypad does nothing. Aim: our own small driver, in the repo
for others, no resident DOS program, nothing running while no key is touched.

## Vendor package (install disk, owner's copy)

`INSTALL.EXE` (DOS) writes `C:\GP_KYPD\SMICRO BUFFER:STD PORT:COM1` and `C:\GP_KYPD\AMOUSE /C1` to
`AUTOEXEC.BAT`, and `device=GENO.386`, `SCVMD.386`, `mouse.drv=GPOINT.DRV` and a `[GENOVATION]` section
(`PortAddress`, `ChargeDelay`, `Delay`, `Numlock`, `Delkey`, `Function`) to `SYSTEM.INI`. Win 3.1 era:
`GENOZIP.EXE` is a plain zip (13 files); `GENO.386` is Genovation's 1992 VxD, built from the DDK
VSIMPLED sample. `KEYTEST.EXE`, named in `NEWINFO.DOC`, is not on the disk.

## Protocol (from GENO.386, confirmed on the 5160)

- The keypad sends nothing on the data line: `SERDUMP` at 1200 baud shows only Microsoft-mouse
  packets (`E0 80 80` left button, `D0 80 80` right) while keys are pressed.
- It is a shift register on the modem lines: DTR is the clock, CTS and DSR (MSR bits 4 and 5) are two
  key bits per slot, RTS stays up to power the touchpad. A line that is active marks a key down.
- Scan (`GENO.386` 0x7EC): DTR on; 12 short DTR pulses (low ~3 port reads, high ~40); one long low
  pulse (load); then 12 samples, a short pulse before each but the first.
- Park (`GENO.386` 0x786, after a scan with no key): 12 pulses, long low then short high. Parked, a
  held key drives CTS or DSR directly, with no clocking (`KEYSCAN P`): the UART's modem-status
  interrupt can wake the driver.
- A scan with `KEYSCAN`'s delays takes 7.8 ms on the 5160 (259 in 2 s).

Key map, measured (`KEYSCAN`, keys pressed left to right, top to bottom):

| Key | Slot | Key | Slot | Key | Slot |
|---|---|---|---|---|---|
| NumLock | 3 CTS | 9 | 6 DSR | 2 | 2 DSR |
| / | 7 CTS | + | 4 DSR | 3 | 1 DSR |
| * | 7 DSR | 4 | 5 CTS | Enter | 0 DSR |
| - | 8 CTS | 5 | 2 CTS | 0 | 1 CTS |
| 7 | 3 DSR | 6 | 4 CTS | . | 0 CTS |
| 8 | 6 CTS | 1 | 5 DSR | | |

`GENO.386`'s own table (0x15E2, Genovation internal codes, replaceable by a redefinition file) did not
decode to a standard scan-code set; the map above is from the hardware.

## Design

One VMOUSE mini-driver VxD replacing `MSMOUSE.VXD` on COM1 (`SYSTEM.INI`: `mouse=*vmouse, gpkey.vxd`;
rollback is the old line). It owns the UART and IRQ 4:

- Receive interrupt: Microsoft serial-mouse packets to `VMD_Post_Pointer_Message`, as `MSMOUSE.VXD`.
- Modem-status interrupt (IER bit 3), register parked: a CTS/DSR change triggers one scan; changed
  slots become make/break scan codes through `VKD_Force_Keys`; park again. Release triggers one more.
- While any key is held: typematic repeat from a VMM timer, plus a slow scan (~100 ms) to catch a second
  key on a line already active. No timer while no key is held.

Cost: nothing at idle beyond the mouse; two scans per keystroke. Interface: DDK `INC32\VMD.INC`
(`Mouse_Instance`, `VMD_Set_Mouse_Data`); exemplar `MSMOUSE.VXD` from the 5160.

Tools: `tools/serdump/SERDUMP.C` (raw serial log), `tools/serdump/KEYSCAN.C` (scan, key map, park test).
Captures: `docs/captures/2026-12-04_glidepoint_serdump/`.
