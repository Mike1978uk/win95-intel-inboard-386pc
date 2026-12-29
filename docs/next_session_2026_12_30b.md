# Next session: SCSI cards for 86Box (written 2026-12-29, 23:10)

Prescribed work goes to a cheaper agent without being asked: Haiku commits, Sonnet chores, Opus diagnosis and driver code.

## First

1. **WDATXT-FASST is merged** (12-29): 86Box #10682, BIOS roms #740. Told Vortex286 on VOGONS (p1465444); watch for an answer about W1 and 350h/360h.
2. **CEI 3Plus** in 86Box: works in 16-bit and 8-bit slots (`docs/captures/2026-12-29_cei3plus_86box/`); gates passed (`docs/captures/2026-12-29_cei3plus_gates/`). Left: the owner's check, his approval of `docs/draft_86box_cei3plus_2026_12_29.md`, then the card and its BIOS.
3. **Mach8 request: third fix.** It does not match the card with LINEDRAW_OPT 00h on the request branch. Find out why before sending.
4. The 256 GB card reads and writes on the 5160, no alternating icons (`docs/captures/2026-12-30_usb_256gb_card/`). Ask: did N: appear by itself,
   and how long was Explorer's wait?

## State

- WDATXT results: `docs/captures/2026-12-29_wdatxt_86box/` and `..._wdatxt_gates/`.
- T130B and Mach8 requests: `docs/draft_86box_two_prs_2026_12_29.md`; gate results in `docs/captures/2026-12-29_86box_two_requests_gates/`.
  Open: is the third Mach8 fix right for the other ATI cards that share the code?
- Floppy errors on the fast Inboard test machine are the test set-up (no Sergey BIOS), not 86Box; `ISPEEDPC`/`FDWAIT` ideas are in
  `docs/captures/2026-12-29_inboard_bed_floppy/`. Open there: the T130B's own BIOS hangs on a plain 8088 XT, with or without our change.

## Then

- DOS driver for the WDATXT: polled first, then DMA. Same chip layer for the CEI 3Plus. Then Windows 95.
- CEI 3Plus: branch `cei-3plus`, worktree `86box_cei`. Ask Vortex286 whether it ever ran in an XT.
- More short-reply lengths in `ASPITST`, on every driver we have: that is what caught the WD model out.
- Questions for Vortex286: does the CEI card work; does the chip take 94h/96h as initiator; W1 13-16; what sits at 350h and 360h.
- How the downloaded manuals and drivers go into the repo (other people's copyright): the owner's decision.
