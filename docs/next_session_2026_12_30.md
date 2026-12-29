# Next session: Simon's database test, then BlueSCSI features on any SCSI card

Opus: driver code, diagnosis, readings, card runs. Haiku agent: every commit and push. Sonnet: research and bed chores. No Fable unless the owner says so.

## 1. First, with the owner

1. **Simon:** wrote on 12-29 (VCF private messages, page 16), the owner answered briefly. Winstone 96 in parts: 0.40 graphics, 0.35 business; **the full run
   stopped in the database test**, which Simon will try again last. Longer reply drafted, offers the newer driver: `docs/draft_simon_2026_12_29.md` (local).
   The owner said "wait": send only on a clear yes. Robin4 is answered.
2. **VOGONS answers "403, not authorized" on every page**, the front page too. The owner tries a phone with Wi-Fi off: if that works, the home address is
   blocked and an admin has to lift it. Do not load the site from here until then. Waiting there: replies in t=112093, thanks to Vortex286
   (`docs/draft_vogons_tmc830_2026_12_29.md`, local, unsent; every post says AI was used).
3. **Two 86Box requests to offer** (owner agreed 12-29: real hardware only, say plainly what users get and what is our own design). Wording for the owner to
   approve: `docs/draft_86box_two_prs_2026_12_29.md` (local). Local branches on `version/next` `7ab894126`, not pushed:
   `ncr53c400-t130b` in `86box_pr_t130b` (4 commits) and `mach8-graphics-ultra` in `86box_pr_mach8` (3 commits). Builds were started 12-29; run
   `ninja -C <folder>/build` again to finish them. Then the gates (`repo-hygiene` section 10, G1 to G11; only G1 done), by a Sonnet agent on copies of
   beds: Trantor's own driver, the other 53C400 cards, the 8514 family, plain VGA. Then fill in the "Tested" lines.
   - Not offered: DaynaPORT+ (our design) and the Super PC BIOS (they have 3.1; ours is Simon's own dump and stays private).
   - `inboard-next` is on the owner's fork since 12-29, `auto-irq9` still there. When the two merge, only those two changes keep it alive; then ask about
     clearing the 30-odd old branches, each checked as merged first.
   - Every ROM we offer goes in our `roms/` too, with a link (owner). All three so far are there.

## 2. BlueSCSI features on any SCSI card (owner, 12-29)

- From the code: the network and dock sound drivers find the BlueSCSI through Windows' own SCSI layer; printing and `TBGET` use ASPI. None names the T130B.
  Only our T130B driver has the doorbell (no polling) and block mode. `USBDRV` has some T130B handling, not read closely.
- **Bed test 12-29:** the network driver works on the TMC-850M and ST01 in 86Box: address, ping, 1 MB each way identical, 18 READs a second when idle
  (`docs/captures/2026-12-29_daynanet_other_cards/README.md`, with where to pick up). Left: the T130B as reference, Device Manager, the disk busy at the same
  time, and the TMC-850M's idle processor use again (9.5%, not settled). Copies `vm_dn_tmc` and `vm_dn_st01` are kept for it; delete them after.
- Then: can `TMCX.MPD` do the doorbell (the card must interrupt when it is selected) and block mode? Sound, printing and USB cards need a real BlueSCSI.
- Correct the pages that say "T130B" where any card should do, once tested: `features/bluescsi.md`, `dist/daynaport/README.md`.

## 3. The 5160

- **Ask the owner first whether it was restarted on 12-29** (they went to do it, with the 2 GB card left in the reader), and what they saw: did the card appear by
  itself, folder icons grey and yellow, the 256 GB card's wait. Settle before measuring.
- **No more stuck DOS sessions** (owner, 12-29). Cause and fix: `docs/captures/2026-12-29_stuck_dos_session/README.md`. `v9xctl` now refuses `DIR`, `TYPE`, `VOL`
  and `IF EXIST`; the refusal has not been run against a machine yet, so try it once on a bed. Next: cut a connection on purpose in a bed.
- On it: firmware `files10` (source `C:\bs\src` `8782512a`, local branch `usb-pegasus`; recovery `C:\bs\P2H21_replug7.uf2`), `DNTRAY.EXE` `7175E75C`,
  `USBDRV.VXD` `90F3214E`. The 2 GB card in the dock may be written; **no other card, the 256 GB one included**.
- With the owner there: set a new wallpaper from `dist/paintdesk/`; do folder icons alternate grey and yellow; put in the 256 GB card for Explorer's wait.
- Unattended after that: Wi-Fi with dock sound, DaynaPORT frames per READ, `GAPS` on XT-IDE and T130X.
- **Explorer's wait on big cards:** `build.ps1 -Trace` logs each request and the time spent in the BlueSCSI; `UDTEST trace` prints the last 512. `from` is the
  distance back from `ud_init`: subtract it from `_ud_init` in that build's map. A loaded driver stays until Windows restarts. The 178 names come in
  0.43 s, so it is not the list. Suspects, not measured: 134 folders looked into for the "+", 16 programs opened for icons, and `go_to` in
  `usb_storage.cpp`, which searches the main folder from the start for each path.
- To tidy: `C:\WINDOWS\TEMP` (`FW*.BIN`, `UC*.BIN`) and `SYSTEM\USBDRB.VXD`.
- The full freeze at 13:28 on 12-29 is not explained: read the log's `SCSI:` lines if it comes back.

## 4. Then

- Vortex286's two cards: research done, `docs/research_wd33c93_cards.md`. Waits on the owner saving `WDATXT.TXT`, `WD83C580A.pdf`, `CEI 3Plus SCSI.zip`
  and `WD7000 3.33.ZIP` into a new empty folder, then go or no-go. Promise nothing before that.
- From Vortex286's VOGONS replies 107 and 108, for `dist/tmc850_st01/BIOS.md` if not there yet: 6.02 is listed on minuszerodegrees as SSI-011SF; 8.4 and 8.5
  work on an 8088 but do not boot unless the PC's BIOS boots 80h; 8.4+ skips removable drives; ST01 3.0 is on theretroweb under seagate-st02;
  3.3.1 to 3.3.5 are SyQuest versions; a 1986 V1.2 (CMS) BIOS exists.
- `docs/worklist.md` for the rest. Beds `vm_mach32b` and `vm_5160_now` run ScanDisk at their next start. Older: `docs/next_session_2026_12_29b.md`.

## Done 12-29

USB cards read and write, Painted Desktop, the SB Pro stutter fix, SCSI ROMs hosted, front page index, what-is-new page and retro
(`features/whats_new.md`, `docs/retrospective_2026_12_29.md`).
