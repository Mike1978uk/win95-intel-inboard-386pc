# BlueSCSI: what can run at once

Work-list item #50. From measurements already in this repo, up to 2026-12-29.
All XT figures are from the 5160 (8-bit bus, Trantor T130B SCSI card).

Network figures are written "to / from the 5160" unless stated. "Secure" means a TLS connection made by the BlueSCSI's
web proxy. Firmware and drivers differ between dates, so compare rows roughly.

## Each thing on its own (XT, measured)

| Thing | Figure | Date | Source |
|---|---|---|---|
| SCSI disk on the BlueSCSI | 302 KB/s write, 396-404 read (test tool). 4 MB copy to `NUL`: 273 KB/s with the 12-24 driver, 237-252 with the published 12-28 driver | 12-24, 12-28 | [4K](captures/2026-12-24_dock_sound_4k/README.md), [disk+net](captures/2026-12-24_disk_with_network/README.md), [network first](captures/2026-12-28_t130x_network_first/README.md) |
| Network, dock cable | 90 / 154 KB/s | 12-14 | [hubs](dock_hubs_2026_12_14.md) |
| Network, wired, later runs | 85-87 / 116-117 KB/s | 12-24, 12-27 | [disk+net](captures/2026-12-24_disk_with_network/README.md), [split](captures/2026-12-27_always_split_5160/README.md) |
| Network, Wi-Fi | 92-94 / 119-122 KB/s | 12-23 | [headset](captures/2026-12-23_headset/README.md) |
| Dock sound | 11 KB/s by default, 22 KB/s cap. About 13 SCSI commands/s; free processor 9,700-10,250 loop passes against 12,050 at rest | 12-24 | [plan](dock_sound_plan.md), [4K](captures/2026-12-24_dock_sound_4k/README.md) |
| Headset | Heard a floor away. Its cost to the 5160's processor: not measured | 12-23 | [headset](captures/2026-12-23_headset/README.md) |
| USB card drive (read-only) | 155 KB/s read through the drive (11 with earlier firmware). Three cards in two readers at once. With a card only plugged in: network 94-97 / 124, disk 108 / 155 KB/s, sound 12.7 commands/s, 0 failed packets; the capture calls this the same as without a card, and does not say whether they ran at once | 12-29 | [drive](captures/2026-12-29_usb_drive/README.md), [cards](captures/2026-12-29_usb_cards/README.md) |
| Dock printer | 40-line page, 2,688 bytes, about 54 s (the printer sets the pace) | 12-24 | [print](captures/2026-12-24_print_with_sound/README.md) |
| Dock serial (Windows, 115200) | 16 KB from the 5160 in 2.4 s (6.7 KB/s). Into the 5160, bursts over about 1 KB lost bytes | 12-13 | [capture](captures/2026-12-13_dockcom_card/README.md) |
| Secure page fetch | `bbc.co.uk`, 885 KB in 13 s (Wi-Fi, by date: the dock network came later) | 12-07 | [design](browser_design_2026_12_06.md) |

## Limits

| Shared part | What is known | Source |
|---|---|---|
| SCSI bus: disk, network, sound and printer data all cross it | Dock sound playing: bus busy 35.4 s of 123 (29 %). It was 75 % before sound went in blocks | [run](captures/2026-12-17_sound_block_mode/run.txt), [table](bluescsi_scsi_review_2026_12_17.md#sound-in-block-mode-done-2026-12-17) |
| The 5160's SCSI card (Trantor T130B) | Best measured with our driver: 403-417 KB/s reading in 64 KB requests. One command holds the bus: a 64 KB disk read about 140 ms. The published 12-28 driver splits requests to the BlueSCSI's own ID into 16 KB pieces: longest wait 46 ms, was 178. Other drives are not split. Older pages quoting about 175 KB/s are superseded | [large requests](captures/2026-12-23_t130x_large_requests/README.md), [disk+net](captures/2026-12-24_disk_with_network/README.md), [network first](captures/2026-12-28_t130x_network_first/README.md) |
| 8-bit bus | Port writes, byte / word / dword: 2.750 / 1.916 / 1.491 us a byte (about 364 / 522 / 670 KB/s). Measured on the parallel port and an empty port, not the SCSI card | [capture](captures/2026-12-20_iochrdy/README.md) |
| 5160 processor | Most of a disk command's time is processor, not bus. Dock sound takes 15-20 % of the free processor | [large requests](captures/2026-12-23_t130x_large_requests/README.md), [4K](captures/2026-12-24_dock_sound_4k/README.md) |
| USB, full speed (12 Mbit/s), shared by every dock device | The link alone measured about 490 KB/s each way; turns matter as well as rate: sound packets with network traffic were 53 % at first; 99.7 % or more once network transfers were split, sending 155 to 138 KB/s. "One transfer slot shared by the dock's devices" fits the counts, not proven | [history](bluescsi_history.md), [sound plan](dock_sound_plan.md#results-2026-12-14), [logs](captures/2026-12-14_dock_sound/README.md) |
| Radio, one for Wi-Fi and Bluetooth | See the headset + Wi-Fi row | [headset](captures/2026-12-23_headset/README.md) |
| BlueSCSI memory (Pico 2 W, 520 KB) | Free heap at start-up 174,272 B, against 151,344 before rarely used code moved out of memory (12-20). Not re-read since | [capture](captures/2026-12-20_cold1/README.md), [RAM plan](bluescsi_ram_plan.md) |

The wired dock link wins while it has a cable, so wired and Wi-Fi never carry traffic together. Dock sound and headset
are one output at a time (owner's rule).

### Memory by feature

| Feature | Memory | Held | Source |
|---|---|---|---|
| SCSI transfer buffer | 66,116 B | always | [RAM plan](bluescsi_ram_plan.md) |
| Network receive queue | 24 frames of 1,520 B (about 36 KB) | always | same |
| Sound buffer (dock or headset) | 32 KB | from the first sound | same |
| Dock buffers with no dock attached | about 38 KB | always, in the published build | same |
| Secure connection | about 23-24 KB each, two at once | per connection | same, [guide](bluescsi_extras_guide.md) |
| Proxy's address and lwIP | 24,184 B | always | [design](browser_design_2026_12_06.md) |
| Network printer's page converter | 12 KB | while converting | [firmware 0091](../bluescsi/firmware/README.md) |
| Serial receive, printer ring | 4 KB each | always, in the published build | [RAM plan](bluescsi_ram_plan.md) |
| Bluetooth | Free heap 150 KB with the radio on or off (12-14); 125 KB while streaming (12-15), older builds | - | [plan](bluetooth_plan.md) |
| USB card | 1.9 KB | per card mounted | [plan](usb_storage_plan.md) |

Build `lean2` (12-28, on the card since 12-29 as part of `stick7`) holds the dock buffers and the browser's sessions only while in use: fixed RAM
300,536 B (`replug7`) to 250,088 B ([RAM plan](bluescsi_ram_plan.md)).

## Costs on USB and the 5160

"Time" is the share of the 5160's free processor taken, counted by a fixed loop (SPIN): fewer passes, more taken.
Memory is in the table above.

| Feature | USB bytes per second | 5160 time |
|---|---|---|
| Dock attached, idle | not measured | none measurable ([12-20](captures/2026-12-20_idle_cost/README.md)) |
| Wired network | 90 / 154 KB/s at most ([12-14](dock_hubs_2026_12_14.md)) | idle: about 3 % before filtering, 0.5 % of Wi-Fi after ([12-20](captures/2026-12-20_idle_cost/README.md)); transferring: not measured |
| Wi-Fi | none (radio) | idle: the baseline of the row above; transferring: not measured |
| Disk images | none (SD card) | most of a command's time; no share given ([12-23](captures/2026-12-23_t130x_large_requests/README.md)) |
| Dock sound | 192,000, silence included, worked out: 192 B x 1,000 frames ([plan](dock_sound_plan.md#the-device)) | 15-19 %, worked out: 1 - 10,248/12,050 and 1 - 9,710/12,050 ([12-24](captures/2026-12-24_dock_sound_4k/README.md)) |
| Headset | none (radio) | not measured |
| Dock printer | about 50, worked out: 2,688 B / 54 s ([12-24](captures/2026-12-24_print_with_sound/README.md)) | not measured |
| Dock serial | 6.7 KB/s from the 5160 ([12-13](captures/2026-12-13_dockcom_card/README.md)) | not measured |
| USB card drive | 155 KB/s read ([12-29](captures/2026-12-29_usb_drive/README.md)) | not measured |
| Secure connection | none | not measured |

## Combinations, XT class

- **Together**: both in use in one run, with a figure.
- **Alone**: each has a figure by itself; no run with both.
- **Not tried**: never run, or no figure for one side under these conditions.

"Network" is the 5160's own traffic. KB/s are to / from the 5160.

| Combination | State | Figures | Date and capture |
|---|---|---|---|
| Dock sound + wired network | Together | Sound packets 99.7 % or more; network 87 / 138. Ping median 61 ms against 10 ms with no sound (12-17, one run) | [12-14](captures/2026-12-14_dock_sound/README.md) ([table](dock_sound_plan.md#results-2026-12-14)), [12-17](captures/2026-12-17_dock_only_ping/) |
| Dock sound + disk (which disk not recorded) | Together | Sound about 99 %, early firmware | [12-14](captures/2026-12-14_dock_sound/README.md) |
| Dock sound + dock printer | Together | Sound 96.5 % (8 % before firmware `mem1`); page about 54 s. Not checked by ear | [12-24](captures/2026-12-24_print_with_sound/README.md) |
| Headset + wired network | Together | 7 of 118 pings lost on the BlueSCSI link, none on the 3Com; no sound heard that day | 12-15, [notes](bluetooth_plan.md#bt5-on-the-card-2026-12-15-the-card-survives-the-headset-no-sound-heard-yet) |
| Headset + Wi-Fi | Together | 44 / 86 playing against 92 / 122 disconnected; 1.1 s of sound held up in 105 s | [12-23](captures/2026-12-23_headset/README.md) |
| Disk + wired network | Together | Published driver: network 19 / 29 (mean of 6), disk alone 237-252. Older driver: 14-17 / 15-29 | [12-28](captures/2026-12-28_t130x_network_first/README.md), [12-24](captures/2026-12-24_disk_with_network/README.md), [12-27](captures/2026-12-27_always_split_5160/README.md) |
| Wired network + dock printer | Together (page held, no paper) | 15 of 15 pings. Not measured while printing | [12-17](captures/2026-12-17_print_freeze/README.md) |
| Wi-Fi + secure | Together | `bbc.co.uk`, 885 KB in 13 s (about 68 KB/s). No plain fetch to compare | 12-07, [design](browser_design_2026_12_06.md) |
| Disk + Wi-Fi | Alone | | |
| Disk + headset | Alone | | |
| Disk + dock serial | Alone | | |
| Disk + dock printer | Alone | | |
| Disk + secure | Alone | | |
| Wired network + dock serial | Alone | Serial into the 5160 lost bytes in bursts, network load not controlled | [12-13](captures/2026-12-13_dockcom_card/README.md) |
| Wired network + secure | Not tried | No secure fetch over the cable has a recorded figure | |
| Wi-Fi + dock sound | Alone | | |
| Wi-Fi + dock serial | Alone | | |
| Wi-Fi + dock printer | Alone | | |
| Dock sound + dock serial | Alone | | |
| Dock sound + secure | Alone | | |
| Headset + dock serial | Alone | | |
| Headset + dock printer | Alone | | |
| Headset + secure | Alone | | |
| Dock serial + dock printer | Alone | DOS serves both at once; only the serial side was exercised | [12-13](captures/2026-12-13_dockdos_com2_card/README.md) |
| Dock serial + secure | Alone | | |
| Dock printer + secure | Alone | | |
| Dock sound + disk + wired network | Together, sound breaks up | Sound about 60 % (gaps heard), disk about 217, network 15 / 25. 12-14 on old firmware: sound about 63 % | [01-01](captures/2027-01-01_sound_disk_network/README.md), [12-14](captures/2026-12-14_dock_sound/README.md) |
| USB card reader + dock sound | Together (card being mounted and pulled, not copied from) | `stick7`: all cards read; no break in the last run. A reader that hangs disturbs sound | [12-29](captures/2026-12-29_usb_cards/README.md) |
| USB card drive + wired network | Together, no rates | Listing and copying worked with the network on | [12-29](captures/2026-12-29_usb_drive/README.md) |
| USB card drive + disk, Wi-Fi, headset, dock serial, dock printer or secure | Alone | | |
| Other three-way mixes, network printer with anything | Not tried | | |

34 possible pairs of nine things, the USB card drive being the ninth (cable with Wi-Fi and dock sound with headset cannot happen): 10 together (two of them with no rates for both), 23 alone, 1 not tried.

For comparison, not the BlueSCSI's disk: with the CF card (XT-IDE) copying, the network falls to 23 / 26
([12-28](captures/2026-12-28_cf_with_network/README.md)).

## Limits that follow: XT with 8-bit SCSI (measured)

These set the tray's choices.

| Limit | Rests on |
|---|---|
| Allow dock sound with the wired network | Dock sound + wired network |
| Allow dock sound with disk use | Dock sound + disk |
| Allow dock sound while a page prints, firmware `mem1` or later | Dock sound + dock printer |
| Allow the headset on Wi-Fi; say downloads run at about half speed | Headset + Wi-Fi |
| Allow the headset with the wired network | Headset + wired network (one run, weak) |
| Do not block the printer because the network is in use | Wired network + dock printer (held page only) |
| Do not block the network during disk use; say it is slow during long copies | Disk + wired network |
| One sound output at a time | Owner's rule, not a measurement |

Set no limit on unmeasured pairs from this page.

## Limits that follow: AT with 16-bit SCSI (estimates only)

**No AT-class machine has been measured.**

| Limit | Estimate | Arithmetic or reason |
|---|---|---|
| SCSI card and bus | Much less of a limit | On the XT a word port write costs less per byte than a byte write (1.916 against 2.750 us), and most command time is processor |
| Disk + network | The network should wait less than on the XT (46 ms with the published driver) | The wait follows command length, and a command should finish sooner |
| USB | Unchanged, but a faster PC could load it further | Worked out: 154 KB/s network + 22 KB/s sound = 176 of about 490 KB/s measured = 0.36 |
| Radio | Unchanged; headset + Wi-Fi should still slow downloads | The sharing is inside the Pico |
| BlueSCSI memory | Unchanged | Same firmware |

Our drivers have been run only with the T130B. On another card the network driver asks instead of being signalled and
runs slower ([page](../features/bluescsi.md#not-tested-and-known-limits)), so a faster card may not give faster figures.

## Runs still needed, in order

All on the XT.

1. Wi-Fi + dock sound (unattended): cable switched off in the tray, then the sound cost script.
2. Disk + Wi-Fi: the disk-with-network script with the cable off.
3. Wired network + secure, and dock sound + secure: a large page through the proxy during each. Needed before the browser.
4. Dock sound + disk again, on the BlueSCSI disk by name, with current firmware and drivers; add the network for the three-way figure.
5. Free heap under load (`Debug = 1`), with sound, a secure fetch and a print together.
6. Wired network + dock printer while it really prints.
7. Dock sound + dock serial and wired network + dock serial: needs the serial cable to a PC.
8. Disk + headset and headset + wired network with sound heard: needs a listener.
9. USB card drive copying, with the network and with sound.
