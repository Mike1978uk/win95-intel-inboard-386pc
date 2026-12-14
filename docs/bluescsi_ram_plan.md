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
