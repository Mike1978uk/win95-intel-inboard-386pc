# BlueSCSI RAM: where it goes and how to get it back (2026-12-14)

Why: the owner wants RAM back on the Pico 2 W (520 KB) for TLS, the browser and Bluetooth. Free heap is 52,776 B in the Bluetooth build (`P2H21_bt1`). Each secure connection (`tls_up`) mallocs about 23 KB, two are allowed, plus root certificates from `cacerts.pem`.

Measured with `arm-none-eabi-nm` on `C:\bs\P2H21bt\BlueSCSI_Pico_2_DaynaPORT.elf`: `.bss` 415,520 B; `.data` 53,652 B, of which 50,253 B is code copied into RAM (441 functions); heap 52,776 B.

## Candidates

| What | Size now | Idea | Est. gain | Risk / measure first |
|---|---|---|---|---|
| DaynaPORT receive queue (`scsiNetworkInboundQueue`) | 97,410 B = 64 frames x 1,520 (raised 20 -> 64 in `9b6bb661` "deeper queue") | 16 frames. The 5160 runs an 8 KB TCP window (32 KB hung Windows), so few frames are in flight | ~73 KB | Queue high-water mark and the dropped-frame counter during a download and a broadcast-heavy period |
| Two TLS engines | `tls_contexts` 24,336 B (upstream `tls.c`, host-side TLS commands via `scsiTLSCommand`); our proxy's `tls_up` mallocs its own | One shared pool, or drop upstream's if the 5160 never sends those commands | ~24 KB | Does anything on the 5160 use `scsiTLSCommand`? |
| Code copied into RAM | 50 KB; includes `amigaWifiCommand` (Amiga Wi-Fi, unused here), `scsiTLSCommand`, `doModeSense` (2.9 KB), `scsiNetworkCommand` | Only the SCSI fast path needs RAM speed: move cold code to flash | 20-30 KB | SCSI read KB/s and DaynaPORT KB/s unchanged |
| Dock buffers (one dock device at a time, owner's rule) | Sound ring `s_sring` 16,384; MCT serial receive `s_mct_rring` 16,384; WCH serial `s_wch_rring` 4,096; printer `s_pring` 4,096; `s_work` 8,192; `s_tx` 6,176; `s_conv` 2,728 | One shared pool for the active device; sound later shared with the Bluetooth headset (dock and headset never play together) | ~24 KB+ | Which can be live together (sound + printer?) |
| Log buffer (`g_logbuffer`) | 16,385 B | 4 KB | 12 KB | Less log kept before an SD write or after a crash |
| Core 1 TLS stack (`g_core1_tls_stack`) | 12,288 B | Paint the stack, read the high-water mark, then size it | 4-6 KB | Stack overflow if cut too far |
| Network stack and proxy: lwIP `memp_memory_PBUF_POOL_base` 24,515; lwIP heap `ram_heap` 16,403; proxy `sessions` 17,056; USB Ethernet receive `rx_buf` 12,112 | 70,086 B | Size from high-water marks. Wired and Wi-Fi buffers could share: Wi-Fi is left while the wire has link | 10-20 KB | High-water marks under load |
| SCSI transfer buffer in `scsiDev` | 66,116 B (8 x 8,192) | Last resort: it sets disk speed | - | Disk KB/s |

Estimated total if all land: about 160 KB, roughly four times the 52 KB free now.

## Method

- Measure before cutting: one build that only adds high-water marks (queue depth, each ring's peak, stack paint, free heap) and logs them.
- Then one change per build, checked on the card with SCSI and network rates against the baseline.
- Assembly language is not the lever on the Pico. Its code runs from flash; RAM holds buffers and the code deliberately copied into RAM. Placement matters, not instruction count.

## CPU time: the same retro (owner, 2026-12-14)

Freed RAM is not faster by itself; what it buys can be (wider TCP windows for the Pico's own traffic, two TLS
connections at once, more SD read-ahead). Moving code from RAM to flash costs speed on a cache miss, so only cold
code moves; SCSI and network rates on the card decide. Speed found directly comes from CPU time, shared with SCSI:
byte-at-a-time copy loops, polls with nothing to do, work done twice. Count before changing, as for RAM.

## Round 1 results, measured on the 5160 (2026-12-14)

Peaks from a 2 MB copy to the 5160 (100 KB/s) and the test scale through the dock, logged by `ram_peaks.cpp`:
network queue 13 frames of 64; sound ring full (it fills whatever it has); serial and printer unused; no TLS ran.

| Change | Freed |
|---|---|
| Network queue 64 -> 24 frames | 61 KB |
| Upstream TLS context allocated on first TLS command, not at boot (still enabled) | 24 KB |
| Dock serial receive 16 -> 4 KB | 12 KB |
| Dock sound ring 16 -> 8 KB (also halves the delay to ~0.7 s at 11 kHz) | 8 KB |
| Log buffer 16 -> 8 KB | 8 KB |

Free heap at boot 53 KB -> 165 KB; after start-up 37 KB -> 151 KB. 2 MB copy 101 KB/s (was 100), intact;
sound heard clean. Images `P2H21_ram1` (cuts), `P2H21_ram2` (+ routine log lines behind `Debug = 1`).

Logging (owner): proven features log nothing routine. Default is boot lines, devices and faults; counters,
summaries and the peaks line need `Debug = 1`. Idle, the BlueSCSI no longer writes its SD card.

Open: during the 2 MB copy the dock sent 92-97% of its sound packets (0 failed); not known whether the
earlier image did the same. A/B with sound playing during a copy, owner listening.
Open: 14 KB is allocated in the first 3 s of boot (likely `cacerts.pem`); look before the browser work.
Not yet measured: core 1 TLS stack and lwIP pools need a session with secure connections.
Budget (work-list scan): Pico items planned total 110-140 KB with buffer sharing; LRDP sends window records
(~1 KB a desktop), no pixels, so no encoder on the Pico.

## Round 2: idle means idle (owner, 2026-12-14)

Same rule as the 5160: what is not in use takes no USB time, CPU or SD writes, because idle work is contention
for something else. Candidates, counted before changing:
- The dock's sound stream sends a packet every ms, silence included: stop it after a few seconds of quiet,
  restart on the next 1C 48 or 1C 47. May explain the dip in sound packets during network load.
- Serial and printer adapters are polled while no program has COM2 or the printer open: poll only when opened.
- Any fixed-schedule timer that wakes to find nothing to do.

## Round 3: code in RAM (2026-12-20, firmware 0073, build `cold1`)

Measured with `arm-none-eabi-size` on `bc1` (0068-0072): `.data` 57,468 B, of which ~48 KB is code placed in RAM by
upstream's RP2350 linker template (every `.cpp` object, SCSI2SD, SdFat, minIni, CUEParser); heap 151,344 B.

- Upstream's "keep TLS code in flash" rule names `*tls.c.o`; a Windows build makes `tls.c.obj`, so it matched nothing
  and TLS code sat in RAM. `*tls.c.o*` matches both: **+5.5 KB heap on every Windows-built RP2350 board** (upstreamable).
- `BLUESCSI_COLD_IN_FLASH` (CMake option, default OFF so other hosts keep upstream placement): settings parser,
  CUE sheets, Amiga Wi-Fi, long file names, mode pages, inquiry, diagnostics, geometry, SPI-mode SD driver stay in
  flash. With it: `.data` 34,540 B, **heap 174,272 B (+22.9 KB on `bc1`)**.
- On the card 12-20: network and BlueSCSI-disk rates unchanged (`docs/captures/2026-12-20_cold1/`). Runtime free heap
  (peaks line, `Debug = 1`) not yet read.
- Upstream shape (owner, 12-20): placement is fixed at build time, so it is a build option, not a `bluescsi.ini`
  setting; run-time defaults for slow PC hosts could become a `System=PC` preset beside upstream's Mac, X68000, NeXT.


## Round 4 candidates: memory shared by things that never run together (owner, 12-20)

Round 1 cut sizes; nothing yet shares. Static buffers on `cold1`, grouped by the rule that keeps them apart:

- **One dock device at a time** (owner's rule): sound ring `s_sring` 8 KB; serial `s_mct_rring` 4 KB (MCT and
  PL2303 already share it) and `s_wch_rring` 4 KB; printer `s_pring` 4 KB + `s_work` 8 KB. One 12 KB pool for the
  active device: ~16 KB. Precondition: the firmware enforces the rule, not only the tray.
  12-24: dropped as one pool. Sound, printer and serial are used together on the Targus dock (sound during a
  page). Only `s_work` moved: with the converter's other buffers, 12 KB, held while a page is converted (0091).
- **Browser only while used**: proxy `sessions` 17 KB, `rx_buf` 12 KB, `copybuf` 5.8 KB, `frame` 1.5 KB, core 1 TLS
  stack 12 KB = ~48 KB taken at first proxy use and given back after an idle minute, as one block (no fragmentation).
- **One parallel-port mode at a time** (owner, 12-20): printer (SPP), or a device in EPP or ECP (Zip, LS-120,
  webcam) once the dock's parallel chip can do it: each mode's buffers come from the same pool as the printer's
  `s_pring` + `s_work`, chosen by the mode in `bluescsi.ini`, so a faster mode adds code, not RAM.
- **Headset or dock sound, never both**: the headset should play from `s_sring`, not a buffer of its own; check.
- Wired or Wi-Fi: little to share; the CYW43 driver's buffers are small, and the wired chip shares the dock with sound.

## Idle means idle for USB (owner, 2026-12-27)

No on/off switch: with nothing on the port the USB code only looks whether something has been plugged in, on the Pico; the 5160 is not asked anything.
Memory does not follow that rule yet. Build `replug4`: fixed RAM (`.bss`) 300,520 B, of which about 38 KB is dock buffers held with no dock there:

| Buffer | Bytes | Idea |
|---|---|---|
| The Pico's own network receive `rx_buf` (`proxy_lwip.c`; not the USB adapter's, as first written here) | 12,112 | with the browser's buffers: take at first use, give back after an idle minute |
| Serial receive `s_mct_rring`, `s_wch_rring` | 4,096 each | one, taken by the chip that is there |
| Printer `s_pring` | 4,096 | take while a document prints |
| Wired send and receive `s_tx`, `s_rx` | 8,224 | with the device |
| `s_lq` (Bluetooth log), `s_buf` (USB host log) | 4,224 | not dock buffers: left |
| Wired self-test `s_wt` | 1,536 | test only: out of the normal build |

The sound buffer (32 KB) is taken at the first sound but never given back. Watch: buffers taken and freed at each plug must not break the heap into
pieces, so take the dock's as one block. Same rule for USB storage from its first line: nothing held with no card in.

**Built 12-28, `lean1` (not yet flashed):** wired buffers, both serial rings and the print ring are held only with their device or a job; the sound
buffer goes back after a minute without sound. Fixed RAM 300,536 -> 275,456 B (-25,080), and 32 KB more while no sound plays. Wired buffers are
freed from the poll after a detach, because TinyUSB calls a driver's close before it stops the endpoints. The browser's share is the next build.

**Built 12-28, `lean2` (on the card since 12-29 as part of `stick7`, replaces `lean1`):** the browser's sessions and copy buffer (22.9 KB and more) are taken at the first
browser connection and given back after 30 s with none open and no name look-up outstanding. Fixed RAM 275,456 -> 250,088 B: 50,448 B less than
`replug7`. The 12 KB receive queue stays: it is filled inside the radio's callback, where memory cannot be taken, and the clock needs it too.


**Review at every release:** `fw_build.ps1` prints the fixed RAM and the change since the build before (`C:\bs\ram_by_build.txt`); growth needs a reason
in the patch's README line. A full review of the firmware after each batch of features.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **BlueSCSI RAM tightening (owner, 12-14)** *local* - get back ~160 KB for TLS, browser, Bluetooth. 12-20 (0073, `cold1`): upstream TLS-in-flash rule fixed for Windows builds (+5.5 KB, upstreamable), start-up and rare-command code kept in flash behind `BLUESCSI_COLD_IN_FLASH` (off upstream): heap 151 -> 174 KB, on the card with network and disk rates unchanged (docs/captures/2026-12-20_cold1/). 12-24 (0091, `mem1`, on the card): the print converter's 12 KB is taken only while it converts. Not pooled: dock sound, printer and serial, which do run together. 12-28: dock, sound and browser buffers held only while used, 50 KB less fixed RAM (`lean2`, built; next: flash and test). Fixed RAM printed at every build. -> docs/bluescsi_ram_plan.md
