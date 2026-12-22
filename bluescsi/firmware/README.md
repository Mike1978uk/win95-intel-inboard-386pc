# BlueSCSI firmware patches

Our changes to [BlueSCSI-v2](https://github.com/BlueSCSI/BlueSCSI-v2) for the 5160's DaynaPORT, Wi-Fi and
hosted LUNs. Target `Pico_2_DaynaPORT` (Pico 2 W).

Apply in order to upstream `main` at `14cf3498`:

1. `git am 0001-*.patch ... 0009-*.patch`
2. `git merge 22c061d2` - jcs's TLS device, [BlueSCSI-v2#464](https://github.com/BlueSCSI/BlueSCSI-v2/pull/464).
   `CMakeLists.txt` and `network.c` conflict; `git apply merge-464-resolution.patch`, then `git add` and commit.
3. `git am 0010-*.patch ... 0042-*.patch`

Through 0015 the result is identical to the tree `BlueSCSI_Pico_2_DaynaPORT_wifi_tls.bin` was built from
(checked 2026-12-07). 0016 adds the browser proxy's lwIP address and 0018 a plain HTTP proxy on it (`docs/browser_design_2026_12_06.md`,
phases 1 and 2); 0017 retries the first refused Wi-Fi key. 0019 gives the BlueSCSI internet time and offers it to the host as
Toolbox DDh "TIME", an RTC for PCs without one (`TBGET ha t -time`, `-settime`). 0020 lets the proxy fetch `https://` pages
(`http://172.31.86.1:8080/https://host/path`), checked against `cacerts.pem` on the SD root (`cacerts.pem` here). `BlueSCSI_Pico_2_DaynaPORT_proxy.bin` is built
from 0001-0020. The 5160 now runs a USB host build of 0001-0023 (`P2H_cam1`, logging fix of 0023 not yet flashed).
USB host builds (`-DBLUESCSI_USB_HOST=ON`, 0009) also need `tinyusb-hub-descriptor-wvalue.patch` applied to the
Pico SDK's `lib/tinyusb` (`patch -p1`): TinyUSB 0.17 asks a hub for its descriptor with wValue 0, and the
Targus dock's Cypress hub (04B4:6560) refuses it; 0x2900 is the value USB 2.0 11.24.2.5 specifies, so hubs that
accepted 0 accept it too. 0021 adds `-DBLUESCSI_USB_DEBUG=ON`, TinyUSB's own enumeration messages in `log.txt`.
0022 caps `log.txt` at 1 MB (the older part goes to `log1.txt`), so a chatty build cannot fill the card and stall SCSI.
0023 raises TinyUSB's enumeration buffer to 1024 bytes, so devices with long descriptors (webcams) enumerate, and logs
UVC frame sizes.
0024 sends frames for one LAN device straight to it (ARP), not via the gateway: the router would not hairpin.
0025 prints: `PRINT.PWG` on the SD root goes to `Printer=` in `[Print]` of `bluescsi.ini` over IPPS (the
printer's self-signed certificate is accepted, for that connection only), then becomes `PRINTED.PWG` or `FAILED.PWG`.
0026 allows three USB hubs (the Targus dock chains three). 0027 adds an ADM8515 USB Ethernet driver, receive only.
0028 carries DaynaPORT traffic over it, Wi-Fi left while the wire has link. 0029 builds on TinyUSB 0.21, 0030 fixes
the received frame length, 0031 adds a wired self-test (`WiredTestIP=`): `../../docs/adm8515_boot_hang_2026_12_08.md`.
0032 converts `PRINT.PCL` (DeskJet 500C PCL3) to PWG raster on the card, 360 dpi, in 1 KB slices between SCSI commands. 0033 runs the print poll while the bus phase is BUS_BUSY, where it rests between commands on the 5160. 0034 ignores `.pcl` and `.pwg` when scanning images (names starting "PR" had registered LaserWriter devices at free SCSI IDs). 0035 ends a combined PCL command at the next ESC: the 500C driver chains text rows as `*b#w...#w`, and text pages were garbled. 0036 runs the proxy poll on the wired path too: without it the Pico's own traffic (ARP, IPP, proxy) stopped while the dock had link. 0037 sets flag 0x80 in the Wi-Fi info reply (1C 04) while the wired adapter has the link, for the tray's link icon. 0038 makes a full wired send queue wait for USB (20 ms at most) instead of dropping frames: 1 MB 5160 to PC over the dock went from 61-68 to 122-127 KB/s on the card, 2026-12-11. 0039 drives the dock's serial and parallel ports, 0040 retries USB enumeration and keeps three boots' logs, 0041 queues print data to the parallel port, and 0042 aborts a dock control request left unanswered for 3 s (a paper-out had frozen printing) and reports paper out and printer error: `../../docs/captures/2026-12-13_dockdos_card/README.md`. 0043 reads the dock serial port's data endpoint as bulk, with a 16 KB receive ring, sets the dock event (bit 40h of byte 2) in an empty, non-armed READ reply and rings the doorbell, logs one line per serial burst and timestamps every log line: `../../docs/captures/2026-12-13_dockcom_card/README.md`.

How 0043 was found: a 512-byte burst into the 5160 had 13 (Windows) and 25 (DOS) wrong bytes, each equal to the stream 64 bytes earlier, one USB packet back. Two independent 5160 drivers failed alike, so the fault was in the BlueSCSI's USB receive on the interrupt endpoint, not the 5160. Bulk through EPX removed it. Bursts over about 1 KB still lose bytes between the U232 and the Pico (open).
TinyUSB 0.21.0 (bulk on the RP2350's EPX, eight times the 0.18 rate): clone tag `0.21.0`, apply
`tinyusb-0.21-hub-and-epx-nak.patch` (hub descriptor, stop-on-NAK for bulk IN, single-buffered host OUT) and
configure with `-DPICO_TINYUSB_PATH=<clone>`; the two older TinyUSB patches are for 0.18 only.
`tinyusb-0.21-rp2-abort-xfer.patch` (after the two 0.21 patches) implements `hcd_edpt_abort_xfer` on the RP2350, which 0042 uses to drop a control request a device NAKs forever.
`tinyusb-0.21-rp2-iso-repeat.patch` (after the 0.21 patches) lets one isochronous OUT endpoint be re-armed from the interrupt; 0046 needs it.
USB host builds also need `tinyusb-defer-attach-while-control-busy.patch` in `lib/tinyusb`: without it a device that
attaches while a class driver holds the control pipe leaves TinyUSB's enumeration stuck, and later devices never enumerate.
`BlueSCSI_Pico_2_DaynaPORT_hostedluns.uf2` is the older 0001-only build described in `../REPORT.md`.
`tinyusb-0.21-rp2-all-2026-12-14.patch` is the whole TinyUSB 0.21.0 tree as built on 12-14 (`git apply` on a clean `0.21.0` clone): it contains every `tinyusb-0.21-*` patch above plus the control watchdog, the per-frame NAK mask, the data-sequence and interrupt-slot guards and the sound refill hook. Use it instead of stacking the separate patches. Then `tinyusb-0.21-rp2-bounded-stop.patch` (12-17): a bounded wait for the controller to stop, DATA0/1 kept when a bulk OUT is withdrawn or fails, queued transfers restarted after a failure.
0051 adds the ACP45EUZ's PL2303 serial and PL2305 printer drivers, USB guards in place of halts, and sound from the 5160 (`DockSound = 1` in `bluescsi.ini`; 1Ch 48h format, 47h data). The serial loop test is gone for good.
0052 plays the last sample of a sound and counts only packets where sound ran dry (`wav2`, on the card 12-14).
0053: free 113 KB of RAM (buffers sized from measured peaks), routine logs behind Debug, Bluetooth radio step 1 (off by default)
0054: Bluetooth search names the devices it finds (radio found the owner's headset and phone by name)
0055: Bluetooth headset playback (Bluetooth = 3, heard on the card; network stops while streaming, open) and a guard for the Pico W check after a watchdog restart
0056: Bluetooth runs on core 1, so SCSI and the wired network carry on while the headset plays; the headset is called when the 5160 opens the sound device and dropped 30 s after the last sound; remote control (AVRCP); USB descriptor walks bounded (a bad reply hung the card in the dock printer driver)
0057: each LUN keeps its own removable images, `Img0-9` and `BlockSize` (faults listed in `../../docs/bluescsi_scsi_review_2026_12_17.md`)
0058: `-DBLUESCSI_SCSI_TIMING=ON` counts where SCSI command time goes, read with `DNTEST time`. Build `time1` (md5 0380d3d3) has 0057-0058; on the card 2026-12-17
0059: printing through the ACP45EUZ dock: the printer port's setting is selected, refused packets and failed reads are retried with pauses, failing Ethernet reads move traffic to Wi-Fi. Needs `tinyusb-0.21-rp2-bounded-stop.patch`. (`../../docs/captures/2026-12-17_print_freeze/README.md`)
0060: a print packet withdrawn from a busy printer keeps its place and is never sent twice. Build `usbfix4` (md5 19f8a289) has 0059-0060, on the card 2026-12-17
0061: headset without the dock: Wi-Fi gives way while it plays; sound with no output plays to nothing instead of never ending; volume. Build `snd7` (md5 784d13c2) is this source. `snd6` (58b126a1) still had a test switch, and the dock stayed silent with it: do not use (`../../docs/captures/2026-12-17_no_dock/README.md`, `../../docs/captures/2026-12-18_dock_back/README.md`)
0062: a dock printer, serial or sound chip whose set-up never started or failed at power-up is set up again (printer and sound up to 4 tries, then left alone); the printer's was lost once among USB errors
0063: the headset is called only while the dock's sound chip is not up. Build `dock1` (md5 57f7c5ab) has 0062-0063, on the card 2026-12-18 (`../../docs/captures/2026-12-18_dock_back/README.md`)
0064: the tray reads the BlueSCSI only on change: network, dock or headset state changing marks the next empty network-read reply (header byte 2 bit 20h); dock status adds attached-but-not-up bits and says the firmware reports changes (byte 55 bit 0). Build `dock4` (md5 abe296c3) is this source, on the card 2026-12-18 (`../../docs/captures/2026-12-18_dock_back/README.md`)
0065: a dock left powered through a BlueSCSI restart can keep only its network chip: once USB is quiet, a full-speed device on a hub port with nothing started resets the dock (host-side unplug and replug), 2 tries until a real unplug of 3 s or more; low-speed ports are skipped. Build `dock8` (md5 5980703a) is this source, on the card 2026-12-19; the reset ran on the 2026-12-19 `set1` flash and brought all four chips back
0066: `bluescsi.ini` holds the Wi-Fi password, and the Toolbox share is reachable from the host: the Toolbox no longer lists, fetches, writes or deletes it; DaynaPORT vendor commands 1Ch 50h (read, secrets as `[set]`) and 51h (one setting from a fixed list, CDB[2] bit 0 restarts); a password the host joins with is saved once it connects. Build `set1` (md5 f3a5e461), on the card 2026-12-19 (`../../docs/bluescsi_secrets_file.md`)
0067: a host's join counts only once its link has held 10 s (an access point let a wrong key in on the old session for a second, and `set1` saved it); a refusal ends the host's join at once and the saved network is rejoined straight away; the retry after a refusal uses the firmware's own copy of the name and key (it used the host's request after it was gone); the saved key refused twice running is reported (info flag 40h) so the tray can ask for a new one. Build `set3` (md5 912d8f5b), on the card 2026-12-19
0068: a host's Wi-Fi join could be undone by the disassociation from the network it left (the driver clears its join state when that event arrives after the new join started), and the reconnect then used the saved key: until the host's join has a result only its key is tried, up to 3 starts; a link coming up cancels a pending refusal retry; info state bit 7 is link up (the driver reads "joined" from the start of a join, so the tray drew full bars with no link); the signal is no longer re-read every 5 s. Build `join2` (md5 fa40b9f9) has 0068-0070, on the card 2026-12-20 (`../../docs/captures/2026-12-20_wifi_join/README.md`)
0069: the network chip's "receiving" line prints the address programmed into it, not the one it held before
0070: a device one of our dock drivers is for counts as started only once that driver holds it, so the 0065 reset also covers a configured device no driver took (the printer port, 12-20); a printer endpoint that will not open is logged
0071: the wired dock chips pass multicast to the 5160 only after it registers an address (DaynaPORT 0Dh), as the Wi-Fi chip does; they were set to all multicast, which cost the idle 5160 about 3% on a home network. Build `mc1` (md5 7f8a508d) has 0068-0071, on the card 2026-12-20 (`../../docs/captures/2026-12-20_idle_cost/README.md`)
0072: a broadcast reaches the 5160 only if it is about it: ARP for or from its address, DHCP replies, NetBIOS for names it registered; address and names learned from its own frames, everything passes until the address is known. Idle 5160 on the wire 12,206 loop passes per 10 s, 11,794 before 0071. Build `bc1` (md5 81919898) has 0068-0072, on the card 2026-12-20
0073: upstream's RP2350 linker rule that keeps TLS code in flash named `*tls.c.o`, which a Windows build (`.obj`) never matched, so TLS code sat in RAM: fixed for both (+5.5 KB heap). Option `BLUESCSI_COLD_IN_FLASH` (default OFF, so other hosts keep upstream placement) keeps start-up and rare-command code in flash: heap 151 -> 174 KB, network and disk rates unchanged on the card. Build `cold1` (md5 78068099), on the card 2026-12-20 (`../../docs/captures/2026-12-20_cold1/README.md`)
0074: optional `BLUESCSI_BUILD_NAME` appends ` build <name>` to the FW Version line (`fw_build.ps1` sets it), so a log names the image even when two builds share a build time; empty keeps upstream's line
0075: `Wired` and `WiFi` in `bluescsi.ini` (both default 1, so upstream behaviour is unchanged) switch each link off; set from the host (1Ch 51h) they apply at once, and the Wi-Fi info reply reports them (0x10, 0x20) and whether a wired adapter is attached (0x08). Wired wins while it has link; Wi-Fi left on is the failover (card, build `sw2`, 12-20).
0076: the proxy also takes a proxy-aware client's `GET https://host/path` and fetches it over TLS, so a browser with no TLS of its own (MicroWeb+) gets secure pages; the `/https://` prefix and `http://` forms are unchanged (card, build `sw3`, 12-21, `tools/rawget/`).
0078: Bluetooth headset run from the host (1Ch 52h/53h): search, pair, forget, choose; `Bluetooth`, `SoundOut` and `HeadsetVolume` apply without a restart. Keys stay on the SD card, masked from the host. A headset starts at 50%, connects at 75% at most and fades in; one that does not answer is called once, not for ever (card, build `btui3`, 12-22)
