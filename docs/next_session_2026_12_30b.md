# Next session: SCSI cards for 86Box (updated 2026-12-30, after midnight)

Prescribed work goes to a cheaper agent without being asked: Haiku commits, Sonnet chores, Opus diagnosis and driver code.

## First

1. **WDATXT-FASST is merged** (12-29): 86Box #10682, BIOS roms #740. Told Vortex286 on VOGONS (p1465444); watch for an answer about W1 and 350h/360h.
2. **CEI 3Plus is offered** (12-30): 86Box #10686, BIOS roms #741. Check both are merged. Vortex286 told on VOGONS (p1465450); asked whether it ever ran in an XT.
3. **Mach8 request: third fix.** It does not match the card with LINEDRAW_OPT 00h on the request branch. Find out why before sending.
4. The 256 GB card is done on the 5160: N: appears by itself after a restart, Explorer shows it almost at once, no alternating icons, read and write
   compare identical (`docs/captures/2026-12-30_usb_256gb_card/`).

## State

- WDATXT results: `docs/captures/2026-12-29_wdatxt_86box/` and `..._wdatxt_gates/`.
- T130B and Mach8 requests: `docs/draft_86box_two_prs_2026_12_29.md`; gate results in `docs/captures/2026-12-29_86box_two_requests_gates/`.
  Open: is the third Mach8 fix right for the other ATI cards that share the code?
- Floppy errors on the fast Inboard test machine are the test set-up (no Sergey BIOS), not 86Box; `ISPEEDPC`/`FDWAIT` ideas are in
  `docs/captures/2026-12-29_inboard_bed_floppy/`. Open there: the T130B's own BIOS hangs on a plain 8088 XT, with or without our change.

## Then

- DOS driver for the WDATXT: polled first, then DMA. Same chip layer for the CEI 3Plus. Then Windows 95.
- CEI 3Plus: branch `cei-3plus`, worktree `86box_cei`. Its driver must also cope with an 8-bit slot, where the card's own BIOS hangs on an XT.
- T130B request: Windows 95 and gates G3, G5, G6, G8 are still to run. Its results so far show no fault from our change.
- One page for all the SCSI cards, T130B included: what each supports, its limits, its drivers. Then offer 86Box's documentation a link.
- Version tables for the other `dist/` pages, as on the SCSI driver page. Offer to update the first post of VOGONS t=113592.
- More short-reply lengths in `ASPITST`, on every driver we have: that is what caught the WD model out.
- Questions for Vortex286: does the CEI card work; does the chip take 94h/96h as initiator; W1 13-16; what sits at 350h and 360h.
- How the downloaded manuals and drivers go into the repo (other people's copyright): the owner's decision.

## Waiting on

- 86Box: #10686 and roms #741.
- Simon: what the Winstone database test showed, and the size of the `TMCX.MPD` in use.
- Vortex286: the questions above, and the TMC-830 test. Disruptor and mkarcher: ST01 test, about 2027-01-11.

## Not done at the end of this session

- The retrospective for this batch (two SCSI cards, the 256 GB card): what helps our own drivers and cards. A Sonnet agent, first thing.
- Clearing up, once the CEI card is merged: beds `vm_wdatxt*`, `vm_cei*`, `vm_cg_*`, `vm_wg_*`, `vm_diag_*`; worktrees `86box_wdatxt`, `86box_wdbase`,
  `86box_basegate`, `86box_cei`, `86box_ceibase`. Keep `vm_wdatxt` and `vm_cei` for the drivers. `N:\CLAUDE_TEST` on the 256 GB card can go.
