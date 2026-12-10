# Next session, from 2026-12-10 (evening)

Prescribed work goes to a cheaper agent without being asked (CLAUDE.md, Models and agents).

## State

- Card BlueSCSI runs `C:\bs\P2H21_tray1` (firmware 0029-0037, TinyUSB 0.21). Recovery: `C:\bs\P2H21_wire1.uf2`.
  Flash and restart over Toolbox, no hands: `tools/bluescsi/card_flash.ps1 <image.bin>`.
- Dock cable in: the 5160's network and the card's own traffic (IPP, proxy, clock) both run over the wire.
- Win95 prints with no prompt: printer "ET-2850 via BlueSCSI" on port `BLUESCSI:` (`drivers/bsmon/`, DeskJet 500C
  driver). Proven 12-10 over Wi-Fi and over the wire; printer off = `FAILED.PWG` in under 100 s.
- Tray (`C:\DAYNA\DNTRAY.EXE`): socket icon and "wired Ethernet" on the wire, bars on Wi-Fi (owner checked tooltip
  and menu). To replace a running tray: `WINLIST all`, then `WINLIST close <hwnd>`.
- Firmware tree `C:\bs\src`, branch `usb-pegasus`, local only; patches exported to `bluescsi/firmware/`.

## Done 12-10 (this session)

- `BSMON.DLL` port monitor + `BSMINST.EXE` (`-printer`, `-remove`); no firmware change needed (Toolbox put).
- PCL converter bug: chained text rows `*b#w...#w` ended by ESC lost the next command; text pages were garbled
  since 12-07 (`DJ_TEST` too). Fixed on PC and card (0035); WordPad job is a regression sample.
- Wired path skipped `proxy_poll()` (since 0028): no own traffic and no lwIP timers on the wire. Fixed (0036).
- Tray link icon (0037). Write-up: `docs/captures/2026-12-10_bsmon_print/README.md`.

## Next, in order

1. **Typed replies on the parked READ**: one header byte (frame, serial, print status) so serial and print share
   the DaynaPORT's channel without extra commands. Also lets BSMON report "printed/failed" to the print dialog.
2. **Compare PiSCSI (owner, 12-10)**: RaSCSI/PiSCSI on a Raspberry Pi offered DaynaPORT over wired and Wi-Fi. Sonnet
   research brief: how it attaches each (bridge vs routing; the owner recalls both worked), how the Pi's own IP
   relates to the Mac's, what it does on a link change, and what we should copy. Cite URLs; note what the sources
   lack. Our design shares one MAC and leaves Wi-Fi while the wire has link.
3. **DaynaPORT+ throughput**: batch more frames per READ/WRITE, then the compression ratio test on this PC
   (`docs/daynaport_compression_research_2026_12_10.md`). 5160 -> PC 62 KB/s on wired is a separate send-path fault.
4. PL2303 serial, then the printer class; ACP45EUZ dock drivers (AX88772A).

## Owner to do

- Reply to red-ray with the 12-10 SIV V5.88 output (`card_archive/siv_2026_12_10/`); Beta-10 waits for that.
- Issue #50 status comment (drives `features/progress.md`, stale). Draft on request.

## Owed

- Winstone 96 run on the card for Simon (`docs/worklist.md`, System).
- Which link the card ends on varies by boot (12-10: one boot joined Wi-Fi with the cable in, no wired link logged).
  Watch for it; the tray now shows it.
