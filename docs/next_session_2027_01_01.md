# Next session (written 2026-12-31, kept current through the day)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.

## Open actions (nothing here is lost if the conversation is compacted)

1. ~~New T130B drivers~~ DONE and published 12-31 (`f0f69ba5`). The 5160 runs both; old ones kept as `C:\DPTEST\T130ASPI.OLD` and `C:\WINDOWS\TEMP\T130X.OLD`.
   The trial lines stay in its `AUTOEXEC.BAT` (after the MWEB line) and do nothing until `C:\WINDOWS\TEMP\T130TRY.1` exists. For screenshots use
   `RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1 -EndpointHost`; the 0.12.0 script's fail.
2. ~~Reply to rasz_pl~~ POSTED 12-31 (p=1465738): NCR 53C90 family, board not identified. Watch for an answer.
3. ~~Microsoft report~~ SUBMITTED 12-31 11:28, pending: https://www.microsoft.com/en-us/wdsi/submission/40002af6-68e7-4ed2-a773-f1d8bcec7e62 (owner's sign-in). Their cloud scan says `Trojan:Win32/Wacatac.C!ml`. Reply to Vortex286 drafted in chat, posted p=1465746.
4. ~~XT-IDE thread~~ POSTED 12-31: https://www.vogons.org/viewtopic.php?t=113620; home-page line added to three posts. `XTIDE.ZIP` is on Releases (`xtide-driver`). Its 64 KB figure corrected to about 140 ms 12-31.
0. **FIRST: Yamaha CD-RW (ID 1) missing on the 5160** since start 824, 12-31 11:49, in DOS and Windows; there at start 823. Owner asked to check its power.
0a. **THE 5160 NEEDS A RESTART AT THE MACHINE (12-31, about 14:00).** Agent gone, ping and file sharing answer. Look at the screen first. The BlueSCSI runs test firmware `ack1`
    (0 losses in 400 rounds). Its SD card holds `ack2`, copied but not checked: **the BlueSCSI installs it at its next power-up.** If it does not come back: `C:\bs\P2H21_files10.uf2`, by hand.
    Then: read-back of 1 MB with `TBGET` again on the firmware that is running, to see whether the stall repeats. Built with `/c/bs/build_p2h21bt.sh`, not `build_p2h21.sh`.
0b. ~~Why the BlueSCSI and T130B lose a byte~~ CAUSE FOUND 12-31, firmware not final. Was: **why the BlueSCSI and T130B lose a byte** ([finding](captures/2026-12-31_lost_byte/README.md)). First try: a firmware test build whose `scsi_accel_async_write` looks at ACK twice before
    going on (one change; `WIDEDIAG 5 100 43` in DOS counts the losses, 18 in 400 rounds without it). Not `req_delay_cc`: it needs SpeedGrade Custom, which changes the clock Wi-Fi and USB run on.
    Upstream BlueSCSI checked 12-31: only build housekeeping since our base (12-04), no report of this.
0c. **Also open:** publish `N53CASPI.SYS` (built, passes on 386 and 8088 beds) once `N53CX.MPD` has a Windows bed; 86Box's `+6`/`+7` for the T130B (real card has proved it, both ways): draft for the owner;
    offer our strip screenshots to the V9x agent's author: draft for the owner; tell Simon; XT-IDE: the driver has nothing left to give, big folders do ([figures](captures/2026-12-31_xtide_speed/README.md)).
0d. ~~32-bit reads in `T130X.MPD`~~ DONE 12-31, version 9 on the card; DOS version 4 in `C:\DPTEST`; old ones `C:\WINDOWS\TEMP\T130X.OLD`, `C:\DPTEST\T130ASPI.OLD`. Was: **32-bit reads in `T130X.MPD`** ([why](wide_transfers_scsi_2026_12_31.md)): `ScsiPortReadPortBufferUlong`, 32 per block, as a build option; roll-back armed; read-only checks first.
    Test driver source: [the change](captures/2026-12-31_t130b_32bit/test_driver.diff).
4b. **Work list, unattended:** network with dock sound, more DaynaPORT frames per READ, long stops of `T130X.MPD` ([figures](captures/2026-12-31_freeze_times/README.md)),
   the `86box_next` merge (staged and built, not committed; compare Windows start-up time first).
5. **V9x Remote Agent 0.21.0:** has real exit codes and long folder listings, not our screenshot strips. Rebase `strips-780210c` on it, or take the PC scripts only.
6. **Old public links:** `dist/swapcomp` and `drivers/xtide_pdr` no longer exist and may be linked from old posts; offer a pointer page.
7. ~~Old test folders~~ DELETED 12-31 with the owner's yes. Kept: `86box_basegate`, the standard 86Box for tests. Branch `wdatxt-fasst` is only in `86box_upstream`.
8. **Session end 12-31:** records and retro done, beds closed. Not run: `repo_check.py --issues`.

## Done 12-31

- One kind of page per SCSI card, cards grouped together on the front pages, releases corrected (`224285c9`, `d01916cd`, `517eed94`).
- Rancho first post now mentions the T130B with its link. Session counts and deliverables: [session log](session_log.md); retro: [12-31](retrospective_2026_12_31.md).
