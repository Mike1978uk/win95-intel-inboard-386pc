# DOS and Windows drivers: always a pair

Every BlueSCSI function has a DOS piece and a Windows piece. The Windows piece runs in protected mode
(VxD, DLL or miniport), so Windows never needs a real-mode driver. The DOS piece is for DOS only.

Why: one real-mode SCSI driver resident when Windows starts puts the T130B, and every device behind it, in
MS-DOS compatibility mode (`docs/ios_safelist_howto.md`).

## The pairs

| Function | DOS piece | Windows piece | State |
|---|---|---|---|
| SCSI card | ASPI manager (`T130ASPI.SYS`) | T130B miniport (`T130X.MPD`) | both published |
| SCSI card: TMC-850 family | ASPI manager (`TMCASPI.SYS`) | our miniport (`TMCX.MPD`), or Windows' own `FD8XX.MPD` | DOS: runs on Simon's 5150 (12-28); Windows: ours 86Box only, Microsoft's runs on Simon's 5150; `dist/tmc850_st01/` |
| SCSI card: Seagate ST01/ST02, Future Domain TMC-840/841/880/881 | the same `TMCASPI.SYS` | the same `TMCX.MPD`, or `FD8XX.MPD` changed by `ST01MAKE.EXE` | 86Box only, `dist/tmc850_st01/`, `drivers/st01/` |
| Network | packet driver (`DP.COM`, with the LUN option) | DaynaPORT network driver (`DAYNANET.VXD`) | DOS: works on the 5160, LUN option not yet offered to its author; Windows: preview, published |
| Wi-Fi set-up | `WiFiSSID`, `WiFiPassword` in `bluescsi.ini`; no scan or join from DOS | tray (`DNTRAY.EXE`) | both work |
| Printer on the dock | `DOCKDOS.COM`, LPT2 | print port monitor (`BSMON.DLL`, `DOCK:`) | both published |
| Network printer | none | `BSMON.DLL`, `BLUESCSI:` | Windows: tested 12-10, published |
| Serial on the dock | `DOCKDOS.COM`, COM2 | `DOCKCOM.VXD` | DOS: published; Windows: works, not in `dist/` |
| Sound, dock or Bluetooth headset | `DOCKWAV.COM`, plays a WAV file | `DOCKSND.DRV` | DOS: built 12-14, never run; Windows: published |
| Headset set-up | none; see below | tray: search, pair, forget | DOS: gap |

## Bluetooth headset from DOS (read in the source 2026-12-28, not run)

The firmware sends sound to the dock or the headset itself, so `DOCKWAV.COM` needs no change for a headset. A headset
paired from Windows is kept on the SD card and is called at power-up when `Bluetooth` is on.

With no Windows: `Bluetooth = 3` and `BluetoothDevice = <address>` in `bluescsi.ini`, with the headset in pairing mode
at power-up, should pair and save the key. The user must already know the address, and there is one attempt per
power-up. Missing: a way to find and pair a headset without Windows.

Programs that drive a Sound Blaster directly, which is most DOS games, will not play through it.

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

Every feature works from both DOS and Windows as far as the hardware allows (owner, 2026-12-28). `bluescsi.ini` plus a
small driver is enough for DOS. A feature that ships on one side has the other on `docs/worklist.md`, or a line here
saying why not. A DOS piece's `dist/` README
carries a dual-boot section: an example `CONFIG.SYS` menu with a DOS entry that loads the drivers and a
Windows entry that loads none, and "leave the DOS entry by restarting, never by running WIN". Template:
`drivers/t130b_aspi/README.md`, "Windows".
