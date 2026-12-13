# Retrospective: 12-10/12-11 dock ports, restart hangs, DaynaPORT throughput

Read from the docs named; nothing built or run. Applies: Y yes, N no, ? unsure. Owner approval needed for W-items
that touch skills or the work list.

## F1: new device classes ride the existing LUN, not new devices

Dock serial and parallel are vendor command 1Ch subcommands (40-46) on the DaynaPORT LUN. Windows needs no new
device node and DAYNAIOS already carries them (`dock_serial_parallel_2026_12_11.md`, Route). Sound is planned the
same way (1Ch 47h/48h, `dock_sound_plan.md`).

| where | applies |
|---|---|
| BlueSCSI printing, `BSMON.DLL` `DOCK:` port | Y: one more port on the same channel |
| graphics (Mach8 escapes) | Y: `M8_ESC_*` already follows this shape; keep new work on it |
| storage drivers | N: one LUN per device by design |

- Lesson: put a new function on a channel Windows already enumerates. Cheapest in drivers, INF and boots.

## F2: a cheap read of the logs beat theory (restart hangs)

Seven boots in a table split the cause in one pass: not the BlueSCSI (`lastlog.txt` clean), not the 3Com (657 hung
with it off), LEAN restarts clean, so the LS-120 driver (`restart_hangs_2026_12_11.md`).

- The morning hang was first blamed on the TCP window change (`daynaport_t130x_counters_2026_12_11.md`). It was also
  a FULL restart, so that attribution was a guess from one boot each way. Record "suspect, not proven" at the time,
  as the counters doc did; the restart doc then corrected it.
- Open: a FULL restart with the drive disconnected would split driver from drive. One boot, not yet done.
- Lesson: a changed variable in the same session as a hang is not the cause until the table of boots says so.

## F3: counters answered the throughput question in one run

T130X counters (`daynaport_t130x_counters_2026_12_11.md`) ruled out status reads (30-40 ms a MB) and showed the
block copy is a fixed cost shared with the 3C509B. Per-command cost is the lever; download takes one frame per READ.

| where | counters | applies |
|---|---|---|
| `xtide_mpd`, `xtide_cdrom` | `XTIDE_ReqCount` only / none (`retro_2026_12_05_daynaport_net.md` F7, W9) | Y: still unbuilt |
| Mach8 driver | bench counters | N: has them |
| the agent (V9x) | per-chunk acknowledgement cost not separated from 5160 processing | Y: the next question |

- The counter build was retired after the run and the quiet driver shipped. Right call; keep the build recipe.
- Lesson: count before choosing a lever. This run priced three candidates and killed one at no build cost.

## F4: research docs that return a number against a stated threshold

`daynaport_compression_ratio_2026_12_11.md` opens with the verdict (go, 1.3:1 threshold, measured 2.73:1 mixed) and
puts the weak case (small old-web pages 1.63:1) in point 3, with what was not measured in point 5. Short enough to act on.

- `piscsi_networking_comparison_2026_12_11.md` is 180 lines of research with no decision at the top beyond "Answers".
  Check it gave the owner a verdict, not a catalogue.
- Lesson: a research brief states the threshold first; the Sonnet agent should be given it in the brief.

## F5: intermittent SCSI stall, three sightings, no owner

`scsi_accel_rp2040_finishRead timeout` seen at cold boot, USB enumeration, and a firmware upload; once a full hang on
a doubled restart (`restart_hangs_2026_12_11.md`). Firmware now keeps three boots' logs. The handoff lists it Open.

| where | applies |
|---|---|
| Mach8 card hangs | Y: same rule (capture when it occurs; no forced repro, memory 12-02) |
| T130B/XT-CF drivers | ?: REQ/ACK loss looks bus-level; not looked for on the real 5160 |

- Lesson: keep logs for several boots back before the next hang happens. Done here; do it for the agent and the card.

## F6: rollback that survives the failure

`C:\3COMFBX.REG` through real-mode REGEDIT, `DefaultRcvWindow` restored from DOSNET, `card_flash.ps1 -AgentHost
192.168.68.62` flashing over the 3Com the restart does not take away. Each was staged before the change.

- Lesson: this is `feedback-no-blind-network-changes` working. Every change that can take the agent away names its
  rollback first.

## F7: sessions

- The retrospective was skipped "for tokens" (`next_session_2026_12_13.md`, Done 12-11). It cost a Sonnet pass
  afterwards. Schedule it at the end of the batch, not at the end of the budget.
- 12-10/12-11 landed about 50 commits in two days, mostly `Docs:` and `BlueSCSI:`. Subjects are short and the log
  is readable; no change needed.
- `DPL.COM` kept as a patch against upstream, not a fork (`drivers/daynaport/dpl/README.md`: base commit, GPL v3,
  rebuild steps). Applies to any third-party DOS tool we change.
- The handoff `Open` list mixes owner questions with firmware faults. Split them next time.

## Work items

- W1 `drivers/daynaport/dpl`: **LUN option upstream to Mike Brutman** - owner sends; memory `mike-brutman-is-a-route`. #50
- W2 `docs/restart_hangs_2026_12_11.md`: **FULL restart with the LS-120 drive disconnected**, one boot. #50
- W3 `xtide_mpd`, `xtide_cdrom`: per-direction byte and timeout counters (carried from 12-05 W9). local
- W4 `docs/dock_sound_plan.md`: first step is a Pico-only test tone; TinyUSB RP2 host has no isochronous OUT, so check
  the host stack before any 5160-side code. #50
- W5 session rule: retrospective written in the session that finishes the batch. local

## Top carry-overs

W2 (hang split), W3 (counters), W4 (isochronous OUT gap), W5 (retro timing).
