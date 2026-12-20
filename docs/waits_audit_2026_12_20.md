# Waits audit, 2026-12-20

Every fixed wait, delay, poll interval and timeout in our code, for the owner's Opus session to
decide which to shorten or remove. Listing only: no verdicts, no code changed.

Costs used (corrected, `docs/captures/2026-12-20_iochrdy/README.md`): I/O byte 2.750 us, word
3.832 us, dword 5.966 us. Loop pass on the card ~100 ns (memory note). "Doubled" below means a figure
made from the old mode-3 PIT reading (5.695, 5.55, 7.64, 3.819 us and the like).

Not covered: `drivers/imation_ls120*` (retired), `xtide_cdrom/xtidecd.asm` (third-party patacd,
unaltered: BIOS-tick timeouts 2/5/30 s, `Wait400ns_ibm` = 3 reads of port 61h), `winlist/spin.c` and
`shot.c` (measurement tools), `dntest.c`, `comtest.c`, `wavplay.c` test sleeps. DNTRAY's source is
`drivers/daynaport/dntray.c`. The firmware tree `C:\bs\src` has no `src\proxy` under `src\src`; the
files are at `C:\bs\src\src\proxy\`.

## 1. Normal-path waits, ranked by how often they run

| # | Where | Waits for | Size | Sized from | Doubled? |
|---|---|---|---|---|---|
| 1 | `mach8_display/src/m8hw.c:146` `m8_fifo_need`; `blt.asm:255` `fill_wait`; `pixel.asm:216` `room_wait`; `spans.asm:199`/`:426` `drain` | Mach8 FIFO entries free, before a draw that needs room | Poll `EXT_FIFO_STATUS` word reads (3.83 us each); give up at 60000 (C) or 65536 (asm bx wrap) polls = ~0.23-0.25 s | Hardware state; limit comment says "~0.4 s on the 5160" | Limit comment yes (0.4 s / 60000 = 6.7 us a poll, near the doubled 7.64). Real ~0.23 s |
| 2 | `m8hw.c:286` `m8_hw_wait_idle` | FIFO empty and GE_BUSY clear, after most calls that read back or switch state | Two word reads per pass, 60000 passes = ~0.46 s limit | Same | Same |
| 3 | `m8feed/src/M8FEED.ASM:350` `Set_Global_Time_Out` | Next top-up of the Mach8 FIFO while a 3D frame queue is non-empty | 1 ms timer, re-armed every tick until the queue empties; header says each tick empties the CPU cache | Design (engine has no DMA or interrupt) | No |
| 4 | `xtide_mpd/src/XTIDETR.ASM:140,1147` `XT_RD_FIRST_WAIT` | Drive's first DRQ after a READ | 1000 passes = ~100 us, silent (no bus) | `docs/captures/2026-10-10_xtlat/`: 40-54 polls "232-313 us" at ~5.8 us a poll | Yes. Real poll ~2.9 us, so real latency ~116-157 us; 100 us is still under it |
| 5 | `XTIDETR.ASM:142,1191` `XT_WR_FIRST_WAIT` | First DRQ after a WRITE | 7000 passes = ~700 us, silent | xtlat: 0.8-3.3 ms at 5.8 us a poll | Yes. Real shortest ~0.4 ms, so 700 us now overshoots it by ~0.3 ms |
| 6 | `XTIDETR.ASM:143,1212` `XT_COMMIT_WAIT` | Commit start after the last sector of every write | 7000 passes = ~700 us, silent, then polls | xtlat: "fastest commit 0.8 ms" (doubled; real ~0.4 ms); typical commit "~110 ms" real ~55 ms | Yes |
| 7 | `XTIDETR.ASM:132,486,543,1222` `XT_POLL_DELAY` | Pacing between status reads once the fast window is spent, and between commit polls | 256 passes = ~26 us plus one read: ~29 us a poll | Comment says "~31 us" (5.55 us read) | Yes, slightly: ~29 us real |
| 8 | `XTIDETR.ASM:131,471,519` `XT_POLL_FAST` | Flat-out status reads before pacing starts | 32 reads, ~93 us real | Comment: "32 x 5.55 us = 178 us" | Yes |
| 9 | `t130b_mpd/src/t130x.c:145-158` `waitv`, used by `pio` (`:217,:224`), `run` (`:451`), `select` (`:336,:352`) | REQ/BSY/phase changes, per byte of every command, message and status | 64 flat reads (~176 us), then a read plus `ScsiPortStallExecution(10)` a poll, ~13 us; limit = SRB timeout or 10 s (`:441`) | Comment `:143`: "a read costs 5.5 us" | Comment yes |
| 10 | `t130x.c:168-180` `block_ready` | Host buffer ready, per 128-byte block of every data transfer | 64 flat reads, then 10 us stall a poll; limit `us/10+64` polls | Same | Same |
| 11 | `t130x.c:340,346,350` | Arbitration/select settle, every command | Stalls 3, 2, 2 us | SCSI spec (2.4 us arbitration delay) | No |
| 12 | `t130x.c:253` | 53C80 accessible after a read-block run, per data-in command | Up to 10 ms; returns at once when ready | Guess | No |
| 13 | `t130b_aspi/T130ASPI.ASM:579` `twait` | Same waits as 9, DOS ASPI | 64 reads, then PIT-timed polls, each poll adds port 61h and 40h reads; limits 250 ms / 2 s / 1 ms (`:726`) / 10 ms (`:953`) | `TICKS_PER_MS 2386` assumes PIT mode 3 (`:68`) | Correct only while the PIT stays in mode 3; mode 2 halves the count rate and doubles every limit |
| 14 | `drivers/dockdos/DOCKDOS.ASM:429` `next_tick` | Next BIOS tick (55 ms) between dock status polls while the print queue has no room, inside the timer interrupt | 55 ms a poll; flush gives up at 546 polls (~30 s), `tf_poll` 91 (~5 s) | Comment | No |
| 15 | `dockdos/DOCKWAV.ASM:146,371` `tick` | Next BIOS tick when the dock refuses a sound block | 55 ms a retry, 200 tries (~11 s); then 54 ticks (~3 s) drain | Comment | No |
| 16 | `docksnd/DOCKSND.ASM:67` `WAIT_MS`, `:68` `DRAIN_MS` | Dock buffer full: ask again; ring empty but still playing | 50 ms (status command each time), 200 ms | Guess | No |
| 17 | `bsmon/BSMON.C:311-328` | Dock printer queue room, per 512-byte block | `Sleep(100)` between room checks (a dock command each); `Sleep(500)` once on a failed check; 20 s with no room asks the user (`:31`) | Guess | No |
| 18 | `bsmon/BSMON.C:126` | Each print SRB's completion | `Sleep(10)` loop, 5 s cap | Guess | No |
| 19 | firmware `usb_dock.cpp:892,958,1402,1416` and `lp_status` (50 ms) | Parallel printer between packets (16-byte packets in FIFO mode, `LP_PKT` in class mode) | Wait 5 ms when a request cannot queue; 10 ms when the FIFO is not empty; 50 ms when the printer is not ready; 100 ms then 1 s after refused packets | Guess | No |
| 20 | `usb_dock.cpp:170-182` `wait_for` | A dock register or line write finishing, called from a 5160 command | Busy loop on `tuh_task`, up to 200 ms (`:1545,1618,1627`); blocks the firmware loop | Guess | No |
| 21 | `usb_pegasus.cpp:92,653` `TX_WAIT_US` | USB send queue full, per Ethernet frame sent | Busy loop up to 20 ms | Guess | No |
| 22 | `bt_radio.cpp:140` `AUDIO_MS` | Next A2DP packet while a headset plays | 10 ms timer | Codec frame pacing | No |
| 23 | `docksnd/docksnd.c:32,201` `ASK_MS` | Dock answer on waveOutOpen | Busy loop with VxD calls, up to 500 ms | Guess | No |

Also on every Direct3D page show: `mach8_display/src/m8dd32.c:2484-2555` `m8dd_page_wait` (up to 480
`m8dd_spin` passes, "~40 ms", stops after `M8DD_PAGE_TICKS` 18000 QPC counts = 15 ms) and
`poly3d.c:243` / `m8hw.c:306` `m8_hw_wait_vblank` (420 reads, "~37 ms"). `m8_spin`/`m8dd_spin` are
1000 `loop` passes commented "~84 us" (7 clocks at 83.5 MHz); at 100 ns a pass that is ~100 us.
`M8DD_PAGE_TICKS` assumes the PIT counts 1193180 Hz in Windows; not checked.

## 2. Periodic and idle polls (background cost)

| Where | Waits for | Interval | Notes |
|---|---|---|---|
| `daynaport/DAYNANET.ASM:43,1139-1166` | Next receive READ when nothing arrived | Starts 4 ms, doubles to 32 ms (`POLL_MIN/MAX`); one SCSI READ per tick | The only standing poll that reaches the 5160 bus on an idle network |
| `DAYNANET.ASM:55,1135` `BELL_PARKED_MS` | A READ slower than 500 ms counts as parked | 500 ms | Statistic only |
| `daynaport/DOCKCOM.ASM:66-68,1360-1375` | Dock serial status | 50 ms when moving; doubles to 800 ms quiet, 5000 ms once the dock event has been seen | Comment: "every poll crosses the bus" |
| `DOCKCOM.ASM:477-496` `PortClose` | Queue drain, then in-flight command | 50 ms x 40 (2 s), then x 300 (15 s) | Close only |
| `daynaport/dntray.c:49,780` `REFRESH_MS` | State read | 30 s; killed when firmware reports changes (`:688`) | Older firmware only |
| `dntray.c:669` | A join's answer | 5 s poll, or one 90.5 s end timer | While joining |
| `t130b_mpd/src/t130x.c:558,605` `BELL_TIMEOUT_US` | Doorbell READ parked on a target | 2 s timer, ~6 port reads each | Lost-interrupt guard, runs while anything is parked |
| `m8feed` / `tools/fb16test/M8FINE.C:76-78` | Refine pass of the 16 bpp screen | Sleeps on an event once done; `Sleep(1000)` after a pass, 250 ms otherwise | Idle priority; `fb16.c:85` `M8_FB16_STILL` 8 ticks (440 ms) still before refining |
| `usb_dock.cpp:1787` `HUB_QUIET_MS` | Hub port status read | 5 s of quiet bus | Control pipe |
| `src/BlueSCSI_print.cpp:120` | A new print file on the SD card | 3 s | SD access while idle |
| `BlueSCSI_platform_network.cpp:72,505,519` | Wi-Fi reconnect; silence rejoin | 10 s doubling to 60 s (`BlueSCSI_config.h:72-79`); 60 s with no frames | |
| `src/proxy/proxy_lwip.c:314,319` | ARP for gateway / peer | 5 s / 1 s until answered | |
| `src/proxy/net_time.c:13-15` | NTP resync | 24 h; retry 30 s; reply 5 s | |
| `src/proxy/ipp_print.c:15,250`, `proxy_http.c:519` | lwIP `tcp_poll` | 2 s ticks (arg 4); IPP gives up after 30 ticks (60 s) | |
| `src/ram_peaks.cpp:14` | RAM peak log | 5 min | |
| `bt_radio.cpp:91-92,142-144` | Bluetooth start / settle / silence | 8 s watchdog, 30 s settled, 5 s silence suspends stream, 30 s drops link | |

## 3. Failure-path and one-time waits

| Where | Waits for | Size |
|---|---|---|
| `xtide_mpd/src/XTIDETR.ASM:133,479` `XT_SPIN_SLOW` | BSY clear / DRQ | 35000 polls x ~29 us = ~1.0 s (comment "1.1 s") |
| `XTIDETR.ASM:110` `XT_SPIN` | Same, builds without `XT_POLL_BACKOFF` | 400000 reads, not in the shipped build |
| `xtide_mpd/src/XTIDEMP.ASM:135,138` | Write left committing, via `RequestTimerCall` | 1000 us = next tick (13.7 ms); 100 wakes (~1.4 s) then timeout |
| `t130x.c:198,201` `bus_reset` | Reset hold, reset to selection | `ScsiPortStallExecution(100)` and `(250000)`: 250 ms busy stall |
| `t130x.c:325` `bus_free` | Bus free | 25000 x 10 us = 250 ms |
| `t130x.c:352,510,520,653,658,678,684` | BSY / SEL / REQ after select, message, reselect | 250 ms each |
| `T130ASPI.ASM:692-697` `bus_reset` | Reset hold; reset to selection | 1 ms, 250 ms (called at `:1145`, `:1254`) |
| `DAYNANET.ASM:566` `nd_sync` | A sync command's reply at load | 8000 ms; SRB timeout 5 s (`:548,882`) |
| `DAYNAIOS.ASM:322-327` | SRB timeout and IOP timer | `dr_timeout` seconds, minimum 1 |
| `DOCKCOM.ASM:1256` | Dock command | 5 s SRB timeout |
| `docksnd/DOCKSND.ASM:391` | Dock command | 5 s SRB timeout |
| `docksnd.c:321` | Unload: task and timer stop | up to 2 s |
| `bsmon/BSMON.C:194-196` | Previous page converting | `Sleep(5000)` x 120 = 10 min |
| `dntray.c:192,220` | Scan; join | `Sleep(500)` x 40 (20 s); `Sleep(5000)` after a join |
| `mach8_display/src/m8hw.c:1159,1218,1531` | Read-back data ready | 60000 polls, then engine reset |
| `usb_dock.cpp:78` `DOCK_SETTLE_MS` | After a device configures, before its set-up | 3000 ms (+2000 ms before "never started" fires, `:1836`); plug and boot only |
| `usb_dock.cpp:693-698,1202` | Parallel / sound set-up retries | 1000 ms, 4 and `SND_TRIES` tries; set-up answer 5 s (`:1829`) |
| `usb_dock.cpp:108,1798` `CQ_ABORT_MS` | Unanswered USB control request | 3000 ms |
| `usb_dock.cpp:370-381`, `usb_pegasus.cpp:178-186` | Read after a failed USB read | 1, 2, 4, ... 64 ms; sick after 40 fails (~2 s) |
| `usb_dock.cpp:1110` `HEADSET_WAIT_MS` | Headset connects before sound is played to nothing | 15000 ms |
| `usb_dock.cpp:1658-1662` | Hub port: down, gone | 1000 ms, 3000 ms |
| `usb_pegasus.cpp:131,300,345,359,481,511-521` | ASIX/Pegasus set-up steps | `send_later` 10, 100, 500 ms; AX88772 bring-up 5, 10, 10, 60 or 160, 150 or 200 ms; 5 retries x 10 ms |
| `bt_radio.cpp:144,303` `RETRY_MS` | Headset call retry | 10000 ms |
| `BlueSCSI_platform_network.cpp:76,96,115` | Join stall; bad-key retry; join proof | 30 s, 3 s, 10 s |

## Flags for the owner's session

- Doubled figures in comments and in sizing: `XTIDETR.ASM:116-133` (5.55 us), `:1299-1300` (5.70, 3.81), `t130x.c:144`
  (5.5 us), `m8hw.c:18` (0.4 s), and the xtlat README (5.8 us a poll). Waits 5 and 6 in section 1 are
  the ones whose size depends on the xtlat microsecond figures.
- The loop-pass unit (`XTIDE_Spin`, `XT_POLL_DELAY`, `m8_spin`) rests on LOOPCAL ("driver assumes 220"
  in its own text, `tools/loopcal/LOOPCAL.ASM:46`), which timed against QueryPerformanceCounter. Which
  PIT mode that run saw is not recorded here; `m8_spin` uses 84 ns a pass, the XTIDE comments 100 ns.
- `T130ASPI.ASM:68` and `LOOPCAL` depend on PIT mode; the DOS agent (Watt-32) sets mode 2.
- Nothing found sized from 220 ns in the shipped code; the only "220" left is the `XT_RD_FIRST_WAIT`
  comment ("Not 220").
