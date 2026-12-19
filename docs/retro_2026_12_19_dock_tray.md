# Retrospective: 12-12 to 12-19 dock sound, printing, headset, tray

Read from the docs named; nothing built or run. Applies: Y yes, N no, ? unsure. Owner approval needed for W-items
that touch skills or the work list.

## F1: the tray reads on a change, not on a timer

The 30 s refresh went in `dock2`; `dock3` changed the icon at once both ways, faster than before (owner)
(`captures/2026-12-18_dock_back/README.md`). The firmware marks the empty network-read reply (byte 2 bit 20h), DAYNAIOS
wakes the tray, the tray reads once (`bluetooth_plan.md`, Controls). The dock's serial port already used the same
doorbell (0043, bit 40h). The owner asked for it: "it needs to be only changing on event".

| where | applies |
|---|---|
| tray/Control Panel | Y: done; the 30 s refresh stays only for older firmware |
| sound driver (`DOCKSND.VXD`) | Y: about 4,800 of 10,000 commands in a 100 s play are buffer-level asks, 48 a second (`bluescsi_scsi_review_2026_12_17.md`) |
| DOS tools (`DOCKDOS`) | ?: not read for a poll |
| graphics/Mach8, storage drivers | N |

- Lesson: before adding a timer, ask what the BlueSCSI already knows and can mark on a reply the 5160 reads anyway.

## F2: recovery code that has not run on the card

Two recoveries shipped without the failure they answer. The set-up retry (0062, `dock1`): "None of the five starts today
needed it" (`2026-12-18_dock_back`). The dock reset (0065, `dock8`): "the reset itself has not run on this build"
(`next_session_2026_12_19.md`). The fault followed flash restarts, then did not recur in two.

- What was proved: the reset brings all four chips up in 2-4 s (`dock7`, run before it looped); the port check, after
  `dock6` read every port as 0. What was not: retry or reset on the final code.
- A test switch is a risk too: `snd6` carried one and the dock was silent with it; removed before 0061.
- Lesson: a recovery path is unproven until it has run. Say so in the README row and handoff, as done here, and name the
  condition that will prove it.

| where | applies |
|---|---|
| BlueSCSI firmware | Y: 0062, 0065 |
| Windows drivers (watchdogs, stall guards) | Y: stall and unload fixes proved on the card; the shutdown hang fix is not (F7) |
| DOS tools | ?: `DOCKDOS` paper-out path was proved by a real paper-out (12-13) |

## F3: a test build that looped (dock7), and what caught it

`dock7` reset the dock in a loop: hub 11 port 1 (status 0303, low speed) never starts, and the software unplug cleared the
try count (`dock7_full.diff`, `hcd_port_connect_status` reads false). It was caught because the handoff said to flash it
and "watch the log for a loop before leaving it on the card". `dock6` before it was caught the same way: log showed a
port read of 0 (TinyUSB answers into the hub's own buffer).

- Fixed in 0065: skip low-speed ports; count only an unplug we did not cause. `dock8` ran two restarts: one scan at 20 s,
  no more rounds in 7 min.
- Lesson: a retry limit the retry itself can clear is not a limit. Any build that acts on hardware on its own runs with
  the log watched and the previous firmware and recovery UF2 ready (they were).

| where | applies |
|---|---|
| BlueSCSI firmware | Y |
| Windows drivers | Y: retry loops in `DAYNAIOS`/`DOCKCOM` |
| tray | N |

## F4: measuring moved the work (block mode, bus busy 75% to 29%)

A source read on 12-17 guessed the loop and the safety delays. Timers (0058, `time1`) showed the BlueSCSI spends 0.2 ms
on a command; sound cost 76 us a byte, 20 times the disk, because `T130X.MPD` sent the sound command through the 53C80 a
byte at a time. Block mode, 128 bytes: bus busy 83.4 s of 112 to 35.4 s of 123; ping median 61 to 26 ms (BlueSCSI network),
37 to 6 ms (3Com); 0 lost (`captures/2026-12-17_sound_block_mode/`). Published in `dist/daynaport/`.

- The note said so itself: "nothing here was measured today unless it says so". The answer came the same day.
- Lesson: read the source for a list of suspects, then measure before touching any. Repeat of the 12-11 counters (F3 there).

| where | applies |
|---|---|
| `xtide_mpd`, `xtide_cdrom` | Y: per-direction counters still unbuilt (12-11 W3) |
| Mach8 | N: bench counters exist |
| BlueSCSI firmware | Y: `time1` counters stay behind a build switch |
| DOS tools | ?: `DOCKDOS` byte-at-a-time? not measured |

## F5: one device at a time, and what shares a lane

Sound packets over the dock: 99% idle and disk only; 53% with network, 63% with disk plus network: the USB host's one
transfer slot (`dock_sound_plan.md`, Results; cause consistent, not proven). While a page prints, sound falls to about 9%.
Headset and Wi-Fi share one radio: 51-65 s lost of 156-168 s, then 0.9 s of 105 after Wi-Fi was let doze while the
headset plays. Four settings in one play, same place; lowering the SBC bitpool alone did nothing (`2026-12-17_no_dock`).

- The worklist item "what can run at once" holds the contention write-up and is open (#50).
- Lesson: compare settings inside one run, as the four-setting play did; separate runs differed by where the owner stood.

| where | applies |
|---|---|
| BlueSCSI firmware | Y: USB, radio and print share one loop |
| sound (SB, dock, headset) | Y: one output at a time (owner, 12-15) |
| Mach8 | N |
| tray/Control Panel | Y: its selector sets the limits |

## F6: three print faults, found one build at a time

`usbfix1` to `usbfix4`: port never selected an alternate setting (read against Linux
[usblp.c](https://raw.githubusercontent.com/torvalds/linux/v6.12/drivers/usb/class/usblp.c)), chunks lost on a withdrawn
packet, a packet sent twice. Each showed on paper, not in a counter; `T130X` was cleared by the 64-byte gap pattern.

- The freeze left with `usbfix1` and its cause is "not proven". Same file, causes 4 and 5: start-up retries and the
  Wi-Fi move are untested.
- Lesson: a symptom that goes away with several changes at once is a note, not a closed bug. The README says so.

| where | applies |
|---|---|
| BlueSCSI firmware | Y |
| DOS tools | Y: `DOCKDOS` LPT2 and COM2 proved on the first dock (ADM8515, 12-13); this dock not run |

## F7: sessions

- 104 commits in the week, 47 `Docs:`. Subjects stay short. The handoff `next_session_2026_12_15c.md` grew by appended
  sections ("Late addition", "HEADSET PLAYS") into four states in one file. Rewrite at each state change.
- The two Windows shutdown faults (0D at 06E7:0B60 after sound; stuck "please wait" with none) have a driver fix proved
  only for the stall. Shutdown: untested with the new driver as of 12-15.
- `dock_chips_research_2026_12_18.md` lists sources that did not answer, with URLs. Keep doing that.
- The retrospective is written here at the end of the batch, as the 12-11 W5 asked.

## Work items

- W1 firmware: **prove 0062 and 0065 on the card**, one boot each, by a run that forces the failure (restart with the dock
  left powered; the fault followed flash restarts). Owner beside the machine. local
- W2 `DOCKSND.VXD`: cut buffer-level asks (48 a second) to an event or 100 ms wait; measure with the headset. #50
- W3 `dock_hubs_2026_12_14.md`: the PS/2 device behind the ACP45EUZ (low speed, never starts) now has its skip; record
  what it is. local
- W4 shutdown: clean restarts after sound with the new driver, owner present (`next_session_2026_12_15c.md`). #50
- W5 skills `repo-hygiene`/`inboard-hw-debug`: add "a recovery path is unproven until it has run" and "watch the log of a
  self-acting build". **Needs owner approval.**
- W6 `docs/worklist.md`: tie "What can run at once" to F5 numbers; move done sound and tray items to
  `worklist_done.md`. **Needs owner approval.**
- W7 handoff template: rewrite state, do not append.

## Top carry-overs

W1 (recovery proof), W2 (status-read cost), W4 (shutdown), W5 (skill lines).
