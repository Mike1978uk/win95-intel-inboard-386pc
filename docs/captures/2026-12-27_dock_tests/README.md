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
Found because the owner pulled the plug with Windows running; a shutdown first would have hidden it.

**Fix, firmware `replug4` (0094, md5 `d97e2804...`) and a "Reset USB dock" tray entry (`DNTRAY.EXE` md5 `ac024c81...`), both on the 5160:**
the check counts from when the devices went; recovery restarts the USB host at once, since announcing the port as attached again did not bring this dock back;
after three tries it goes on once a minute; a dock whose network is in use is not reset for one missing device.

| Dock reset from the tray, three builds | Dock complete after | Network address quiet for |
|---|---|---|
| `replug2`: recovery as before | 17 s | about 80 s |
| `replug3`: USB host restarted at once | 7.5 s | 45 s |
| `replug4`: the move to the wire announced to the LAN | 7 s ([log](dock_reset_replug4.txt)) | 3 s |

The 3Com card kept answering, so the 5160 was running throughout. The quiet spell was the LAN still sending to the Wi-Fi side: a gratuitous ARP ended it.
Not tested: the once-a-minute tries.

## The owner's five pulls on `replug4`, and three faults

[Log](dock_pulls_replug4.txt). The fourth was followed by the tray's reset; the fifth was made with a sound playing, which stopped and went on after the plug-in.

| Pull | Came back |
|---|---|
| 1, 3, 5 | everything |
| 2 | all but the printer port |
| 4 | the network chip only, then nothing on the dock answered. The tray showed the wire (it had link), but no frame passed for 85 s, until the reset |

| Fault | Cause | Fix | Proof |
|---|---|---|---|
| Silent dock left alone | The dock check read a hub that does not answer as the end of its ports | A hub that fails on port 1 is a silent dock: reset | PC replay: old code fails, new passes ([`dockwatch_test`](../../../tools/bluescsi/dockwatch_test/)). Not seen again on the dock yet |
| Printer port missing | A transfer error damaged the adapter's configuration descriptor; TinyUSB does not check its length, so no driver took it | Checked and read again; and one reset at start-up or after a plug-in if a device is still missing | "arrived damaged, read again", then the port up, twice ([1](dock_resets_replug6_hang.txt), [2](dock_resets_replug7.txt)) |
| BlueSCSI dead at the fifth USB restart since power-up | TinyUSB 0.21 claims one of the SDK's eight spin locks at every host start and never frees it. Automatic restarts count too | Claimed once (TinyUSB's master frees it) | `replug6` died at reset 5; `replug7` (.bin md5 `e3c6065b...`) passed 12 of 12, everything back each time |

The dead BlueSCSI answered neither the network nor SCSI, its watchdog did not restart it, and Windows was sluggish. Switching off the dock and the
BlueSCSI did not clear it, since other supplies fed it; everything off did. No crash was written to `err.txt`; why is not known.
What silenced the dock in pull 4 is not known either: the dock, or the Pico's USB side.

**`replug7`, the owner's hands, 12-28: seven of seven** ([log](dock_pulls_replug7.txt)), some by the dock's power, the last few with music, which went on
afterwards. Network, printer, serial and sound were back 6 to 10 s after each plug-in. In the third the damaged descriptor was read again and the printer port
came up. No silent dock, so that reset is proven in the replay only. Published in `dist/daynaport/` with `DNTRAY.EXE` `ac024c81...`.

## Started without the dock, 12-28: passes

[Log](start_without_dock.txt). Everything switched off, dock unplugged, 5160 started; the dock still chosen as Windows' sound device.

| Check | Result |
|---|---|
| Start | normal, no message, all eight devices present |
| Network | Wi-Fi; the first join failed, the second worked 22 s after power-up |
| A sound from any program | on the Sound Blaster (heard by the owner) |
| A sound sent to the dock itself | refused at once (waveOutOpen 6) |
| WordPad page to `DOCK:` | one message, "The dock's printer port is not connected", within 1 s; no job left, not shown again |
| Dock plugged in, Windows running | network, printer, serial and sound up in 5.4 s; a sound on the dock heard by the owner |

**Printers:** the three that printed to a file were removed and the ET-2850 made the default.
