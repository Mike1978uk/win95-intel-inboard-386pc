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
([`find_printer.py`](../../../tools/bluescsi/find_printer.py)); 1 of 5 questions went unanswered, so it has to be asked again.

**Fixed the same day** (firmware patch 0093, build `find1`; new `BSMON.DLL`), run on the 5160 with the owner at the printer
([log](printer_lookup.txt)):

| Test | Result |
|---|---|
| `Printer=` still the old address | Found in 0.5 s, page printed, Windows told 16 s after sending |
| Printer switched off | [One message](printer_off_message.png), 15 s after sending; nothing sent again |

After the restart that loaded the firmware the BlueSCSI's network answered at 20 s, went quiet for some seconds, then recovered by itself;
cause not known.

**Volume:** `DOCKSND.DRV` offered Windows no mixer. One is written ([`mixer.c`](../../../drivers/docksnd/mixer.c)): main and wave volume, each with mute, scaled by
the BlueSCSI. In the bed [`MIXTEST`](mixtest_bed.txt) passes and [Volume Control](volume_control_bed.png) opens on it. It needs `mixer1=docksnd.drv` under
`[drivers]`. The bed has no BlueSCSI, so nothing was heard there.

On the 5160 the same evening, by ear, music from [`make_tune.py`](../../../tools/dock_sound/make_tune.py) on the dock: both sliders and both mutes work.
Choosing the output in our tray menu also sets the preferred device in Control Panel. On the headset (`HeadsetVolume=75`) the same: sliders and mutes work, no packets dropped in the BlueSCSI's log.

**Bluetooth off with the headset:** choosing any other output in the tray menu now switches the radio off at once, which Wi-Fi shares (owner).
The tray's own Volume menu is gone. On the 5160 (`DNTRAY.EXE` md5 `3c722007...`), the menu worked over the network with the owner
wearing the headset: headset to Sound Blaster and headset to dock, disconnected at once each time and the Bluetooth tick gone.
Called again 31 s after a disconnect the headset did not answer (page timeout, one message); the next call, a minute later, connected in 1.4 s.

**Dock unplugged while Windows runs:** the network moved to Wi-Fi by itself, the dock left the tray's list, a sound sent to it was refused
(waveOutOpen 6) and nothing hung. A page to the dock printer was tried by the owner earlier, not in this run. No start with the dock unplugged yet.

**Dock plugged back in: failed, it stayed off** ([`dock_replug_fault.txt`](dock_replug_fault.txt)). Wire, serial and sound came up in 5 s; hub 11 port 2
did not start, so the dock's recovery (`usb_dock.cpp`) reset everything. The "nothing enumerated 8 s after connecting" check
(`usb_host_log.cpp`) counted from the plug-in, not from that reset, and restarted the USB host in the middle of it. Its three tries and the recovery's two were used up.
Firmware `replug1` (md5 `5eed89c3...`) counts from when the devices went, and an unplug gives the tries back. Built, not run on the 5160.

**Printers:** the three that printed to a file were removed and the ET-2850 made the default.
