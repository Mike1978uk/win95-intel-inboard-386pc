# BlueSCSI: what can run at once

Work-list item #50. From measurements already in this repo, up to 2026-12-28.
All XT figures are from the 5160 (8-bit bus, Trantor T130B SCSI card).

Network figures are written "to / from the 5160" unless stated. "Secure" means a TLS connection made by the BlueSCSI's
web proxy. Firmware and drivers differ between dates, so compare rows roughly.

## Each thing on its own (XT, measured)

| Thing | Figure | Date | Source |
|---|---|---|---|
| SCSI disk on the BlueSCSI | 302 KB/s write, 396-404 read (test tool); 4 MB copy to `NUL` 273 KB/s, 237-246 on 12-27 | 12-24, 12-27 | [4K](captures/2026-12-24_dock_sound_4k/README.md), [disk+net](captures/2026-12-24_disk_with_network/README.md), [split](captures/2026-12-27_always_split_5160/README.md) |
| Network, dock cable | 90 / 154 KB/s | 12-14 | [hubs](dock_hubs_2026_12_14.md) |
| Network, wired, later runs | 85-87 / 116-117 KB/s | 12-24, 12-27 | [disk+net](captures/2026-12-24_disk_with_network/README.md), [split](captures/2026-12-27_always_split_5160/README.md) |
| Network, Wi-Fi | 92-94 / 119-122 KB/s | 12-23 | [headset](captures/2026-12-23_headset/README.md) |
| Dock sound | 11 KB/s by default, 22 KB/s cap. About 13 SCSI commands/s; free processor 9,700-10,250 loop passes against 12,050 at rest | 12-24 | [plan](dock_sound_plan.md), [4K](captures/2026-12-24_dock_sound_4k/README.md) |
| Headset | Heard a floor away. Its cost to the 5160's processor: not measured | 12-23 | [headset](captures/2026-12-23_headset/README.md) |
| Dock printer | 40-line page, 2,688 bytes, about 54 s (the printer sets the pace) | 12-24 | [print](captures/2026-12-24_print_with_sound/README.md) |
| Dock serial (Windows, 115200) | 16 KB from the 5160 in 2.4 s (6.7 KB/s). Into the 5160, bursts over about 1 KB lost bytes | 12-13 | [capture](captures/2026-12-13_dockcom_card/README.md) |
| Secure page fetch | `bbc.co.uk`, 885 KB in 13 s (Wi-Fi, by date: the dock network came later) | 12-07 | [design](browser_design_2026_12_06.md) |

## Limits

| Shared part | What is known | Source |
|---|---|---|
| SCSI bus: disk, network, sound and printer data all cross it | Dock sound playing: bus busy 35.4 s of 123 (29 %). It was 75 % before sound went in blocks | [run](captures/2026-12-17_sound_block_mode/run.txt), [table](bluescsi_scsi_review_2026_12_17.md#sound-in-block-mode-done-2026-12-17) |
| The 5160's SCSI card (Trantor T130B) | Best measured with our driver: 403-417 KB/s reading in 64 KB requests. One command holds the bus: a 64 KB disk read about 140 ms. Older pages quoting about 175 KB/s are superseded | [large requests](captures/2026-12-23_t130x_large_requests/README.md), [disk+net](captures/2026-12-24_disk_with_network/README.md) |
| 8-bit bus | Port writes, byte / word / dword: 2.750 / 1.916 / 1.491 us a byte (about 364 / 522 / 670 KB/s). Measured on the parallel port and an empty port, not the SCSI card | [capture](captures/2026-12-20_iochrdy/README.md) |
| 5160 processor | Most of a disk command's time is processor, not bus. Dock sound takes 15-20 % of the free processor | [large requests](captures/2026-12-23_t130x_large_requests/README.md), [4K](captures/2026-12-24_dock_sound_4k/README.md) |
| USB, full speed (12 Mbit/s), shared by every dock device | 1.5 MB/s raw, about ten times the fastest dock figure here, so turns matter more than rate: sound packets with network traffic were 53 % at first; 99.7 % or more once network transfers were split, sending 155 to 138 KB/s. "One transfer slot shared by the dock's devices" fits the counts, not proven | [survey](../bluescsi/SURVEY.md), [sound plan](dock_sound_plan.md#results-2026-12-14), [logs](captures/2026-12-14_dock_sound/README.md) |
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

Build `lean2` (12-28, on the card since 12-29 as part of `stick7`) holds the dock buffers and the browser's sessions only while in use: fixed RAM
300,536 B (`replug7`) to 250,088 B ([RAM plan](bluescsi_ram_plan.md)).

## Pairs, XT class

"Network" is the 5160's own traffic. "Not measured" includes pairs seen attached or working with no figure for both
in use.

| Pair | Measured together | Date | Source |
|---|---|---|---|
| Dock sound + wired network | Sound 99.7 % or more; network 87 / 138 KB/s | 12-14 | [plan](dock_sound_plan.md#results-2026-12-14) |
| Dock sound + disk (which disk not recorded) | Sound about 99 %, early firmware | 12-14 | [capture](captures/2026-12-14_dock_sound/README.md) |
| Dock sound + dock printer | Sound 96.5 % (8 % before firmware `mem1`); page about 54 s. Not yet checked by ear | 12-24 | [capture](captures/2026-12-24_print_with_sound/README.md) |
| Headset + wired network | 7 of 118 pings lost on the BlueSCSI link, none on the 3Com; no sound heard that day | 12-15 | [notes](bluetooth_plan.md#bt5-on-the-card-2026-12-15-the-card-survives-the-headset-no-sound-heard-yet) |
| Headset + Wi-Fi | Playing: 44 / 86 KB/s against 92 / 122 disconnected; 1.1 s of sound held up in 105 s | 12-23 | [capture](captures/2026-12-23_headset/README.md) |
| Wired network + dock printer | Page held (no paper): 15 of 15 pings. Not measured while printing | 12-17 | [capture](captures/2026-12-17_print_freeze/README.md) |
| Disk + wired network | During a long copy 15 / 28 KB/s against 85 / 116; on 12-27, 11-17 / 16-21 | 12-24, 12-27 | [capture](captures/2026-12-24_disk_with_network/README.md), [split](captures/2026-12-27_always_split_5160/README.md) |
| Wi-Fi + secure | The one `bbc.co.uk` fetch above, about 68 KB/s. No plain-fetch figure to compare | 12-07 | [design](browser_design_2026_12_06.md) |
| Disk + Wi-Fi | not measured | | |
| Disk + headset | not measured (seen working, no rate) | | |
| Disk + dock serial | not measured | | |
| Disk + dock printer | not measured | | |
| Disk + secure | not measured | | |
| Wired network + dock serial | not measured (serial loses bytes in bursts over about 1 KB; network load not controlled) | | |
| Wired network + secure | not measured | | |
| Wi-Fi + dock sound | not measured | | |
| Wi-Fi + dock serial | not measured | | |
| Wi-Fi + dock printer | not measured | | |
| Dock sound + dock serial | not measured | | |
| Dock sound + secure | not measured | | |
| Headset + dock serial | not measured | | |
| Headset + dock printer | not measured | | |
| Headset + secure | not measured | | |
| Dock serial + dock printer | not measured | | |
| Dock serial + secure | not measured | | |
| Dock printer + secure | not measured | | |

26 possible pairs, 8 with a figure. Also not measured: three or more at once, and printing to a network printer while
anything else runs.

## AT class (16-bit SCSI card)

**No AT-class machine has been measured. Everything here is an estimate, with no figures for the PC side.**

| Limit | Expectation | Estimated from |
|---|---|---|
| SCSI card and bus | Should be much less of a limit: a 16-bit card with DMA or word transfers, and a faster processor | On the XT, a word port write already costs less per byte than a byte write (table above), and most command time is processor |
| USB | Unchanged: it is on the BlueSCSI | 12 Mbit/s is fixed. Dock network 154 KB/s plus sound 22 KB/s is about 0.18 of 1.5 MB/s; a faster PC could push the network much further into it |
| Radio | Unchanged; headset + Wi-Fi should still slow downloads | The sharing is inside the Pico |
| BlueSCSI memory | Unchanged | Same firmware |
| Disk + network | A 64 KB command should hold the bus for less than 140 ms, so the network should wait less | The 12-24 finding that the wait follows command length |

Our drivers have been run only with the T130B. On another card the network driver asks instead of being signalled and
runs slower ([page](../features/bluescsi.md#not-tested-and-known-limits)), so AT figures may not follow from the card
being faster.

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

## Missing measurements worth taking, in order

1. Wi-Fi + dock sound (the work list's next one, unattended): cable switched off in the tray, then the sound cost script.
2. Disk + Wi-Fi: the existing disk-with-network script with the cable off.
3. Wired network + secure, and dock sound + secure: a large page through the proxy during each; needed before the browser.
4. Free heap under load (`Debug = 1`), with sound, a secure fetch and a print together: it says whether "everything on" fits.
5. Dock sound + dock serial and wired network + dock serial: needs the serial cable to a PC.
6. Disk + headset: needs a listener.
