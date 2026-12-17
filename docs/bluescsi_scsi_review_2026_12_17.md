# How good is the BlueSCSI's own SCSI code, for this machine? (2026-12-17)

Owner's question: we took the SCSI side as it came and only added to it. First read of the source (`C:\bs\src`,
`f228ee04`); nothing in this note was measured today unless it says so.

## Short answer

The transfer engine is not what limits the 5160. Two things around it deserve a retro: how long a command waits
before the BlueSCSI answers it, which our additions can make worse, and safety delays aimed at old music samplers.

**Measured the same day (end of this note): the BlueSCSI spends about 0.2 ms on a command that takes 2 to 12 ms. It is
not the limit. Dock sound was: our own driver sends it a byte at a time, and the bus was busy 75 % of the time.**

## Findings

1. **Moving bytes: no gain expected.** The Pico drives REQ/ACK in hardware (PIO and DMA). The 5160 takes
   3.8 us a byte in words (`daynaport_t130x_counters_2026_12_11.md`), so the 5160 sets the pace. Synchronous
   SCSI is no use to a 5380-type card.
2. **Per-command cost is the lever**, as the 12-11 counters found: about 4 ms per extra command, not split between
   Windows, our driver and the BlueSCSI. That split is the missing number.
3. **One loop does everything.** Selection is noticed by interrupt but answered only when the main loop comes round
   to `scsiPoll()`, after the network, USB, blink and print work. Longest pass seen: 39-40 ms with the headset
   playing (12-15). So our additions can delay every command, the disk's included.
4. **Sampler delays, SCSI-1 hosts only.** A host that selects without ATN gets 1 ms at selection, 100 us at each
   phase change, 400 us before data and 10 ms on SEEK (`scsi.c`, `scsiPhy.cpp`, `BlueSCSI_disk.cpp`): about 2 ms a
   command with data. `T130X.MPD` and `T130ASPI.SYS` send IDENTIFY, so they avoid all of it. Trantor's `T130.MPD` does not.
   `SelectionDelay`, `PhaseChangeDelay` and `DataPhaseDelay` in `bluescsi.ini` override them (0 means "default"
   for the last two, so use 1). Not tried.
5. **Read-ahead is 8 KB, one buffer for the whole card.** Any read from another LUN discards it.
6. **No disconnect in the stock code.** A command that waits on the SD card or a device holds the bus for all. The board
   cannot drive reselection (`bluescsi/RESELECT_PINS.md`); the doorbell is our way round it.
7. **Our LUN code had faults of its own**, found in this read and fixed in the version prepared for upstream: see below.

## The retro, in order

1. Measure: count time from selection to BSY, and from command to status, on the Pico; worst and mean, per LUN. Read once
   after a run, no log line per command. One run idle, one with dock sound, one with the network busy.
2. If the wait for the loop shows: answer selection first, and cap the time each of our polls may take per pass.
3. Only then look at read-ahead per LUN, and only if the disk is measured to wait for the SD card.

## LUN patch faults (fixed; on the card in `time1`, 12-17)

- LUN 0 and the LUNs behind it shared one list of removable images, so an eject could bring up another LUN's image.
- `Img0`-`Img9` and `BlockSize` for a LUN were not read from its own section (`[SCSI5L1]`).
- Listing eject buttons read through a null pointer when a hosted LUN had a button (boards with buttons only).
- A drive stored in the Pico's flash could open over the slot a hosted LUN was using.
- After an SD card change, the old LUN map was used for the first read of the settings.

The 5160's present images (one disk, network and TLS LUNs, no removable or ROM drive) do not reach any of these.

## Build `time1` (2026-12-17, on the card)

`C:\bs\P2H21_time1.bin`, md5 `0380d3d3673ca84eac00d0e1cec23e45`, FW Version `Dec 17 2026 12:49:37`: bt6 plus patches
0057 (LUN faults) and 0058 (timers). Recovery: `C:\bs\P2H21_ram2.uf2`.

- Flash: `pwsh tools\bluescsi\card_flash.ps1 C:\bs\P2H21_time1.bin`, owner beside the machine.
- Measure: `pwsh tools\bluescsi\scsi_time.ps1` settles Windows, then idle, network, disk and dock sound, about 7 minutes.
- `to answer` is selection to BSY: the main-loop wait. `to act` is last command byte to our next phase: our own work.
  The rest of `whole` is mostly the 5160 moving data; a wait on the SD card in the middle of a transfer hides there.
- A network READ parked for a doorbell makes `to act` or `whole` long by design; judge by the disk's slot.
- The selection interrupt itself runs from flash, so a cache miss delays it unseen by these timers. Candidate fix.

## Results on the 5160 (2026-12-17, settled, `docs/captures/2026-12-17_scsi_time1/`)

Flash by network with Windows running: agent back in 31 s, no restart needed. Disk, network and TLS LUNs all present.

| Run | Commands | To answer, mean / worst | To act, mean | Whole command, mean | Bus busy |
|---|---|---|---|---|---|
| Idle, 65 s (network) | 729 | 0.15 / 4.1 ms | 0.02 ms | 2.3 ms | 3 % |
| 1 MB to the 5160 (network) | 1,085 | 0.17 / 3.2 ms | 0.002 ms | 4.1 ms | 30 % |
| 1 MB to F: and back (disk) | 557 | 0.16 / 3.9 ms | 0.04 ms | 11.9 ms | 25 % |
| Dock sound, 100 s | 7,182 | 0.19 / 4.4 ms | 0.08 ms | 11.6 ms | 75 % |

- **Our share is 0.2 to 0.3 ms a command.** Over the whole sound run that is 1.9 s of 83 s on the bus. Answering faster is not worth
  work; the main-loop worry (finding 3) is answered, with no headset playing.
- **Disk: 3.2 us a byte**, the pace of the 5160's word I/O. Nothing to win there.
- **The worst waits (3-4 ms) match the print check**, the longest job in the loop at 3.8-4.3 ms, run even with nothing to print.
  37 answers of 10,000 took over 1 ms. Minor.
- **Sound costs 76 us a byte, about 20 times the disk.** `T130X.MPD` used block mode only for disk and network commands, so the
  sound command (1C 47) went through the 53C80 byte by byte, several port accesses each. This is why both networks
  answered slowly while sound played.

## Sound in block mode: done (2026-12-17)

`T130X.MPD` sends dock sound and printer data (1C 47, 1C 46) in 128-byte blocks; the firmware reads the full length of both.
Build `cd1e2d1a` (with the 12-11 counters), on the card; the old driver is `C:\WINDOWS\SYSTEM\T130X.SAV` (`e7a789fd`). Same 100 s file, settled,
headset off, after a restart. `docs/captures/2026-12-17_sound_block_mode/`.

| With dock sound playing | Before | After |
|---|---|---|
| SCSI bus busy | 83.4 s of 112 (75 %) | 35.4 s of 123 (29 %) |
| Ping, BlueSCSI network: median / over 60 ms / worst | 61 ms / 60 / 407 | 26 ms / 12 / 115 |
| Ping, 3Com: median / over 60 ms / worst | 37 ms / 33 / 379 | 6 ms / 0 / 52 |
| Pings lost, either network | 0 | 0 |

- Owner's ear, dock speakers: scales as before, finished cleanly.
- 1 MB to the 5160 (10.6 s), to F: and back, and to the PC again (8.7 s): identical.
- Windows restart before it, after sound had been played: clean, agent back in 145 s.
- Printing to `DOCK:` with it: a clean page (owner, 12-17), after three BlueSCSI firmware faults were fixed (`docs/captures/2026-12-17_print_freeze/README.md`). Published in `dist/daynaport/`.

## Next: fewer status reads while sound plays

About 4,800 of the 10,000 commands are `DOCKSND.VXD` asking how full the buffer is: 48 a second, 64 bytes each, a byte at a
time. With the buffer full it asks straight after every block, then again 50 ms later, for room for one 512-byte block. Waiting
100 ms and not asking right after a send would cut that to about 10 a second, with over 14 KB of the 16 KB still queued.
Not measured: a run with the headset playing.
