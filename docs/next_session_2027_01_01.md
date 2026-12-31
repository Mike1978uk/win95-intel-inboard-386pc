# Next session (written 2026-12-31, kept current through the day)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.

## Open actions (nothing here is lost if the conversation is compacted)

1. **New T130B drivers** (uncommitted: `drivers/t130b_aspi/T130ASPI.ASM`, `drivers/t130b_mpd/src/t130x.c`, `build_ledger.tsv`).
   Fixes from the Rancho driver: bus reset when a drive holds the bus after a device reset (DOS), a check for bytes left
   when the chip says it is free, a card reset after a write only under 128 bytes left.
   `T130ASPI.SYS` 3,470 bytes `d8301ab91056f934653679baf248d0d1`; `T130X.MPD` 13,312 bytes `b74328dfec75d76889f13843b3daf72d`.
   Order: DOS on the 8088 and Inboard beds, stock 86Box and ours, published driver as control; 5160 DOS; Windows bed; 5160 Windows
   with the AUTOEXEC rollback. Then publish as versions 3 and 8 (zip, md5s, `dist/t130b`, `dist/t130b_aspi`, `dist/daynaport`).
   **Progress 12-31:** Inboard bed, DOS: new PASS in stock 86Box and ours; published FAILS both (stock: READ(10) adapter 13; ours: wrong data
   after a device reset). 5160 DOS run staged by `C:\DPTEST\VISIT.BAT` (results `C:\DPTEST\N0..N4.TXT`; it restores `CONFIG.SYS` and the old
   driver itself). AFTER IT: delete `VISIT.BAT`, or the next DOSNET start runs it again. If the 5160 does not come back: power cycle, pick LEAN.
   The 5160's screenshot failed (guest error 11, 1460) before the restart; try again after it.
2. ~~Reply to rasz_pl~~ POSTED 12-31 (p=1465738): NCR 53C90 family, board not identified. Watch for an answer.
3. **Microsoft false-alarm report** (12-31: form opened, "Software developer" chosen, stopped at the sign-in; the tab is open for the owner) for `WD33X.MPD` (`e1b6e9bd70d545cae49302afb947edbc`, "Trojan:Win32/Wacatac.B!ml"). Approved by the owner; sign-in is the owner's.
   **12-31 11:20:** DOS proven on the 5160, disk and network. Windows bed: PASS, same speed as before. 5160 now starts the new `T130X.MPD`; the old one
   is `C:\WINDOWS\TEMP\T130X.OLD`, `C:\AUTOEXEC.T13` is the AUTOEXEC before the trial lines, `T130TRY.2` must be deleted once it has started well.
   Publishing edits are scripted in the capture's last step: dist copies, md5s, versions, `dist/daynaport/SHA256.TXT`, `T130B.ZIP`.
4. ~~XT-IDE thread~~ POSTED 12-31: https://www.vogons.org/viewtopic.php?t=113620; home-page line added to three posts. Left: `XTIDE.ZIP` on Releases, so downloads are counted.
4b. **Work list:** T130B fixes, then unattended items (`86box_next` merge, network with dock sound, first Wi-Fi join, tape in the emulator, PC-side tests).
5. **V9x Remote Agent 0.21.0:** has real exit codes and long folder listings, not our screenshot strips. Rebase `strips-780210c` on it, or take the PC scripts only.
6. **Old public links:** `dist/swapcomp` and `drivers/xtide_pdr` no longer exist and may be linked from old posts; offer a pointer page.
7. **Old test folders:** list with sizes for the owner; delete nothing without a yes.
8. **Session end:** work list, done list, replies list, contributor ledger, sources, retrospective, `repo_check.py --issues`, open questions, close beds.

## Done 12-31

- One kind of page per SCSI card, cards grouped together on the front pages, releases corrected (`224285c9`, `d01916cd`, `517eed94`).
- Rancho first post now mentions the T130B with its link. Replies read; nothing else posted.
