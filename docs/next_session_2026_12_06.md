# Next session — 2026-12-06 (branch `t130b-miniport`)

Prescribed work goes to a cheaper agent without being asked: Opus diagnosis/driver code; Haiku every commit and
push (exact paths, `git commit -F`, push from PowerShell); Sonnet research and write-ups, no commits.

## Goal

DaynaPORT+ on BlueSCSI as the 5160's **only** network card (free the 3C509B slot), portable to other SCSI
adapters (doorbell only behind T130X; plain polling elsewhere). Then USB (DESIGN.md §4), which reuses the doorbell.

## Card state now

- **3C509B disabled** (`Enum\Root\Net\0001` ConfigFlags 05); DaynaPORT TCP/IP at **192.168.68.71** with gateway
  192.168.68.1. Agent: `v9xctl.ps1 -Host 192.168.68.71`. Desktop: `3Com network ON.reg` / `OFF.reg` (copies
  `C:\DAYNA\3COM_ON.REG`, `3COM_OFF.REG`; repo `docs/captures/2026-12-05_daynanet_card/nic_3com_*.reg`).
- T130X.MPD: stats build (bus state at timeouts, 100-byte `C7 'T'`). Previous: `C:\DAYNA\T130X.S2`.
- DAYNANET.VXD: pause/resume (ioctl 2/3), doorbell only with T130X. DNTEST: `net`, `t130x 5 0`, `bell`, `rxon 5 1`.
- DNTRAY.EXE in `C:\DAYNA` — built, **never run**.
- Firmware `_l`: doorbell + counters (`1C 7F`, 54 bytes) + **WiFi power save off** (`CYW43_NONE_PM` on join).
- Restarting the BlueSCSI turns its receiver off: with the 3C509B off, use `start C:\DAYNA\FWSWAP.BAT`
  (TBGET reboot, 25 s wait, `DNTEST rxon`) — never a bare `TBGET 1 5 -reboot`.

## Results (12-05, DaynaPORT the only card)

| | DaynaPORT | 3C509B (both cards in) |
|---|---|---|
| Ping, busy | 8-32 ms | 4-17 ms |
| Ping after 60 s idle | 8-32 ms (was 1.6-2.4 s before power save off) | - |
| 1 MB PC -> 5160 | 82-87 KB/s | 36 KB/s |
| 1 MB 5160 -> PC | **15 KB/s** | 166 KB/s |

- Two cards on one subnet broke TCP connects (intermittent): never measure TCP with both enabled.
- Doorbell side verified lossless: every frame rung in and read in ~4-9 ms; no ring blocked by a held bus.
- 5160 -> PC stalls in ~2 s gaps (26 T130X timeouts per get, no send pending in DAYNANET during them).
  Hypothesis: full-size outbound frames (only this direction has them) lost or corrupted between DAYNANET and the
  radio, so Win95 TCP waits its RTO.

## Next, in order

1. **Analyse `C:\Users\lycet\dnget2.etl`** (pktmon, full frames, one 86 s get started 17:56:10): `pktmon etl2pcap`
   then look for retransmissions, frame sizes over ~1000 B arriving or not, bad checksums. Earlier capture
   `C:\Users\lycet\dnget.etl` holds two failed connects (dual-homed era, 17:28-17:30).
2. Fix the send path accordingly; re-measure get.
3. Shutdown BSOD 0D at 033F:000004F8 (seen on two agent reboots, photos `bsod.jpg`, `bsod_latest_1.jpg`): make
   DAYNANET stop READs at System_Exit (reuse the pause path).
4. DAYNANET: re-enable the receiver itself after a target reset (UNIT ATTENTION), so FWSWAP.BAT is not needed.
5. Run DNTRAY on the card (agent screenshot), soak, then write-up, doorbell spec, INF package.

Plan doc: `docs/t130b_miniport_plan.md` — add the 12-05 results above to its doorbell section.
