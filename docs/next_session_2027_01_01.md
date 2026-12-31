# Next session (written 2026-12-31, kept current through the day)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.

## Open actions (nothing here is lost if the conversation is compacted)

1. ~~New T130B drivers~~ DONE and published 12-31 (`f0f69ba5`). The 5160 runs both; old ones kept as `C:\DPTEST\T130ASPI.OLD` and `C:\WINDOWS\TEMP\T130X.OLD`.
   The trial lines stay in its `AUTOEXEC.BAT` (after the MWEB line) and do nothing until `C:\WINDOWS\TEMP\T130TRY.1` exists. For screenshots use
   `RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1 -EndpointHost`; the 0.12.0 script's fail.
2. ~~Reply to rasz_pl~~ POSTED 12-31 (p=1465738): NCR 53C90 family, board not identified. Watch for an answer.
3. ~~Microsoft report~~ SUBMITTED 12-31 11:28, pending: https://www.microsoft.com/en-us/wdsi/submission/40002af6-68e7-4ed2-a773-f1d8bcec7e62 (owner's sign-in). Their cloud scan says `Trojan:Win32/Wacatac.C!ml`. Reply to Vortex286 drafted in chat, posted p=1465746.
4. ~~XT-IDE thread~~ POSTED 12-31: https://www.vogons.org/viewtopic.php?t=113620; home-page line added to three posts. `XTIDE.ZIP` is on Releases (`xtide-driver`). **To correct in that post:** "about 80 ms" for 64 KB should be about 140 ms; owner asked 12-31.
4b. **Work list, unattended:** network with dock sound, more DaynaPORT frames per READ, long stops of `T130X.MPD` ([figures](captures/2026-12-31_freeze_times/README.md)),
   the `86box_next` merge (staged and built, not committed; compare Windows start-up time first).
5. **V9x Remote Agent 0.21.0:** has real exit codes and long folder listings, not our screenshot strips. Rebase `strips-780210c` on it, or take the PC scripts only.
6. **Old public links:** `dist/swapcomp` and `drivers/xtide_pdr` no longer exist and may be linked from old posts; offer a pointer page.
7. **Old test folders, about 11.5 GB,** waiting for a yes: `vm_dn_*` 7.9 GB, `86box_cei*` 1.1, `vm_cei*` 0.9, `86box_wd*` 0.7, `86box_basegate` 0.4 (keep: it is the standard 86Box for tests),
   `vm_wdatxt*`, `vm_cg_*`, `vm_wg_*`, `vm_diag_*` 0.1 each.
8. **Session end 12-31:** records and retro done, beds closed. Not run: `repo_check.py --issues`.

## Done 12-31

- One kind of page per SCSI card, cards grouped together on the front pages, releases corrected (`224285c9`, `d01916cd`, `517eed94`).
- Rancho first post now mentions the T130B with its link. Session counts and deliverables: [session log](session_log.md); retro: [12-31](retrospective_2026_12_31.md).
