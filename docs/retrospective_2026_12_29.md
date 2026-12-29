# Retrospective: 12-24 to 12-29 - SCSI cards, USB cards, painted desktop

Read from the repo; nothing built or run for this page. "Where else" is ideas, not results: **nothing in that column is measured.**

## Results

- Painted Desktop: a repaint on the 5160 takes 0.5 s for three of the four patterns timed, 1.2 s for the fourth
  ([capture](captures/2026-12-29_painted_desktop/README.md)).
- USB cards read and write on the 5160 at about 150 KB/s ([capture](captures/2026-12-29_usb_write/README.md)).
- Disk copy and network together: 19 / 29 KB/s to / from the 5160, longest wait 46 ms, disk about 10 % slower
  ([capture](captures/2026-12-28_t130x_network_first/README.md)).
- SCSI drivers for the TMC and ST01 cards; a slow CD drive's longest freeze 27.6 s to 0.45 s, in 86Box
  ([capture](captures/2026-12-28_tmcx_slow_drives/README.md)).

## Techniques, and where else

**1. A strip repeated by Windows in place of a full picture.** `drivers/paintdesk/paintdsk.c` (text-free pattern 38 KB
at 256 colours).

- `tools/wallpaper/make_wallpaper.py`: the 800x600 picture cost about 2.3 MB; its gradient and tiling could be a strip,
  the lettering not.
- Mach32 driver: the painted desktop can come from the same strip, no driver code needed to start.

**2. Ask Windows for less.** 12 of 16 s to set a wallpaper were Windows telling every program a setting had changed
(measured in the bed). The program no longer asks.

- No other tool under `drivers/` or `tools/` asks for that broadcast (searched). `drivers/daynaport/dntray.c` and any
  installer we add: keep it that way.
- Same question for other Windows services we call in a loop: `drivers/usbdrive/usbdrv.c`, what Explorer asks for each
  folder (`UDTEST trace`).

**3. Firmware code run on a PC against disk images** (`bluescsi/usbtest/`): 47 runs, failing and full cards included,
and two faults found in the card library.

- Page converter and simplifier (`BlueSCSI_print.cpp` and the proxy): feed them stored pages and broken ones.
- Dock recovery (`usb_dock.cpp`): replayed on a PC once; make the replay a kept test.
- Settings and secrets file parsing: a bad line should cost a run, not a BlueSCSI that does not start.

**4. A pretend card inside the driver** (`drivers/usbdrive/fake.c`, `build.ps1 -Fake`): the Windows side tested in 86Box,
which has no BlueSCSI.

- `drivers/docksnd/`: the bed opens Volume Control but hears and counts nothing.
- `DNTRAY.EXE`: the "not found" and "not connected" states still on the work list.
- `DOCKCOM.VXD` receive: the lost and wrong bytes could be replayed from a fixed stream.

**5. Wait only where the card needs it.** `TMCX.MPD` waited for each of a block's last 16 bytes, now the last 4:
1034-1038 to 1307-1328 KB/s in 86Box ([capture](captures/2026-12-29_tmcx_read_speed/README.md)). Found against the card
maker's sample.

- `drivers/tmc_aspi/TMCASPI.ASM` already waits for first and last only: nothing to do.
- The new `TMCX.MPD` has not run on a real card.
- Any driver of ours with a vendor sample: compare the waits before timing anything else.

**6. Send replies the way the SCSI driver already moves fast.** USB replies went a byte at a time (85 us each, 11 KB/s);
as blocked DaynaPORT reads, 155 KB/s ([capture](captures/2026-12-29_usb_drive/README.md)).

- `block_ok` in `drivers/t130b_mpd/src/t130x.c` leaves every other `1Ch` reply byte by byte: dock serial receive (`43h`,
  up to 512 bytes, 44 ms worked out: 512 x 85 us) and dock status (`40h`).

**7. Make the emulated device misbehave** (slow reads, long messages, lost bytes, swapped signals). It found a card
stopped for good after a reset, and two T130B drivers taking message bytes as commands.

- `drivers/xtide_mpd/`: retry, reset and wedged-drive work has no other way to be tested.
- Floppy disk change (#18): the same method.

**8. Measure the freeze, not only the speed** (`GAPS`, `tools/xtsect/`).

- XT-IDE driver during long requests; T130X with the CD changer. Neither measured with it.

## Smaller

| What | Where else |
|---|---|
| Buffers held only while used: 50 KB less fixed RAM (`bluescsi_ram_plan.md`, `lean2`) | 32 KB of each new feature; 1.9 KB a USB card already does it |
| Only the BlueSCSI's requests are split, not other drives (the Jaz hung) | any change to all SCSI IDs: decide per device |
| A slow test machine blamed on a driver until the drivers swapped machines | any bed timing: A/B across two copies |
| Old and new 86Box forks compared by pictures and hashes | each future catch-up with 86Box |
| A page listed cards our own research note said would not work | check a support table against its source before publishing |
| Pulling the plug found faults that commanded resets had not | USB card pulled during a write: not yet done |

## Proposed work-list items, gain for effort

1. Dock serial and status replies as blocked reads (`block_ok` and firmware): a few lines, frees the 5160 per byte.
2. Simon tries the faster `TMCX.MPD`: one download.
3. `features/bluescsi.md` review and redate: `tools/repo_check.py` calls it stale (checked 12-28, changed since).
4. `GAPS` on the XT-IDE and T130X drivers: an existing program, one unattended run each.
5. Faulty-disk tests in 86Box before the XT-IDE retry work.
6. Pretend BlueSCSI for the sound driver and tray in the bed.
7. PC tests for the page converter and simplifier, on the `bluescsi/usbtest` pattern.
8. Keep the dock-recovery replay as a test.
