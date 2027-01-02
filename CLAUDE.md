# Project Context

Windows 95 on a real IBM 5160 fitted with an Intel Inboard 386/PC. This repository holds:

1. **`drivers/`** — the Windows 95 storage drivers written here, which are now the main
   deliverable: `xtide_mpd` (shipped), `trantor_t130b` (shipped), `imation_ls120` (LS-120
   reverse-engineering; `imation_ls120_mpd` is RETIRED - the vendor driver supersedes it),
   `xtide_cdrom`
2. **`86box_full/`** — 86Box fork with the Inboard 386/PC hardware model (`src/device/inboard386.c`)
3. **`hardware/`** — real 5160 reverse-engineering (INBRDPC.SYS, PAL/GAL analysis)
4. **`vxd-patches/`, `custom_vkd/`, `ivt68fix/`, `mach8_w31_display/`** — the
   guest-side fixes, Windows 95 and Windows 3.x
5. **`dist/`** — the published artefacts, byte-identical to what was tested
6. **`docs/`** — the writeup, plans, handoffs and correspondence
7. **`roms/`, `references/`, `test_harness/`, `tools/`** — ROMs, third-party specs, real-mode
   test programs, deployment and capture scripts

`86box_upstream/` is a working clone, gitignored. It is **not** pristine — it carries this
project's own diagnostic commits and feature branches (currently `lpt-epat-bridge`), so never
diff against it to decide what is upstream.

See `README.md` for the quick start and `docs/what_worked_and_what_didnt.md` for the fix inventory.

## Writing rules

Credit: these are adapted from [Fabien Sanglard's `agent.md`](https://fabiensanglard.net/agent.md/index.html),
suggested by @andrew-hoffman on issue #3 — the git history had become hard to read.

### Commit messages

- **Subject: 50 characters, 72 absolute maximum.** Capitalised, no trailing period,
  imperative mood ("Fix the alias", not "Fixed the alias").
- **Body: 5 lines or fewer, wrapped at 72.** Say *what* and *why*, never *how* — the diff
  already says how. If it needs more than 5 lines, it needs a doc.
- **Ramble in the plan files, not in the history.** Long reasoning, elimination logs,
  measurement tables and handoff notes go in `docs/`; the commit links to them.
- One logical change per commit. Do not touch unrelated code in the same commit.

### Pull requests (upstream 86Box especially)

- Title and opening paragraph must stand alone. A reviewer should know what broke, why,
  and what the fix is, without reading the diff.
- State what was tested and on what. Say plainly what was *not* tested.
- Minimise changed lines. No drive-by reformatting.

### Code comments

@andrew-hoffman, on [issue #22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22),
2026-09-13 — apply this from the next commit, not "later":

> *"comments should document why code does what it does, not what the code used to do, it
> leaves a lot of comments about things that don't happen anymore. That's what the Git
> history is for"*

- **A comment explains why the code is the way it is.** State the constraint — the register
  is write-only, the FIFO has no back-pressure, nInit is the reverse request. Not the story
  of how we found out.
- **No dated war stories in source.** "Measured 2026-09-13 as 145 bytes lost" belongs in the
  commit message and in `docs/`. The diff already records what changed, and a comment about
  behaviour that no longer exists is worse than none — it describes a program nobody is
  running.
- **Delete a comment when its bug is fixed**, the same way a diagnostic hook goes when its
  question is answered (`inboard-hw-debug` technique 21).
- Keep the one exception the project has earned: a comment that stops someone re-breaking
  something — *"do not raise this, the port aliases onto the 8259"* — is a live constraint,
  so it stays. Say the constraint, not the incident.

### Comments are a canary — @JoshRodd, 86Box/86Box#8010, 2026-09-20

> *"double-check comments it writes to make sure they are not non-sensical ... Comments
> going off the rails could mean code is off the rails, too."*

- **Re-read every comment in a file you generated or ported**, before it is committed and
  certainly before it is submitted. A comment describing a different device, a function
  this file never calls, or a bug that was fixed elsewhere is evidence the code was moved
  without being understood.
- **Porting carries comments with it.** `lpt_bpck.c` went out in #8012 still talking about
  the LS-120, `rdisk_*` functions it does not call, and a dated WRITE(10) diagnostic — in a
  read-only CD-ROM. Caught by this rule within an hour of it being written down.

### Alert, do not fix — same source

> *"don't tell it to just 'fix it'; tell it to alert you but NOT make any changes so you can
> manually review what went wrong."*

- When something looks wrong in work already committed, pushed or submitted: **say what is
  wrong and stop.** Do not open an editor. The owner decides whether it is fixed, reverted,
  or left.
- **Owner's override, 2026-10-10:** a known breakage in work *we* built or modified is fixed fully, and
  the owner is told what was wrong and what was done. *"my rules override those of others - of course i
  need to know of issues and it can be decided."* Alert-and-stop is for anything not ours or not settled.
- This is stronger than the general "ask before outward-facing actions": it applies to the
  *local* tree too, because a silent fix destroys the evidence of how it went wrong.

### Hand-written for humans — same source

> *"would you be comfortable making sure to hand-write PRs? ... it can be frustrating when an
> AI responds with a comment to a human who typed a comment out."*

- **PR text and replies to people are the owner's to write.** Draft on request; never post.
  Already covered under Git, GitHub, docs — restated because it was asked for directly by a
  maintainer after it was breached on #8010.
- **Audit generated code, especially a whole new file.** @JoshRodd's phrase for the failure
  mode is *"vibe rot"*: a codebase several agents have contributed to without anyone reading
  the result. A 1,000-line file that compiles is not a file that has been reviewed.

### Prose

- Use as few words as possible; pick every word deliberately.
- No superlatives, no self-congratulation, no "comprehensive"/"robust"/"seamless".
- Negative results are worth recording, but in one line — see `docs/what_worked_and_what_didnt.md`.

## Use the skills — without being asked

This file loads every session; the skills do not. **Invoke the matching skill BEFORE deriving an
approach, not after.** Each one exists because the approach was already worked out the hard way,
and re-deriving it wastes a session and repeats mistakes that are already written down.

**Route by what the task is, first.** The domain decides the skill; the symptoms below are
just the common cases.

| If the work is… | Use | Typical triggers |
|---|---|---|
| **Git, GitHub, docs** — commits, PRs, issues, releases, the README, anything public-facing | **`repo-hygiene`** | `git status` has drifted; raising or merging a PR; closing an issue; shipping a patched file; before pointing anyone new at the repo; asked whether things are tidy or current |
| **The emulator or the real 5160** — a bug, a hang, a device, timing, POST | **`inboard-hw-debug`** | Boot hang, black screen, POST code, device not detected, reset, timing mismatch. Also before proposing *any* new diagnostic approach — check the numbered techniques first |
| **A driver whose data is wrong** (a sub-case of the above, common enough to be its own skill) | **`win9x-dma-driver-audit`** | Distorted audio, garbled transfers, stalling reads — the device works but the bytes are wrong. Also before trusting any Windows 9x driver on this machine |

If a task spans two domains — fixing an emulator bug *and* then raising the PR for it — use each
skill at the point its domain starts, not both up front.

Two rules that apply to all of them:

- **Do not assert what the skill would have checked.** The last time tidiness was asserted rather
  than the pass run, it missed four stale claims and a self-corrupting command in a skill file.
- **Keep them current.** A technique that resolves *or rules out* a real bug gets written back,
  including retractions — several numbered techniques carry corrections to their own earlier
  conclusions, and those are the most valuable lines in the file.

**But don't burn tokens on them.** A skill is a once-per-topic load, not a per-step ritual:

- **Once per session per skill.** Already loaded this session? Follow it; don't reload it.
- **Not for mechanical work.** A one-line edit, a commit, a grep, answering a question from
  context — just do it. The trigger is *starting a new investigation* or *a real tidy pass*,
  not touching a file the skill happens to mention.
- **Not to confirm what you already know.** If the answer is in the conversation, use it.

**Never use `$1` or `$2` in a skill file.** They are substituted with the skill's invocation
arguments at load time and will silently corrupt the surrounding command.

## Working rules

- **Never `git add -A`.** Stage deliberately. This tree carries large untracked VM
  directories and emulator dumps by design.
- Verify a claim before committing it. `stat` the built exe against `git log` before
  trusting a test run; re-read GitHub state after any `gh` write.
- **The work list stays lean** (owner, 2026-12-02): one list, `docs/worklist.md`, grouped by component with
  graphics together; no item cap and no separate backlog (owner, 12-03). One or two lines per item, tied to a
  GitHub issue or marked local once picked up. Progress goes in the linked doc, never in the item.
  An item done moves to `docs/worklist_done.md` in the commit that lands it; one not worked for a month goes
  under its section's `### Later` or is dropped, the owner's call. Issues stay as short as the list: the opening
  states the goal, comments record results in a line or two with the link.
- **DOS and Windows keep pace** (owner, 2026-12-28): every feature we build works from both, as far as the hardware
  allows. The DOS side may be as plain as a `bluescsi.ini` setting plus a small driver. A feature that ships on one
  side only gets the other side on the work list, or one line saying why not. Table: `docs/dos_windows_driver_pairing.md`.
- **Wider than our machine** (owner, 2027-01-02): every capability is designed for, and tried on, other people's hardware
  too, unless it is made for a named card (Mach8, Mach32). An extra software layer to get there is fine. Its page pairs
  what we deliver with everything it depends on (firmware, driver, card) and lists the hardware: works, does not, not tried.
  BlueSCSI features are not offered upstream before that table is filled in.
- Patch scripts can silently no-op — always confirm `Patched: N` with N > 0.
- Never propose disabling `INBRDPC.SYS` as a test variable; it is required, not optional.
- Closing the loop with a contributor whose input was verified, shipped, or disproved is
  a deliverable, not a nicety. Ledger: `docs/contributor_input_ledger.md`.
- **Always thank them for their continued input.** A reply that is all findings and no
  thanks reads as extraction. These people steer the project for nothing — @andrew-hoffman
  has changed its direction repeatedly — and the thanks is the part that keeps them
  engaged. Drafts have gone out without it; put it in before showing the owner.
  **This applies to people who engaged with this project** — raised an issue, answered a
  question, sent a config. It does **not** extend to every source cited: for a public
  write-up we merely relied on, credit by reference is sufficient and no reply is owed.
  Ask before treating a citation as a contact.
- **Always cite with the URL.** For a source we relied on, the link is the credit — and it points
  the next person at something useful. Name plus URL plus one line on what it actually gave us.
  Record what a source did **not** contain too: that saves the next reader a dead end.

## Models and agents — standing, every session

Owner's rule (2026-11-13, restated 11-21 and 12-01): prescribed work goes to a cheaper agent, without
being asked. Name the agent and model when starting one.

- **Opus (main session):** driver code, diagnosis, reading measurements, card runs, deciding what a
  result means. Never hands diagnosis to another model.
- **Haiku agent:** every commit and push. Exact paths, never `git add -A`; message via temp file +
  `git commit -F`; push from PowerShell; report hash and push line.
- **Sonnet agent:** research, write-ups, downloads, prescribed bed chores — from a written brief. No
  commits, no diagnosis.
- **Fable:** only when the owner says he has time for it.

Every handoff in `docs/next_session_*.md` restates this section's first line.

## How to spend a session

Also from @andrew-hoffman, on [issue #3](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/3):

> *"You might need to save tokens by only actively prompting instead of letting Claude Code
> run in a loop and burn all it wants to and not always on the highest priority action items."*

- **Prompt actively; do not run open-ended.** Do the named thing, report, stop. An unattended
  loop reliably picks its own priorities, and they are not the owner's.
- **Cheapest test first, always.** A config change and one boot beats a build. A Control Panel
  tab beats a trace hook. State the cost of a step before taking it.
- **Read the machine before theorising.** On 2026-08-25 every theory derived from source was
  wrong, and all three answers came from the hardware: `BOOTLOG.TXT`, a COMrade memory read, and
  the System control panel's Performance tab. Andrew's contributions have consistently been
  *where to look*, not *what to think* — take the steer, then go and measure.
- **A negative result from an unverified run is not a result.** Prove the patched file loaded
  (Technique 74) before explaining why the patch did nothing.
