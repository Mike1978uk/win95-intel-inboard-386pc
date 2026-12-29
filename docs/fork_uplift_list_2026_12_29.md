# What only our 86Box fork has (2026-12-29)

For the work-list item "Bring our 86Box fork up to date". Fork = `86box_auto`, branch `auto-irq9` (`859e888d5`).
Upstream = `86box_plain` (`845726024`). Merge base `5468d59` (10-18), 7,334 upstream commits back. No code was built or run.

## Read first

- **The port is largely done already.** `86box_next` (branch `inboard-next`) is upstream plus **8 commits**, then
  uncommitted DaynaPORT+ and a T130B reset fix. The branch is **not pushed** (no `mike/inboard-next`). Its exe was
  built 12-29 12:00; no test record was found.
- **One thing is missing from it:** the TMC-850M interrupt and disconnects. Upstream has neither.
- `86box_auto` also holds 101 uncommitted lines of diagnostics that exist nowhere else.

## Commits (`845726024..auto-irq9`, no merges), oldest first

| Hash | Subject (short) | Files | Class | Evidence / who needs it | In `inboard-next` |
|---|---|---|---|---|---|
| `e2c3c0c3b` | pic: IRQ 9 as IRQ 2 | `pic.c` | UPSTREAM | `289b1d6ee` (#10603); same logic in `pic.c` | not needed |
| `26fd9ec4c` | mach8: 8 bpp frame at CRT_OFFSET | `vid_8514a.c`, `vid_ati_mach8.c` | UPSTREAM | `8709bb957` (#8995) | not needed |
| `0e06740ab` | inboard386: price port I/O | `inboard386.c`, `io.c`, `io.h` | DEAD | reverted by `cb343b80b` | not needed |
| `1de1577b4` | mach8: POLY_MODE direct lines | `vid_ati_mach8.c` | CARRY | no `dl_poly` upstream. Mach8 beds: DOS polygon fills come out blank without it | `a61324411` |
| `98305a51a` | mach8: latch VBLANK | `vid_ati_mach8.c` | CARRY | no `mach_vga_vblank_start` upstream. M8A2, M8REGS match the card with it | `8a778f21a` |
| `86e76671b` | mach8: short stroke DIR_TYPE | `vid_ati_mach8.c` | CARRY | upstream still writes `~0xe8 ... \| 0x08`. M8SSV4 matches the card (36/36) | `c827fc11d` |
| `cb343b80b` | retire the port I/O pricing | as `0e06740ab` | DEAD | cancels `0e06740ab`; also removed the `IO_CENSUS` port census | not needed |
| `617f42704` | ncr53c400: whole 128-byte blocks | `scsi_ncr53c400.c` | CARRY | T130X.MPD beds: the real T130B loses a partial block | `2e1894c1b` |
| `bb94084a6` | ncr53c400: disconnect/reselect | 5380, 53c400, `scsi_device.c`, headers | CARRY | `T130X.MPD` stops without the select interrupt; `vm_5160_dbg` | `a8eda5405` |
| `10dab3ec0` | ncr53c400: gate the IRQ | `scsi_ncr53c400.c` | CARRY | same driver: a lost edge loses the reselection | `28840aba4` |
| `a44428fbc` | network: DaynaPORT+ | `net_daynaport.c`, `network.c/h` | CARRY (extras) | plain adapter is upstream (#10619, `e83317c11`). Extras: `vm_5160_dbg`, `vm_dayna` | uncommitted |
| `ed514bb53` | scsi: free the bus unpolled | `scsi_device.c` | CARRY | `fd8xx.mpd` and T130B stop polling; never reselected without it | `ab4fb92ed` |
| `8399e1b5d` | scsi: TMC-850M | `scsi_tmc950.c`, `scsi.c` | CARRY (IRQ, disconnect) | card is upstream (#10604, `f6b0609cc`); upstream: "no interrupt is modelled" | **missing** |
| `859e888d5` | Super PC BIOS on the Inboard | `m_xt.c` | CARRY | `vm_simon` (`bios = superpc25_5150`, `docs/simon_5150_bed.md`) | `a69d9c6d3` |

Counts: UPSTREAM 2, CARRY 10, DEAD 2, LOCAL TOOL 0 committed.

The TMC disconnects are our own addition and 86Box gets the card without them (owner, 12-27,
`docs/future_domain_tmc950_2026_12_24.md`). Carrying them in the fork keeps `vm_tmc950`, `vm_tmcslow`, `vm_tmcw`
(`disconnect = 1`) meaningful. Dropping them is the other choice: **owner decides**.

## Uncommitted in the two worktrees

| Where | What | Class | Apply onto `inboard-next` + its own WIP |
|---|---|---|---|
| auto `x86seg.c` | `INBOARD_FAULTLOG`: ring-0 faults to `faultlog.txt` | LOCAL TOOL | clean |
| auto `scsi_device.c` | `IO_CENSUS`: SCSI command, disconnect, reselect log | LOCAL TOOL | clean |
| auto `scsi_ncr53c400.c` | `IO_CENSUS`: T130B port counts per command | LOCAL TOOL | clean |
| auto `vid_ati_mach8.c` | `MACH8_FLOG=<n>` write log; `M8STEP` markers (not gated by a variable) | LOCAL TOOL | 1 conflict |
| next, 3 network files | DaynaPORT+ rebuilt on upstream's adapter (`daynaport_plus`, same name in cfg) | CARRY | clean on plain |
| next `scsi_ncr53c400.c` | T130B reset bit no longer resets the SCSI bus | CARRY | clean on plain |

The reset fix is in no commit and not in `auto-irq9`: upstream's newer reset calls `ncr5380_reset`, which drops
disconnected targets. It may be worth offering upstream.

## End result: tree against upstream

- `auto-irq9` differs from the merge base in exactly the 17 files the 14 commits touch (+1322 / -35). It has no
  merges since then, so **no fork change lacks a commit**.
- Against `845726024` the same files differ far more (+2842 / -2619). The rest is upstream's own work: PIC, 8514/A,
  Mach8, SCSI, network and XT machine changes. These can shift bed behaviour and boot time; check after the move.

## Applying onto plain (scratch clone, `git cherry-pick` in fork order, conflicting picks skipped)

| Group | Picks | Trial result on plain | Work left |
|---|---|---|---|
| Mach8 (3) | `1de1`, `9830`, `86e7` | conflicts: `1de1` 2 hunks, `86e7` 1; `9830` clean | none: resolved in `next` |
| Super PC BIOS | `859e` | clean | none |
| SCSI/T130B (4) | `617f`, `bb94`, `10da`, `ed51` | `617f` clean; others 1-2 hunks each (`10da`, `ed51` partly because `bb94` was skipped) | none: resolved in `next` |
| DaynaPORT+ and reset fix | `next` WIP | clean | commit as two |
| TMC interrupt/disconnect | from `scsi_tmc950.c` of auto | 3-way merge (base `f6b0609cc`): 1 conflict, the header comment | small; needs the SCSI group first |
| Diagnostics | auto diff | see table above | small; optional |

The merged TMC file was not compiled. Check one thing: `irq` and `disconnect` are read in the init shared with the
TMC-840 and ST01, whose config lists have no such entries, so `irq` would read 0 where the code tests for -1.

## Suggested order

1. Commit `next`'s WIP (DaynaPORT+, T130B reset) and push `inboard-next`.
2. Port the TMC interrupt and disconnects (or drop them, owner).
3. Re-apply the diagnostics that are still wanted.
4. Build; boot a copy of `vm_5160_now`; check boot time, Mach8 pixels, `T130X.MPD`, DaynaPORT+, `vm_simon`.
5. Point `bed_launch.ps1 -Exe` at the new build. Keep `86box_auto` until the beds pass.

## Bed config keys upstream does not know (`vm_*/86box.cfg`, 118 beds; checked by name, not by loading)

| Key or value | Beds | In `auto-irq9` | After the move |
|---|---|---|---|
| `net_02_card = daynaport_plus`, its section | `vm_5160_dbg`, `vm_dayna` | yes | needs the `next` WIP |
| `bios = superpc25_5150` | `vm_simon` | yes | in `next` |
| `disconnect = 1` (T130B) | `vm_5160_dbg`, `vm_dayna`, `vm_extmsg_w`, `vm_extmsg_w2` | yes | in `next` |
| `disconnect`, `irq` (TMC-850M) | `vm_simon`, `vm_tmc*` | yes | **ignored** until ported |
| `stride = 2` and `bios = xtcf_lotech` (XT-IDE) | 59 | **no** | still ignored |
| `bios = cimon5150_superpc25` | `vm_5150` | no | stale name from the #10 diagnostic branch |

The XT-CF stride-2 model is only on side branches (`xtcf-lotech-stride2`, `mach8-pr-prep`, `inboard-ext-256k-diag`),
so it is outside this uplift. Neither `auto-irq9` nor upstream reads these keys: those 59 beds are not getting it.

## Noticed on the way (not changed)

- `features/upstream.md`, "Try it", still says IRQ 9 delivery is fork only; #10603 merged it.
- `tools/m8bench/M8BENCH.C` still marks tests with C5h on port 80h; no committed build counts them since `cb343b80b`.
- The shared repository (`86box_upstream/.git`) reports object `88a4b746` unreadable; `git log --all -S` stops on it.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **Bring our 86Box fork up to date (owner, 12-28)** *local* - it last took in 86Box on 10-18, about 7,000 commits back. Everything offered so far is merged (12-29), so it can start. What only our fork has, to offer or drop on the way: the T130B's select interrupt and disconnects (`T130X.MPD` stops without them) and our DaynaPORT+ extras.
