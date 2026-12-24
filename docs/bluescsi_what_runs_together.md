# BlueSCSI: what can run at once

Work-list item #50. From measurements already in this repo, up to 2026-12-24.
All figures are from the 5160 (8-bit bus, Trantor T130B SCSI card).

## Limits

| Shared part | One measured figure | Source |
|---|---|---|
| SCSI bus: disk, network, sound and printer data all cross it | Dock sound playing: bus busy 35.4 s of 123 (29 %). It was 75 % before sound went in blocks | [run](captures/2026-12-17_sound_block_mode/run.txt), [table](bluescsi_scsi_review_2026_12_17.md#sound-in-block-mode-done-2026-12-17) |
| USB host: one transfer slot shared by the dock's devices | Sound packets with network traffic: 53 % at first; 99.7 % or more once network transfers were split, sending 155 to 138 KB/s | [logs](captures/2026-12-14_dock_sound/README.md), [table](dock_sound_plan.md#results-2026-12-14) |
| Radio shared by Wi-Fi and Bluetooth | Wi-Fi with the headset playing: 44 KB/s to the 5160, 86 from it; quiet: 94 and 119 | [capture](captures/2026-12-23_headset/README.md) |
| Free memory on the BlueSCSI (heap) | 174,272 bytes, against 151,344 before rarely used code moved out of memory | [capture](captures/2026-12-20_cold1/README.md) |

- The one-slot explanation fits the packet counts but is not proven ([plan](dock_sound_plan.md#results-2026-12-14)).
- A secure (TLS) connection takes about 23 KB of that memory ([RAM plan](bluescsi_ram_plan.md)). Later firmware has
  changed what is held; the heap has not been re-read on the 5160 since.

## Pairs (XT class)

"Network" is the 5160's own traffic. The wired dock link wins while it has a cable, so wired and Wi-Fi never carry it
together. Dock sound and headset are one output at a time (owner's rule). "Secure" is a TLS connection.
"Not measured" includes pairs seen attached or working with no figure for both in use.

| Pair | Result | Source |
|---|---|---|
| Dock sound + wired network | Sound 99.7 % or more; 138 KB/s sending, 87 receiving | [plan](dock_sound_plan.md#results-2026-12-14) |
| Dock sound + disk (which disk is not recorded) | Sound about 99 %; early firmware | [plan](dock_sound_plan.md#results-2026-12-14) |
| Dock sound + dock printer, page printing | Sound 96.5 % with firmware `mem1`; about 8 % before it | [capture](captures/2026-12-24_print_with_sound/README.md) |
| Headset + wired network | 7 of 118 pings lost on the BlueSCSI link, none on the 3Com; sound not heard that day | [notes](bluetooth_plan.md#bt5-on-the-card-2026-12-15-the-card-survives-the-headset-no-sound-heard-yet) |
| Headset + Wi-Fi | Works. Downloads about half speed; 1.1 s of sound held up in 105 s | [capture](captures/2026-12-23_headset/README.md) |
| Wired network + dock printer | Printer out of paper, page held: networks normal, 15 of 15 pings. Not measured while printing | [capture](captures/2026-12-17_print_freeze/README.md) |
| Disk + wired network | Network falls from 85 / 116 KB/s to 15 / 28 during a long disk copy: each 64 KB disk read holds the bus about 140 ms | [capture](captures/2026-12-24_disk_with_network/README.md) |
| Disk + Wi-Fi | Not measured | |
| Disk + headset | Not measured (seen working, no rate) | |
| Disk + dock serial | Not measured | |
| Disk + dock printer | Not measured | |
| Disk + secure | Not measured | |
| Wired network + dock serial | Not measured (serial loses bytes in bursts over about 1 KB; network load not controlled) | |
| Wired network + secure | Not measured | |
| Wi-Fi + dock sound | Not measured | |
| Wi-Fi + dock serial | Not measured | |
| Wi-Fi + dock printer | Not measured | |
| Wi-Fi + secure | Not measured | |
| Dock sound + dock serial | Not measured | |
| Dock sound + secure | Not measured | |
| Headset + dock serial | Not measured | |
| Headset + dock printer | Not measured | |
| Headset + secure | Not measured | |
| Dock serial + dock printer | Not measured | |
| Dock serial + secure | Not measured | |
| Dock printer + secure | Not measured | |

Not covered: printing to a network printer from the BlueSCSI, and three or more things at once.

## AT class (16-bit SCSI)

No capture from an AT-class machine: **every pair above is not measured**.

Expectations only, none tested:

- A 16-bit card should move bytes faster, so the SCSI bus should be less of a limit.
- The USB slot, the radio and the BlueSCSI's memory are on the BlueSCSI, so those limits should remain.
- A faster PC may push more network traffic, which would press harder on the USB slot and the radio.

## Suggested tray limits (XT class)

| Limit | Measured row it rests on |
|---|---|
| Allow dock sound with the wired network; no user limit needed | Dock sound + wired network |
| Allow dock sound with disk use | Dock sound + disk |
| Allow dock sound while a page prints, with firmware `mem1` or later | Dock sound + dock printer |
| Allow the headset on Wi-Fi; say downloads run at about half speed (the Bluetooth menu already says sound may skip) | Headset + Wi-Fi |
| Allow the headset with the wired network | Headset + wired network (one run, weak) |
| Do not block the printer because the network is in use | Wired network + dock printer (held page only) |
| Do not block the network during disk use, but say it is slow during long copies | Disk + wired network |

Keep one sound output at a time: the owner's rule, not a measurement. Set no limit on unmeasured pairs from this page.

## Worth measuring, cheapest first

The order is a judgement of effort.

1. Wi-Fi + dock sound: wired switched off in the tray, then the sound cost script.
2. Dock sound + dock serial, then wired network + dock serial: needs the serial cable to a PC.
3. Disk + headset: headset switched on, someone to listen.
4. Wired network + secure, then dock sound + secure: a fetch through the BlueSCSI's HTTPS proxy during each.
5. Wi-Fi + dock printer and dock serial + dock printer: one sheet each.
6. Headset + printer, serial, secure.
