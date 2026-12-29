# DaynaPORT throughput: T130X counters, 2026-12-11

For #50 (work list: DaynaPORT throughput). Decides which costs to remove next: status reads, per-command cost, or
the bytes moved.

## Setup

- 5160 in FULL, BlueSCSI `P2H21_txwait1`, wired (dock Ethernet).
- `T130X.MPD` counter build (md5 `64FE6203...`, `5abc1f34`); previous driver saved on the card as `C:\T130X_PRE.MPD`.
- 1 MB of random bytes, V9x agent `put` (PC -> 5160, "download") and `get` (5160 -> PC, "upload"), host-timed,
  connect included (agent `ping` 0.37 s). `DNTEST t130x` before and after each transfer.
- Card settled: `M8IDLE 10 10 600` reached quiet in 15 s, run after the measurements, about 10 minutes after boot.
  The first run, about 1 minute after boot, is discarded (download 22.4 s).

## Results (settled run)

| | download 1 MB | upload 1 MB |
|---|---|---|
| time | 10.46 s (98 KB/s) | 8.75 s (117 KB/s) |
| repeat (no counters) | 11.20 s | 8.20 s (125 KB/s) |
| SCSI commands | 1,120 | 693 |
| 128-byte blocks | 9,713 (1.24 MB) | 9,760 (1.25 MB) |
| status reads waiting for a block | 6,899 (0.71 per block) | 4,984 (0.51 per block) |
| DaynaPORT bytes | in 1,185,152 | out 1,114,368 in 217 sends (5.1 KB each) |

Commands count every T130B target, not only the DaynaPORT.

## What it means

- **Status reads cost nothing worth having:** under one waiting read per block, about 30-40 ms per MB at 5.7 us
  per read. Not a lever.
- **Block copy is fixed cost, shared with the 3C509B:** 1.24 MB of word I/O at 3.819 us/byte = 4.75 s per MB
  either way. The 3C509B pays the same per byte; only the extra 24 % (headers, agent protocol, rounding each frame up
  to 128 bytes) is ours to cut.
- **Per-command cost is the lever.** Upload already sends about 3.5 frames per WRITE; download takes one frame per
  READ and needs 1.6x the commands. The extra 427 commands line up with download's extra 1.7 s (about 4 ms each,
  disk write vs read not separated). So: several frames per READ ("more data" flag), download first.
- Not tried: dword I/O to the 53C400 buffer (3.183 vs 3.819 us/byte, -17 % on the copy). 86Box decodes only
  ports +4/+5 to the buffer; real T130B decode of +6/+7 is unknown and needs one card probe.

## Multi-packet reads and the TCP window

- The driver already asks for 4 KB per READ (CDB[5] `F0`) and the firmware already packs queued packets into it.
  About 790 packets came in about 676 READs: the queue is nearly always empty when the READ arrives.
- Firmware `bell` counters around one settled 1 MB download (10.7 s): 348 replies from the 5160, about 2 packets
  each (delayed ACK); packet in to READ about 1 ms; packet in to reply out about 31 ms mean (integer means, about
  +/- 9 ms). 348 x 31 ms is the whole transfer: download is one serial cycle per two packets, and the cycle is the
  5160's own work (bus copy about 12 ms, TCP, agent, CF write), not the link. Not separated yet: 5160 processing
  versus the agent's own per-chunk acknowledgement.
- Against the 3C509B (`docs/daynaport_network_writeup.md`): download 98 vs 36 KB/s, already ahead; upload 125 vs
  166 KB/s, about 2 s per MB behind. Upload is the remaining gap.
- `DefaultRcvWindow="32120"` was tried and backed out: the desktop stopped taking clicks while it was being written,
  and the next boot stopped at the wallpaper. Restored to `"8192"` (the Win95 default) from DOSNET with real-mode
  REGEDIT; Windows then booted and transfers matched (10.5 s / 8.1 s). One boot each way: suspect, not proven.
  Any retry needs a rollback that runs without the agent.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 DaynaPORT throughput (owner, 12-11)** - measure first, in a FULL boot: status reads per 128-byte block, per-command cost, byte moves, 5160 processing (counters in T130X, one card run, download and upload). Counters 12-11: status reads negligible, per-command cost is the lever (download 1,120 commands/MB vs upload 693; docs/daynaport_t130x_counters_2026_12_11.md). Then in that order: wired send fault (5160 -> PC 62 KB/s wired vs 102-127 Wi-Fi), more frames per READ (the driver already batches both ways; reads average about 1.2), LZ4 in 8 KB batches (ratio test 12-11: go, mixed browsing 2.73:1 mean, 1.72x per batch; small old-web pages 1.41x). Goal: upload to the 3C509B's 166 KB/s. Wired fault found 12-11: a full 4-frame USB send queue dropped frames (21 of 537); fixed (`P2H21_txwait1`, on the card 12-11): wired upload 61-68 -> 122-127 KB/s. Graphics lessons apply: one status check per batch; the Pico packs (and compresses) the next batch while this one moves. -> docs/daynaport_compression_ratio_2026_12_11.md
