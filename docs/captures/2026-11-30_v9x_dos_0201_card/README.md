# V9x DOS agent 0.20.1 on the 5160, 2026-11-30

Release: https://github.com/michaeldale/V9x-Remote-Agent/releases/tag/v0.20.1
`V9XAGNT.EXE` md5 6c829266c35f2de242f2ee01b1c1defd, `V9XLOOP.BAT` md5 46e9eaad64ffbb089d69a5aa70c13de1.
Previous files kept on the card as `V9XAGNT.B19` / `V9XLOOP.B19`. `AGENT.INI` and `WATTCP.CFG` unchanged.

Boot: DOSNET (INBRDPC.SYS NODIAGS NOPAUSE, HIMEM, DOS=HIGH,UMB, no EMM386), CPU setup script,
3C509B packet driver at 0x320 IRQ 2, DHCP 192.168.68.62.

## Passed

- `info`: AgentVersion 0.20.1, DOS 7.0, cwd C:\V9XREMOT.
- `mem` 0:400 16 bytes; F000:FFF0 16 bytes (BIOS date 05/09/86); 4096 bytes.
- HMA FFFF:0010 32 bytes via DPMI without EMM386 (VDISK3.3 header).
- `in 0x21` = B8. `shell VER`.
- `shell -Detach`: job ran with the agent unloaded, agent came back (BootCounter 102 -> 103), output correct.

## Not tested

- Stray-connection wedge case (Michael asked for real-NIC data).
- HMA under EMM386.
- Esc exit at the keyboard.

## Notes

- Start-up prints a Watt-32 warning: `%WATT_ROOT%\inc\sys\watcom.err was created with a different compiler
  version (12.90 vs 13.0, __WATCOMC__)`. Harmless so far; to report to Michael.
- Root of C:\ was full (FAT root, 512 entries). Freed by deleting a stale 0-byte `EIPSAMP.EXE...PART` and moving
  30 `M8*.BIN` dumps to `C:\M8TEST` (owner approved).
