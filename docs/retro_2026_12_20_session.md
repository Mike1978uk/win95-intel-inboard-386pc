# Retrospective: 12-20 Wi-Fi join race, printer not taken, bench noise

Read from the docs named; nothing built or run. Applies: Y yes, N no, ? unsure. Owner approval needed for W-items
that touch skills or the work list.

## F1: "still" is not "idle"

M8FINE refined the screen when it was still. `mem_to_mem` draws into memory bitmaps and `cursor_move` moves only the
pointer, so the screen was still while the machine was busy: 25 ms of sends a call. `mem_to_mem` 68/64/247 ops/s with
it, 237-270 without; `cursor_move` 271-349 against 1,210-1,285. The driver now counts every blit, output, pixel call
and pointer move as activity (`captures/2026-12-20_bench_noise/README.md`; `worklist_done.md`, "Bench noise").

| where | applies |
|---|---|
| Mach8 driver | Y: fixed. Other drawing entry points not on the activity list would repeat it (`m8_fb16_drawn` callers) |
| BlueSCSI firmware | ?: the 0065 reset waits for "USB quiet" (`bluescsi/firmware/README.md`); quiet on USB is not quiet on the 53C80 or the network |
| `DOCKSND.VXD` | ?: buffer-level asks run on a timer, 48 a second (`retro_2026_12_19_dock_tray.md` F1), whatever else the bus is doing |
| Wi-Fi power save | ?: "let Wi-Fi doze while the headset plays" (12-19 F5) keys on one signal, the headset |
| agent, tools | ?: any helper that waits for "no screen change" before acting |

- Lesson: a background task that waits for one quiet signal starves or disturbs whatever uses the others. Count every
  kind of work as activity, or ask the owner of the shared resource.

## F2: stop, then start, with the stop's event arriving late

The tray's join was leave, then join. The leave's disassociation arrived 25 ms after the join began, the driver cleared
its join state, and the reconnect timer rejoined with the saved key and ended the host's join as failed. A 3 s retry
after a refusal then fired after the link was up (`captures/2026-12-20_wifi_join/README.md`, owner's first join).
0068 tries only the host's key until its join has a result and cancels the retry when the link comes up.

| where | applies |
|---|---|
| BlueSCSI firmware | Y: fixed for Wi-Fi. Same shape: the dock reset (host unplug then replug, 0065), the restart around Windows, headset connect and drop |
| Windows drivers | ?: `DAYNAIOS` pause then resume, `DOCKSND` stop then start; not read for a late completion |
| tray | Y: `DNTRAY` now ignores "joined" without bit 7 (link up) |
| DOS tools | ?: `DOCKDOS` port close then open |
| Mach8, storage | N |

- Lesson: after a stop, a completion event may arrive after the next start. Give each start an identity, or state the
  rule "ignore events from before this start", and log both with timestamps.

## F3: "present" is not "serviced"

The printer chip (067B:2305) enumerated, so 0065 counted it as started, but no driver held it. `DNTEST dock` said
"parallel absent". 0062 and 0065 both missed it (`captures/2026-12-20_wifi_join/README.md`, `join1`; firmware 0070).
Related: the driver reported "joined" from the start of a join, so the tray drew full bars with no link (0068).

| where | applies |
|---|---|
| BlueSCSI firmware | Y: 0070 for dock drivers. Not checked for the headset, the serial chip, the sound chip |
| tray | Y: bars fixed. The dock dot (12-18) reads "attached but not up" bits; confirm it follows the working state |
| Windows | ?: Device Manager shows a device present with a driver loaded; "present" there is the same weak test |
| `DNTEST`, agent checks | ?: a "found" line that means enumerated, not usable |
| Mach8, storage drivers | N |

- Lesson: test the state the user needs (a driver holds it, the link is up), not the state that is easy to read.

## F4: measure the whole path before optimising

SHOT's 16 s read-back was mostly the file: the BitBlt alone is 3-7 s and falls on repeats (paging of a 1.4 MB DIB
section); a 1.4 MB copy on the card takes 14.9 s. A driver-side 16 to 24 bpp path never ran, because GDI gives a
DIB-section destination to the DIB Engine; it was removed (`captures/2026-12-20_bench_noise/README.md`).

Open items resting on a timing that may include something else:

| item | where it may hide a second cost |
|---|---|
| #41 pace spinning drivers (`worklist.md`) | a 2,000 us wait per command: latency vs bus time on a CD with AIN on, not yet measured whole |
| #49 driver order, glyph and brush work (`worklist_triage_2026_12_03.md`) | Mach8 timings are bench numbers; the bed misprices I/O (memory index) |
| #50 DOCKSND 48 asks a second | the cost per ask is a bus crossing; the 12-19 retro measured the count, not the share of bus time |
| #50 sound with network: 53% (12-19 F5) | cause "consistent, not proven"; the transfer slot is a guess |
| any card file copy or capture timing | includes disk and paging, as here |

- Lesson: split a long time into its parts with one timer per part before writing a fast path. `SHOT time` did this and
  took minutes.

## F5: a handoff claim without evidence

12-19's handoff said "the card saved the right Wi-Fi key". It was a wrong key kept by 0066 after a one-second link, and
the owner had not re-entered it ("already connected"). A morning went on a refusal that was real
(`captures/2026-12-20_wifi_join/README.md`; the line is corrected in `next_session_2026_12_19.md`).

Claims in the current files that rest on assertion:

| claim | where | what shows it |
|---|---|---|
| "dock reset proven (0065)" in the handoff vs firmware README: ran on `set1`; 12-19 retro: "has not run on this build" | `next_session_2026_12_19.md`, `firmware/README.md` | a log line from the final build; say which build |
| "7 of 8 logs BADAUTH" for the 12-07 item; 12-20 shows a saved-wrong-key cause that day | `worklist.md` (#50 first join) | re-read the 12-04 to 12-11 logs for the leave-then-join order (F2) |
| "no false dock reset on `join2`" | wifi_join README | one start; a healthy dock only |
| "closed: clean with the new driver 12-15, 12-17, 12-18" | `worklist_done.md` (shutdown) | three runs, owner-observed; the "please wait" case is one restart over the agent |

- Lesson: write what was seen, not what was intended, and name how it was checked. A key is checked by a join with it, not
  by a save.

## F6: recoveries that cannot be proven until the fault comes back

0070 joins 0062 and 0065: shipped on the card (`join2`), "not yet needed" (`worklist.md`, dock set-up retried;
`wifi_join` README, Proven / not yet). Also owed: a tray join on 0068, and empty bars with Wi-Fi not connected.

| where | applies |
|---|---|
| BlueSCSI firmware | Y: 0062, 0065, 0070, and the 0067 "saved key refused twice" flag |
| tray | Y: empty bars not seen yet |
| Windows drivers | Y: shutdown "please wait" fix proved for the stall only |
| storage, Mach8 | N |

- What proves each: 0062 a log showing a set-up retry; 0065 a start with a chip missing, then four chips up (it ran
  once, `set1`); 0070 a start where a driver misses its device; empty bars a tray with Wi-Fi in use and the cable out.
- Lesson: each unproven recovery needs its trigger written next to it, and a way to cause the trigger if the owner is at
  the machine. A line saying "not yet needed" does not do that.

## Work items

- W1 firmware: list in the README, one line per recovery (0062, 0065, 0067 flag, 0070), the log line that proves it and
  the way to cause it. local
- W2 firmware: check the headset, serial and sound chip for the F3 test (driver holds it, not just enumerated), as 0070
  did for the dock drivers. local
- W3 firmware: review the other stop-then-start paths (dock reset replug, restart around Windows, headset drop) for the
  late-event shape; log each start with a number. local
- W4 `DOCKSND.VXD`, firmware 0065: check what "quiet" means (F1) before cutting buffer-level asks (12-19 W2); measure bus
  share, not only count. #50
- W5 Mach8: list every drawing entry point against `m8_fb16_drawn`; any not counted as activity lets M8FINE run during
  it. local
- W6 `worklist.md` #50 first join after boot: re-read the saved BlueSCSI logs for the leave-then-join order; 0068 may
  explain the 12-07 refusals. **Needs owner approval.**
- W7 `worklist.md` #41, #49, #50 sound: before the next optimisation, time each part (the F4 table). **Needs owner
  approval.**
- W8 handoff template: a "claims not yet shown" line, one per statement of state (key saved, reset proven). Name the build.
- W9 skills `inboard-hw-debug`: add "a stop's event can arrive after the next start" and "test the working state, not
  presence". **Needs owner approval.**
- W10 agent (`V9x-Remote-Agent` fork): screenshot in strips, no file (X54, the owner's call).
- W11 tests owed on the card: tray join on 0068 with the key; empty bars with Wi-Fi and no cable.
