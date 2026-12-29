# Bluetooth on the BlueSCSI: plan (2026-12-14)

Work-list item: #50 Bluetooth, the Pico 2 W's own radio (CYW43439 + BTstack), no dongle.
Order asked for: gamepad as a joystick, tethering, then headphones, then headset mic.
Desk work only; nothing run on the card. Builds on
`docs/dock_sound_bt_research_2026_12_13.md` (not repeated: A2DP, HFP/SCO patch, PicoW-usb2bt-audio,
arduino-pico 20 KB figure). Sound path: `docs/dock_sound_plan.md`. Feature page: `features/bluescsi.md`.

## 1. Memory: measured, then estimated

Measured on `C:\bs\P2H21\BlueSCSI_Pico_2_DaynaPORT.elf` (`arm-none-eabi-size -A`, `-nm`).

| Region | Bytes |
|---|---|
| SRAM total (520 KB) | 532,480 |
| `.data` 53,480 + `.bss` 397,716 + vectors/uninit 288 | 451,484 |
| shared_log 2,048 + scratch_x 1,536 + stacks 5,120 | 8,704 |
| **`.heap` (what is left)** | **70,756 (69 KB)** |

- The link places the heap in whatever is left, so free RAM is about **69 KB**, and that heap is
  shared by everything that mallocs (lwIP, BearSSL/mbedTLS paths, BTstack if it mallocs).
  Section sum 530,944 of 532,480: 1.5 KB is alignment.
- Largest statics (`-nm`): `scsiNetworkInboundQueue` 97 KB, `scsiDev` 66 KB, `tls_contexts` 24 KB,
  `memp_memory_PBUF_POOL_base` 24 KB, `s_mct_rring` 16 KB, `g_logbuffer` 16 KB, `ram_heap` 16 KB,
  `sessions` 17 KB, `rx_buf` 12 KB. Candidates to shrink if BT needs room: the inbound queue
  and the TLS contexts (TLS is not needed while BT runs). Not examined for safe sizes.
- Flash: image ~0.82 MB of text, rodata and data, plus a 128 KB bootloader section. The Pico 2 W has
  4 MB (board spec, not read from the ELF). Wi-Fi firmware blob `w43439A0_7_95_49_00_combined`
  is 225 KB of that. Flash is not the limit.

Estimates (sources; no measured figure for the combination exists):

| Piece | RAM | Flash | Basis |
|---|---|---|---|
| BTstack core, Classic + HCI | ~20 KB | ~80 KB | arduino-pico figure (Classic+BLE) |
| A2DP source + AVDTP + SBC encoder + PCM ring | +15-30 KB | +40 KB | guess; encoder state and ring sizes unread |
| HID host (gamepad) | +2-4 KB | +10 KB | guess |
| PAN (BNEP over lwIP) | +5-10 KB | +20 KB | guess; BNEP packets are lwIP pbufs |
| BT controller firmware | 0 (sent to chip) | 44 KB header text; binary smaller, not measured | `cyw43_btfw_43439.h` |

- Unknown: every row but the first. Cheapest way to settle it: link the BTstack library with the
  config for one profile and read the `.bss` delta from `size`. That costs a build, no hardware.
- Gamepad alone fits in 69 KB. A2DP plus PAN together probably does not without shrinking the
  statics above. Do not run them at once.
- SBC encode CPU on the RP2350: unknown (arduino-pico says it takes "a significant share of CPU").
  The SCSI target runs on the cores; encode time competes with it. Measure, do not assume.

Sources:
- ELF measurements above: this repo's own build, gave exact figures; says nothing about BT.
- https://arduino-pico.readthedocs.io/en/latest/bluetooth.html : ~80 KB flash, ~20 KB RAM for the
  stack. Lacked: A2DP/PAN/HID extras.

## 2. What the SDK ships

`C:\Users\lycet\bluescsi-toolchain\pico-sdk-internal` carries BTstack 1.6.2 in `lib/btstack` and the
CMake libraries in `src/rp2_common/pico_btstack/CMakeLists.txt` and `pico_cyw43_driver`.

- Present: `pico_btstack_classic` (A2DP source and sink, AVDTP, AVRCP, HFP, HID, BNEP, SDP, L2CAP, RFCOMM),
  `pico_btstack_ble`, `pico_btstack_mesh`, `pico_btstack_sbc_encoder`, `pico_btstack_sbc_decoder`,
  `pico_btstack_sbc_common`, `pico_btstack_bnep_lwip` (+ a FreeRTOS variant),
  `pico_btstack_run_loop_async_context`, `pico_btstack_flash_bank`, `pico_btstack_cyw43`
  (needs `CYW43_ENABLE_BLUETOOTH=1`).
- Source for each profile exists in `lib/btstack/src/classic`: `a2dp_source.c`, `hid_host.c`,
  `bnep.c`, `hfp_ag.c`. Examples in `lib/btstack/example`: `a2dp_source_demo.c`, `hid_host_demo.c`,
  `panu_demo.c`, `hfp_hf_demo.c`.
- Our firmware links `pico_cyw43_arch_poll` + `pico_async_context_poll` (CMakeLists lines ~367-445). The
  Pico examples use `pico_cyw43_arch_*_background` or threadsafe with `pico_btstack_cyw43`; whether
  `pico_btstack_cyw43` + the BTstack async-context run loop works on a poll context: **unread, unknown**.
  First build question. The BT HCI transport shares the Wi-Fi SPI/PIO bus code (`btstack_hci_transport_cyw43.c`).
- No `pico_btstack_*` library for HID host exists as its own target; it is part of classic.
- Not examined: BTstack config header we would need (`btstack_config.h` flags, buffer counts, `ENABLE_CLASSIC`
  only vs with BLE). Turning BLE off is the main RAM lever.

## 3. Wi-Fi and Bluetooth together on the CYW43439

- https://www.raspberrypi.com/news/new-functionality-bluetooth-for-pico-w/ : Wi-Fi and BT share one
  SPI link to the chip; that bus was the hard part. Lacked: throughput, limits.
- https://www.farnell.com/datasheets/3758304.pdf : chip lists coexistence and adaptive frequency hopping.
  Search snippet showed contents only; no numbers.
- https://www.github.com/earlephilhower/arduino-pico/issues/1837 : one user reports trouble running both.
  Not read in full.
- https://community.infineon.com/t5/AIROC-Wi-Fi-and-Wi-Fi-Bluetooth/CYW43439-LWB-Bluetooth-Signal-Strength-Issues/m-p/365456 :
  different module, Linux; BLE signal weak once Wi-Fi connected, poster blames antenna sharing. Snippet only.
- https://datasheets.raspberrypi.com/picow/connecting-to-the-internet-with-pico-w.pdf : Raspberry Pi's
  connectivity datasheet. Contents only seen; coexistence section not opened.
- Same band: both radios are 2.4 GHz on one antenna. Expect Wi-Fi throughput to drop while BT streams
  (A2DP is continuous). No source gives a figure. **Unknown: our DaynaPORT rate with BT active.**
- Our baseline to compare against: DaynaPORT download rate on the card (settle first, `M8IDLE.EXE 10 10 600`).

## 4. Order and first steps

| Step | Why this order | Cost |
|---|---|---|
| 1. Radio alongside Wi-Fi + SCSI (no profile) | proves the shared-chip risk before any feature | build + one boot |
| 2. Gamepad: HID host | no audio clock, no heavy RAM, lowest bandwidth; needs the VJOYD VxD (`dock_sound_bt_research` 5) | HID descriptor dump first |
| 3. Tethering: PAN (BNEP) | lwIP already present; but Wi-Fi is already an uplink, so value is lower (Kevin's PicoPCMCIA use is a card with no Wi-Fi) | RAM |
| 4. A2DP headphones | needs the Pico-side mixer and the 5160 command path; heaviest CPU/RAM | highest |
| 5. HFP mic | SCO patch, one firmware build, one headset (research doc 2) | last |

Two setups, both supported (owner, 2026-12-14):
- **No dock:** Wi-Fi carries the network and Bluetooth shares the radio with it. No extra hardware,
  not even a USB cable; the case to aim for. Coexistence is the risk.
- **Dock attached:** the wired adapter carries the network and the firmware leaves Wi-Fi while it has
  link (`BlueSCSI_platform_network.cpp`), so Bluetooth has the radio to itself. Low risk; test it first.
Sound reaches either output through the same 1C 47 commands, so DOCKSND.DRV needs no change.

Recommended first test (step 1, no 5160 involvement beyond a normal boot):
1. Build the existing firmware with `CYW43_ENABLE_BLUETOOTH=1`, BTstack Classic only, HCI power-on and
   inquiry scan. No profile, no pairing.
2. Boot the card with Win95 running a network download and a disk read.
3. Measure, against the same build without BT: free heap (log at boot), DaynaPORT download KB/s,
   SCSI read KB/s, any SCSI timeout or Windows I/O error, Wi-Fi drops (`cyw43` link status),
   and Pico temperature if available.
4. Repeat while inquiry runs continuously (worst scan load), then with a paired HID gamepad idle.
Pass: no SCSI errors, download within noise of baseline, heap above 20 KB free afterwards.
Gamepad HID: the 0079:181C receiver is USB, not Bluetooth; a Bluetooth pad needs buying or an
existing one that pairs by HID. Which pad: owner's call (not in the repo).

Tethering source note: no source found for Kevin's PicoPCMCIA Bluetooth tethering. The search found
only the BNEP/lwIP library (`pico_btstack_bnep_lwip`) and `panu_demo.c`; whether PAN has run end to
end on a Pico W is not shown anywhere found. Ask Kevin (`kevin-moonlight-is-a-contact`; owner sends).

## 5. Risks

1. RAM: 69 KB heap shared with lwIP and TLS; BT may need 25-50 KB with a profile. Mitigate: BLE off,
   shrink inbound queue, no TLS during BT. All unmeasured.
2. Radio sharing: Wi-Fi throughput loss, possible Wi-Fi drops; no figures. The DaynaPORT path is the
   5160's only network.
3. SPI/PIO bus contention: BT and Wi-Fi share one bus; BT polling adds latency to SCSI-side work if on
   the same core. Core and interrupt placement unread.
4. Poll-mode architecture: our `cyw43_arch_poll` may not suit `pico_btstack_cyw43`'s run loop.
5. Real-time load: SBC encode (A2DP) competes with the SCSI target and 1 ms USB frames. Unmeasured.
6. HFP/SCO needs a patch tied to one SDK build (research doc 2): our SDK is internal, version not checked.
7. Bus cost on the 5160 side: joystick poll per game frame crosses the slow bus; cache a record on the
   card (standing rule: no polling, doorbell).
8. Flash safety: every flash needs the recovery UF2 first; BT adds boot steps that can hang before the
   SCSI target is up. Keep a switch in `bluescsi.ini` to leave BT off (one feature at a time rule).
9. Sources thin: BTstack coexistence and PAN on Pico are unreported; everything in section 1's
   estimates is a guess until a library-only build is measured.
10. One owner-visible rule: card stays LEAN until asked; BT is another optional feature, not default.

## Step 1 result (2026-12-14, card, dock attached, wired network)

Image `P2H21_bt2`, `Bluetooth = 2`: radio up 1.5 s after start; free heap 150 KB, the same as with the radio off.
Found by name within 18 s: "Goodmans Metallic ENC TWS" (`42:4A:F7:86:05:92`, class 0x240404 headset) and the
owner's phone. Names need a remote name request after the search; the search reply carried none.
Not Bluetooth: after a restart with the radio off, the DaynaPORT address (.71) again took about 2.5 minutes to
answer while the 3Com (.62) answered throughout. The DaynaPORT path is slow to recover after some BlueSCSI
restarts (other restarts today: 16 s); open, worklist. Check over the 3Com agent (.62) when it happens.
Owner: search only on request, 20-30 s, from the tray; the radio stays off (`Bluetooth = 0`) until then.
Next: pairing (just-works, key in flash away from the ROM-drive area), A2DP stream from the DOCKSND path, tray.

Pairing design (owner, 2026-12-14): the Pico keeps each paired device's address, name and link key in flash
(~100 B each); the tray lists them, with Forget. Known devices are called by address, no search. The link is
made when the 5160 opens the dock sound device with the headset as output, held for a grace period after the
sound stops (setting, ~30 s), then dropped and the radio switched off until the next open (doorbell).

Stored devices and secrets (owner, 2026-12-14): paired devices are one line each (address, name, link key),
like the Wi-Fi password. Secrets live in their own file (e.g. `secrets.ini`) that the Toolbox and any network
share never list or serve, as protected system files elsewhere; `bluescsi.ini` stays shared for settings.
Secrets change only through explicit commands (set Wi-Fi, pair, forget) that write but never read back.
Today the Toolbox shares the SD root, so `bluescsi.ini` and its Wi-Fi password are readable from the 5160.

## Step 2 first result: headset plays (2026-12-14, card, dock attached)

`Bluetooth = 3`, `BluetoothDevice = 42:4A:F7:86:05:92`, `BluetoothTone = 1`. Images `P2H21_bt3`, `P2H21_bt4`.
Proven: the Pico paired (just-works, key in RAM only), connected, agreed SBC at 44.1 kHz and streamed a 441 Hz
tone the owner heard in the headset, continuously; the dock got silence meanwhile (`g_bt_audio`). No extra
hardware. Tone too loud: a quarter of full scale with no volume control.

Not usable yet; three findings for one measuring build (per-second: timer ticks, frames encoded, packets
handed over, can-send events, longest main-loop pass), first next session:
1. bt3 called the headset at 3.8 s; leaving Wi-Fi for the wire at 6.8 s while audio ran stalled the main loop;
   watchdog bus reset at 25 s, restart at 40 s (`err.txt`). The 5160 hung on its disk meanwhile.
2. bt4 called at 18.8 s, after the network settled: no stall, SCSI and the Toolbox kept working, but the
   DaynaPORT network (.71) stopped while the headset streamed; the 3Com (.62) was fine.
3. The tone was heard well after "playing" was logged.
All three suggest the Bluetooth work starving or blocking the network polling on the same core and the shared
radio bus. Status 4 (page timeout) when the headset was off: expected.

Guard added (bt4): after the watchdog restart in bt3 the Pico W check read the shared pin wrong with the radio
chip still running, and the boot ran with no network or Bluetooth. If the check fails, the radio is now powered
down (WL_ON low 100 ms) and read again, with both readings logged.
Also to do: volume (Windows device volume, AVRCP from the headset buttons); keys in the protected secrets file.

Why the dock does not suffer and the headset does: the dock's sound is converted in the USB interrupt and
needs nothing from the main loop; the headset's encoding, BTstack timers and radio polling all run in the main
loop beside SCSI and the network, over a radio bus shared with Wi-Fi. Fix to test: a lane of its own for
Bluetooth (core 1, or the radio serviced by interrupt), chosen from the measurements.

## Logs re-read (2026-12-15): the hang was ours, the "stopped network" is unproven

From `err.txt`, `lastlog2.txt` and `lastlog3.txt` on the SD card; no card run needed.

- The bt3 hang was not Bluetooth. The watchdog's stack dump, matched to the build, is `lp_open` in `usb_dock.cpp`,
  the driver for the second dock's Prolific printer port. It steps through the USB descriptor by its length byte;
  a failed USB transfer left zeros, so it never ended, and SCSI and both network routes went with it.
  `sp_open`, `uss_open` and the wired adapter's open had the same unguarded walk.
- bt4 never starved the main loop: for the 160 s the headset played, the USB interrupt rate stayed at about 2,000/s.
- "The network stops while it streams" is unproven. The headset was called at 18.8 s, before Windows was up, so the
  DaynaPORT address was never seen working first. The slow recovery seen with Bluetooth off explains it equally well.
- Nothing capped the sound owed after a stall, so a stall became lasting delay.

Build in progress (bt5), chosen by the owner's aim that the card is never lost:
- Every descriptor walk is bounded.
- With `Bluetooth` on, core 1 services the radio from its lowest interrupt (BTstack, SBC encoder, Wi-Fi receive);
  with it off the firmware runs as before. Log lines and Wi-Fi frames pass to core 0 through queues.
- The headset is called when the 5160 opens the sound device. The stream suspends 5 s after the last sound and the
  link drops after 30 s.
- A start or a stream that hangs the card leaves Bluetooth off at the next boot.
- Counters per stream: time to first packet, longest timer gap, longest wait to send, longest main-loop pass.

To test: network known good first, then play a sound with the headset on.

## bt5 on the card (2026-12-15): the card survives the headset; no sound heard yet

Image `C:\bs\P2H21_bt5.bin` (md5 986bb795), second dock attached, wired network. `Bluetooth = 3`, `BluetoothTone = 0`.
`.71` was confirmed working before any sound was played, which the 12-14 test lacked.

- Boot with Bluetooth off: normal; `.71` back 16 s after the restart. The printer port gave "control request
  unanswered for 2.5 s", as before the 12-14 hang, and this time the card carried on.
- Boot with Bluetooth on: radio on core 1, up at 3.8 s; `.71` back 39 s after the restart.
- Headset streaming about 39 s in four runs: `.71` lost 7 of 118 pings, `.62` none. No dock-only run to compare yet.
  Longest main-loop pass 40 ms, longest encoder timer gap 17 ms, encode 5.4 ms at worst, free memory 125 KB.
- Headset call to playing: 1.05, 0.32 and 1.96 s; first packet 26-36 ms after the stream starts.
- Open: the headset connects and is sent packets at the right rate but the owner heard nothing.
- Open: `WAVPLAY` never finished (killed at 60 s, twice); the second run stopped feeding after about 4 s.
- Open: the dock driver refuses 16-bit stereo at 22 kHz, the format of `Jungle Windows Start`. Sound Recorder plays to
  the first wave device (Sound Blaster) and the owner heard nothing from that either; not looked into.

Controls decided (owner, 2026-12-15):
- One output at a time, dock or headset, never both; Bluetooth is off, radio included, until turned on.
- All of it from the taskbar item: Bluetooth on/off, output, search and pair on request, paired list, Forget.
- The taskbar item covers the whole card: "BlueSCSI not found" when it is absent, "Dock: not connected" greyed out
  when there is no dock. It checks when opened, not by polling.
  Amended (owner, 2026-12-18): one icon, the network link as before, a dot for the dock (green up, amber attached
  but not up) and blue while the headset plays. Read only on change (owner: "it needs to be only changing on
  event"): the BlueSCSI marks the empty network-read reply (header byte 2 bit 20h) when network, dock or headset
  state changes, DAYNAIOS sets the tray's event (DeviceIoControl 4), and the tray reads the status once. No
  timer with today's firmware (dock status byte 55 bit 0); older firmware or DAYNAIOS keep the 30 s refresh.
- No boot-menu entry for the dock: callers report "not ready". `DOCK:` already does (`BSMON.C`
  `dock_write`); the 20 s wait is for a printer that is there and takes nothing. Not tested with no dock.
- Sound was accepted only while the dock was up; lifted 12-17 (firmware 0061).

## Dock alone against the headset (2026-12-17)

`BEEPL.WAV` (100 s, 11 kHz) to the dock, headset switched off, desktop settled first; one ping a second to both networks
for 118 s. `docs/captures/2026-12-17_dock_only_ping/`.

| Run | BlueSCSI network (`.71`) | 3Com (`.62`) |
|---|---|---|
| No sound | 0 lost, median 10 ms, worst 55 | 9 lost, median 7 ms, worst 30 |
| Dock sound | 0 lost, median 61 ms, 60 over 60 ms, worst 407 | 0 lost, median 37 ms, 33 over 60 ms, worst 379 |
| Headset (12-15) | 14 lost, 52 over 60 ms | not recorded |

- The slower replies come with sound on either network, so they are the 5160's own load, not the BlueSCSI's.
- The lost pings appear only with the headset. One run each, on different boots.
- The 3Com losing 9 with no sound is unexplained.
- With `Bluetooth = 3` and the headset off, the firmware called it four times in 100 s (about 15 s each). The dock
  played throughout.
- Owner, same day: with the dock unplugged the network fell back to Wi-Fi, and went back to the wire when it was plugged in.

## No dock, one radio for Wi-Fi and the headset (2026-12-17)

Works: 0.9 s lost of 105 s, one floor away. Figures and what did not help: `docs/captures/2026-12-17_no_dock/README.md`.

Owner's decisions, same day:
- Stereo always. Slower network while the headset plays is accepted, if stated.
- Taskbar choice: "best sound (network off)" or "sound and network"; the dock's cable gives both.
- The taskbar item shows printer, serial, sound and other USB devices as unavailable when the dock is out.
- Think of people with a BlueSCSI alone: no sound card, no dock, perhaps no network.

## Controls in the tray (2026-12-22)

Firmware 0078 (`btui3`) and `DNTRAY.EXE`: search, pair, forget, volume, playback device and a test sound, all from
the tray icon. Bluetooth switches on without a restart (radio away 1.5 s, wired network lost one ping). The headset
starts at 50% (-18 dB), never connects above 75%, and fades in over a second. The owner paired from the menu.
The link was dropped 30 s after the last sound, too soon: next section.

## Staying connected, and where sound goes without the headset (2026-12-23)

Firmware 0079-0082 (`btui7`), `DOCKSND.DRV` and `DNTRAY.EXE` of the same day.

Owner's rules:
- Headset chosen but off: the installed sound card, then the dock if there is no card. The tick shows the real device.
- Connected means connected. Only Wi-Fi shares the radio, so only there, after 5 quiet minutes, the tray asks: stay
  connected, or disconnect until the next sound. "Don't ask me again" keeps that answer; the Bluetooth menu undoes it.

How: dock and headset are one Windows device, so `DOCKSND.DRV` declines to open while the chosen headset is away and
another wave device exists. Windows 95's Sound Mapper then uses that one ("use preferred devices only" is off).

| Card test, 12-23, headset off | Result |
|---|---|
| Start-up of 12-23 on `btui3` | First sound at 161 s called the headset, no answer 5 s later: why it reached the dock |
| Headset called after power-up | At 13 s, known to be away at 18 s |
| Open our device directly | Refused, error 6 |
| Play on the device Windows prefers | Sound Blaster: 11,530 of 11,530 bytes, nothing reached the BlueSCSI |
| Same with the dock chosen (control, twice) | Reached the BlueSCSI |
| Tray tick | On the Sound Blaster, headset "(not answering)" |
| Question window, tick box and "Stay connected" | `BluetoothQuiet=1` saved (window shown by a test build) |

Not tested: anything with the headset on; a PC with no sound card. A sound already playing does not move.

## After the listening tests: the build of 2026-12-23 afternoon (`btui11`)

Firmware 0083-0087, `DOCKSND.DRV`, `DOCKSND.VXD` and `DNTRAY.EXE` of the same afternoon. Owner's decisions, 12-23:

- **The installed sound card plays until the headset can.** A headset plays nothing for 8-9 s after connecting, so it
  counts as away until 9 s have passed; a sound that went elsewhere has it called for the next one. On a PC with no
  sound card everything still goes to the headset.
- **No question after 5 minutes, no `BluetoothQuiet`.** A connected headset stays connected; "Disconnect until the
  next sound" stays in the menu.
- **Shared radio said plainly.** While Wi-Fi and the headset share it, the Bluetooth menu shows "Sharing the radio
  with Wi-Fi: sound may skip during downloads".
- **Signal** in the menu and the hover text (good, weak, very weak), sent only on a change. The words' limits (-70, -80)
  are not calibrated: a floor away the chip reported -16 to -28, so its scale may not be dBm.
- **A search does not leave the radio on.** If only the search switched it on, it goes off when nothing was found, or
  60 s after devices were found and none was paired.

A radio stall is caught up for 200 ms, was 60 ms: what was thrown away was never made up, so each stall ate into the
headset's own reserve (0.2 s lost in the 13 s start-up sound, heard as tiny gaps). To be heard again.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 Bluetooth and sound controls in the tray (owner, 12-15)** - Bluetooth off until turned on, radio included (owner 12-20: never on at start-up unless the tray asked; the card set to `Bluetooth=0` 12-20); dock or headset, never both; search, pair, Forget; "BlueSCSI not found" and "Dock: not connected" states, checked on opening; printer, serial, sound and other USB shown unavailable with no dock; choice of best sound (network off) or both (owner, 12-17). Owner 12-20: one "Select sound device" choice (named so 12-23) in the tray - Sound Blaster (or any installed card), dock, headset - set as the Sound Mapper preferred device, with fall-back to the Sound Blaster when the headset or dock goes away; a device turned off in the tray costs nothing: `DOCKSND.VXD` and `DOCKCOM.VXD` are already dynamic (VXDLDR), so load on first open and unload on close or off, and the Pico frees that device's pool (docs/bluescsi_ram_plan.md, round 4). For the whole tray (owner 12-20): one small program, no timers, state read when the menu opens or the firmware reports a change, each feature loaded only while used, the menu shows only what is attached. Owed: one tray Wi-Fi join with a typed key, and the bars with Wi-Fi not connected (docs/captures/2026-12-20_wifi_join/). -> docs/bluetooth_plan.md
- **#50 Bluetooth on the BlueSCSI (owner, 12-06/12-07)** - headset plays Win95 sound with the dock (12-15) and without it, sharing the radio with Wi-Fi (12-17, 0.9 s lost of 105 s upstairs). Next: real stereo material, no Wi-Fi configured; then gamepad, tethering, mic. -> docs/bluetooth_plan.md
