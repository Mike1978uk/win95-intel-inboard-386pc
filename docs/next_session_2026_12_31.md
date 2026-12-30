# Next session (written 2026-12-30, evening)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.

## First: replies and downloads

1. `python tools/watch_downloads.py` shows which counts moved. `N53C400.ZIP` and `WD33C93.ZIP` started at 0 on 12-30; the first download of each is our own check.
2. Open the pages in [`replies_to_check.md`](replies_to_check.md).
3. Look for Vortex286's and red-ray's answers on the `WD33X.MPD` trojan alarm (Inboard thread, reply 118). False alarm: scans clean here, and it rebuilds the same from
   the source. New thread for the three cards: https://www.vogons.org/viewtopic.php?t=113614. Texts: [`draft_vogons_n53c400_2026_12_30.md`](draft_vogons_n53c400_2026_12_30.md).

## Done 12-30

- **Rancho RT1000B, Longshine LCS-6821N, Corel LS2000:** DOS and Windows 95 drivers, version 1, 86Box only. All three work on an 8088 XT; the Corel with a modified ROM.
  [Page](../dist/n53c400/README.md), [tests](captures/2026-12-30_n53c_drivers/README.md).
- WD33C93 drivers published and posted; CEI 3Plus correction merged in 86Box (#10724).
- The makers' own drivers fetched and run beside ours.

## Next

1. **Review across all our SCSI drivers** (Sonnet): one table of cards and what each can do, then a skill for making the next one.
2. **`T130ASPI.SYS` and `T130X.MPD`:** bring over the fixes from the new drivers (bus held after a device reset; stock 86Box). Needs the real card.
3. **T130B request to 86Box:** gates left to run. It also lets the Rancho start. [Draft](draft_86box_two_prs_2026_12_29.md).
4. **BlueSCSI on the new cards:** network proven in Windows. Sound, printing, USB and DOS networking not tried.
5. **`86box_next`:** the merge of `version/next` is staged and built (`build_1230`), not committed. Compare Windows start-up time with the build before, then commit.
6. Windows 95 with the new driver in stock 86Box: the emulator closed before the desktop; find out why.

## Waiting on the owner

- Reporting `WD33X.MPD` to Microsoft as a false alarm (their form needs a Microsoft sign-in).
- Old test folders (`vm_cg_*`, `vm_wg_*`, `vm_wdatxt*`, `vm_cei*`, `vm_diag_*`, and the `86box_*` build trees): list and sizes first, then clear on a yes.
- Real cards to test: none of the three is owned.

## State

- The 5160 is off and was not touched. All beds of this session are closed.
- Test beds and downloads are in the session's scratch folder, which may be cleared; nothing there is needed again.
