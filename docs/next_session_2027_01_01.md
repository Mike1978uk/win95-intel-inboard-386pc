# Next session (written 2026-12-31, 15:55, for a clean start the same day)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.
Tokens count double until 3 January (owner). Earlier detail of 12-31: [session log](session_log.md).

## State of the machines

- **5160:** on, Windows, start 835, agent on .71 and .62. Normal `CONFIG.SYS`. `C:\TBGET.EXE` is version 2; the old one is `C:\WINDOWS\TEMP\TBGET.OLD`.
- **BlueSCSI:** runs test firmware `ack2` (installed at the owner's full shut-down, clean log). Recovery by hand: `C:\bs\P2H21_files10.uf2`.
- **Firmware tree** `C:/bs/src`, branch `usb-pegasus`: the `ack2` change is **not committed**. `ack1` is `C:\bs\ack1.patch`; both patches are also in
  [the lost-byte record](captures/2026-12-31_lost_byte/README.md). Build: `cmake -DBLUESCSI_BUILD_NAME=<name> /c/bs/P2H21bt`, then `/c/bs/build_p2h21bt.sh`.
- No emulated machines running. Chrome tabs are left open for the owner.
- Test scripts: `C:\Users\lycet\AppData\Local\Temp\claude\s\893439545763\scratchpad\t130\visit7.ps1` (DOS lost-byte test), `...\scratchpad\apix\bed.py` (Rancho Windows bed). A clean-up may remove them.

## Do first

1. **Lost byte: choose the firmware.** `ack1` lost none in 400 rounds (18 before). Run the same DOS test on `ack2` with `visit7.ps1`, put `CONFIG.SYS` back, compare speed.
   Then commit one of them in `C:/bs/src`, export the patch to `bluescsi/firmware/`, and draft an upstream report for the owner.
2. **Blue screen in `APIX`:** [record](captures/2026-12-31_apix_crash/README.md). `TBGET.EXE` version 2 is published. Not reproduced; why a reply took over 5 seconds is not known.
   Left: run the new `BSMON.DLL` (print a page; ask first, one sheet by hand), `TBGETD.EXE` in the DOS visit of item 1, `-put`, `-flash` and `-reboot` with version 2; then publish.
   `tools/bs_flash.ps1` gives `TBGET` time limits; ending it while it waits can still crash Windows.
3. **Yamaha CD-RW (ID 1):** missing since start 824. The owner did a full shut-down at 15:35, so look whether it is back.

## Waiting for answers

- Michael Dale: [screenshot strips offered, Mach8 and DirectX links](https://github.com/michaeldale/V9x-Remote-Agent/pull/2#issuecomment-8258492308). If yes, rebase `strips-780210c` on 0.21.0. Also reachable on VOGONS.
- Simon (VCF messages): DOS driver version 5 and the new `TMCTEST`, sent 15:29.
- rasz_pl (p=1465738), and Microsoft's [false-alarm report](https://www.microsoft.com/en-us/wdsi/submission/40002af6-68e7-4ed2-a773-f1d8bcec7e62) (owner's sign-in), then tell Vortex286.

## Mach8, before the Mach32 goes in (owner asked for this list)

One visit with the owner at the monitor, in this order:

1. Blue screen `0E at 0137:BFF9A07C` after a full-screen program changes colour depth. Published as a known problem, no fix recorded.
2. Bus and clock settings (B2-B5). 3. 640x400: pixel clock halved, letterbox (X45, X49).
4. Page flips and scrolling on the VGA half (X50, X51): code to write first. 5. Lock read-back and GetDC rows (X18, X31). 6. IndyCar 500 `CUSTOM.GRA` (X30).
7. Rebuild `M8DD32.DLL` from committed source, test, publish: the published one cannot be rebuilt.

Mostly in the emulator: Explorer scrolling, #49 leftovers, 16-bit off-screen surfaces, the third Mach8 fix for 86Box.

## Also open

- 86Box: `+6`/`+7` for the T130B (uncommitted in `86box_next`): gates G1-G11, then a draft for the owner and a row in `features/upstream.md`.
- Network with dock sound; more DaynaPORT frames per READ; long stops of `T130X.MPD` ([figures](captures/2026-12-31_freeze_times/README.md)); `86box_next` merge (compare Windows start-up time first).
- Files from the SD card read a byte at a time (97 s a MB): the driver could use blocks if the last, short reply is handled.
- Big folders on C: slow opens ([figures](captures/2026-12-31_xtide_speed/README.md)); try the reorder on a bed copy, ask first.
- Old public links: `dist/swapcomp` and `drivers/xtide_pdr` no longer exist; offer pointer pages.
