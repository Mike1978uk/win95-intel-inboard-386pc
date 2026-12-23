# Dock printer and serial for DOS, and COM2 for Windows: plan

For #50. Firmware side done and tested 2026-12-11 (`docs/dock_serial_parallel_2026_12_11.md`): vendor command
`1Ch` on the DaynaPORT LUN (ID 5 LUN 1). `40h` status (52 bytes), `41h` serial line, `42h` serial send,
`43h` serial receive, `44h`/`45h` parallel registers, `46h` print data (taken whole or refused). Windows
printing works through BSMON's `DOCK:` port. Rule (owner): the Pico does the device work; the 5160 issues
whole-block commands only.

## DOS: one TSR, `DOCKDOS.COM`

- **SCSI path:** DOS ASPI (`T130ASPI.SYS`, already loaded by the DOSNET menu entry). Build on Mike Brutman's
  `references/daynaport_dos/dp_asm/src/scsi.asm` (GPL): it already makes ASPI calls from a packet driver's
  interrupt context on this machine. The TSR is GPL as a result; credit him (owner's contact,
  memory `mike-brutman-is-a-route`).
- **LPT2 (INT 17h, DX=1):** AH=0 puts a byte in a 512-byte buffer; flush with `1C 46` when full, on form
  feed, or after two timer ticks idle (flag set in INT 08h, flush done from INT 28h or the next INT 17h, never
  inside INT 08h). AH=1 init sends nothing. AH=2 status from the last `1C 40` (status byte = USS720 register 0
  masked as the BIOS returns it; "busy" while the BlueSCSI queue has no room).
- **COM2 (INT 14h, DX=1):** AH=0 baud/format to `1C 41`; AH=1 send through a small buffer flushed as for LPT2;
  AH=2 receive from a local buffer refilled by `1C 43` (poll when empty, with the BIOS's timeout); AH=3 status
  from `1C 40` (MSR and LSR). Other DX values chain to the old vectors.
- **BIOS data area:** LPT2 at 40:0Ah and COM2 at 40:02h get a marker address so DOS and programs see the
  ports; equipment word counts raised. Nothing answers at that address: programs that write the UART or
  printer port directly cannot be served (stated in the help text).
- **Never into Windows:** loaded only from DOS boot-menu sections. INT 2Fh AX=1605h (Windows starting): the
  TSR turns its hooks into pass-through and prints why; it does not abort Windows.

## DOS and Windows kept apart (owner, 12-13)

Applies to every DOS-side BlueSCSI piece, not only this TSR. No real-mode driver on the path into Windows:
one there puts the T130B in compatibility mode for every unit (`docs/ios_safelist_howto.md`). Same rule as
`T130ASPI.SYS` (`drivers/t130b_aspi/README.md`, "Windows"):

- **Boot menu is the separation.** DOS drivers load only in DOS menu sections; the Windows section loads none.
- **The IOS safe list is not the fix.** Listing a DOS driver in `IOS.INI` hides the warning but leaves it
  resident under Windows; not done.
- **Guard if Windows is started anyway:** INT 2Fh 1605h/1606h, hooks pass through and the chip is not
  touched until Windows exits.
- **Published apart:** DOS pieces and Windows pieces in separate `dist/` folders. Each DOS README carries a
  dual-boot section: an example `CONFIG.SYS` menu (DOS entry with the drivers, Windows entry without), and
  "leave the DOS entry by restarting, never by running WIN".

The pairing table and the full list of guards: `docs/dos_windows_driver_pairing.md`.

## Boot menu: a plain DOS entry

`[DOSPROMPT]` beside `DOSNET`: `T130ASPI.SYS`, 3Com packet driver and `DPL.COM` (as DOSNET), `DOCKDOS.COM`,
then a prompt with the keyboard free; no agent. `EXIT` restarts into Windows through the existing
`CONFIG.WIN` + `REBOOT.COM` path. Owner edits `CONFIG.SYS`, or the agent with backup and diff (memory
`feedback-owner-edits-config-sys`).

## Windows: COM2 as a VCOMM port driver

- A VxD registering a VCOMM port `COM2` (DDK `VCOMM` port driver model, as `SERIAL.VXD`): open, close, set
  state (baud, format, DTR/RTS), write, read, status, events.
- SCSI from ring 0: through `DAYNAIOS.VXD`'s pass-through, or IOS directly on the DaynaPORT DCB, as DAYNANET
  does. Writes buffered and sent as `1C 42` blocks.
- Receive first by a timer poll while the port is open (`1C 43`, ~50 ms), then the DaynaPORT doorbell: a
  "serial data waiting" bit in the READ header so nothing polls.
  Design (12-13): the firmware rings the existing doorbell (patch 0005) when serial bytes arrive and sets a
  "dock event" bit in the READ reply header (byte 2, beside armed 80h); DAYNAIOS sees DAYNANET's READ complete
  with the bit and wakes DOCKCOM through a callback (API v3); DOCKCOM drops its timer. Until then the poll
  backs off 50 -> 800 ms on a quiet line. Needs a firmware flash: next firmware batch.
  Done 12-13 (firmware door3, DAYNAIOS v3, DOCKCOM): 22 B after 10 s quiet read at once; 3 bells and 14 polls in 25 s (was 0 and 30). Bursts over ~1 KB still lose bytes between the U232 and the Pico (12-23: a send buffer overrun from 1 KB on is fixed in firmware 0084; retest): `docs/captures/2026-12-13_dockcom_card/`.
- First user: COMrade 95 on COM2 (owner, 12-11): the 5160's COM1 has the mouse.

## Order

1. `DOCKDOS.COM` LPT2 (printer proven) and the `[DOSPROMPT]` entry; test `COPY file LPT2`.
2. COM2 in `DOCKDOS.COM`; test with the COMrade cable on the dock and a terminal on the PC's COM2.
3. Windows COM2 VxD, then the doorbell bit.

Not decided: whether the Windows COM2 driver goes through DAYNAIOS or IOS directly; settle by reading how
DAYNANET issues its commands.
