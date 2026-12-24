# Retrospective: 12-24 - sharing the USB channel and the SCSI bus

Read from the repo; nothing built or run. "Where else" is ideas, not results.

## Results

- Dock sound keeps 96.5% of its packets while a page prints, 8% before (firmware `mem1`;
  `captures/2026-12-24_print_with_sound/README.md`). Not checked by ear; rare use, closed (owner).
- A disk copy cuts the network from 85/116 to 15/28 KB/s
  (`captures/2026-12-24_disk_with_network/README.md`).
- Splitting long disk reads (`T130X.MPD -Cut 16`): correct data, no gain on the 5160, 18/23 and 18/18 KB/s.
  Not shipped (`captures/2026-12-24_split_reads_5160/README.md`).

## Findings, and where else

**1. A busy printer held the one USB channel.** A packet it would not take is now held 4 ms in every 104, was 500
in every 550 (patch 0090).

- Network and serial through the dock: the patch says sound and network share the channel. Neither was measured
  during a page.
- Parallel devices through the Pico (#50, LS-120, Zip, webcam): a device that is not ready must not hold it.
- Any other transfer to a slow USB device in `usb_dock.cpp`: check how long a refused one is left pending.

**2. RAM held only while a job runs.** The page converter's 12 KB is taken per page; with no memory the document
waits (patch 0091). A failed request no longer halts the board (0092).

- BlueSCSI RAM tightening: browser buffers, about 48 KB (`bluescsi_ram_plan.md`, round 4); TLS needs the room.
- Parallel-port modes and dock buffers: one pool (same page).
- Every new caller has to handle "no memory".

**3. A lower request limit is not the fix.** Asked for 16 KB, Windows sent 4 KB commands and the disk lost 22%
(`captures/2026-12-24_disk_with_network/README.md`).

- XT-IDE disk driver, LS-120: do not shorten the limit to free the bus or processor without counting the commands
  Windows then sends.
- A driver that wants shorter commands has to split them itself.

**4. SCSIPORT ignores a timer request while one is pending; cancel first**
(`captures/2026-12-24_split_reads_bed/README.md`).

- The shipped SCSI driver's 20 ms check on a held command had this fault (T130X IRQ 3 item, CD-RW and scanner
  waits).
- XT-IDE disk driver (`XTIDEMP.ASM:657`, `:1058`, `:1126`) and the retired `LS120MP.ASM:650`, `:725` use the same
  call. Whether any can ask twice is not checked.

**5. A repeating script loop must end on a flag file and be checked.** A copy still running stopped Windows
restarting and spoiled one reading (`tools/bluescsi/disk_with_net.ps1`).

- Other scripts that start programs detached: `snd_cost.ps1`, `tools/m8cardscripts/` (`tunrun.ps1`,
  `twist_card.ps1`, `flip2d_cycle.ps1`). Not read for this.
- Any soak or combined-load test for "What can run at once on the BlueSCSI".

**6. A trigger must not depend on the thing being starved.** The split driver splits only after a network command
has run; a network held off by the disk seldom gets one in. Inferred from command times, not traced
(`captures/2026-12-24_split_reads_5160/README.md`). The bed test split every request, so it could not show this,
and the bed does not price the bus.

- Next split build: stay on for a set time after the last network command; try `-CutAlways` first.
- Any adaptive rule (dock sound, receive polling, printer retry): ask what happens when its signal is what is
  blocked.
- Bed tests: run the shipping trigger, not only the forced one.

**7. Empty floppy drives fail cleanly.** A: 7.5 s, B: 7.8 s; the remote agent answered throughout
(`captures/2026-12-24_siv/README.md`).

- The freeze while SIV read the drives: empty drives alone do not freeze Windows. SIV asks another way, not tried;
  the second freeze happened without SIV.
- Scripts that list drives: allow about 8 s for each empty floppy.

## Smaller, from the same day

| what | where else (idea) |
|---|---|
| File send in 128-byte blocks: 98 s -> 11 s (`captures/2026-12-24_dock_sound_4k/README.md`) | any command the SCSI driver still moves a byte at a time |
| Dock sound in 4 KB pieces: 34 -> 13 commands a second (same page) | serial and print, 512 a command |
| `BSMON` spends the reported room before asking again (`788b5be1`) | other ask-then-send pairs |
| Explorer: about 270 small sends a redraw cost more than their pixels (`captures/2026-12-24_explorer_profile/README.md`) | X11 burst-shaped sends; X2-X3 |

## Next, cheapest first

1. `-CutAlways` on the 5160; drop the split if it gains nothing.
2. Read the XT-IDE timer paths for a second request while one is pending.
