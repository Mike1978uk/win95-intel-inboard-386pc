# Dock, headset and printing on the 5160, 2026-12-27

Run by the owner.

| Test | Result |
|---|---|
| Forget the headset, pair it again | Works |
| Windows' shut-down and start-up sounds on the headset | Heard |
| Dock unplugged | "Dock" no longer offered; sound went on in the headset |
| Dock plugged back in, no restart | Found; network moved back to the wire |
| Print to the dock with it unplugged | One message: printer port not connected |
| Test page to the ET-2850 | **Lost.** Windows said printed |
| Windows' volume slider | **Beeps, but does not change the headset or dock** |

Not run: DOS serial and printer with the dock unplugged; power-up with it unplugged.

**Lost page:** the BlueSCSI's log has `sending PRINT.PWG ... to 192.168.68.55`, then `lwIP error -14` (connection reset). The router had moved the
printer to .67; `Printer=` still held the old address. The printer answers a one-shot mDNS question for `_ipps._tcp.local` with its name and address
([`find_printer.py`](../../../tools/bluescsi/find_printer.py)); 1 of 5 questions went unanswered, so it has to be asked again. Not yet in the firmware.

**Volume:** `DOCKSND.DRV` offered Windows no mixer. One is written ([`mixer.c`](../../../drivers/docksnd/mixer.c)): main and wave volume, each with mute, scaled by
the BlueSCSI. In the bed [`MIXTEST`](mixtest_bed.txt) passes and [Volume Control](volume_control_bed.png) opens on it. It needs `mixer1=docksnd.drv` under
`[drivers]`. The bed has no BlueSCSI, so nothing was heard: not yet tried on the 5160.

**Printers:** the three that printed to a file were removed and the ET-2850 made the default.
