# Next session, from 2026-12-11

Prescribed work goes to a cheaper agent without being asked (CLAUDE.md, Models and agents).

## State

- Card BlueSCSI: `C:\bs\P2H21_txwait1` (wired send waits for a USB slot instead of dropping; source
  `C:\bs\src` branch `usb-pegasus`, `usb_pegasus.cpp`, not yet committed or exported to `bluescsi/firmware/`).
  Recovery: `C:\bs\P2H21_tray1.uf2`. Wired upload 5160 -> PC now 122.3, 125.7, 126.6 KB/s (was 61-68).
- 5160 boots FULL by default; DOSNET restarts into Windows through `C:\CONFIG.WIN` and `REBOOT.COM`.
- `T130ASPI.SYS` published (`dist/t130b_aspi/`, `0f7dd930`): PASS on the 5160 and on an 8088 XT bed
  (`vm_t130aspi_8088`, IBM XT 1986, needs a floppy drive: `bed_launch` now refuses `fdd_01_type = none`, Technique 158).
- Downloads page asks for reports as new issues (`dist/README.md`); CONTRIBUTING and the XT-IDE page point there.

## Done 12-11

- 8088 bed boots (cause: no floppy drive); launcher check `921bb600`.
- Compression ratio test: go. Mixed browsing 2.73:1 mean in 8 KB batches, 1.72x per batch; small old-web pages
  1.41x (`docs/daynaport_compression_ratio_2026_12_11.md`).
- Wired upload fault found: the 4-frame USB send queue overflowed during a multi-frame SCSI WRITE (21 of 537
  dropped). Fixed (`txwait1`, flashed): 1 MB 5160 -> PC 64.4, 60.8, 67.7 KB/s before, 122.3, 125.7, 126.6 after, files
  identical; log shows 0 dropped. Wired upload now matches Wi-Fi's best; the 3C509B's 166 KB/s is the next target.
- T130X counters built, not deployed: commands, 128-byte blocks, status reads waiting per block
  (`drivers/t130b_mpd/build/T130X.MPD` md5 64FE6203...; `DNTEST t130x` prints them); committed `5abc1f34`.

## Next, in order

1. Done 12-11: firmware fix committed (`dc375e2e` in `C:\bs\src`), exported as patch 0038 (`7b630197`).
2. Deploy the counter T130X on the card in FULL; one download and one upload of 1 MB; read `DNTEST t130x`
   before and after. Decides batching vs status polling vs per-command cost (`docs/worklist.md`, DaynaPORT throughput).
3. Batching with the "more data" flag, then LZ4 batches packed ahead on the Pico.
4. BlueSCSI upstream: split the LUN patch against current `main`; owner approves the offer text.
5. Machine-wide retro (Sonnet), including finished and retired work: what the USB send fix, block-only transfers and
   per-batch status checks mean for XT-IDE and the rest; new items into the work list.
6. Public-pages audit findings F1-F20 (`docs/public_pages_audit_2026_12_11.md`; F16, F17, F18, F20 fixed 12-11).

## Owed

- DOSNET still loads the 3Com packet driver (`3C5X9PD.COM 0x60`) beside the DaynaPORT one (`DPL.COM 0x61`):
  move the DOS agent to the DaynaPORT and drop the 3Com from DOS, then the card can come out.
- Note to Mike Brutman (the `-l` LUN option, T130ASPI results), after the BlueSCSI LUN offer is up.
- `vm_5160_dbg/card.img` still holds the DPTEST folder.
