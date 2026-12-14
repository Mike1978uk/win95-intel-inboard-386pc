# Next session (after 2026-12-14 afternoon)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State of the card

- BlueSCSI runs `P2H21_bt4` (17:27:41), `bluescsi.ini`: `DockSound = 1`, `Bluetooth = 0`,
  `BluetoothDevice = 42:4A:F7:86:05:92`, `BluetoothTone = 1`. Recovery image `C:\bs\P2H21_ram2.uf2`.
- Windows: DOCKSND.DRV + DOCKSND.VXD installed (`wave1=docksnd.drv`), proven by ear. Undo: `C:\WINDOWS\TEMP\SNDBACK.BAT`.
- If `.71` (DaynaPORT) is silent, use the agent on `.62` (3Com) at once: logs via
  `tools/bluescsi/card_log.ps1 -WindowsHost 192.168.68.62`, flashing via `card_flash.ps1 -WindowsHost 192.168.68.62`.

## Do next, in order

1. Bluetooth measuring build: per-second counters while streaming (timer ticks, frames encoded, packets handed
   over, can-send events, longest main-loop pass), behind `Debug = 1`. Three findings to explain:
   network stops while streaming, late first sound, Wi-Fi exit during a stream hangs the card.
   `docs/bluetooth_plan.md` "Step 2 first result".
   Design to test after measuring (owner agreed 12-14): give Bluetooth its own lane, as dock sound has the USB
   interrupt. Either SBC encoding and radio servicing on core 1 (idle except during TLS), or the radio chip
   serviced by interrupt (SDK "threadsafe background" mode) instead of polling. The measurements decide which;
   test that the network, SCSI and Wi-Fi are unaffected while the headset streams.
2. Slow DaynaPORT recovery after a BlueSCSI restart (16 s to 10 min seen 12-14; BlueSCSI has wired link at 7 s).
3. DOS: `DOCKWAV.COM` from the DOS boot entry with T130ASPI, owner present.
4. Idle means idle: stop the dock sound stream when silent; poll serial/printer only while open.
   `docs/bluescsi_ram_plan.md` round 2.

## Decided 12-14 (owner)

- Logs: proven features log only boot lines and faults; counters behind `Debug = 1`.
- Bluetooth searches only on request, 20-30 s, from the tray. Paired devices: one line each with address,
  name, key, in a protected secrets file the Toolbox and network shares never serve.
- Headset link made when the 5160 opens the sound device, dropped after a grace period, radio then off.
- LRDP sends window records, no pixels: no encoder on the Pico.
