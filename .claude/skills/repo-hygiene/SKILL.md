---
name: repo-hygiene
description: Keep this repository legible to outside contributors - short commit messages and PRs, a clean git status, current issue state, and every shipped fix actually published. Use when writing a commit or PR, when git status has drifted, when the README or issues have gone stale, or when asked to tidy the repo.
---

# Repo hygiene

A public repository that other people are expected to contribute to has a second job beyond
being correct: being **readable by someone who was not here**. This skill is the standing
procedure for that.

Origin: @andrew-hoffman raised it on
[issue #3](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/3) — the git history
had become impossible to follow. He pointed at
[Fabien Sanglard's `agent.md`](https://fabiensanglard.net/agent.md/index.html). The writing rules
below are adapted from it and also live in `CLAUDE.md`, which is always loaded; this skill adds
the periodic tidy-up pass, which is not.

---

## 1. Writing rules

### Commit messages

| Rule | |
|---|---|
| Subject | **50 characters**, 72 absolute maximum |
| Style | Capitalised, no trailing period, imperative — "Fix the alias", not "Fixed the alias" |
| Body | **5 lines or fewer**, wrapped at 72 |
| Content | *What* and *why*. Never *how* — the diff already says how |
| Overflow | If it needs more than 5 lines, it needs a doc. Commit links to it |
| Scope | One logical change. Never touch unrelated code in the same commit |

**Ramble in the plan files, not in the history.** Elimination logs, measurement tables,
handoff notes and reasoning go in `docs/`.

### Pull requests

- Title and opening paragraph stand alone. A reviewer knows what broke, why, and what the
  fix is, without reading the diff.
- State what was tested, on what. State plainly what was **not** tested.
- Minimise changed lines. No drive-by reformatting.

### Prose

Fewest words that carry the meaning. No superlatives, no self-congratulation. Negative
results are valuable but get one line, not a page.

---

## 2. The staging trap — read this before committing

`git commit` commits **everything in the index**, not just what you passed to the `git add`
immediately before it. If an earlier step left renames or `git rm --cached` staged, they get
swallowed by the next commit and its message becomes a lie.

This has already happened once here and needed a `reset --soft` and a redo.

```bash
git status --porcelain          # look before every commit
git diff --cached --stat        # and confirm the index is what you think
```

Also: **`git reset` (mixed) undoes a previous `git rm --cached`.** If you reset to redo a
series, re-apply the untracking afterwards, or you will silently recommit the artefact you
meant to drop.

**Never `git add -A`.** This tree carries large untracked VM directories by design.

---

## 3. The tidy pass

Run when `git status` has drifted, or before pointing anyone new at the repo.

### git status → 0

Every entry is either a deliverable or noise. Noise here has three shapes:

1. **Per-experiment VM directories** (`vm_qbr/`, `vm_shadow/`, `vm_test_*/`…) — throwaway
   86Box working dirs. Ignore the pattern; record the config that mattered in `docs/`.
   **Exception: `vm_win311/` is tracked** — it holds the Win 3.11 Inboard drivers
   (`IBKBD.DRV`, `IBVKD.386`) and the INT 15h shim source.
2. **Per-run captures** — `stderr_log*.txt`, `vram_dump*`, `live_*.txt`, `*_dump.bin`.
3. **Regenerated files that are tracked** — a dump or `.pyc` rewritten by every run shows
   as modified forever. Untrack it; the file stays on disk.

Before ignoring a directory wholesale, check what is *tracked* inside it:

```bash
git ls-files <dir>              # anything here is someone's deliverable
```

### Front page

Root-level `.md` files are the shop window. Session notes, handoffs and "NEXT_SESSION_*"
files belong in `docs/archive/` with a README saying which documents win when they disagree.
Rewrite the State section each session; do not append dated sections (`next_session_2026_12_15c.md` grew by appending).

### README

- **Two lines per contributor, maximum.** Detail goes in its own doc under `docs/`.
- The "tractable issues" table goes stale fast — regenerate it from `gh issue list --state open`.
- State what is merged upstream, and separately, **what is still not upstream**. That second
  list is the one outside contributors can act on.

### Issues

A reader should not have to scroll a comment thread to learn the current state. Prepend a
compact `> ### Status — <date>` block to the body; leave the original text below it intact.
Say honestly when something is deployed but unmeasured.

**The block is updated in the same session as the comment that changes the state** - a
finding, a retraction, a sub-question opened or closed. Replace the block, do not stack a
second one. A comment that changes nothing (a side topic, a cross-post) needs no update.
On 2026-09-28 the owner checked #31 and #29 from a phone and saw no progress: both had
answers, but only in comments.

Sweep - any issue with comments whose first body line is not a status block, or whose block
predates its newest comment, needs a look:

```bash
gh issue list --state open --limit 100 --json number,body,comments --jq '.[] |
  [.number, (.body|split("\n")[0][:60]), ((.comments|last|.createdAt[:10]) // "none")] | @tsv'
```

Status blocks are GitHub writes: draft them and get the owner's go-ahead on the wording.
After any status-block change or issue close, rerun `python tools/progress_page.py` and commit
`features/progress.md`: it is the public view of what is in progress and done.

**After any upstream PR or a change on the machine, sweep every issue it touches in the same session.**
2026-10-11: PR #8289 went up and #49, #45, #33 and #48 kept stale blocks until the owner asked.

**Rewriting a body: normalise line endings first.** Issue bodies come back with `
`; splitting on `
`
and editing put blank lines between #45's table rows and broke the table (words intact, rendering not).
Normalise to `
`, write the file with `newline='
'`, and check afterwards that no table row is
followed by a blank line. GitHub keeps every body version (`userContentEdits` in GraphQL) - the way back.

### Contributor links

Every link a contributor posts on an issue belongs in `docs/resources_and_sources.md`, with what it
was offered for. On 2026-09-26 a sweep found 19 of @andrew-hoffman's never recorded, including the
tool that patches `VMM32.VXD` after Setup - needed that day and four weeks old. Sweep: list every
non-owner comment's URLs with `gh api .../issues/N/comments` and print those absent from `docs/`.

### Publication check

Any fix that shipped must be reachable by someone who does not have this working tree:

```bash
find vxd-patches custom_vkd ivt68fix dist -type f \
  \( -iname "*.VXD" -o -iname "*.DRV" -o -iname "*.SYS" -o -iname "*.PDR" \) |
  while read f; do
    git ls-files --error-unmatch "$f" >/dev/null 2>&1 || echo "UNTRACKED: $f"
  done
```

Then cross-check `FIXES.md` lists each one. `HSFLOP.PDR` was deployed to real hardware and
absent from `FIXES.md` and the post-install bundle for a full session — nobody outside could
get it.

**Also check the emulator side.** A fix in `86box_full/` that has general value beyond this
project belongs upstream. Diff against the stock clone rather than trusting memory:

```bash
diff 86box_upstream/src/<file>.c 86box_full/src/<file>.c
```

⚠ **Corrected 2026-09-10: `86box_upstream/` in this tree is NOT a pristine clone.** It carries our
own diagnostic commits on top (`c8d05f2`, `e56c90d`, `bc617db`, `3d26999` — trace toggles, a write
watchpoint, the XT-CF stride-2 work) and is several upstream releases behind, so the diff above
reports hundreds of unrelated files and proves nothing. It is gitignored, so this is local-only
state and nobody cloning the repo sees it. Before trusting that diff again, check the tree is clean:

```bash
git -C 86box_upstream fetch origin
git -C 86box_upstream log --oneline origin/master..HEAD    # MUST be empty
```

If that prints anything, clone `https://github.com/86Box/86Box.git` fresh to a scratch directory
and diff against that instead.

That is how the XT 4-bit DMA page latch was found to be missing from 86Box — `dma_force_xt`
had gone up, but `dma_page_is_xt()` and the `val & 0x0f` truncation had not.

---

## 3b. Line endings and binaries

`.gitattributes` at the repo root pins this. Two things it protects, both suggested by
@andrew-hoffman on issue #3:

1. **`*.sh eol=lf`** — the deploy scripts were LF only by accident. With `core.autocrlf=true`
   and no rules, a fresh Windows clone hands you CRLF copies bash refuses to run.
2. **Explicit `binary`** for `*.VXD`, `*.DRV`, `*.SYS`, `*.PDR`, `*.386`, `*.COM`, `roms/**`.
   Autodetection was getting these right, but it works by sniffing for a NUL byte early in
   the file. A patched VxD that happens not to have one gets silently mangled. This project's
   whole value is byte-exact patches; do not leave that to a heuristic.

CRLF is forced for anything DOS, Windows 3.x/9x or the 1995 DDK MASM toolchain consumes:
`*.BAT`, `*.CFG`, `*.INI`, `*.INF`, `*.ASM`, `*.INC`, `*.DEF`, `MAKEFILE`.

**`86box_full/` is deliberately excluded** — it ships upstream 86Box's own `.gitattributes`,
and a subdirectory's rules win. Leave it that way so the tree stays diffable against master.

### Before changing these rules

```bash
git check-attr binary text eol -- <a few representative paths>   # rules resolve as intended?
git add --renormalize .
git diff --cached --numstat | grep -P '^-	-	'                 # MUST be empty
```

That last line lists binary blobs the renormalize would rewrite (git prints `-` for both
counts on a binary). **If it prints anything, stop** — you are about to corrupt a patch file.

(It deliberately avoids `awk` positional variables: **`$1`/`$2` in a skill file are substituted
with this skill's own invocation arguments when it loads**, silently corrupting the command.
Found the hard way — the line used to read `awk 'everything=="-" && is=="-"'` at load time.)

### The policy being right does not mean the file on disk is right

`eol=crlf` is applied **on checkout**. A file created in the working tree and committed from
there never gets that checkout, so it keeps whatever endings it was written with — while
`git check-attr` and a fresh clone both look perfect.

`PORT.INF` in the XT-IDE port driver (retired to `docs/archive/xtide_pdr_retired/`) sat
LF-only in this working tree for days under a correct
`*.INF text eol=crlf` rule. Windows 95 parses INF files line by line: it read the whole file
as one line and refused the install with *"does not contain information about your hardware"*.
Nothing in git was wrong, and nothing in git would have told you.

Before deploying any text file to a DOS or Win9x guest, look at the bytes, not the rules:

```bash
python -c "d=open('FILE','rb').read(); print(d.count(b'
'), d.count(b'
')-d.count(b'
'))"
```

Zero CRLF and a non-zero second number means the guest will reject it.

#### Bound on that claim, measured 2026-09-05

An **LF-only `XTIDEMP.INF` installed successfully** on Windows 95 - Add New Hardware read it,
created the device node, and copied the driver. So "Windows 95 reads an LF INF as one line" is
not universal; whatever defeated `PORT.INF` had a narrower cause, or depends on the path the
file arrives by. Do not use that story to explain away a failed install without checking the
bytes for yourself.

**CRLF is still the right answer** - `.gitattributes` mandates it, DOS tooling needs it, and the
cost of being wrong is a mystery install failure. But the rule to carry forward is the general
one, not the specific claim: *check the bytes on the artefact you are about to deploy.*

And note what git will and will not tell you here. With `core.autocrlf=true` the object database
stays LF, so converting a working-tree file to CRLF produces **no diff and nothing to commit** -
`git add` reports "no changes added". That is correct behaviour and it means a `git status` of
zero says nothing at all about the bytes you are about to copy onto a card. Deploy from a file
you have just inspected, not from one git says is clean.

### Never write `.gitattributes` with a truncating redirect

`cat > .gitattributes` destroyed 127 lines of pinned binary and line-ending policy here, to
add four lines that were **already in the file**. Read it first; append or edit in place. The
rules above exist precisely because losing them corrupts patch files silently.

A directory-wide `binary` macro will also catch READMEs living in that tree. Use `-text`
instead, so the `*.md` / `*.txt` rules further down the file can still win. That mistake was
made and caught here by `check-attr`, not by eye.

**On this repo the renormalize was a no-op** — `core.autocrlf=true` had already kept the
database LF-clean, so there was no mass normalising commit to make. Check before assuming
you need one.

---

## 4. Verify after writing

Same rule as the hardware work: **a confirmation that looked good is not a confirmation.**

- After any `gh` write, re-read the state. A `gh issue reopen` here reported success and
  did not stick.
- Before trusting a test run, `stat` the built exe against `git log`.
- After a patch script, confirm `Patched: N` with N > 0.

---

## 5. Close the loop

When a contributor's input is verified, shipped, or disproved, **telling them is a
deliverable**, not a nicety. Record it in `docs/contributor_input_ledger.md` with its
`[PRIMARY]` / `[AI-SOURCED]` tag and whether they have been told yet.

---

## 6. "Behind by N commits" does not predict conflicts — apply it and see

2026-09-20: `lpt-epat-bridge` was **34 ahead of and 21,833 behind** 86Box
master, which looked fatal. The submittable subset then applied to current
master with **zero conflicts** — nine files, 1,963 lines, `git apply --3way`.

A big commit count means the *project* moved, not necessarily the files you
touched. Measure the thing you care about:

```bash
git -C <clone> worktree add --detach /tmp/master origin/master
git diff $(git merge-base origin/master HEAD)..HEAD -- <the files you'd submit> > /tmp/subset.patch
cd /tmp/master && git apply --check --3way /tmp/subset.patch
```

Generating the patch from `merge-base..HEAD` **restricted to the submittable
files** is what keeps cherry-picked upstream fixes, local diagnostics and
project-specific code out of it automatically.

### Pick the files from the whole range, not from memory

2026-10-11, Mach8 PR: the subset was chosen as "the four Mach8 files". A real fix lived in a fifth,
`vid_svga.c` (one DAC behind both port sets), so the rebased build passed every register probe and still
failed ATI's TEST.COM with a black screen. List what the branch touched first, then remove diagnostics
file by file:

```bash
git diff --stat <merge-base>..HEAD -- src/       # every file the work touched
git log --oneline <merge-base>..HEAD -- <file>   # per file: real fix, or DIAGNOSTIC?
```

And run the end-to-end test (here TEST.COM, watched) on the submitted build, not only the probes.

### The drift shows up at COMPILE time, not apply time

The same patch then failed to build on one line:

```
src/disk/hdd.c: error: duplicate case value
    case TAPE_BUS_LPT:        <- upstream added this since our merge base
    previously used here: case CDROM_BUS_LPT:
```

Both are `6`. Upstream had independently grown LPT-attached device support and
already handled that value, so **our case was redundant** and the fix was to
delete ours — which is also the minimal diff the PR rules ask for.

**So the order is: apply, build, then run.** A clean apply says nothing about
semantics, and "it applies" is not a validation anyone should be told.

### Check whether upstream already solved it before porting anything

Before the port, confirm the gap still exists on master and that nobody has
filled it:

- our three `ecp_*` device callbacks: **still absent** on master, so still novel;
- a parallel-port ATAPI bridge: **still absent** (the only similar device is
  `lpt_ditto.c`);
- but `lpt_device_t` had gained `strobe`, `read_ctrl`, `epp_write_data` and
  `epp_request_read`, so the device should now *use* those rather than
  reimplement them.

⚠ **Hooks with no consumer get rejected.** An additive callback is only
justified by a device that calls it, so a "small safe interface PR" split out
on its own may be the wrong shape. Decide that before writing the PR, not after.

---

## 7. For a device submission, the acceptance test is a working device

2026-09-20, caught by the owner before a PR went out: *"it has to work and the
drive has to be there for this to be a submission, or people will try it and
say it's failed."*

The evidence assembled for "runs on current master" was:

- `Init Success ls120mp.mpd` in `BOOTLOG.TXT`, and
- `EPAT: device reset: status 50, signature 14 EB` in the emulator log.

Both true. **Neither is a working drive.** `HwInitialize` is non-vetoing, so
`Init Success` says the driver loaded, not that it found anything - which is
already written down as a lesson in `inboard-hw-debug` and was cited anyway.
A bridge answering a reset says the model responds to a register poke, not
that a volume mounted.

**The acceptance test for a device model is: attach it, boot, get a drive
letter.** In this bed that is `tools/fixtures/LSWRITE.BAT` via the runner's
`-Startup`, which writes `drive X` or `no ls120 volume` into `C:\LSPROBE.TXT`
from inside the guest. Unambiguous, and generated by the guest rather than
inferred by us.

⚠ **And test it with the driver a stranger would use.** Every bed run here
used *our* miniport, because the runner's `-Driver` deploys to a hardcoded
`LS120MP.MPD`. The driver a person reproducing the work would reach for is the
vendor's `sd120ppd.mpd`, which sits unused in the bed image at
`C:\LS120FIX\`. Demonstrating the model with a project-local driver does not
support a claim that the device works.

### ...and a stranger has to be able to attach it from the Settings dialog

#8010 (LS-120) and #8012 (BackPack) merged on 2026-09-21 with nothing under
`src/qt/`. Every test here set the bus by hand in `86box.cfg`, so the missing
menu entry never showed up. Users then asked how to configure the devices, and
OBattler added "LPT" to the CD-ROM and removable-disk bus lists the next day
(`90baccc21`).

Before submitting a device, **open Settings in a fresh build and attach it from
there**, starting from an empty config. If it can't be reached, the PR is not
finished: either add the UI or say in the PR that it is config-file only.

### The general rule

Before writing "tested" in a PR, name the **observation** that would convince a
stranger, and check you have it. "The subsystem initialised" is not it. A
submission that fails on first contact costs more than one never sent.

---

## 8. Evidence in a public claim must not be a property of YOUR machine

2026-09-21, caught by the owner on 86Box#8010: the PR said *"the drive
enumerates as `J:`"*. `J:` is not a property of the bridge. It is a property of
this machine's SCSI chain - a Zip at `D:`, a Nakamichi changer's five LUNs at
`E:`-`I:` - so the SuperDisk lands at `J:`. Nobody reproducing it gets `J:`.

The bed image replicates that chain, which is why `LSENUMJ.BAT` probes `J:` and
nothing else, so the bed happily confirmed a letter that means nothing to a
reader.

**Before a claim goes public, separate the observation from the configuration
that produced it.** The claim that travels is *"the drive enumerates, takes a
drive letter, its directory reads, and a write lands"*, with the free-space
delta as evidence - none of which depends on which letter it got.

A useful test: would a stranger who reproduced this correctly still see the
number you quoted? If not, quote the thing they would see.

---

## 9. A rebase moves the branch ref out from under a sibling worktree

Rebasing a branch that another worktree has checked out updates `refs/heads/`
for both. The other worktree's **files are not touched**, so its `git status`
suddenly shows a large staged diff that is really just old-base vs new-base -
here, 660 deleted lines across the sound backend and `machine_table.c`, none of
it anyone's work.

It looks exactly like destroyed local changes, and the reflex is `git reset
--hard`. Check first - it costs one command:

```bash
git diff            # UNSTAGED: real local work. Empty means nothing is at risk
git status --porcelain | grep '^??'   # untracked
git stash list
```

If `git diff` is empty, nothing is at risk and the fix is not a hard reset:

```bash
git checkout HEAD -- .    # refresh index+worktree from the new HEAD
```

**Rebase in a throwaway worktree** (`git worktree add -f <tmp> <branch>`) and
this does not arise - but the branch ref still moves, so the main checkout
still needs the refresh afterwards.

---

## 10. The upstream submission gate - every item, every PR (G1-G11)

Each follow-up patch after an 86Box submission traced to a check nobody ran:

| Escaped | PR | Gate that would have caught it |
|---|---|---|
| No Settings entry; OBattler added one (`90baccc21`) | #8010, #8012 | G3 |
| `J:` quoted as evidence - a property of this machine | #8010 | G6 |
| Comments about the LS-120 and `rdisk_*` in a CD-ROM bridge | #8012 | G5 |
| `#define ENABLE_LPT_BPCK_LOG 1` / `ENABLE_EPAT_LOG 1` left forced on | #8010, #8012 | G1 |
| `case` fall-through: every IDE/SCSI CD-ROM also adds a BackPack that claims LPT1 | #8012 | G2, G9 |
| Media menu labels an LPT drive "(Unknown Bus)" | #8010, #8012 | G3 |
| NULL `dev` dereferenced in `svga_out`: every non-8514 VGA card segfaulted (#8290, fixed `13751de8c`) | #8289 | G2, G11 |

Tick all of these (G1-G11), in the PR's worktree, before the owner is asked to open it:

- **G1 No debug left on.** In every touched file, no `#define ENABLE_*_LOG 1`, no forced
  log define, no `pclog` outside a `*_log()` helper, no `#if 1`/`#if 0` experiments.
  `git diff origin/master -- <files> | grep -nE '^\+.*(define +ENABLE_|_LOG +1|#if [01]|pclog)'`
- **G2 Absent means unchanged.** Boot a config that does NOT use the new code (same class
  of device on another bus, nothing on the port) on master and on the branch, both built
  with the new module's log enabled. The logs must match: no new attach, no claimed port,
  IRQ or I/O range. Read every `switch` the diff touches for fall-through into new cases.
  **No exemption for a shared file.** #8289's G2 was marked "not run - the changed files build
  only into those devices"; `vid_svga.c` runs for every VGA card. If the diff touches a file
  other devices use, G2 and G11 are mandatory. Read every new condition for a pointer that can
  be NULL for those devices, and check it is tested before it is dereferenced - including
  inside a macro (`ATI_GRAPHICS_ULTRA` reads `dev->local`).
- **G3 Settings attach** from an empty config in a fresh Qt build (section 7), then read the
  Media menu and status bar: every new bus needs a label there too. #8010 and #8012 show
  "(Unknown Bus)" because `qt_mediamenu.cpp` names only ATAPI and SCSI for CD-ROMs and
  removable disks.
- **G4 Working device** with the driver a stranger would use (section 7).
- **G5 Every comment re-read** against this file, not the one it was ported from
  (`CLAUDE.md`, "Comments are a canary").
- **G6 Every claim reproducible** by a stranger (section 8); what was not tested, said plainly.
- **G7 Builds on current master** with no new warnings: apply, build, run (section 6).
  Re-fetch first - upstream may have fixed or moved it (`git log origin/master -- <files>`).
- **G8 Minimal diff.** No reformatting, no project-local diagnostics, one change per PR.
- **G10 The owner verifies it by hand, as with the 3C509B (#8076).** On the submitted HEAD, in
  a Qt build, with the owner driving: attach from Settings, read the Media menu (bus label,
  image path), then in the guest read Device Manager (every entry the device creates, and the
  name it shows), use the drive letter (read and write), and shut down cleanly. Automated runs
  do not satisfy this: on 2026-09-24 they missed the "(Unknown Bus)" label, the "86B_RD00"
  drive name, the SCSI-only model list and the renumbered SuperDisk type. The owner saw them.
- **G11 Smoke-test what you did NOT modify** (@andrew-hoffman, our #49, 2026-10-12). On the
  submitted HEAD, boot to the guest OS on at least: a plain VGA card (IBM VGA or ET4000), one other
  SVGA card from a different vendor, and a stock 386/486 machine with its default devices.
  The emulator must stay up past POST and into the OS. Run this for every PR, whatever G2 concluded.
  **8514-family PRs (Mach8, Mach32, 8514/A): regress all four** - ATI Graphics Ultra (`mach8_vga_isa`),
  the ATI 8514/ULTRA add-on (`8514_isa` with ATI extensions - the same Mach8 chip), Mach32, IBM 8514/A.
  TC1995 (86Box Discord, 2026-10-12): the three ATI parts share the extended registers and 8514/A
  compatibility, so a Mach8 fix should usually apply to all of them; #8289 was gated to the Graphics
  Ultra (`ATI_GRAPHICS_ULTRA`, 118 lines) and never tested the add-on. A gate that excludes a sibling
  needs a measured reason, not a moved test result.
- **G9 The last run is on the submitted HEAD.** Compare the exe's build time with the newest
  commit's time; any commit after the last run is untested. #8012's final commit
  (`90d81f013`, 11:25) is the one that caused the regression, and the last bed run used an
  exe built at 11:21.

Record the G1-G11 result in the handoff next to the PR number. An item not run is written as
not run, never as passed.

---

## 11. The showcase standard - the owner's rules for keeping the repo usable (2026-12-06)

The owner looked at the GitHub page on 2026-12-06 and could not find work he knew existed. The
causes: a release four months old, a DirectSound driver nobody could download, a retired driver
still listed as a live fix, a checksum two builds out of date, and BlueSCSI firmware filed under
`cloud/`. These rules keep it from drifting again. **Any new rule about how the repo is kept goes in
this section**, so the update process carries it (owner, same day).

**Run the check at the end of every session that touched `dist/`, `FIXES.md` or an issue:**

```bash
python tools/repo_check.py --issues     # must print "0 problem(s)"
```

It finds: a `dist/` folder with no README or missing from `dist/README.md`; an md5 in `FIXES.md` or a
`dist/` README that matches no file in `dist/`; a retired file linked as a live fix; and open issues
whose status block is missing or older than their newest comment.

It also reports `STALE features/x.md` when the source a page describes (the table `SOURCES` in
`tools/repo_check.py`) has a commit newer than the page's last commit. Each page
carries a line near its top, `Last checked against the work: YYYY-MM-DD`; the check uses that date
when it is later than the page's last commit. Run it at the end of every session that touches those
paths: re-read the page against the work, fix it, and update the date (a page reviewed with nothing to
change just gets the new date). Add a new page's source paths to `SOURCES` when the page is created.

**A review reads the page as a first-time visitor, not only its facts** (owner, 2026-12-27: a fact check passed the BlueSCSI and
wallpaper pages, both out of date in shape, one leading with a picture no longer in use). First screen: what it is, does it work, does it apply
to me, how do I get it. Dated narrative goes to `docs/<topic>_history.md`. List every page and say read or not read. Pictures come from
the machine itself (`tools/winlist/SHOT.EXE`), with product numbers left out.

### Versions and links (owner, 2026-12-29)

- Every driver page in `dist/` has a **Latest** line at the top (version number, date) and a **Versions** table: number, date, size, md5, what
  changed, tested on what. A new build gets the next number in the commit that publishes it. Example: `dist/tmc850_st01/README.md`.
- A new build also goes into its release zip, README included, the same day. On 12-29 the zip still held the build before.
- Send people the `/raw/` address of a file: `/blob/` opens a page with nothing to show for a binary, and Simon took it for broken.
- Published file names and folders never change or move; links to them are in other people's forums. Open every link once before sending.

### Names

- **Plain English first, internal name in brackets.** "Floppy drive-size fix (`FD08FIX.COM`)", never
  "FD08". Applies to the README, `features/` pages, `dist/` READMEs, issue status blocks and reports to
  the owner. Work-list codes (X52, A3, S4) never appear in public pages.

### Where things live

| What | Where |
|---|---|
| Anything a person can install | `dist/<name>/`, listed in `dist/README.md`, README in the template order there |
| Retired drivers, and fixes built but never needed | `dist/retired/` with a row in `dist/retired/README.md`: what it did, why retired, what replaces it. Kept, not deleted |
| BlueSCSI firmware and notes | `bluescsi/` |
| Showcase page per achievement | `features/` |
| Every submission to another project (86Box, V9x Remote Agent, Watt-32, BlueSCSI, any new one) | a row in `features/upstream.md` under that project, with the upstream repository linked, the session it is made; state updated when it merges or closes. A new project gets a row in the summary table and its own section |
| ROMs read from our own cards | listed in `roms/README.md` ("Ours"); everything else there is the unchanged 86Box set |
| Superseded planning notes | `docs/archive/` |

Nothing new at the repository root except the shop-window files (`README.md`, `CONTRIBUTING.md`,
`FIXES.md`, `LICENSE`, `CLAUDE.md`, `AGENTS.md`).

The README is a front page, not a log: the hero, the achievements grid (one row per `features/` page,
one measured result each), Try it, the machine, where things are. Detail goes on the feature page.
The pre-redesign README is kept at `docs/archive/README_2026_12_06.md` because pages link into it.
Before a README or `features/` change is committed, every relative link must resolve to a tracked
file (or one in the same commit).

### Branches

**Repo-wide work - README, `features/`, `dist/`, docs structure, skills - is committed on `master`.**
Feature branches are for building one piece (`t130b-miniport` for the T130B driver); a feature
branch that carries shared work makes it look as if everything belongs to that feature (owner,
2026-12-06, after the redesign landed on `t130b-miniport`). Before the first commit of a session,
check `git branch --show-current` against what the work is, and say which branch it goes on. When a
feature ships, merge it to `master` the same session, so `master`, which is the front page, shows
it.

### When something ships, in the same session

1. Its `dist/` folder, byte-identical to what was tested, md5 in its README.
2. Its row in `dist/README.md` and, if it patches a Windows file, its entry in `FIXES.md`.
3. Its tile in the README achievements grid and its `features/` page (or a section of one).
4. The status block of every issue it touches.
5. A driver for a card (ours or someone else's; owner, 2026-12-27): its README names the card and chip as an owner would search
   for them, and has a section "Compared with the vendor's driver": what each does and does not do, measured where we can, and
   when to stay with the vendor's.

When something is retired, the same session moves it to `dist/retired/`, adds its row, and marks its
`FIXES.md` entry RETIRED at the top. A build that replaces a published one updates every md5 that
named the old one (`repo_check.py` finds the ones missed).

### Claims

- "First" or "only" goes in public only with a recorded prior-art search, cited, in `docs/`. Without
  one, describe what it does and leave the reader to judge. (Owner believes `XTIDEMP.MPD` is a first;
  no search is recorded yet.)
- Sell with measured numbers and pictures, not adjectives. Each number links to its capture.

### Issues

- **Latest state at the top**: the `> ### Status - <date>` block (section 3). One summary comment per
  issue per session, not a stream of small updates; detail goes in the linked doc.
