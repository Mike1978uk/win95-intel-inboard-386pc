# Public pages audit, 2026-12-11

Scope: `README.md`, `features/*.md`, `dist/README.md` and `dist/*/README.md`, `FIXES.md`, `bluescsi/*.md`, `CONTRIBUTING.md`.
Checked against: git log since 2026-11-01, `docs/worklist.md`, `docs/worklist_done.md`, `docs/next_session_2026_12_11.md`,
`docs/5160_tuned_config.md`, open issues (12), `gh pr list --repo 86Box/86Box --author Mike1978uk` (24 merged).

Checks that passed:
- `python tools/repo_check.py --issues`: `0 problem(s)`.
- Relative links in README and `features/`: all resolve to tracked files. The four hits (`drivers/`, `.claude/skills/`) are directories.
- Upstream: 24 merged 86Box PRs, matching `features/upstream.md` and README. "27 contributions" = 24 + 2 + 1.
- Progress counts: "12 open, 43 done" is true today, but typed by hand.
- FIXES.md, `xtide-driver.md`, `wallpaper.md`, `retired.md`, `contributors.md` and `system-fixes.md`: no stale claims found beyond F16 and F19.

Cause categories: (a) fact restated in several places, (b) number copied instead of linked, (c) generated page not regenerated,
(d) work landed, feature page not updated, (e) other.

## Findings

All the BlueSCSI findings share one cause. The 12-10 work (wired dock, print port, fixes) landed in 8 commits after the last page edit
(`817b367c`, 12-10 morning). No page was touched by the later commits `1a3297dd`, `492e7a22`, `c5b8db3f`.

| # | Where | Stale text | True now, evidence | Cat |
|---|---|---|---|---|
| F1 | README:27 | "Next: Windows 95 printing straight to it" | Win95 prints to port `BLUESCSI:` with no prompt, `1a3297dd`; proven on Wi-Fi and wire, `docs/next_session_2026_12_11.md` | d |
| F2 | README:27 | "34 firmware patches" | `bluescsi/firmware/` holds 0001-0037 (37 patches) | b |
| F3 | README:27, dist/README:44 | Firmware link `BlueSCSI_Pico_2_DaynaPORT.uf2`, sold with clock, proxy, dock, print | That uf2 is built from 0001-0015 (`dist/daynaport/README.md:52`). Clock (0019), proxy (0016-0020), print (0025, 0032-0035), wire (0028-0037) are not in any downloadable file. dist/README row lists only "several devices, faster network, remote reboot" | d |
| F4 | README:24 | "1.045 times the speed ... pixel-identical in all 35 drawing tests; 16-bit colour" | Issue #49: the run predates 16-bit colour and DirectX and was not repeated. `features/mach8-driver.md:52,56`: current build is 0.975x the previous one, 36 tests. README joins an old number to new features | a |
| F5 | README:23,27; dist/README:17; bluescsi.md:5; dist/daynaport/README.md:7; storage-drivers.md:5; windows95-on-xt.md:37 | Status of the network driver and T130X: "Shipped / preview", "Shipped; tested on the 5160", "Preview", "Shipped; real machine" | Same package, three words. README and bluescsi.md say Preview; dist/README and windows95-on-xt.md say Shipped | a |
| F6 | progress.md #50 row (updated 2026-12-07); issue #50 status block | "USB Ethernet driver is parked after boot hangs"; "the print converter still runs on a PC ... moving it onto the Pico is next"; "Next: the print converter on the Pico" | Dock Ethernet carries the 5160 at 96/62 KB/s (`94281045`, `7cdf91de`); the card converts and prints (`99b058f8`); Win95 print port (`1a3297dd`). The page copies the issue block, and the handoff lists "Issue #50 status comment (drives `features/progress.md`, stale)" as owner-to-do | c |
| F7 | progress.md #61 row (issue #61 block, 2026-12-06) | "Next: a firmware change that holds a network read until a frame arrives" | Parked-READ doorbell shipped 12-05 (`51b1069f`, `febe01f1`, `99d7abce`); issue block was already behind when written | c |
| F8 | bluescsi.md:99,102-122 | "patches 0001-0015", "against BlueSCSI-v2 `5e64e3b`", table stops at 0015 | `bluescsi/firmware/README.md`: 0001-0037, base `14cf3498` plus jcs's #464 merge. 22 patches (0016-0037) undocumented on the page | d |
| F9 | bluescsi.md:145,179 | "Not yet: Windows 95 printing straight to the board with no manual step" (twice) | `1a3297dd`, `drivers/bsmon/` (BSMON.DLL, BSMINST.EXE) | d |
| F10 | bluescsi.md:181 vs :20-24 | "TLS offload ... Assessed only; nothing built" | Same page says the board proxies `https://` pages (patch 0020, `45aa4600`, browser phase 3 TLS `a655cd88`) | a |
| F11 | bluescsi.md:92,178 | Tray row has no wired-link icon; planned table says `See "USB dock" below` | Link icon shipped in source `c5b8db3f` (firmware 0037, socket on wire, bars on Wi-Fi). The USB dock section is above the table, not below | d |
| F12 | dist/daynaport/README.md:7; bluescsi.md:5 | "the 5160 has since moved to a later test build (patch 0016, not released)" | Card runs `P2H21_tray1`, patches to 0037 | d |
| F13 | dist/README.md, every features page | No mention of the print port monitor | `drivers/bsmon/` has BSMON.DLL, BSMINST.EXE; nothing in `dist/`; grep for `BSMON` and `BLUESCSI:` in README, features, dist READMEs finds nothing. A shipped, working feature has no download and no page | d |
| F14 | upstream.md:13,107-112 | "Nine firmware patches ... against `5e64e3b` ... nothing has been submitted yet"; "state checked 2026-12-06" | 37 patches, rebased onto upstream main with #464. Whether any are offered is for the owner; the count and base are wrong | d |
| F15 | bluescsi/REPORT.md:3, DESIGN.md:3, NEXT_TESTS.md:3, ISSUE_UPDATE.md:3, USB_PLAN.md:3, REMOTE_ACCESS.md:3 | "Built, untested on the 5160"; "Nothing here is built"; "Nothing built" | Hosted LUNs, USB host, Toolbox put and TBGET all run on the card. These are dated notes whose status lines read as current. Only RESELECT_PINS and SURVEY are fine as history | e |
| F16 | CONTRIBUTING.md:15; xtide-driver.md:165,184 | "report on #21"; "#24" as the open test | Both closed (#21 2026-09-05, #24 2026-09-07). A visitor following the call for XT-IDE results lands on a closed issue. Also: no open issue exists to receive them | e |
| F17 (fixed 12-11) | directx.md:185 vs progress.md #58, worklist X19 | "Seen on the card and in 86Box" (blue screen) | Issue #58: "seen on the card only"; worklist X19: "Bed same sequence clean: card-only" | a |
| F18 (fixed 12-11) | directx.md:188 | "DirectInput ... not looked at" | Issue #58: "a probe is written, not yet run on the card" | d |
| F19 | windows95-on-xt.md:43,47,48,72; upstream.md:65,69,81; tools-and-skills.md:44; contributors.md:4,153 | "What works, per the README: ... a 3Com 3C509B network card" and other facts sourced from `docs/archive/README_2026_12_06.md` | The 3C509B is disabled; the BlueSCSI is the network. Pages cite a frozen file as if it were live, so the facts cannot update | e |
| F20 (fixed 12-11) | docs/worklist.md:81,83; docs/worklist_done.md | Print item still open with no Win95 print port; no done entry for BSMON, tray link icon (0037) | The source of truth lags its own handoff (`next_session_2026_12_11.md` "Done 12-10"). Item 12-10 print port and tray icon belong in `worklist_done.md` | e |

Count: (a) 4, (b) 1, (c) 2, (d) 9, (e) 4. Total 20.

## Facts that appear in more than one page

| Fact | Copies | Diverged |
|---|---|---|
| Network driver status (Shipped / Preview) | README, dist/README, bluescsi.md, dist/daynaport README, storage-drivers.md, windows95-on-xt.md | Yes (F5) |
| Firmware patch count and range | README, bluescsi.md (x3), dist/daynaport README, upstream.md, dist/README, firmware README | Yes: 34 / 0015 / nine / 37 (F2, F8, F14) |
| Mach8 1.045x, 35 tests | README, mach8-driver.md, progress.md, issue #49 | README lost the caveat (F4) |
| What the BlueSCSI board does (print, clock, proxy, wire) | README row, bluescsi.md (5 places), progress.md, issue #50, dist/README | Yes (F1, F6, F9, F10) |
| DirectDraw blue screen: where seen | directx.md, mach8-driver.md, progress.md, worklist X19 | Yes (F17) |
| "Open issue to report on" | CONTRIBUTING, xtide-driver.md | Closed issues (F16) |

## Recommended structural changes, ranked

1. **One status per deliverable, in `features/<page>.md` line 5 only.** README grid, dist/README and dist/*/README link or quote
   nothing but the word, generated from that line. Fixes F5 and half of F1, F9, F12. Concretely: extend `tools/repo_check.py` to
   fail when the status word in README, dist/README and the page's `**Status:**` line differ.
2. **Patch count and range live in `bluescsi/firmware/README.md` only.** README, bluescsi.md, upstream.md say "see the patch list"
   and link it. Add a `repo_check.py` rule: any "patches 0001-00NN" or "NN firmware patches" in a public page must equal the
   count of `bluescsi/firmware/00*.patch`. Fixes F2, F8, F14.
3. **Regenerate `features/progress.md` as a gate, not a habit.** `repo_check.py --issues` already compares status blocks with
   comments; add: fail if `features/progress.md` differs from `tools/progress_page.py` output (needs `gh`). Update the issue
   status block in the same commit that lands work for that issue (the handoff names #50 as owed). Fixes F6, F7.
4. **Retire the pointer to `docs/archive/README_2026_12_06.md` as a fact source.** Replace each link in F19 with the live doc
   (`docs/5160_tuned_config.md`, `docs/what_worked_and_what_didnt.md`) or drop the claim. Add a `repo_check.py` rule: no
   `features/` link into `docs/archive/`.
5. **Put a status header on every note in `bluescsi/`**: "Historical, 2026-12-03" or a link to the current state. Fixes F15.
6. **Closed-issue links.** `repo_check.py`: a "report on #N" or "open" statement that names a closed issue fails. Open a new
   open-ended issue for XT-IDE card reports (owner decides). Fixes F16.
7. **Ship what the front page sells.** F3 and F13: refresh `dist/daynaport/` firmware and tray to the card's build and add
   `dist/bsmon/` (or hold the README claims until they are in). Rule: a README row may name only features whose files are in `dist/`.

## Gate to add to repo-hygiene section 11, "When something ships"

Add as step 5 and a check:

> 5. **A commit that closes or changes a worklist item with a public effect updates, in that commit, the page it affects.**
> Before committing a change under `bluescsi/firmware/`, `drivers/`, `tools/` or `dist/`, run
> `git diff --cached --name-only` and name the `features/` page for it (BlueSCSI: `features/bluescsi.md`, `README.md` row,
> `dist/daynaport/README.md`). If none is staged, say why in the commit body. The same commit moves the worklist item to
> `docs/worklist_done.md`, and the session's last commit regenerates `features/progress.md`.
> `python tools/repo_check.py --issues` must also print `0 problem(s)` for: status words equal across README, dist/README and
> the page; firmware patch counts equal the file count; progress.md equals the generator output; no link from `features/` into
> `docs/archive/`; no "report on #N" naming a closed issue.

The existing gate ("When something ships, in the same session") failed on 12-10 because it is a session-end list. The BlueSCSI
commits landed one by one and no commit was blocked on a page. A per-commit check against staged paths is cheap and would have
caught F1, F8, F9, F11, F12, F13.
