# Next session, from 2026-12-11

Owner's rule (2026-11-13, restated 11-21 and 12-01): prescribed work goes to a cheaper agent, without
being asked. Name the agent and model when starting one.

## Card state now

- BlueSCSI firmware `P2H21_print2` (patches through 0041). Recovery: `C:\bs\P2H21_log3.uf2`,
  `C:\bs\P2H21_txwait1.uf2`.
- T130X is the published `dist/daynaport/T130X.MPD` (quiet; the counters build is retired).
- Boot menu default LEAN, kept until the owner says otherwise (LS-120 driver off, drive disconnected).
  Backups `C:\CONFIG.F11`, `C:\CONFIGW.F11`.
- 3Com enabled in Windows with no gateway, 192.168.68.62, beside the DaynaPORT at .71. Rollback
  `C:\3COMFBX.REG` through real-mode REGEDIT from DOS.
- `BSMON.DLL` with the `DOCK:` port (old one `C:\WINDOWS\SYSTEM\BSMON.OLD`). Printers "Brother M-1009"
  (Epson FX-80) and "Brother text" (Generic / Text Only), both on `DOCK:`.
- Printer on the dock's parallel port; COMrade cable on the dock's serial port. comrade95 MCP server
  stopped this session.

## Done 12-11

- Dock serial both ways at 115200 (`docs/dock_serial_parallel_2026_12_11.md`).
- Dock printer from DNTEST and from Windows through `DOCK:` (same doc).
- Firmware print queue (same doc).
- Endpoint pool fix; USB enumeration retry at cold power-on.
- Three boots' logs captured.
- Two-card coexistence: `dist/daynaport/README.md`, section on a second network card.
- Restart hangs traced to the LS-120; LEAN restarts clean (`docs/restart_hangs_2026_12_11.md`).
- Flash over the 3Com: `card_flash.ps1 -AgentHost 192.168.68.62`.

- `DPL.COM`'s LUN option kept as a patch against Mike Brutman's repository: `drivers/daynaport/dpl/`.
- Dock sound planned: `docs/dock_sound_plan.md`; first step a Pico-only test tone (TinyUSB's RP2 host has no isochronous OUT).
- Wi-Fi first-join key refusal: 3 of 7 logs, with and without USB enumeration, so not USB load (work list).
- Owed: the session retrospective (Sonnet, `feedback-retrospective-every-feature`), skipped for tokens.

## Next, in order (`docs/dock_ports_dos_and_com2_plan.md`)

1. `DOCKDOS.COM` LPT2 and the `[DOSPROMPT]` menu entry; test `COPY file LPT2`.
2. COM2 in `DOCKDOS.COM`; COMrade cable on the dock, terminal on the PC's COM2.
3. Windows COM2 VxD, then the doorbell bit.

## Open

- SCSI REQ/ACK stall (`finishRead` timeout; once a full hang on a doubled restart). Own investigation,
  start with the `inboard-hw-debug` skill.
- Upload gap against the 3C509B: 125 vs 166 KB/s.
- BlueSCSI management over its own network address (work list).
- Brother errors on the FX-80 driver's opening codes: printer quirk, not the port.
- A FULL restart with the LS-120 drive disconnected, not yet tried.

## Ways in

- Windows agent: `v9xctl.ps1 -Host 192.168.68.71` or `.62` (both work under Windows now).
- DOS agent: .62 through `-EndpointHost`.
- Settle with `M8IDLE.EXE 10 10 600` before any measurement.
