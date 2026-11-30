# Next session: Doom 640x480 page-ins, with the new counter (written 2026-11-30)

Started from `next_session_2026_11_28.md`. Owner drives Doom 95 by hand on the bed; one Doom run a round,
every counter batched into it, capture checked two ways before asking for another.

## Done 11-30

- Run-stats counter: Unlock and Flip timed apart (73a0168); pause limit 3 s (ff51a9b). Bed check with the
  1 s build: Flip 21.2/s against M8DDB's own 21.4-21.6 (`captures/2026-11-30_counter_bed/`).
- V9x DOS agent 0.20.1 passed on the 5160 (`captures/2026-11-30_v9x_dos_0201_card/`); `dist/dos-agent` is
  the release. `bootmode.ps1` now detects DOS by OS version (8b8b92a). Replies posted: Andrew on
  [#50](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/50#issuecomment-7274386607),
  Michael on [PR #2](https://github.com/michaeldale/V9x-Remote-Agent/pull/2#issuecomment-7274732289).
- Card: C:\ root was full (FAT 512 entries); 30 `M8*.BIN` dumps moved to `C:\M8TEST`, now 446/512.

## Bed state

`vm_5160_dbg`: M8DD32 `caff87ef` (3 s limit, not yet run), release SBDS `7a68e0bd`. Old M8DD32 as
`M8DD32.B26`. Launch: `tools\bed_launch.ps1 -Exe 86box_auto\build_gdb\src\86Box.exe -VmPath vm_5160_dbg
-AllowMouse`. The screen stays black through BIOS and early boot; that is not a paused bed.

## Next, in order

1. **One Doom run at 640x480 on the bed, by the owner**, with System Properties > Performance open
   (free memory) before and after. Read `HKLM\Software\M8DD` (17 values; regedit exports `software\`
   lowercase). Check: `UnlockFps100` near the 11-26 ~1.5 locks/s, `UnlockPausedMs` only menus/loads,
   `PageIns` per Unlock against 11-26's 4.5-17.6.
2. Whose pages: 300 KB back buffer in RAM, Doom's heap, or our DLL. Unattended stand-in first if the run
   leaves it open.
3. 640x480 send path (pixels vs engine, EngineWrites 0); M8FEED adaptive budget; skip unchanged frames
   (#54); M8FEED avoiding SBDS's tick.
4. Card run last, by the owner.

## Open, lower

- Repoint `tools/dosagent/stage_dosnet.py` and `bootmode.ps1` (`$ctl`) to the 0.20.1 release.
- V9x stray-connection case on the real NIC (Michael asked); Watt-32 `watcom.err` version warning reported.
- Card root directory: tidy more test files.
- X41 tiled wallpaper; tidy the card desktop; FM music stalls, dxdiag Music crash, per-sound play cap.
