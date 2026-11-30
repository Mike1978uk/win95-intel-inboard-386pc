# M8DD run-stats counter on the bed (2026-11-30)

Bed `vm_5160_dbg`: M8DD32 `8e4fa40b` (commit 73a0168), release SBDS `7a68e0bd` back in place of the trace
build. `M8DDB modex cnt1130`, run by the agent, exit 0. `HKLM\Software\M8DD` read before (11-26 Doom run,
old 11-value format) and after (17 values: this run).

| Clock | Calls | Ms | Fps100 | GapMax | Slow100 | Paused ms |
|---|---|---|---|---|---|---|
| Flip   | 56    | 2,500 | 2,120 (21.2/s)  | 152 | 1  | 3,379  |
| Unlock | 3,837 | 7,426 | 51,535 (515/s) | 988 | 11 | 19,180 |

- Flip check passes: 21.2/s against M8DDB's own `mx_flip` 21.63 and `mx_flipblt` 21.43 ops/s. The two
  set-up gaps between those tests went to `PausedMs`, as intended.
- Unlock is a mix of seven tests (`mx_lock` alone 3,670/s), so there is no single bench number to check it
  against; Doom is that check. Locks = Unlocks = 3,837; PageIns 617; EngineWrites 0.
- **Open:** `UnlockGapMaxMs` 988 sits just under the 1 s pause limit (`mx_frame` 770 ms/op). Doom at
  640x480 ran ~1.5 locks/s on 11-26, with page-ins: a frame over 1 s would be counted as a pause and
  raise the rate. Owner to decide whether to raise `M8DD_RUN_PAUSE` before the Doom run.
