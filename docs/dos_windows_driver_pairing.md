# DOS and Windows drivers: always a pair

Every BlueSCSI function has a DOS piece and a Windows piece. The Windows piece runs in protected mode
(VxD, DLL or miniport), so Windows never needs a real-mode driver. The DOS piece is for DOS only.

Why: one real-mode SCSI driver resident when Windows starts puts the T130B, and every device behind it, in
MS-DOS compatibility mode (`docs/ios_safelist_howto.md`).

## The pairs

| Function | DOS piece | Windows piece | State |
|---|---|---|---|
| SCSI card | ASPI manager (`T130ASPI.SYS`) | T130B miniport (`T130X.MPD`) | both published |
| Network | packet driver (`DP.COM`, with the LUN option) | DaynaPORT network driver (`DAYNANET.VXD`) | DOS: works on the 5160, LUN option not yet offered to its author; Windows: preview, published |
| Printer on the dock | `DOCKDOS.COM`, LPT2 | print port monitor (`BSMON.DLL`, `DOCK:`) | DOS: built 12-13, card test pending, not published; Windows: tested 12-11, published |
| Network printer | none | `BSMON.DLL`, `BLUESCSI:` | Windows: tested 12-10, published |
| Serial on the dock | `DOCKDOS.COM`, COM2 | COM2 port driver (VCOMM VxD) | both planned |
| Sound | planned | planned | `docs/dock_sound_plan.md`; step 1 is a Pico-only tone |

## How the DOS pieces stay out of Windows' way

1. **Boot menu separation.** DOS entries load the drivers; the Windows entry loads none. Leave a DOS entry by
   restarting, never by typing `WIN`.
2. **No `IOS.INI` safe-list entries.** That hides the warning and leaves the driver resident.
3. **Refuse to load under Windows.** `DOCKDOS` asks INT 2Fh 1600h and quits if Windows is running.
4. **Guard on Windows' start and exit broadcast** (INT 2Fh 1605h and 1606h), for the case where Windows is
   started anyway. `T130ASPI` refuses every request with status 04h. `DOCKDOS` passes LPT2 to the BIOS, drops
   its buffer and prints one line. The chip is not touched until Windows exits.
5. **No SCSI work inside the timer interrupt.** `DOCKDOS`'s INT 08h only counts idle ticks; the send happens
   from INT 28h or the next INT 17h.
6. **Own stack.** Callers of INT 17h and INT 28h may have little.
7. **One copy only.** A signature check refuses a second load.
8. **Small.** `T130ASPI` about 3 KB resident (measured, `MEM /C`); `DOCKDOS` about 1.9 KB (estimate from the
   source, not measured).

## Rule for anything new

A DOS piece is built only when its Windows counterpart exists or is on `docs/worklist.md`. Its `dist/` README
carries a dual-boot section: an example `CONFIG.SYS` menu with a DOS entry that loads the drivers and a
Windows entry that loads none, and "leave the DOS entry by restarting, never by running WIN". Template:
`drivers/t130b_aspi/README.md`, "Windows".
