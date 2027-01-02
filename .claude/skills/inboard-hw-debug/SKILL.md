---
name: inboard-hw-debug
description: Diagnostic methodology for 86Box-Inboard hardware/timing/boot bugs - live tracing, data-vs-render separation, config gotchas, bisection against real hardware. Use whenever debugging a new boot hang, black screen, device-not-detected, or timing mismatch in this project, instead of re-deriving an approach from scratch.
---

# Inboard hardware-debug methodology

This is a living document. Every time one of these techniques resolves (or rules out) a real
bug in this project, update this file with what actually worked — a new technique, a
refinement of an existing one, or a note that something didn't pan out. Don't let it go stale;
a technique that isn't kept current is worse than no technique, because it looks authoritative.

Source: distilled from `INBOARD_86BOX_PORT_PLAN.md` (2026-07-24 → 2026-07-29 investigation) and
the 2026-07-31 repo-recovery session. See `memory/recovery_plan_2026_07_31.md` for the incident
this was extracted from.

## Windows 95 boot fix inventory — MOVED

The canonical list of everything required to boot Windows 95 on this machine now lives
in **`docs/win95_boot_fix_inventory.md`**. It is a reference checklist, not a method, so
it is kept out of this file to stop it loading every time something unrelated is being
debugged.

**Read it before re-diagnosing any Win95 boot hang from scratch**, and update it there
rather than adding another dated note.

---

## ⛔ INDEX — find it here before reading 8,000 lines

This file is long because every technique in it was paid for. **It is not meant to be read
end to end.** Find what applies, read that, and add back what you learn.

### Start here for a NEW problem

| situation | go to |
|---|---|
| Anything at all | **Core principle** - live evidence beats static disassembly, which has produced confident wrong answers here repeatedly |
| A device fails a vendor test, or a register's meaning is unclear | **147** - read the vendor's own sources first: the test's expected values, the programmer's guide, the vendor driver. Then one probe to confirm |
| Replaying writes taken from an 86Box log | **148** - expand `*** N repeats ***`; check the replay against the driver's own loop counts |
| Before proposing ANYTHING | **113** - check issue STATE, the newest `docs/next_session_*.md`, and the component's spec index. Three things were re-derived on 2026-09-11 for want of this |
| A working binary exists for the hardware | **112** - disassemble it IN FULL, FIRST. `tools/pedis.py <file> sections\|imports\|all\|io` |
| "It does not reproduce in the emulator" | **90** - that is a claim about the emulator. Check what it does not model |
| `Init Failure` for a miniport, and the card is never touched | **166** - imports against the PDR's export table, then the address it was given |
| A blue screen now and then, `0D at 033F:...` or any address nobody can name | **169** - read what the selector points at, then call that code directly |
| A program faults in `AllocSelector` or `AllocSelectorArray`, or a crash hits the NEXT program | **168** - somebody freed selectors that were not theirs |
| A fix did nothing | **74** prove the driver LOADED; **70** `stat` the binary against `git log`; **89** a binary that cannot be rebuilt is not evidence |
| Two fix-and-run cycles have failed | **80** - stop fixing, start bisecting. **88** - bisect by REMOVING the component |
| Two cycles produced no INFORMATION, not just no fix | **123** - build the readback channel before anything else. A bisect needs a signal to bisect on |
| Timing, throughput, "is this fast enough" | **109** - 5.55 us per 8-bit I/O access, MEASURED. Do not use the old 1 us figure |
| A DEBUG-script probe hangs, or its results look impossible | **121** - an out-of-range short jump DELETES ITSELF, and data can land inside code |
| One timeout constant bounds two different waits | **122** - a reset settle is seconds, a status poll is milliseconds. Never share |
| The driver's base does not come from its own device node | **125** - enumerate who else owns that address. Device Manager cannot show this clash |
| An error line in a log looks like the cause | **127** - grep a run that WORKED for the same line before explaining it. Base rate first |
| A fix passed in the bed | **127b** - can the bed even produce the failure you fixed? If not, the run proves no regression and nothing else |
| An XT bed restarts after the memory count, or a new bed will not boot | **158** - no floppy drive; build new beds by copying one that boots |
| About to run the bed | **131** - launch only via `tools/bed_launch.ps1`, then the pre-flight checks, every time. **132** - the scripting traps when staging one |
| Setting up an A/B | **130** - build the baseline from the LIVE artefact's ledger flags, not from source |
| A device model works with OUR driver and fails with the VENDOR's | **133** - raw wire trace first; the model's own log only shows its interpretation |
| A run came back POSITIVE | **129** - "unverified is not a result" applies to good news too |
| Attributing RAM, "what is locked" | **136** - System Monitor's locked figure includes the disk cache; subtract it. `tools/le_locked.py` for driver shares |
| Need Safe Mode | **137** - F5 skips `INBRDPC.SYS`; use the boot menu's SAFE entry (`WIN /D:M`) |
| Editing `AUTOEXEC.BAT` / a boot menu | **138** - never a bare `GOTO %CONFIG%`; `IVT68FIX` must stay the last command before Windows |
| A bed run: what to watch, screenshots, which bed has which device | **140** - count a PERFLOG label's rows before the boot; `PrintWindow` armed before launch |
| A driver's start-up time does not change with the device's state | **141** - an empty bridge position or a fast-bus loop count running to its timeout |
| The emulator cannot produce the fault (parity, I/O channel check) | **142** - inject it (`INBOARD_NMITEST`) as a positive control |
| Editing ANY DOS/Windows text file (`.INI`, `.BAT`, `.SYS` config, `.INF`) on the card or in an image | **139** - read the bytes first: CRLF or LF? Match on what is there, never on what it should be |
| Selling a transfer-width win | **128** - attribute the fixed per-access cost first. **128c**: XT-IDE cannot use dword |

### By area

| area | techniques |
|---|---|
| Tracing and instrumentation | **123** (build it FIRST), 1, 10, 11, 12, 13, 25, 45, 47, 48, 49, 93 |
| Config that is silently ignored | 4, 43, **69** |
| Disassembly and binary analysis | 16, 29, 44, **60**, 91, **112** |
| Win9x drivers, IOS, SCSIPORT | 74, 81, 82, 83, 85, 86, **88**, 92, 94, 96, 97 |
| Hardware / XT-specific traps | 37, 56, **62**, **75**, 100, 101, 102, **125** |
| Characterising a storage device before writing its driver | **126** - probe derivation, every media/drive state, timing an A/B honestly |
| Memory map, the Inboard's own quirks | 63, 66, 67, 71, 72 |
| Process and evidence discipline | **124** (measured vs inferred), 7, 28, 59, 77, 89, 98, 99, **103**, 104, 110, 111, 113, **121c**, **127**, **129**, **130**, **131** |
| Bus cost, transfer width, throughput | **109**, **128**, 128a-d |
| Writing or trusting a DEBUG-script probe | **121**, 121a, 121b, 121c, 105, 116 |

### Elsewhere, deliberately

- **`docs/win95_boot_fix_inventory.md`** - the Win95 boot checklist. Moved out 2026-09-11;
  it is a reference list, not a method.
- **`drivers/imation_ls120_mpd/IMPLEMENTATION.md`** - the LS-120 build spec. ⛔ **The driver
  itself is RETIRED** (reads, never wrote; the vendor driver supersedes it). The spec and the
  transport work behind it stand - they are what produced the 86Box EPAT device.
- **`drivers/imation_ls120/TRANSPORT_SPEC.md`** - the bridge protocol. **Read its index.**
- **`docs/bus_optimisation_plan.md`** - the 26-lever optimisation ledger.

⚠ **Techniques 80-94 are largely the retired IOS `.PDR` effort** (`docs/archive/xtide_pdr_retired/`).
The approach was abandoned for a SCSIPORT `.MPD`, but the techniques generalise and several
carry retractions - which are the most valuable lines in the file. Do not delete them; do
skip them when the problem is not a Win9x storage driver.

---

## Core principle: live evidence over static disassembly or guessing

Every fix in the port plan that stuck was found by tracing what the emulator actually did at
runtime, not by reading disassembly and reasoning about what it *should* do. Static analysis
repeatedly produced confident, wrong conclusions in this codebase (see "Two contradictory
static-analysis conclusions" and the double-shifted-address diagnostic bug, both in the port
plan). If a fix is based on reading code rather than watching it execute, treat it as a
hypothesis, not a finding, until traced.

## Technique 1: CS:PC ring-buffer tracing to find a one-shot trigger address

When something fails once, deep in a boot sequence, and you need the *exact* instruction that
caused it: `386_dynarec.c` already has a ring-buffer CS:PC history mechanism used throughout the
port plan investigation. Log `ring_last_cs`/`ring_last_pc` (the ring's own dedup-tracking
variables) *before* the current instruction writes into the ring — this avoids wraparound-order
ambiguity that makes a full ring dump unreliable for finding "the instruction right before X."
Add a real-address-gated hook (fires only on the specific CS:PC of interest), not a blanket trace
— blanket traces produce too much volume to read and can themselves perturb timing.

## Technique 2: separate "data" from "pixels" before chasing a rendering bug

If a screen looks corrupted, don't assume the underlying data is wrong. Dump the actual text-mode
VRAM content directly (physical `B8000` read, not a screenshot) and compare against what's on
screen at the *same* logical moment. The port plan's `vram_dump.txt` technique — append a
timestamped snapshot every few real seconds — solves the "which screenshot corresponds to which
dump" correlation problem that caused a false lead earlier in the same investigation (comparing a
stale one-shot dump against a screenshot taken much later). If the dumped text is clean while the
screen shows garbage, the bug is in the render path (e.g. `vid_cga.c`'s `charbuffer` latch), not
in CPU/BIOS logic — a completely different fix location.
**2026-07-31 addition**: this same mechanism (already wired into the current build, writes to
`<exe_dir>/vram_dump.txt` continuously) is also the most reliable way to check DOS-level boot
progress when a `PrintWindow` screenshot looks static — a small/cropped emulator window can hide
new text below the visible area even though the VM is actively progressing. Check the log file
tail for `[vramdump] appended snapshot` and read the dump file itself before assuming a hang.

## Technique 3: distinguish a real freeze from "slow but progressing"

Before concluding something is hung, confirm the CPU is genuinely not executing. A `[modecheck]`-style
heartbeat (dump CS:PC once a second) that shows the same few addresses cycling means the CPU is
alive and polling/looping, not deadlocked — this ruled out several false "hang" reports in the
port plan (the Mach8 self-test's 65-170s real-time duration looked like a hang until this check
was added) and confirmed at least one genuine blocking wait (the SB Pro digitized-sound hang,
where DSP port activity stopped completely and stayed stopped for 60+ seconds with zero log
growth — a real difference from the polling-loop pattern).

## Technique 4: config value silently ignored → check the section name, not the key name

If a config value seems to have no effect, don't assume the underlying mechanism is broken —
check where 86Box is actually looking for it first. Device-specific `device_config_t` options
(e.g. `enable_5161`, `bios`, `bus_width`, T130B's `irq`/`zero_wait`) are read from an INI section
named after the *owning device's* `.name` field (`dev->name` in `device.c`'s
`machine_get_config_int()`), not `[Machine]` and not the device's `internal_name`. A key in the
wrong section is silently accepted as "not found" and the compiled-in default applies — no error,
no warning. This bit the project badly once already (`enable_5161` misplacement, port plan lines
~1060-1090) and would have caused another false lead in the 2026-07-31 recovery if not checked
directly against the C source. **Always grep the actual `device_t` struct for `.name` before
writing a new section header** — don't infer it from the machine-table display name (which can
differ, e.g. `machine_table.c`'s `"[386SX] IBM XT (1982) w/ Intel Inboard 386/PC"` vs the actual
config-owning device's `"IBM XT (1982) w/ Intel Inboard 386/PC"`, no prefix).

## Technique 5: bisect against a real-hardware-measured target, not a theoretical one

When a timing constant needs tuning (e.g. `isa_cycles`), don't compute it from first principles
and stop — get a real-hardware reference measurement (the user's own physical 5160, timed via
video or a benchmark utility) and bisect the emulator constant against *that* number specifically.
The port plan's CPU-speed grade (`83.5MHz`) was only trusted once five independent real-hardware
tools converged on the same figure — a single measurement (or a "performs like X" inflated
figure from a benchmark utility, e.g. LANDMARK's "233MHz" claim) is not enough on its own.

## Technique 6: A/B against a stock, non-Inboard machine to isolate scope

When something looks Inboard-specific, build a disposable comparison VM (or reuse `ibmxt86`, a
genuine stock 8088 machine profile already in 86Box) with the same peripheral card and no project
code involved. If the bug reproduces there too, it's a general 86Box bug (report upstream
eventually, don't keep chasing an Inboard-specific explanation) — this is exactly how the SB Pro
digitized-sound hang was correctly re-scoped from "Inboard IRQ bug" to "general `dma_xt8237`
bug," and how `enable_5161`/`io_waitstates` were correctly ruled out as complete explanations for
POST `101`.

## Technique 7: don't trust a memory file's specific claim without re-deriving it once

This project's own condensed memory files have been wrong before — not vague drift, but specific,
citable claims (a `dma16`-disable "fix" that never appears anywhere in the port plan; a
black-screen "regression" that was actually introduced by the session that wrote the memory file
claiming it). Before acting on a memory claim that names a specific config key, function, or fix,
grep the primary source (port plan) or the actual C source for it. If it's not there, the claim is
unverified — correct the memory file rather than propagating it forward again.

## Technique 8: don't guess hardware geometry/config that can be read directly

If a value can be read off the actual asset instead of computed or guessed (disk CHS geometry
from the image's own MBR partition table and BPB, ROM offsets from the actual binary's contents,
real I/O addresses from `CHECKCPU`/`COMRADE`-style real-hardware readouts), read it directly
rather than deriving it from a formula or an example config for a *different* disk image.
**2026-07-31 case**: a first attempt computed HDD CHS from file size using 86Box's own auto-calc
formula, in the wrong field order (`cyl, heads, spt` instead of the actual `spt, hpc, tracks`
order `config.c` expects) — produced sector errors on boot. Parsing the image's own MBR partition
table directly (`heads`/`spt` decoded from the CHS-end field, `1 partition-end LBA / (heads*spt)`
for cylinder count) gave the real geometry and fixed it immediately. When in doubt about a
config's exact field order, grep `config.c`'s `sscanf`/`ini_section_get_string` call for that key
rather than trusting an example from a different context.

## Addendum to Technique 4: numbered-instance sections auto-migrate from bare names

Multi-instance devices (a card that could have more than one, e.g. `scsicard_1`) get a section
name of `"%s #%i"` (`dev->name` + instance number) once instance > 0 — confirmed in
`device.c`'s `device_set_context()`. This looked like it might repeat the `enable_5161` trap
(writing `[Trantor T130B]` when the real section is `[Trantor T130B #1]`), but it's actually
safe: `device_set_context()` (`device.c` ~line 277-283) auto-renames a bare non-numbered section
to the numbered one on load if the numbered one doesn't exist yet, and 86Box's own config-save
persists the renamed result — confirmed 2026-08-01 by writing a bare `[Trantor T130B]` section by
hand, booting, and finding the values correctly present (not defaulted) under
`[Trantor T130B #1]` after 86Box rewrote the file. Still always grep for `.name` and check
whether the owning device is single- or multi-instance before assuming a bare name is wrong, but
don't panic if 86Box "corrects" your section header on the next save — that's this migration
path working as intended, not silent data loss.

## Technique 9: real keystroke injection into the running VM via `inject_key.txt`

OS-level `SendKeys`/`SendInput` do not reach 86Box's SDL/Qt keyboard handling (confirmed
repeatedly in the port plan, 2026-07-24/25 — a known limitation, not root-caused, possibly
synthetic input being filtered). This project has its own file-based channel instead, wired
directly into `keyboard_input()` in `386_dynarec.c` (~line 1654, present and compiled in as of
2026-07-31): once per second it polls for a file named `inject_key.txt` in the **process's own
current working directory** (not the `-P` profile dir, not the exe's own dir unless that's also
the CWD at launch — whatever directory 86Box.exe was actually launched from), reads a decimal XT
Set-1 scancode (optionally prefixed with a bare `s` to hold Shift around it, for `:` and other
shifted characters the plain make/break protocol can't reach otherwise), injects a make+break
pair, logs `[keyinject] sent scancode N (0xXX)` to stderr, and deletes the file so the next
keystroke can be dropped. Confirmed working live 2026-08-01: single test character appeared at
a `C:\>` prompt in `vram_dump.txt` within ~1s of writing the file.

**Practical driver script**: write the scancode, wait for the file to disappear (consumption),
then write the next one — don't burst multiple files, only one is read per poll. A small
char→scancode table covering lowercase a-z/0-9/space/`.`/`/`/`\`/`-`/`,`/shifted `:` is enough
for typical DOS command-line testing (FORMAT, COPY, DIR, CD, etc.) A working version of this
driver lives in scratch form each session — rebuild it from this description rather than
searching for a committed copy, none is checked in (it's throwaway tooling, not project code).

Combine with Technique 2's `vram_dump.txt` polling to read command output back without needing
to look at the actual window.

## Technique 10: check for pre-existing gated trace hooks before writing new ones

Before adding a new Technique-1-style CS:PC/register hook for a bug that's been investigated
before, grep the relevant source file for the bug's old name first (e.g. `grep -rn "sb.*hang\|sbprov2-hang"` in `.c` files, not just this memory dir). The 2026-07-27 port-plan
investigation into the SB Pro digitized-sound hang left exactly the hooks needed to root-cause
it — `[picimr5]` in `pic.c` (logs every PIC1 IMR write that flips the IRQ5 mask bit, capped at
50 hits) and `[dspC]`/`[dspE]` in `snd_sb_dsp.c` (logs write-buffer-status and IRQ-ack port
reads, capped at 80 hits each) — each with a `"Remove once root-caused"` comment, still present
because the bug was never actually root-caused before. **2026-07-31 reproduction session**:
these hooks, read together with the ring-buffer-adjacent `[sbcmd]` DSP-command log, gave the
exact trigger instant for free with zero new instrumentation - see `recovery_plan_2026_07_31.md`
punch-list item 6 for the full sequence (`0x40` Set Time Constant issued twice, IRQ5 masked
immediately after, then total silence). Writing a fresh hook from scratch would have reproduced
work that was already done and just never followed up on.

## Technique 11: trigger-armed uncapped tracing when generic hooks are exhausted before the interesting window

Fixed-hit-cap hooks (Technique 1/10 style) get silently exhausted by ordinary boot-time noise
(PIT reprogramming, keyboard polling, PIC IMR churn) long before execution ever reaches the
actual bug — checking a capped hook's hit count against real elapsed time (or line number) is
the tell. Don't just raise the cap globally (it explodes log volume with irrelevant boot noise).
Instead add one small global flag (e.g. `int foo_trace_armed = 0;`) set by whichever earlier
event marks "we're now in the interesting window" (found via Technique 1), and gate new,
*uncapped* logging in every function you want visibility into on that flag. 2026-07-31 SB Pro
session: the generic `[iotrace]`/`[dspC]`/`[dspE]` hooks were all capped-out during ordinary boot
long before the fatal `imr 00->AC` IRQ5 mask; a flag armed by that exact PIC transition, checked
in `dma.c`'s `dma_write`/`dma_channel_read` and `snd_sb_dsp.c`'s `sb_write`, gave clean, complete,
uncapped visibility into the post-mask window with zero boot-noise pollution — proving in one
capture that zero further DMA-controller or DSP-port I/O happens at all after the mask (ruling
out a DMA-arbitration bug and pointing instead at a VMM-level scheduling/wait primitive).

## Technique 12: CS:PC-triggered execution trace for protected-mode/VMM hangs, same pattern one layer up

When Technique 11's device-level tracing proves a hang *isn't* a hardware-register bug (e.g. zero
further DMA/DSP I/O after the trigger point), the next layer up is the CPU's own instruction
stream, not another device. Add the same trigger-armed hook (Technique 1/11 style) directly in
`cpu/386_dynarec.c`'s `exec386()` per-instruction loop (next to the existing `F000:E0AB`/`F8C8`-
style one-shot hooks, right before the ring-buffer update) — arm on the specific CS:PC the fault
was already pinned to (a flat/protected-mode selector like `0028` means VMM32/VxD ring-0 code, not
BIOS real-mode), then trace the next N *distinct* (CS,PC) values with the same consecutive-dedup
approach the ring buffer uses (a raw uncapped per-instruction log floods on any spin/wait loop). A
short, non-growing set of unique addresses in the post-trace confirms a genuine spin/wait at the
emulator level; a long, non-repeating trace shows the real code path taken first. **2026-07-31 SB
Pro session**: added as `[vmmhang]`/`[vmmhangpost]` targeting `0028:80051271` (the VxD context that
stops being scheduled, pinned via real-hardware comparison — see `recovery_plan_2026_07_31.md`
item 6). Register macros for a 32-bit dump: `EAX`/`EBX`/`ECX`/`EDX`/`ESI`/`EDI`/`ESP`/`EBP` in
`cpu/cpu.h` (`cpu_state.regs[n].l`) — note `CS` is the raw selector (`cpu_state.seg_cs.seg`), not a
real-mode-style base; don't `<<4` it for protected-mode addresses, use `cpu_state.seg_cs.base` if a
linear/physical address is ever needed instead of just the selector:offset pair.

## Technique 13: offline segment-confinement analysis from an existing per-second modecheck log — no rebuild needed

When a boot looks stuck but you already have a `[modecheck]` heartbeat log running (Technique 3),
check for genuine forward progress *before* writing any new instrumentation: `grep -o
"CS:PC=[0-9A-F]*:" run.log | sed 's/CS:PC=//' | uniq` lists distinct CS segments in order of first
appearance — real boot progress moves through many segments (BIOS → IO.SYS → MSDOS.SYS →
COMMAND.COM → ...); if the segment value stops changing and stays fixed for minutes while the
`[vramdump]` screen text also stops changing, that's your hang window, found for free from data you
already collected. Then check *within* that segment for a repeating cycle vs. genuine (if slow)
work: `grep -o "CS:PC=SEGVAL:[0-9A-F]*" run.log | sed 's/.*://' | sort | uniq -c | sort -rn | head`
— if most offsets appear only once each and span a wide range, it's not a 2-3 instruction spin
loop (rules out the simplest hang class immediately, no new hooks needed). A near-100%-unique,
wide-ranging offset spread that *still* never leaves the segment for minutes is a strong signature
of a genuine non-terminating loop in whatever routine owns that segment (e.g. a relocation/retry
loop that keeps advancing through fresh table/buffer addresses without ever reaching a terminating
condition) — worth a live Technique 1/12-style trace centered on that segment next, but this
offline pass already tells you where to point it without burning a rebuild cycle first.

**2026-08-01 case**: booting a real-hardware-lineage Windows 95 image (see the CF-card note under
"real hardware bridge" below) reached `Starting Windows 95...` normally, then CS:PC became confined
to segment `650B` (highly plausibly the real-mode VMM32 monolithic-builder, based on file layout —
`vmm32/` folder + a pre-combined `VMM32_combined.VXD` both present on the source card) for 300+
continuous seconds — 389 of 390 one-per-second samples were unique offsets spanning the segment's
full range, never returning to any BIOS/DOS segment, while the text-mode *and* graphics-plane VRAM
both stayed completely blank (matches the real 5160's own described "blank flashing cursor" symptom
— a hardware-drawn text cursor blink leaves the underlying character cell itself blank, so a raw
VRAM dump of a real flashing-cursor hang and a "nothing ever got drawn" hang look identical this
way) and the PIT channel-0 timer kept ticking throughout (not a total system freeze, same shape as
the earlier SB Pro VMM hang investigation's "one context permanently stops, everything else still
runs" finding). This is a real, reproducible emulator-side hang at the same boot stage the user
independently described from prior real-hardware/local testing ("Windows 95 has completed updating
files, continuing to load Windows 95... hangs at a flashing cursor") — strong first-time evidence
the emulator does reproduce the real machine's core blocker. Not yet root-caused to a specific
instruction; next step is a live Technique 1/12 trace scoped to segment `650B` specifically (arm
on first entry to that segment, log next N *distinct* offsets with full register dump) to find
whether it's a genuine infinite loop in the VMM32 combiner or something slower but still finite that
just needs more real time than tested so far.

## Technique 14: identify a mystery CF-card/disk-image by physically matching against the source device, not by filename

When several same-named-family disk image backups exist (e.g. `*_golden*.img`, `*_ready_for_real_hw*.img`,
multiple `*_combined_patched*.img`) and it's unclear which one matches current real-hardware state,
check whether the actual physical source media is still mounted before trusting any filename/date
heuristic. `Get-Partition -DriveLetter X | Get-Disk` (PowerShell) reports the real physical disk's
`FriendlyName`/`Size`/`BusType` — matching that exact byte size against candidate `.img` files'
`ls -la` sizes is a hard, unambiguous filter (multiple checkpoint images from the same card will
share its exact physical byte count, e.g. `1968390144` bytes for this project's Trantor/FNK CF
reader+card combo — a value that recurs across `Golden_win95_vm_installed.img`,
`5160_combined_patched_real_hw_test.img`, `Prestaged_pre_vmm.img`, etc., confirming they're all
snapshots of the same physical card, not independent images). **Don't try to raw-`dd` the physical
device itself from an unprivileged shell** — opening `\\.\PhysicalDriveN` for even read-only access
needs admin and will fail cleanly (safe to attempt once, not worth escalating for). Use an existing
`.img` snapshot from the same lineage instead, and reconcile specific changed files (a newer
`CONFIG.SYS`, a `INBRDPC3.SYS` replacing `INBRDPC.SYS`, etc.) by direct comparison against the live
mounted card rather than assuming any one backup is fully current.

**Known quirk of this specific CF card**: its MBR partition table and FAT16 BPB both describe a
larger partition (~2,045,772,288 bytes / 3,995,649 sectors) than the card's actual addressable
physical capacity (1,968,390,144 bytes, per `Get-Disk`) — consistently, across every image ever
captured from it. This is **not corruption** (verified: MBR and BPB agree with each other, just not
with the physical device) — it's an inherent property of this reader/card combination. **Implication
for `86box.cfg`**: don't trust the image's own baked-in MBR/BPB geometry for `hdd_01_parameters`
(Technique 8's normal approach) when working with this specific card's images — it will describe a
disk larger than the actual file, which can misbehave. Instead compute geometry from the *actual
file's byte size* via 86Box's own `hdd_image_calc_chs()` algorithm (`disk/hdd_image.c` ~line 150,
size argument in MB, `spt`/`heads`/`cyl` derived per the documented VHD-spec formula) — this
guarantees the computed disk size stays at or under the real file size, so 86Box never tries to
read past EOF. For the 1,968,390,144-byte family: `hdd_01_parameters = 63, 16, 3813, 0, ide`.

## Technique 15: when forcing a Win95 VMM32 recombine, preserve the existing `VMM32.VXD`, don't delete it

To make Windows 95 pick up new/patched override VxDs from `WINDOWS\SYSTEM\VMM32\`, it's tempting to
delete the existing `WINDOWS\SYSTEM\VMM32.VXD` (the combined blob) so Windows is forced to rebuild
from scratch. **This is wrong and produces a new, misleading failure mode.** A genuinely
pre-combine Windows 95 image (e.g. this project's `Prestaged_pre_vmm.img`) still has a `VMM32.VXD`
present — a small, generic, CD-shipped placeholder (~411KB vs. ~690KB for a real full combine,
FAT-timestamped to the OS build date rather than any local session) — and Windows expects to read
and *update* this file in place, not find it missing. Deleting it outright causes Windows to
explicitly report `Windows could not combine VxDs into a monolithic file before starting` and stop
at a "Press any key to continue" prompt — a real, on-screen diagnostic, but a different bug than
the one being investigated, and confusing if you don't already know to expect it. **Fix**: only
replace the individual override VxD files inside `VMM32\` (delete-then-recreate each one — see the
pyfatfs note below), and leave the top-level `VMM32.VXD` alone. Windows' own hardware-detection
logic decides when to actually recombine; forcing that decision by deleting its input isn't
necessary and isn't how the real reimage-and-boot workflow this project mirrors ever does it.

**2026-08-01 case**: exactly this mistake, caught by the user, cost one full boot-and-diagnose
cycle. The corrected retry (same 3 patched VxDs, `VMM32.VXD` left in place) combined cleanly
(`Please wait while Setup updates your configuration files...` → `Completed updating files,
continuing to load Windows...`, no error) and reached a stall the user confirmed live matches
where the real 5160 permanently gets stuck — the strongest reproduction of the project's core
Win95 blocker so far. See `memory/win95_emulator_repro_2026_08_01.md` for the full trace.

**Related pyfatfs note**: in-place overwrite of an *existing* file entry can fail with
`PyFATException: FREE_CLUSTER mark found in FAT cluster chain` if that specific file's on-disk
cluster chain is unusual (seen on a VxD that turned out to be an unidentified third-party variant,
not a clean stock/patched copy). Workaround: `fs.remove(path)` then `fs.writebytes(path, data)` —
delete and recreate rather than overwrite in place — worked cleanly where direct overwrite didn't.
**Always copy the target image before any pyfatfs write** (this mistake was caught mid-session:
briefly wrote directly to a OneDrive source-of-truth file, hit the FREE_CLUSTER error partway
through, had to restore from a pre-emptive backup) — never operate on the only copy of anything.

## Technique 16: dump live guest memory through the real page-table translation, not a physical-address guess

When a CS:PC address needs identifying and static disassembly of the "obvious" source file
(BIOS ROM, a driver's own disk file) doesn't explain it, dump the actual guest memory the CPU is
executing from and disassemble *that* instead of guessing. Use `readmemb(base, offset)` (defined
in `cpu/386_common.h`, already visible from `cpu/386_dynarec.c`), not `mem_readb_phys()`, whenever
paging might be active (`CR0.PG`, bit 31) - `readmemb()` goes through the real page-table lookup
(`readlookup2`), so it reflects what the CPU genuinely sees; `mem_readb_phys()` reads a raw
physical address and will silently return the wrong bytes if the linear-to-physical mapping isn't
what you assumed (e.g. inside a V86 box that isn't identity-mapped the way you expect). For a V86
or real-mode segment, the linear base is simply `segment << 4` (no descriptor table involved) - so
`readmemb(((uint32_t)segment) << 4, offset)` walking `offset` from 0 to 0xFFFF and writing each
byte to a file (same pattern the existing `[vramdump]` hook already uses for `0xB8000`) gives a
clean 64KB dump to `objdump -D -b binary -m i8086` offline. **Once dumped, extract readable ASCII
strings first** (`re.findall(rb'[\x20-\x7e]{5,}', data)` in Python) before disassembling anything -
recognizable strings (error messages, filenames, component names) very often identify what's
actually at an address far faster and more reliably than trying to disassemble blind, especially
in low DOS memory where multiple unrelated resident drivers get loaded contiguously and an address
that looks like "one component" from its segment number alone can actually span several.

**2026-08-01 case**: a CS:PC trigger address in segment `0048` turned out, once dumped and
string-extracted, to span `INBRDPC.SYS`, `HIMEM.SYS`, `EMM386.EXE`, `IFSHLP`, and `WININIT.INI`
error/component strings all in one contiguous block - simply the normal `CONFIG.SYS` driver load
order in low memory, not evidence of one specific "owner" component. The `WININIT` string in
particular reframed the whole investigation: Windows' file-commit/setup-finalization mechanism
processes a *list* of pending operations, which is a fundamentally different failure shape ("long
but finite, might just need more real time at this interpreted CPU's effective speed") than "stuck
forever" - a distinction that would have been easy to miss from CS:PC address ranges alone.

**Caveat on exact trigger addresses from exception dispatch**: `ring_last_cs`/`ring_last_pc` (the
Technique 1 "previous unique CS:PC" ring-buffer state) is proven reliable for normal
`call`-based control flow ([e0abtrap]), but a CPU *exception* (e.g. `INT 06h` Invalid Opcode,
raised by the processor itself mid-fetch, not by a deliberate `call`/`int` the ring buffer's
per-instruction check necessarily saw first) may not route through the exact same point in the
per-instruction loop - treat an exception-triggered "caller" address as approximate, not exact,
until cross-checked (e.g. does the reported offset actually decode as plausible code, or does it
land inside a data/string region as happened here).

**Caveat on `objdump`'s linear disassembly desyncing across embedded data**: a ROM/driver dump
almost always mixes real code with embedded data (option-ROM tables, error strings, DDBs) that
`objdump -D -b binary` cannot tell apart from code - it disassembles every byte linearly from
whatever start address you give it, so one misinterpreted data blob upstream of the address you
actually care about can desync every subsequent instruction boundary, silently producing plausible-
looking but wrong decodes from that point on. **2026-08-02 case**: disassembling a known-correct
call site (`F000:AC00`, confirmed live via `x86_int_sw`'s own `CS:oldpc`) showed a garbage 4-byte
instruction spanning what should have been a clean 2-byte `int 0x10` - `objdump` had desynced
somewhere earlier in the 64KB dump and never resynchronized. **Fix**: when you already know the
exact byte offset that matters (from a live trace, not a guess), read the raw bytes directly
(`open(path,'rb').read()[offset-N:offset+M]` in Python, or equivalent) and hand-decode or spot-
check against the opcode table yourself, rather than trusting a linear `objdump` pass through a
file you know contains non-code bytes upstream of your target.

**Caveat on `cpu_use_dynarec`**: every debug hook this project's investigations rely on
([modecheck], [vramdump], [e0abtrap], [vmmhang], [int6entry], etc.) lives inside `exec386()`,
`cpu/386_dynarec.c`'s *interpreter* loop. Compiled dynarec blocks don't run through that function,
so switching `cpu_use_dynarec` to `1` for a speed boost would very likely make all of them go
silent. Fine for a plain "does this ever finish" endurance test where no tracing is needed: not
fine for any session actively relying on this project's hook infrastructure.

## Driving the VM without any live guest agent (Technique 9 + Technique 2)

For keyboard input and output readback, the project has its own host-native channel — no COMrade,
no serial bridge, nothing guest-side to keep alive across VM restarts: Technique 9's
`inject_key.txt` polling (wired into `keyboard_input()` in `386_dynarec.c`) for input, Technique
2's `vram_dump.txt` for text-mode output readback. Prefer this over any live-agent bridge for
*internal* emulator debugging (reproducing a hang, driving DOS/Windows menus, reading a screen) —
it has no external dependencies (HHD, named pipes, a TSR that has to survive every VM relaunch) and
nothing to reconnect when the VM is killed and restarted, which happens constantly during this kind
of investigation.

## Technique 17: an exception's dispatch function being confirmed silent doesn't rule out that vector - check for alternate dispatch paths into the same lower-level function

If a hook on the "obvious" raise function (e.g. `x86_int()` in `386_common.c`) is properly
time-gated (Technique 11 style, no cap-exhaustion false negative) and still shows zero calls for a
vector you know is firing (confirmed some other way - e.g. a handler's own entry address being
reached repeatedly), don't conclude "it's not really that vector." Check for *alternate callers*
into the same lower-level dispatch function first. **2026-08-01 case**: hardware IRQ delivery in
`exec386()` (`386_dynarec.c`, the interpreter loop actually active when `cpu_use_dynarec=0`) calls
`pmodeint()` (`x86seg.c`) **directly**, bypassing `x86_int()` entirely - `x86_int()` is only one of
at least two callers into `pmodeint()`, which is the true single choke point for all
protected-mode interrupt/exception dispatch regardless of origin. Hook the lowest common function,
not the first plausible-looking one. (This same session also independently re-confirmed the
opposite lesson still applies too: after fixing an *unrelated* bug, the *original* "obvious"
hook - `x86_int()` - started firing again where it hadn't before, because the fix changed what
code ran at the trigger address. Don't assume a prior "never called" finding stays true forever;
re-verify after any code change that touches the relevant address.)

## Technique 18: a 4-line vector-formula check in the emulator's own PIC source can rule out (or in) a whole theory in minutes

Before building a live trace to test a "wrong hardware IRQ vector" theory, check whether the
emulator's PIC vectoring formula makes the theory even *possible* from the source alone.
`pic_irq_ack_read()` (`pic.c`) computes `vector = IRQ_line + (ICW2 & 0xf8)` - since `IRQ_line` is
0-7 and `ICW2 & 0xf8` is always a multiple of 8, a specific target vector often has only one or two
possible `(base, IRQ_line)` decompositions, decidable by inspection. **2026-08-01 case**: this
correctly predicted vector 6 requires `ICW2 base=0` + `IRQ6` - a real, checkable claim, not a
hand-wave - which then got *disproven* by direct tracing (see Technique 19), saving a great deal
of time that would otherwise have gone into building a fix for the wrong theory first.

## Technique 19: gate hides-the-real-window bugs can recur one layer above where you just fixed one - always double check by removing the gate first, not tightening it further

Technique 11's lesson (fixed-cap hooks get exhausted by boot noise before the interesting window)
has a mirror-image failure mode: a *time*-gated hook can equally hide the one write/call that
actually matters, if it happens to land before the gate opens. **2026-08-01 case**: a
`[picICW]`/`[picICW1]` trace gated `>=60s` (chosen to skip "ordinary BIOS POST noise") showed zero
PIC vector-base writes for the rest of a 300+s run - seemingly confirming a "PIC never
reprogrammed, stuck wrong" theory. Removing the gate entirely (not adjusting it - removing it)
revealed the *one* write that mattered happened at **t+0s**, correctly setting the standard value,
and was never touched again - completely reversing the conclusion. **Rule of thumb**: when a
gated hook shows *zero* hits and that itself is the interesting result (not just "nothing relevant
happened yet"), always re-run once with the gate fully removed (small hit-cap only) before trusting
the negative - a "confirmed" absence that's actually a gate artifact is worse than an honest "don't
know yet", because it looks authoritative.

## Technique 20: real-mode DOS device driver (.SYS) append-and-detour needs the declared resident size grown too, unlike 32-bit VxD patches

This project's established append-and-detour technique (relocate/extend code past a file's
original end, detour via a short/near jump) works differently depending on what kind of file is
being patched. For **32-bit protected-mode VxDs** loaded by Windows 95's VMM32 (e.g. this
project's `VPICD_INBOARD.VXD`/`VDMAD_INBOARD.VXD`/`VKD_INBOARD.VXD` patches), appending past the
original end is safe as-is - VMM32's loader has no equivalent shrink step. For a **real-mode DOS
character-device driver** (`.SYS`, loaded via `CONFIG.SYS`), it is *not* automatically safe: DOS
frees everything past whatever "end of resident code" address the driver's own `INIT` routine
reports back via the standard request-header fields (`ES:[BX+0xE]`=offset, `ES:[BX+0x10]`=segment)
once `INIT` returns. **2026-08-01 case**: `INBRDPC.SYS`'s `INIT` declared a resident size of only
`0xEA0` bytes via `LEA AX,[0xEA0]` (found by disassembling the `INIT` handler with
`objdump -m i8086`, the same instrumentation-free static-analysis approach useful once a function's
rough location is already known from other tracing) - appended code at file offset `0xc695` (far
past that boundary) was being silently discarded from memory after `INIT` completed, with no error
at patch-build or patch-deploy time; the failure only showed up later, as a *second*,
seemingly-unrelated fault when something eventually jumped into the reclaimed memory and executed
whatever had since overwritten it. **Fix pattern**: find the `LEA`/immediate-load instruction that
sets the resident-size value in the request-header-fill code (search near the driver's documented
`INIT` entry point), grow the immediate to cover the new appended-code end address (with a small
margin), and if there's a conditional alternate-size computation gated on a runtime flag you don't
want to depend on, force the unconditional path (e.g. flip a `JNE`/`JE` to `JMP` - same operand
byte, same target, now unconditional) rather than trying to also patch the alternate branch's
logic. **Always check this before appending to any real-mode `.SYS` driver in this project again**
- it would have saved a full round of "the mechanical fix works but doesn't resolve anything" this
session had it been checked first.

## Technique 21: a resolved bug's own diagnostic hook can start causing the next bug's symptoms - audit "one-shot" hooks for whether they're actually gated on the failure, not just elapsed time

A hook built to catch a specific historical bug can keep firing on every future boot if its
trigger condition isn't actually "this specific failure is happening" but something weaker that's
merely correlated with it (e.g. "N seconds after reaching segment X" instead of "N seconds after
reaching segment X **with no further progress**"). Once the original bug is fixed, a hook like
this doesn't go quietly inert - it keeps firing on the code path that's now perfectly normal, and
if its payload is expensive (a large dump, many syscalls), it can itself become a new, confusing
symptom: it blocks the interpreter loop for real, disk-speed-dependent wall-clock time, which looks
exactly like a fresh hang (frozen window, silent heartbeat, no visible POST progress) to anyone
watching the actual screen - a false "regression" report with a completely different, no-longer-
relevant root cause.

**2026-08-02 case**: the `[optionrom]` hook (Technique 13's originating investigation, 2026-07-26)
fired unconditionally 8 real seconds after CS first became `0xC000` and dumped 1,048,576 ring-buffer
lines in one burst - its comment claimed this was gated on "no further progress," but the code never
actually checked for that, so it fired on every single boot through the Mach8 option ROM, hang or
not. This had presumably been quietly eating real time in every run since 2026-07-26, but on
2026-08-02 it was mistaken live for a genuine new boot failure ("no Mach8 BIOS banner, black
screen, doesn't clear") - checked config/ROMs/disk image first (all correct, per Technique 4/8's
"verify before guessing" spirit) before the real cause was found by directly correlating the
`[modecheck]` heartbeat going silent against this hook's dump progress in the same log file at the
same moment. **Fix pattern**: once a hook's target bug is confirmed fixed (check for the actual
fix code nearby, e.g. an `AX = BX + 1`-style force resolving the original loop), remove the hook
entirely rather than leaving it "just in case" - a diagnostic hook with no remaining diagnostic
value and a real per-boot cost is a liability, not a harmless leftover. Before concluding a fresh
"it doesn't boot anymore," grep for large/expensive fprintf loops or one-shot dumps gated near the
same CS:PC/segment the boot is currently stuck at - a still-in-progress multi-million-line write
(check the log file's growth and whether its last line is torn/incomplete) is a distinguishable,
checkable signature, not a guess.

## Technique 22: a repeatedly-called shared entry point can be an innocent pass-through link in a hook chain - verify the segment is a protected-mode/real-mode match before assuming causality, and be ready to trace one more hop back

When a live trace (Technique 1/12 CS-transition-into-segment style) finds something calling a
shared, well-known entry point (a driver's resident API, an interrupt multiplex handler) over and
over with unchanging parameters, don't stop at "found the caller" - verify two things before
committing to a fix location:
1. **Does the calling/called segment's addressing mode actually match what you think it is?** A
   plain `segment:offset` CS value seen in a live trace is inherently real-mode/V86-mode code - a
   protected-mode component (a VxD, a flat 32-bit selector) *cannot* be the code executing there,
   no matter how plausible the theory connecting them seemed from static analysis alone. **2026-08-02
   case**: a live `OUT 0x60,0xDD/0xDF` A20-toggle loop was initially attributed to Windows 95's
   `VKD.VXD` (a protected-mode VxD) based on a strong, well-sourced hypothesis (Al Williams'
   primary-source A20 code, a project research doc explicitly indicting stock VKD's readback logic)
   - but the loop's actual `CS` value (`0E77`) was a real-mode segment, which `VKD.VXD` structurally
   cannot produce. Dumping and identifying the segment (Technique 16) found it was `HIMEM.SYS`
   instead - a completely different, correctly-behaving component.
2. **A shared entry point being called doesn't mean the caller wanted *that* entry point
   specifically** - many resident TSRs/drivers install hooks on the same shared interrupt (`INT
   2Fh`'s multiplex interface is the classic example: dozens of drivers can each claim a different
   `AH` "multiplex ID" on the same vector, chaining to the next hook for anything not theirs).
   Tracing "who calls segment X" with the CS-transition technique will faithfully report the
   *immediately preceding* link in that chain, which may itself just be relaying a request meant for
   someone else entirely. **2026-08-02 case**: traced a tight 300-hit identical retry loop
   (`AX=0x1213`) to a caller in segment `0F86`; disassembly showed `0F86`'s own code at that address
   is the tail of *its* `INT 2Fh AH=0x16` ("Windows Init/Exit Broadcast") hook, chaining onward via a
   stored vector to `HIMEM.SYS`'s `INT 2Fh` handler (`AH=0x43`) because neither wanted `AH=0x12`.
   Both `0F86` and `HIMEM` were innocent pass-through links, not the real source or destination.
   **When this happens, apply the exact same CS-transition-into-segment trick one hop further back**
   (trace who calls into the first "caller" you found) rather than assuming the first hit is the
   end of the chain - shared multiplex/dispatch points often need walking multiple links deep before
   reaching a component that actually initiated or resolves the request.

## Technique 23: repeated forced VM kills poison the next boot's own recovery logic - detect and auto-clear it, and beware stale content in ever-growing log/dump files

Iterating on a boot-hang investigation necessarily means killing the VM mid-boot, over and over, to
apply new instrumentation. This has a real side effect on Windows 95 specifically: it sets the OS's
own "did not finish loading on the previous attempt" dirty flag, so **every subsequent boot shows
the Startup Menu** (Normal/Logged/Safe Mode/etc.) with a real-time countdown (as short as ~13s) that
defaults to **Safe Mode** once it expires - and Safe Mode is independently known-broken on this
project's hardware (unloads `INBRDPC.SYS`, losing the waitstate/memory-mapping setup). **Reacting to
a chat notification and manually pressing a key is not fast enough to reliably beat this timer** -
confirmed by losing two consecutive test runs to Safe Mode this way before switching to an automated
fix: a tight (~2s) polling loop watching for the menu's own on-screen text, then writing the `1`
key's scancode to `inject_key.txt` (Technique 9) the moment it's detected, with no dependency on
notification round-trip latency.

**A related trap when building that detector**: `vram_dump.txt` (Technique 2) is a single file that
keeps growing across every relaunch this session, never truncated - a naive `grep "target text"
vram_dump.txt` matches *any* occurrence in the file's entire history, including stale content from a
previous, already-killed run. This produced a real false positive (the startup-menu detector fired
at t+18s, absurdly early, because the text was leftover from the prior run). **Always restrict the
check to the latest snapshot** (`tail -n <lines-per-snapshot> vram_dump.txt | grep ...`) before
trusting a text-based detection against any file that accumulates across runs rather than being
truncated at process start.

**2026-08-02 addendum: the auto-clear script itself had a real bug for two full runs before being
caught** - it wrote the digit's scancode (`1` = Normal mode) to `inject_key.txt` but never followed
up with **Enter**, so it correctly typed `1` into the `Enter a choice:` prompt and then sat there
re-typing the same unsubmitted digit every polling cycle forever, never advancing. The VM was
found live-stuck at this exact menu for 60+ real seconds (screen showing `Enter a choice: 1` with
no progress) before the missing Enter was noticed. **A one-shot keystroke automation script needs
the same scrutiny as any other new code - test that the target screen actually changes state after
firing, don't just confirm the trigger condition was detected.** Fixed by sending scancode 2 (`1`)
then, after a short delay, scancode 28 (Enter), with a `handled` state flag so it fires once per
menu appearance (re-arms only once the menu text is confirmed gone from the latest snapshot)
rather than spamming keystrokes at a screen that already moved on.

## Technique 24: when a guest-OS component's expected behavior is documented but its actual failure mode isn't, run the same guest on a stock reference machine profile with the same instrumentation, and diff the traces

Technique 6 (A/B against a stock, non-Inboard machine) is normally used to *rule out* an
Inboard-specific explanation for a bug. It has a second, more targeted use: when a guest OS
component (a driver, a VxD, a protocol handshake) is suspected of expecting hardware behavior this
project's XT+Inboard target doesn't provide, but static analysis/documentation only tells you *that*
a mismatch might exist, not the *exact* sequence of calls/responses involved - run the identical
guest OS build on a stock reference machine profile 86Box already ships (a plain AT/386, not the
Inboard XT), with the *same* live trace instrumentation already built for the XT investigation left
active. Most instrumentation keyed to the guest OS's own internal file structure (a specific driver's
disassembled offsets, a documented interrupt/multiplex protocol) will fire identically on either
machine, since it's tied to the Windows/DOS build, not the hardware - only genuinely
hardware-dependent behavior (e.g. a real 8042 correctly answering a keyboard-controller command
sequence) will differ. The resulting two traces turn "guess what's missing on the XT+Inboard side"
into a direct diff against a real, successful reference execution - much more tractable than
continuing to reason from documentation or partial static analysis alone.

**Setup caveat**: don't reuse a disk image whose `CONFIG.SYS`/`SYSTEM.INI` were prepared for the
Inboard-specific target (loads `INBRDPC.SYS`, Inboard-patched VxDs, etc.) - those lines don't belong
on the reference hardware and will produce unrelated noise, defeating the comparison. Use a genuinely
vanilla install of the same guest OS build for the reference run, or a copy of the working image
with the Inboard-specific `CONFIG.SYS`/`SYSTEM.INI` lines stripped out first.

**2026-08-02 case (planned, not yet executed)**: after tracing a Windows 95 boot stall through
`HIMEM.SYS`, `IFSHLP.SYS`, and an `INT 2Fh` multiplex-hook chain without finding a definitive root
cause, and independently observing a BIOS keyboard-buffer-full beep suggesting something isn't
draining keyboard input via `INT 16h`, the natural next step identified was: boot the same Windows
95 build on a stock AT/386 86Box profile with the same `[a20trace]`/`[himemcaller]`-style
instrumentation active, and diff which `INT 2Fh`/keyboard-controller calls a genuinely successful AT
boot makes (and gets correctly answered) against what the XT+Inboard boot does - directly filling
the gap between "what Windows 95 expects" and "what this hardware actually provides."

**2026-08-02 case (executed, decisive)**: for the segment-650B wild-jump investigation (see
`memory/xt_650B_root_cause_null_far_call_2026_08_02.md`), after a specific patch failed to fix the
crash and the exact triggering mechanism remained unclear, ran the **same compiled debug build**
(not just the same guest OS - the identical binary with all trace hooks already compiled in)
against the AT success recipe's own profile (`vm_win95_at_gap/86box.cfg`, same
`Golden_win95_stage1_copy.img`-lineage disk image). Key design choice: the detector hook
(`[nulljump]`) was written to fire on the *generic symptom* (`CS:PC==0000:0000`, wherever that
happens) rather than a hardcoded address specific to the XT investigation - this mattered, because
if the AT run's boot-logo code lives at a different segment (plausible, given a different
CONFIG.SYS-driven low-memory layout), an address-specific hook would silently never fire and give
a false "AT doesn't have this bug" result for the wrong reason (never even reaching the check),
indistinguishable from a true negative. A generic symptom-based hook doesn't have this blind spot.
Result: zero hits across an entire run through to a confirmed working desktop - a clean, direct,
decisive negative that conclusively reframed the bug as Inboard/XT-specific rather than a general
Windows 95 boot-logo or emulator-interpreter issue. **Housekeeping**: the AT profile directory
lacked its own `roms/` folder (only the XT profile directory had one) - symlinked rather than
copied (`ln -s ../vm_win311/roms vm_win95_at_gap/roms`) to avoid duplicating a 106MB tree.

## Addendum to Technique 29: a live-fresh-read hook can rule out self-modifying code cheaply, separate from the underlying PC-bookkeeping question

When a static byte capture (a one-shot dump taken after the fact) seems to contradict live
execution behavior (Technique 29's core scenario), don't assume self-modifying code is the
explanation just because it's a plausible sounding one for old real-mode boot code - test it
directly and cheaply: add a hook that reads the bytes **fresh, live, every single time** the
CPU's PC reaches the address in question (not one-shot), and compare across visits. Identical
bytes across many visits rules out self-modification cleanly, narrowing the remaining
possibilities to the tracing/interpreter's own PC-advancement bookkeeping - a completely
different, and for this project novel, class of question (see Technique 29's case for the
specific unresolved discrepancy: a real disassembler proves the static bytes at `0048:0619` can
only ever decode as a 2-byte instruction, yet the live raw-ring trace proves the real execution
step there was 3 bytes - confirmed NOT self-modifying, 10 identical live reads across one boot,
still unexplained as of this session's end). A cheap, one-hook test is worth running before
spending more time reasoning about which explanation is more plausible.

## Technique 25: tally counts at a shared choke point instead of logging every hit, when you need "what's being called and how often" rather than "the exact sequence"

Technique 11's trigger-armed uncapped logging solves "show me every distinct address visited"
but is the wrong shape for a different, equally common question: "which services (interrupts,
ports, function codes) does the guest request during this window, and roughly how often" -
answering that with one `fprintf` per call either explodes log volume at a hot choke point (any
polling loop calls the same `INT`/port dozens of times a second) or needs a cap that gets
exhausted by boot noise (Technique 11's original problem) long before the interesting window.
Instead, keep a small in-memory table (a short linear-scan array of `(key, count)` pairs is fine
- these hot paths are already running through a slow interpreter, so a scan of a few dozen
entries is noise next to that) keyed on whatever identifies "the same kind of call" (e.g.
`(int_num << 8) | AH` for software interrupts), increment it on every hit with zero I/O, and only
`fprintf` the whole table on a coarse timer (every 5-10 real seconds, gated well past the boot-
noise period the same way Technique 11's arming flag is). This gives a live, low-volume, at-a-
glance answer to "what does the guest actually keep asking for" without needing to know the
interesting address/window in advance - useful as a first-pass survey before reaching for
Technique 1/12's address-specific tracing.

**2026-08-02 case**: added `[intcalltally]`, gated to start dumping at t+100s (past ordinary
POST/CONFIG.SYS noise) and every 10s thereafter - a direct, low-cost way to see INT 15h/16h/21h
call volumes during the CONFIG.SYS-stage stall, motivated by the still-unexplored "BIOS keyboard-
buffer-full beep" lead (a strong hint nothing is calling `INT 16h` to drain input). First placed at
`x86_int()` (see Technique 26 below for why that was wrong and had to be moved to `x86_int_sw()`).
Paired with `[kbdbuf]`, a per-second read of the BIOS Data Area's own keyboard-buffer head/tail
pointers (`0000:041A`/`0000:041C`) added to the existing `[modecheck]` per-second block - real-mode
low memory is always identity-mapped, so `mem_readb_phys()` is the right tool here (same as the
existing `B8000` VRAM dump), not `readmemb()` (Technique 16's page-table-aware reader is for
segments that might be paged, which BIOS Data Area addresses never are). Result at the actual
stall this session: `head`/`tail` sat equal (buffer empty) throughout, so the buffer-full theory
didn't hold for *this* particular stall instance - the beep from the prior session was a real,
but apparently not-always-present, symptom.

## Technique 26: two functions can both plausibly be "the INT dispatch choke point" - verify which one the specific instruction you care about actually reaches, by checking a real hit first

Technique 17 established that hardware-IRQ delivery and CPU-raised exceptions share a single choke
point (`pmodeint()`) regardless of caller. It's tempting to assume the *same* function is also the
choke point for the software `INT n` instruction - but this codebase actually has two separate
top-level functions, `x86_int(num)` (CPU-raised exceptions only: divide error, BOUND, GP, double
fault, etc - grep its callers, all are exception sites) and `x86_int_sw(num)` (the real `INT n`
opcode's own handler, in `x86_ops_int.h`) - both eventually call into `pmodeint()`, but a hook
placed in `x86_int()` will **never** see a guest's `INT 21h`/`INT 16h`/`INT 2Fh` calls, only
CPU exceptions. **2026-08-02 case**: `[intcalltally]` was first added to `x86_int()` (a plausible-
looking choke point - Technique 17's own writeup already documents it as receiving both real-mode
and V86 dispatch) and immediately "worked": it started producing a suspiciously clean, steady,
exactly-once-per-second tally entry (`INT05h/AH4Fh`). That regularity was itself the tell that
something was wrong - real guest interrupt traffic is bursty, not metronomic - and cross-checking
`num=5`'s callers found it's the `BOUND` range-check exception, not a real interrupt, confirming
the hook was on the wrong function entirely. **Lesson**: before trusting a new hook's first "hit,"
check whether the specific call/value it reports is even *possible* to originate from where you
placed it (grep the hooked function's own other callers/call sites) - a hook on the wrong-but-
adjacent function can still produce plausible-looking, non-empty output and pass a superficial
sanity check.

## Technique 27: a steadily-growing counter can be a red herring if its growth rate matches a known, universal periodic event (the ~18.2Hz PC timer tick) rather than being unique to the bug under investigation

A hit-count that climbs smoothly and linearly for the entire observation window looks exactly like
"the one thing still happening in an otherwise-frozen stall" - but before treating it as the bug's
own active loop, check its growth rate against the standard PC timer tick (IRQ0, ~18.2 ticks/
second, the classic `1193182/65536` PIT-divisor rate every DOS/BIOS system runs at from power-on).
If the observed rate is in that neighborhood, the counted call is very likely part of ordinary,
universal BIOS timer-tick housekeeping (cursor blink state, a `INT 1Ch` user-hook tail, etc) that
fires at that rate on *every* boot, hang or not - not a symptom specific to the stall. **2026-08-02
case**: `[int10Fcaller]`'s per-call-site tally found a single site, `F000:AC00` (disassembled via a
direct Python byte-read at the dump file's own offset, not `objdump`'s linear scan, which desyncs
across the ROM's embedded data blobs and silently produces wrong instruction boundaries - see the
caveat this added to Technique 16's own live-dump approach), growing at a measured ~19/s across a
230-second window (188 hits at t+20s -> 4551 at t+250s) - close enough to 18.2Hz, once wall-clock
sampling noise is accounted for, to identify it as the BIOS's own periodic `mov ah,0Fh` / `int 10h`
video-state check, not a bug-specific spin. **Still a useful negative result**, though: with this
one explained away, literally nothing else in the same tally advanced during the stall - meaning
the actual stuck loop makes zero application-level software-interrupt calls of any kind, reinforcing
(at a deeper level than the existing CS:PC-segment evidence) that this is a pure CPU-level spin with
no OS-service dependency, consistent with the SHLD-based bitstream-decoder theory from earlier this
session (`memory/win95_emulator_repro_2026_08_02.md`).

## Technique 28: a binary "patch" script must assert it actually found and changed something, or a build-mismatch can silently produce an unpatched file with a misleading name

When a patch script searches a binary for a specific raw byte pattern (an opcode, an immediate
operand) and rewrites matching sites, it must refuse to write output if it found zero matches -
otherwise a stock/reference file from a different build than the one the search pattern was
originally derived against will silently produce a "patched" output file that is actually
byte-identical (or near-identical) to plain unpatched stock, with no error, no warning, and a
filename that confidently claims otherwise. This is exactly the kind of silent-failure trap
Technique 7 warns about for memory-file claims, but it applies just as sharply to tooling output.

**2026-08-02 case**: `vxd-patches/patch_vpicd.py` and `patch_vdmad.py` both had this bug -
`open(OUT, "wb").write(data)` ran unconditionally, with no check on the `patched` counter first.
Confirmed by re-running both scripts fresh against this project's own actual disk image's real
stock `VPICD.VXD`/`VDMAD.VXD` (extracted directly from
`image_backups/Prestaged_pre_vmm.ORIGINAL_2026-08-01.img`, not assumed): both reported "Found 0 raw
candidates" and then wrote an output file anyway. Direct comparison proved `vxd-patches/
VPICD_INBOARD.VXD` and `VDMAD_INBOARD.VXD` - deployed and relied on across every prior XT
investigation session - were genuinely unpatched stock the entire time (VDMAD: exact md5 match to
stock; VPICD: identical except a 16-byte internal project-watermark region). `patch_vkd.py` was
unaffected because it already had an unconditional `assert actual == ORIGINAL_BYTES` before
touching anything - the fix applied to the other two scripts (both now `raise SystemExit(1)` on
`patched == 0`) brings them to the same safety standard. **Lesson for any future patch/codegen
script in this project**: always assert a nonzero, expected-shape result before trusting or writing
its output, the same way a live trace hook's first "hit" needs sanity-checking (Technique 26) - a
script that "succeeds" by doing nothing is far more dangerous than one that errors loudly, because
its output looks identical to a real fix at every layer above it (file exists, right name, right
size in the lucky cases) until someone directly diffs the bytes.

## Technique 29: when a ring-buffer "predecessor" address looks nonsensical, widen the byte capture and hand-decode carefully before concluding it's just an approximation artifact - it can be a symptom of a wild jump, one hop further upstream

Technique 17 warns that an exception-triggered "caller" from the ring-buffer predecessor
technique can be approximate. It's tempting to stop there whenever a predecessor address looks
too low/implausible to be real code ("it's just an artifact of the dispatch mechanism"). Before
accepting that explanation, systematically rule out every dispatch mechanism first (a short,
cheap list: hook the interrupt/trap-gate CS-assignment point for the specific destination
selector; hook the same function's *entry* unconditionally for the specific source segment,
since a zero-hit result there is a strong, direct negative per Technique 19's "always test the
gate-removed case" spirit; hook the V86-mode IRET branch filtered on the specific bad value).
If all of those come back clean/negative, the nonsensical address is very likely a genuine
*symptom* worth explaining on its own terms, not noise - it can be the CPU's actual, if
accidental, decode position after a real (but different) wild jump happened even further
upstream.

**Capture more bytes than seems necessary, and hand-decode opcode-by-opcode, tracking exact
instruction length at every step** - a short window (10 bytes) can end mid-instruction-stream
without ever reaching the actual control-transfer opcode, producing a false "this looks like
ordinary ALU code, not a jump" read that stalls the investigation. Widening to 50+ bytes and
decoding forward strictly (never skip/guess an instruction boundary) is cheap compared to
another live-hook rebuild cycle. Once a plausible transferring instruction is found (e.g. an
indirect `CALL FAR [mem]`/`JMP FAR [mem]`), resolve its actual operand (the displacement,
the memory location it reads from) and read that location's *live* contents directly with one
more hook - don't stop at "this instruction shape could explain it," confirm the specific data.

**2026-08-02 case**: `[seg650Bcaller]`'s ring-buffer predecessor for the segment-650B stall
reported `caller=0000:0038` - implausibly low, "looks like an artifact." Ruling out `pmodeint()`
interrupt/trap-gate dispatch (both for the `650B` destination and the `0000:0000` intermediate
step), `pmodeint()` entry from the source segment at all (zero hits, a clean negative), and
`pmodeiret()`'s V86-IRET branch (filtered on the destination segment, zero hits) left only a
direct instruction-level far transfer. A first 10-byte capture from the true predecessor address
decoded as ordinary `OR`/`ADD`/`ROR` opcodes with no visible jump - widening to 56 bytes and
decoding through an intervening `RET` (a real subroutine return, not the actual bug) found the
real culprit: `CS: CALL FAR [0144]` (`2E FF 1E 44 01`), an indirect far call. Resolving `0144`'s
linear address and reading it directly confirmed a genuinely uninitialized (all-zero) far
pointer - the true root cause, three full hops upstream of where the ring buffer's raw
predecessor value first pointed, and the reason `0000:0038` looked nonsensical in the first
place: it wasn't a caller at all, it was the CPU already several steps into decoding raw IVT
table bytes as an accidental instruction stream after the *real* wild jump had already happened.
Full writeup: `memory/xt_650B_root_cause_null_far_call_2026_08_02.md`.

**2026-08-02 correction, same session, added after live-testing the fix**: patching the
`0048:0144` pointer (redirecting it to a safe `RETF` stub, confirmed via a live read that the
patch genuinely took effect and persisted) produced **the identical crash** - proving the
hand-decoded `CS: CALL FAR [0144]` instruction, despite reading a genuinely-zero pointer, was
**not actually the live-executed trigger**. This is the sharpest possible restatement of this
technique's core warning: a plausible-looking hand-decoded instruction that reads confirmed-bad
data is still only a hypothesis until the fix is tested end-to-end - reading confirmatory data
is not the same as confirming causality. **Always test the fix, not just the diagnosis, before
updating memory to say "root cause found."**

The follow-up investigation added two tools worth reusing directly: (1) a small **always-append,
never-deduplicated** per-instruction ring buffer (separate from the main dedup-on-change ring
buffer already described above) - the main ring buffer is correct for "which distinct addresses
ran" but a backward hand-decode from its last recorded predecessor can still desync if the
hand-decode itself has an error, since the main ring never proves your decoded instruction
*lengths* were right, only that the addresses it happened to record were real. An undeduped ring
directly gives ground-truth instruction boundaries (the delta between consecutive raw entries
*is* the real length of whatever executed there) with zero decoding involved. (2) Feed the
reconstructed byte stream to a **real disassembler** (`capstone`, `CS_MODE_16` for real/V86-mode
16-bit code) instead of continuing to hand-decode - and cross-check its output against the raw
ring's ground-truth boundaries opcode-by-opcode, not just at the end. This combination caught a
second, deeper anomaly by itself: capstone's linear decode from a confirmed-correct starting
point (`0617`) desyncs from the raw ring's own ground truth almost immediately (`0619` onward) -
the bytes there (`00 EC`) can only ever decode as a 2-byte `ADD AH,CH` under standard x86 rules,
yet the raw trace proves the real execution step was 3 bytes. That contradiction remains
unresolved as of this session's end (candidate causes: self-modifying code, an interrupt-boundary
PC-advancement artifact, or a bug in the hook's own `cpu_state.pc` read timing) - a good example
of a case where the disciplined tooling (raw ring + real disassembler) surfaced a genuine anomaly
that pure hand-analysis had been silently overwriting with a plausible-but-wrong story.

## Technique 30: when the exact mechanism resists identification, a blind "neutralize this address" patch can unblock progress without ever finding it

Techniques 29's mechanism-hunt for the segment-650B wild jump hit a genuine wall: a real
disassembler contradicted the live execution step length at a nearby address, and no amount of
further hand-analysis or live-fresh-byte-reading resolved it. **Don't let an unresolved mechanism
question block trying the fix anyway**, once you have one fact nailed down with certainty (here:
raw undeduped tracing proved `0048:0637` is the *exact*, single, zero-intermediate-steps
instruction that transfers control to the bad destination, even though *what it decodes to*
remained unclear). A one-shot hook that fires the moment `CS:PC` reaches that exact address and
forcibly sets `cpu_state.pc` past it (skip execution entirely, don't try to emulate what "should"
happen) is cheap to try and immediately falsifiable - either the downstream symptom stops
recurring (strong evidence the address really was the trigger, regardless of why) or it doesn't
(back to the mechanism hunt, but you've lost almost nothing).

**2026-08-02 case**: `[skip0637]` (`386_dynarec.c`) - `if (CS==0x0048 && cpu_state.pc==0x0637) { cpu_state.pc = 0x0639; }`,
one-shot - completely eliminated the segment-650B stall that had resisted a specific, verified-but-
insufficient data patch (`[patch0144]`, Technique 29) earlier the same session. The CPU proceeded
into genuinely new territory (segment `020B`, confirmed INBRDPC.SYS's own resident code) that this
project had never reached on the real XT+Inboard profile with genuinely-patched VxDs, all without
ever resolving what the `0637` instruction actually was. **This doesn't mean the mechanism question
stops mattering** - a blind skip is a debugging tool to find out whether an address is truly load-
bearing for the bug, and to make forward progress while the real question stays open, not
necessarily a deployable end-state fix (skipping unknown guest code has obvious correctness risk
for real use) - but for an emulator-side investigation trying to find out "how far past this point
does the system actually work," it's a legitimate, high-value experiment to run before continuing
to sink time into full mechanism identification.

**Compounding finding, same session**: once past the `0637` block, combining this skip with an
*already proven, previously undeployed-on-this-profile* fix (`inbrdpc_fixed_v2.bin` from
`memory/win95_emulator_repro_2026_08_01.md` - an INT06h fault-loop + resident-size fix for
INBRDPC.SYS, confirmed effective back on 2026-08-01 but never tested with genuinely-patched VxDs
until now) pushed boot further still, through HIMEM/EMM386 territory, before hitting a new stall.
**Lesson**: when a session finds a new way past an old blocker, always check whether previously-
built-but-shelved fixes for *later* blockers are still sitting unused and worth re-deploying on
the newly-reachable configuration - this project has accumulated several such fixes
(`inbrdpc_fixed_v2.bin`, the VxD patches, etc.) across sessions that only pay off once whatever
was blocking progress *before* them is separately resolved.

## Technique 31: a near CALL/JMP through a computed pointer can be the last *visible* step before a wild far-jump - the actual transfer is hiding in already-visited code the dedup ring buffer won't show

When backward-tracing a wild jump (Technique 1/29 style) lands on a **near** CALL/JMP (opcode
shape confirms it - e.g. `FF /2` = `CALL r/m16`, same segment only) as the "immediate predecessor"
of a segment change, don't conclude the trace is wrong or the mechanism is exotic. The main ring
buffer only records *distinct* (CS,PC) pairs - it silently skips any instruction whose address was
already logged earlier in the same run. A near call's target is very often code that ran earlier
in boot (a subroutine, a shared handler) and is therefore invisible to a "predecessor" query even
though it executed again, for real, in between the near call and the eventual far transfer. The
apparent contradiction ("this near call can't explain a CS change") is the tell that real
execution happened in a gap the ring buffer can't see, not a decoding error.

**Fix**: don't try to hand-wave past the near call - capture the operand register values (the
base/index registers the indirect addressing mode actually uses, e.g. `BX`+`SI` for a `[BX+SI+
disp8]` near call) so the exact target address is known, then arm a **raw, undeduped** per-
instruction trace (the same tool Technique 29's addendum built for the 650B bug's `0619`
discrepancy) starting the moment that near call is taken, running forward with no dedup until `CS`
actually changes - this shows every instruction in the gap with zero blind spots, including
repeated visits to old code, and will contain the real `CALL FAR`/`JMP FAR`/bad `RETF` responsible.

**2026-08-03 case**: EMM386 halted with "error #04 in an application at memory address 0128:009B"
on the XT+Inboard profile (post-[skip0637]+`inbrdpc_fixed_v2.bin`, a new stall past the
segment-650B fix). A [seg650Bbackward]-style 40-step backward dump found the predecessor of
`0128:0017` (first entry into the faulting segment) was `0048:00A8`, decoding unambiguously as
`CALL WORD PTR [BX+SI-0x0A]` - a near call that structurally cannot change `CS`. Segment `0128`
itself, once dumped and string-extracted (Technique 16), turned out to be a live FAT
directory-entry buffer (a `BOOTLOG.TXT` entry visible in the bytes) - pure data, not code - and the
whole `0128:0017-009B` span the CPU "executed" through it was later confirmed (via a wider
40-step-back dump) to be garbage-decoded data bytes the entire way, the same "wild jump into blank/
data memory" shape as the segment-650B null-far-call bug
(`memory/xt_650B_root_cause_null_far_call_2026_08_02.md`). Segment `0048` itself was already
established (that same prior investigation) to be `IO.SYS`'s own low-memory boot-time code, not a
loadable driver - meaning this is very likely a second, still-not-fully-explained symptom of the
same unresolved `IO.SYS`/XT-hardware-detection mystery that produced `0637`, not an INBRDPC.SYS or
EMM386 bug specifically. Not yet resolved as of this session's end: the exact instruction inside
the near call's target that performs the actual far transfer - next step is capturing `BX`/`SI` at
`0048:00A8` and running the raw-trace forward from there, per this technique.

## Live hardware bridge (COMrade / COMR95) — real hardware only, not the VM

For cross-checking emulator behavior against the **real 5160**, `COMRADE`/`COMR95` (Windows
95-compatible build, `COMR95 /com1 /baud 115200`) is the live bridge — HELLO/status, text screen,
desktop thumbnails/screenshot, file read/write, directory listing, CRC hashing, keyboard input.
See `memory/comrade_bridge.md` for current capability details. Use it to settle "does real
hardware show this too" questions directly instead of guessing from a photo or a stale note —
this was flagged as the fastest way to resolve the "ROM BIOS shadow RAM failed" system-BIOS
mismatch (`mem_dump` of physical `0xF0000-0xFFFFF` on real hardware) but wasn't available in the
session that hit it. Check whether it's connected before assuming it isn't.

### 🛑 READ BEFORE `file_write`: everything you send is LF, and DOS cannot read LF

**`file_write`'s `data` parameter does not translate line endings.** A file composed here arrives
on the card with bare `0A` line endings, and every DOS text consumer needs `0D 0A`:

| target | what LF does |
|---|---|
| `.BAT` | `COMMAND.COM` prints `OFF` (from `@ECHO OFF`) and then silently does nothing |
| `DEBUG` script | the whole file reads as **one line**; DEBUG truncates at its ~128-byte buffer, rings the BEL continuously, then executes whatever partial command landed and interprets the rest as commands |
| `.INF` | may install fine, may be rejected as *"does not contain information about your hardware"* - see the repo-hygiene skill for the measured bound on this |

**The rule: send anything destined for a DOS tool as `encoding='base64'` with explicit `0D 0A`.**

**The free check:** a CRLF file is exactly 1 byte per line larger than the LF one. `file_write`
returns `bytes_written` - compare it. Ours went **304 -> 313 for 9 lines**, which is the whole
verification, and it costs nothing.

⚠ **And do not build that string in a bash heredoc.** Both times this was written up, the escape
sequences were mangled between the heredoc and Python and a literal line break landed in the file -
once in the DEBUG script, once in this skill's own text describing the bug. **Technique 84 already
says this: use the Edit/Write tools for anything containing backslashes.** Or sidestep escapes
entirely and write the byte values as hex, the way this section does.

Symptom to recognise from across the room: **the machine's speaker beeping continuously.** That is
DEBUG's BEL on buffer overflow, it is benign in itself, and nothing has been written to disk - but
the console will be unusable. `dos_status` is the honest health check (ours answered at 39 ms RTT
throughout, proving the machine was never wedged), file I/O keeps working so the corrected script
can be staged before the console recovers, and a reboot is the cheap clean fix.

### Addendum 2026-08-23: COMR95 and COMRADE are NOT interchangeable - check which one is running

Confirmed by reading the Win95 agent's own dispatch table (`win95/comr95.c`, `dispatch_frame`):

| Capability | DOS `COMRADE.EXE` | Win95 `COMR95.EXE` |
|---|---|---|
| file read/write, dir list, hash | yes | yes |
| screen text, keystrokes, reboot | yes | yes |
| **`mem_read` / `mem_write`** | **yes** | **no** - falls through to `ST_BAD_ARGS` |
| **`io_in` / `io_out`** | **yes** | **no** |
| `bus_stim` / `idx_*` / `io_rmw` / `pic_snapshot` | yes | no |
| `desktop_screenshot` | no | yes (but see below) |

**Plan around this: DOS mode is a superset for nearly all diagnostic work.** Any port or memory
probe - the `02E8` Mach8 check, DMA register reads, PIC state - needs a DOS boot, not the Windows
session. Everything else in Windows is reachable as files.

**`desktop_screenshot` times out at the default 8s op-timeout, and asking for a smaller thumbnail
does not help.** `handle_screenshot()` does a `StretchBlt` of the **entire** screen into a 32bpp DIB
before downscaling, so cost is set by source resolution and the 8-bit ISA bus, not output size.
Raise `--op-timeout` in the MCP server args if it is needed.

**Reading a register does not mean the register is readable.** `io_in 0x83` (DMA page, channel 1)
returns `0xFF` on the real 5160 - the page latch is write-only and the bus floats. Any experiment
built on writing a page register and reading it back to observe 4-bit truncation **cannot work on
this hardware**. Establish readability before designing a probe around it.

**MCP server paths (as of 2026-08-23):** both `comrade` (COM2, real hardware) and `comrade86box`
(COM3) now run Ahmad's tree at `Open-Source-PC110\Software\COMrade` under the pythoncore 3.14
interpreter, which is a strict protocol superset of Kevin's. `MSDOS.SYS` on the card has
`BootGUI=1`, so **a reboot goes straight to Windows** - and COMrade autostart is commented out in
`AUTOEXEC.BAT`, so rebooting unattended loses the bridge until someone starts the agent by hand.

**Do not use this bridge (or the `comrade86box` MCP variant) to introspect the *VM* itself —
decided against 2026-07-31 after a long session chasing it.** The architecture is fundamentally
mismatched for that: the MCP server's process lifecycle is tied to the Claude Code session, while
the VM gets killed and relaunched constantly during debugging, and nothing in the chain (86Box's
named-pipe server, HHD's COM-port-to-pipe client bridge, the python MCP client holding the COM
handle open) reconnects when one side restarts — whichever side started first just holds a dead
handle. It also duplicates capability the project already has natively and more reliably
(Technique 9/2 above, plus Technique 1/10/11/12's source-level tracing) for anything that's about
the emulator's own internal state. `comrade`/COMrade proper stays real-hardware-only.

## Technique 32: when you need a calling convention/data-structure format for a NEW patch, live-capture it from a reliable profile running the identical code, don't guess from the problematic profile's own uncertain disassembly

When building a patch that needs to correctly speak an existing protocol (a BIOS service's
calling convention, a driver's internal data layout) and the code implementing/using that protocol
is byte-identical across a working profile and the problematic one (e.g. `HIMEM.SYS` on AT vs XT
Inboard), don't try to reverse-engineer the format from the problematic profile's own disassembly
if that profile is also the one with unresolved non-determinism or unreliable static analysis —
add a generic capture hook (keyed on the *symptom*, e.g. `INT 15h` with a specific `AH`, not a
hardcoded address) and run it on the *reliable* profile instead, where you already know execution
will complete cleanly. The resulting live-captured data (register values, memory structures) is
then directly reusable when building the new patch for the problematic profile, since the code
generating it is the same binary either way.

**2026-08-03 case**: needed the exact 48-byte GDT descriptor-table format `HIMEM.SYS` builds for
`INT 15h AH=87h` to write a new extended-memory probe in `INBRDPC.SYS`. A first attempt tried to
find a reusable "build a descriptor" helper by disassembling `INBRDPC.SYS` itself around a
plausible-looking `call` target — the target address didn't even exist in the file (a disassembly
desync, the same class of mistake Technique 29 already warns about). Instead, added `[int1587gdt]`
to `x86_int_sw()` (`386_common.c`, generic on `num==0x15 && (AH==0x87||AH==0x88)`, not tied to any
address) and ran it on the AT profile — which boots reliably — capturing the exact live descriptor
bytes `HIMEM.SYS` builds there. This is standard, real-world-proven Microsoft code, not a guess;
the same hook fired identically on the XT profile immediately afterward, confirming the exact same
calling pattern reproduces there too (same binary, same behavior) — the AT capture wasn't just
analogous, it was ground truth for both profiles at once.

## Technique 33: a new hook installed at a driver's INIT very first instruction can trip the driver's own residency/duplicate-load self-check — install after any early self-check logic runs, not before it

DOS TSRs/device drivers commonly self-check "am I already loaded" near the very start of their own
`INIT` routine, often by inspecting whether some interrupt vector they care about already points
into their own code segment. If a new patch installs an interrupt hook by detouring `INIT`'s first
instruction, that hook's install runs *before* the driver's own self-check — which can then see its
own hook already installed and incorrectly conclude a second copy of itself is loading, even on a
genuinely single, fresh load. The fix is mechanical once suspected: move the detour to a *later*
same-length-replaceable instruction in `INIT`, positioned after whatever early self-check logic the
driver does (a `call`/`self-test-table loop` a little further in is usually a safe, easy landing
spot), and re-test — no need to fully prove the self-check's exact mechanism first (same spirit as
Technique 30's "blind fix, verify by testing" approach).

**2026-08-03 case**: `INBRDPC.SYS`'s own new `INT 15h` hook, first installed via a detour at
`INIT`'s literal first instruction (`0xA701`), caused it to immediately show its own genuine,
pre-existing stock error — *"There's more than one DEVICE=iNBRDPC.SYS command in the CONFIG.SYS
file"* — on a verified single-line, freshly-cloned, non-dirty `CONFIG.SYS`/image. Moving the same
hook-install call to a same-length-replaceable instruction at `0xA731` (after the driver's own
16-entry self-test-table loop) eliminated the false error completely, with the hook's actual
functionality unaffected. The mechanism (does `INBRDPC.SYS`'s duplicate check specifically inspect
`INT 15h`'s vector?) was never fully proven, only strongly suspected and successfully worked around
— consistent with Technique 30, a working fix doesn't require a fully proven mechanism first.

## Technique 34: a stack-pointer delta of exactly +2 with BP unchanged, right before a "wild jump," means it's a plain RET into a missing-code gap, not a corrupted pointer — the fix target is different

When backward-tracing a CS-segment change that looks like a wild jump (Technique 1/29/31 style),
check the stack pointer's own delta across the transfer before assuming a bad table/pointer is
involved. If `SP` increases by exactly 2 and `BP` is unchanged, that's the unmistakable signature
of a plain, ordinary `RET` (near call/return) — the transfer target is not a corrupted jump table
entry or a bad computed address at all, it's a completely legitimate *return address* from some
earlier, correctly-functioning `CALL` elsewhere in the code. This reframes where the bug actually
is: not "what wrote a bad pointer here," but "why is the code that's supposed to exist at this
known-legitimate return address missing/zeroed" — a different, narrower question, and the next
step is finding what calls into the routine that returns here (to learn what's upstream) and what
should occupy the return address itself (to learn what's missing), not chasing a pointer-table
theory that doesn't apply.

**2026-08-03 case**: a live raw register trace (`[seg1278trace]`/`[seg1278raw]`, armed a few
instructions before the observed transfer, avoiding the ambiguous static-disassembly trap Technique
29 already warns about) showed `SP` going from `0FE2` to `0FE4` and `BP` staying at `0FE4` across
the `0048:1278` → `0048:00B6` transfer — confirming a plain `RET`, not a wild jump. This reframed a
second, previously-mysterious wild-jump-into-segment-0128 crash as "IO.SYS's own low-memory
workspace has ANOTHER location where expected resident code is missing on this hardware," the same
underlying disease as the already-known `0048:00A8` bug, not a new or different bug class.

## Technique 35: when patching binary VxDs/DRVs stalls out on ambiguous disassembly, read the real DDK source instead of guessing at more offsets

This project spent many sessions finding and patching individual `IN AL,64h`-style byte patterns in
stock `VKD.VXD`/`KEYBOARD.DRV` — each one a real, necessary fix, but each also just one instance of
a whole *class* of AT-only assumption scattered across a file with no map of where the rest might
be. The actual breakthrough came from abandoning further binary-patch guessing and building the
target VxD **from Microsoft's own period DDK sample source** instead (`Windows95_ddk\KEYB\SAMPLES\
VKD\`), reading the real procedure (`VKD_Int_09`) in readable assembly, and fixing the logic
directly. This is strictly more reliable than pattern-scanning a stripped binary once DDK source
exists for the target file, and works for the *whole* function's logic in one look, not just the
one byte sequence you happened to search for.

**Toolchain, confirmed to run natively on modern Windows 11, no DOSBox needed**: genuine 32-bit PE
MASM 6.11c (`Windows95_ddk\MASM611C\ML.EXE`) via WOW64, linked with the bundled VC++ 2.0-era
`Windows95_ddk\MSVC20\LINK.EXE` (modern `link.exe` dropped the `/VXD` flag this needs). `$env:INCLUDE`
must include **both** `INC32` (most VMM headers) and `INC16` (`PIF.INC`/`CMACROS.INC` only live
here) — the sample `MAKEFILE`'s `INC16`-only path fails. Working build script: `custom_vkd/build.ps1`.

**Escalation rule of thumb**: if a second or third binary patch attempt at the same general class of
bug (same file, same kind of port/API assumption) is needed, that's the signal to stop guessing at
more offsets and check whether DDK source exists for the file first.

## Technique 36: prove a bug is real and hardware-specific (not a red herring) by cloning the *unpatched* base onto a known-good reference profile, never an already-patched image

When a fix doesn't fully resolve a symptom and you're not sure whether the remaining gap is a real,
narrower bug or a fundamentally wrong theory, get a clean differential comparison: clone the exact
same disk state onto a machine profile known to have correct, standard hardware for the subsystem in
question (e.g. `deskpro386`, a real dual-8042/dual-PIC AT, as the reference for anything XT+Inboard
is suspected of getting wrong), and confirm the same UI/behavior works normally there.

**Critical gotcha, caught by the user mid-session**: clone from the **truly unpatched** base image,
never from an image that's already had XT/Inboard-specific patches applied. An XT-patched image's
fixes (e.g. "always report port 64h ready") assume no real 8042 exists — deploying them onto a real-
8042 AT profile is testing something that was never a fair comparison to begin with, and any result
is uninterpretable. Re-clone from source and remove only the hardware-specific driver (e.g.
`INBRDPC.SYS`) that doesn't apply to the reference machine.

## Technique 37: an emulator-side self-heal/timeout workaround can silently mask an incomplete fix — check whether it's modeling real hardware behavior (must be ported to real HW) or emulator-only forgiveness (won't exist on real silicon) before declaring victory

`kbc_xt.c`'s `[blockedtimeout]` (a bounded auto-clear of a stuck keyboard-latch flag) let a real
keystroke-delivery bug look fully fixed in emulator testing, because the timeout quietly compensated
for a missing acknowledgment the guest software should have performed itself. The distinction that
matters: is the workaround modeling something a **real chip** would also eventually recover from
(then it's fine, it's accurate emulation), or is it emulator-only leniency for a genuinely broken
guest-side assumption (then real hardware will hit the original bug in full, with no recovery)? Here
it was the latter — real XT keyboard hardware, per FastDoom's real-hardware-validated ISR, requires
an explicit port-0x61-bit-7 acknowledgment per keystroke or it never presents the next one, with no
timeout escape at all. Caught by directly comparing the emulator's own self-heal condition against
independently-sourced real-hardware reference code (FastDoom), not by testing on real hardware and
finding out the hard way. **Before trusting an emulator-confirmed guest-software fix as ready for
real hardware, explicitly ask what happens if every emulator-side leniency/self-heal this session
relied on is removed.**

## Technique 38: an uninitialized-memory-poke fix proven only inside the emulator's CPU core needs a *timing-equivalent* real-mode translation, not just a byte-identical one

A fix implemented as a live physical-memory write inside the emulator's dynarec (`[patchint68]`,
pre-filling an uninitialized interrupt vector) has no real-hardware form by default — there's no
"CPU hook" to deploy to real silicon. The translation has to be a real, running program on the
target, and **timing matters as much as the bytes do**: the same write, tried at boot start, was
already proven to get clobbered by ordinary BIOS POST/DOS low-memory init before the vector was ever
used — only firing it right before the specific code path that needs it (empirically, "the moment
segment 0EAF starts running") survived. The real-hardware translation (`IVT68FIX.COM`, a 26-byte
hand-assembled `.COM`) is called from the **very last line of `AUTOEXEC.BAT`**, as late as possible
before Windows auto-launches — the closest real DOS boot gets to matching the only timing already
proven to work, not an arbitrary convenient place to put it.

## Technique 39: once real hardware is available and behaving consistently with the emulator, prefer it for verification over another emulator rebuild/boot cycle — it's free in token budget, an emulator cycle isn't

Once an emulator-confirmed fix chain has real-hardware deployment ready, and token budget is tight,
the highest-value move is often to skip a "let's verify once more in the emulator first" cycle and
deploy straight to real hardware instead. A full rebuild-clone-boot-monitor cycle in the emulator
costs real assistant budget; a real-hardware boot costs the user's time, not tokens, and gives
strictly stronger evidence (COMrade/COMR95 can query live state) than another simulated pass. This
is specifically the right call when: the remaining unknown is a genuine timing/environment question
(not a logic bug you can reason about from source), and a wrong guess on real hardware is cheaply
recoverable (a card image, not a one-way action).

## Technique 40: a black-screen/stall late in first-time Setup completion may just need a reboot — don't assume a fresh, deeper bug before trying the cheapest recovery step

Real-hardware Setup hit a black screen at the same "About to show Help files" point the emulator had
previously hit (before the display-driver fix). Rather than immediately assuming a new, undiagnosed
bug, a plain reboot was tried first — and it went straight through to a fully working desktop. Not
yet root-caused *why* the reboot helped (worth investigating if it recurs), but the practical lesson
for this specific class of "everything traces correctly, then the boot just doesn't visibly proceed"
symptom late in first-boot Setup completion: try the cheap, reversible recovery step (reboot) before
spending investigation budget on a fresh live-tracing session.

## Technique 41: when a PR/submission strips "debug hooks" by excluding whole files, it can silently drop real fixes tangled inside them — diff every file with this project's fingerprints, not just the files the submission's own file list says it touched

A submission built by hand-selecting which files to include (because the rest "looked like debug
scaffolding") is a different, riskier operation than stripping debug lines from files that *are*
included. A file full of `fprintf`/trace blocks can also contain a handful of genuinely necessary
behavioral fixes woven in between them - excluding the whole file because it reads as debug-heavy
silently drops those too, with no error, no warning, and a merged PR that looks complete.

**2026-08-21/22 case**: `86Box/86Box#7626` (this project's own Inboard 386/PC submission) was
scoped by an earlier session to "the device model and the small number of core-file timing/PIC/DMA
fixes it depends on," explicitly excluding "debug/tracing hooks" - see `upstream-submission/
README.md`'s own description. This wholesale exclusion silently dropped three files containing real,
load-bearing fixes that happened to also carry heavy trace instrumentation: `cpu/386_dynarec.c` (the
101 self-test's two follow-up fixes - IRQ1 suppression across a specific BIOS self-test window, and
forcing a DMA-refresh status bit the guest's own read-and-clear check would otherwise miss - plus a
whole family of Mach8/ATI option-ROM PIT-readback delay-loop fixes), `cpu/cpu_table.c` (the
hand-calibrated 83.5MHz Blue Lightning speed grade, with its own tuned `mem_read_cycles`/
`atclk_div`, interpolated between the stock 75/100 entries - omitting it makes 86Box silently snap
any request for 83.5MHz to the untuned 100MHz entry instead), and `device/kbc_xt.c` (a bounded
self-heal for a stuck XT keyboard-latch flag). **Diagnostic method that found all three**: `grep -rl
"2026-07-2[0-9]\|2026-08-0[0-9]"` across the whole local source tree for this project's own
dated-comment convention, cross-referenced against `gh pr diff <PR#> --name-only` - any file with
project fingerprints that *isn't* in the PR's file list is a candidate for exactly this failure
mode, regardless of how debug-heavy it looks.

**Practical fix pattern once found**: extract just the non-`fprintf`/non-`static ... _hits`-counter
lines (a `grep "^[<>]" diff_output | grep -v "fprintf\|fflush\|static.*_hits\|..."` filter works
well for a first pass), verify each surviving hunk actually mutates guest-visible state (register
writes, `picintc()`/`device_add()` calls, table entries) rather than just observing it, and port
only those hunks - not the whole file - into a clean patch.

## Technique 42: don't assume upstream drift explains a regression just because a shared subsystem has a large diff — check whether the specific mechanism you depend on is still wired correctly before writing off the whole subsystem as "moved on without us"

A large diff in a shared core file (hundreds+ lines) looks alarming and invites a "upstream rewrote
this, our fixes don't apply to the new reality" conclusion. Before accepting that, check the *exact*
call chain your own fix depends on, function by function, in the current upstream version - a large
diff is very often dominated by an alternate code path gated behind a build flag (dead weight, not
active), or general unrelated improvement work, with the actual integration point your fix needs
either untouched or (better still) already accounted for by an upstream maintainer.

**2026-08-21 case**: `src/pit.c` showed a 1189-line diff against this project's fork - an entire
`#ifdef NEW_PIT` alternate PIT implementation (`ctr_set_out`/`ctr_decrease_count`/`ctr_tick`, a
different counter model) that doesn't exist in the older fork at all. This looked like a serious
architectural divergence worth treating as a probable root cause for a boot failure under
investigation. Checking the actual commit history (`gh api repos/86Box/86Box/commits -f
path=src/pit.c`) instead of just the diff size found the real story: upstream introduced that
overhaul on 2026-07-18, found it broke too much, and reverted it back close to the old behavior on
2026-08-04 - and on 2026-08-06, the exact day this project's PR merged, a maintainer commit titled
"Make the PIT use the correct DMA refresh function depending on the DMA type in use and fix a
warning in the InBoard 386 code" applied a compatibility fix to *both* PIT code paths, keyed
directly off this project's own `dma_xt8237_active()` (which the same commit changed from `static`
to exported specifically so `pit.c` could call it). The large diff was mostly inert alternate-path
code plus general unrelated work; the one thing that mattered for this project was not only intact,
it had been proactively kept compatible by upstream. **Lesson**: `gh api .../commits -f
path=<file>` (commit history, not just a diff) is cheap and can turn "this looks scary" into either
a confirmed real regression or a confirmed non-issue in a couple of minutes - check it before
spending a debugging session on a subsystem-level theory.

## Technique 43: when testing two builds against the same disk image, give each its own config file - config auto-normalization can silently corrupt the *other* build's settings

86Box rewrites `.cfg` files on every load, filling in normalized/default values including, for a
machine's own `device_config_t` section, a header matching the *currently loaded binary's* exact
device `.name` string (Technique 4). If two builds with different internal device names (e.g. after
an upstream rename) are run alternately against the same physical config file, each run's
auto-rewrite can silently break the *other* build's next run - a device-specific key like
`enable_5161` that was correctly set stops resolving the moment the section header no longer matches
whichever binary is about to read it, and 86Box falls back to that key's compiled-in default with no
error. This reproduces a previously-fixed bug (see the `enable_5161`/section-name case under
Technique 4) for a completely different, self-inflicted reason - not a code regression at all, just
shared test-harness state.

**2026-08-21/22 case**: alternating a local build (`ibmxt_inboard386_device.name = "IBM XT (1982) w/
Intel Inboard 386/PC"`, pre-rename) and a fresh upstream clone (renamed by a maintainer to `"IBM XT
(Inboard 386/PC)"`) against one shared `86box.cfg` produced a confusing, seemingly-random pair of
POST errors (`1801` then `301`) on *both* builds at different points, including the previously
"confirmed working" local build - purely because whichever build ran last had rewritten the section
header to its own name, silently defaulting `enable_5161` back to enabled (`1`) for the other one on
its next run. **Fix**: maintain one config file per build/binary under test (a cheap `cp` + `sed` on
the section header line), never share one file across builds with different internal device names -
and if a "working" build suddenly shows a previously-fixed symptom, check whether something *else*
touched the same config file since its last known-good run before assuming a real regression.

## Technique 44: static ROM-file disassembly can desync from live execution in ways that look like a completely different, coherent-but-wrong routine - not just garbage bytes - re-verify with a live dump before trusting a "this address is X" conclusion built on the static file

Technique 16 already warns that static disassembly can desync across embedded data and produce
plausible-but-wrong decodes. It's tempting to assume this only produces obviously-broken output
(garbage opcodes, decode errors) that's easy to catch. It can instead produce a *different, entirely
self-consistent, plausible-looking* routine at the same address - passing every sanity check a static
read alone could apply, and only contradicted by direct comparison against live CS:PC behavior (e.g.
a live trace showing the address participating in a real multi-address loop, when the static decode
at that address shows straight-line/padding code that couldn't produce a loop at all).

**2026-08-22 case**: two addresses found via live `[modecheck]` heartbeat tracing (`F000:E69F`,
`F000:E842`, both part of a live-observed keyboard-wait/RAM-test investigation) decoded, from the
*static* ROM file at the address math's own file offset, as pure `int3` (`0xCC`) padding - unused
filler, not real code. But the live CS:PC trace showed genuine branching behavior at exactly those
addresses (`E842`→`E843`→`E845`→`E849`→`E84D`→ back to `E842`, not a monotonic int3-by-int3 crawl),
which is structurally impossible if the live bytes really were padding. A live one-shot dump
(`mem_readb_phys()` loop around the target address, written to a file, same pattern as the existing
`vram_dump.txt`/Technique 16 tooling) at the *exact* moment `CS:PC` reached each address, disassembled
with capstone, revealed the real live content - a completely different, coherent, correct BIOS
routine (the standard `INT 16h`-style keyboard-buffer poll at `E842`; a `AAAA`/`5555`-pattern RAM
verify loop at `E69F`) that the static file's bytes at the same nominal offset never matched at all.
**Root cause not yet determined** (why the static U18 file and the live-mapped content disagree this
severely at this address - candidates: wrong file-offset math for this specific BIOS revision's
chip-select boundary, a shadow-copy/relocation this project's own `bios_load_aux_linear` two-chip
handling does that the naive offset math doesn't account for, or the "two 32KB chip" split boundary
being different than assumed). **Lesson**: any time a live CS:PC address's *static* disassembly is
used to justify a conclusion (a branch is "the error path," a loop's shape, anything beyond "there is
some byte here"), re-verify with an address-triggered live dump before trusting it, even when the
static decode looks perfectly plausible on its own - "plausible" is not the same as "correct" here,
and this file/BIOS combination has now demonstrated it can fail silently in both directions.

## Open investigation, checkpoint 2026-08-22: PR #7626's submission gap, "301" POST message, and the real ROM-offset mismatch

**Status**: not resolved this session. Real, validated progress made (see Techniques 41-44 above),
but the specific trigger for a `301` POST message (appearing on a fresh 86Box/86Box upstream clone
plus the three files from Technique 41, using this project's own real hardware configuration -
Mach8, Trantor T130B, `pristine.img`, `cpu_speed=83500000` - but confirmed **absent** on this
project's own full local build under an identically-matched config) was not found.

**What's confirmed so far**:
- The three-file gap (Technique 41) is real and independently worth submitting upstream regardless
  of `301` - it demonstrably fixes the original PIC-IMR/DMA-refresh POST-101 region (confirmed via
  live CS:PC tracing showing clean progression through the exact addresses that region's fixes
  target) and a genuine, previously-unknown third Mach8 PIT-delay-loop ROM-revision address
  (`0x7B16`, alongside the already-known `0x7B37`/`0x7B23`) - found and fixed live this session,
  confirmed to unblock what had been a genuine, non-progressing freeze (`[modecheck]` showed
  `CS:PC` completely unchanged for 28+ real seconds before the fix, cycling normally after).
- `301` is **not** the standard "keyboard hardware self-test failed" code taken at face value - the
  address it leads to (`F000:E842`) is a completely generic, shared "wait for any keystroke" BIOS
  routine (`INT 16h`-style buffer poll), not something specific to a keyboard fault. Something
  upstream of it decided to print an error and call this shared routine; that decision point is not
  yet found.
- Every XT-keyboard-specific source file (`kbc_xt.c`, `keyboard.c`, `keyboard_xt.c`) is confirmed,
  via full diff against the fresh clone, functionally identical (Technique 41's `blockedtimeout`
  aside) - so this is not a missing keyboard-emulation fix in the same shape as the other three.
- The `enable_5161`/config-section bug (Technique 43) is a real, independently-confirmed recurrence
  of an already-fixed historical bug, fully explains a *different* symptom (`1801`) that was
  initially conflated with `301`, and is fully resolved by using correctly-matched per-build config
  files - not the remaining `301` question.
- Static disassembly at the two live-traced addresses (`E69F`, `E842`) does not match live content
  at all (Technique 44) - any further static-file-based reasoning about this specific BIOS ROM
  should be treated as unreliable until the offset mismatch itself is understood.

**Next step, not yet taken**: the actual decision point that leads to printing `301` and jumping to
the shared wait-for-key routine has not been located. The live-dump-and-disassemble technique
(Technique 44) works and should be repeated backward from `E842`'s known live entry point (a
[seg650Bcaller]/Technique 29-style backward trace, live-dumping the *actual* predecessor rather than
trusting the static file) rather than continuing to guess forward from static-file addresses that
have already been shown unreliable for this ROM.

**Later same session - important correction and a new technique (45) below**: confirmed
`enable_5161=0` genuinely resolves correctly and the device is genuinely not added (direct
`fprintf` inside `machine_ibmxt_inboard386_init()` itself, not inference from config content) -
Technique 43's fix is real and holds. A first attempt at pinpointing `301`'s exact trigger via a
literal-text-in-VRAM scan (mirroring the historical `1801` technique) landed on `F000:E418` - the
5161 test's own entry point - but this was a false positive caused by the scan's own throttle
(checking video RAM only every 500 real instructions is far too coarse a resolution for a
backward-trace window of only ~200 raw ring-buffer entries; by the time the coarse scan noticed
"301" was already on screen, live execution had moved 0-500 instructions further on, so the ring
buffer's tail no longer reached back to the real trigger at all). Tightened to every-instruction,
then throttled to every-20-instructions as a compromise - and hit Technique 45 below before getting
a clean capture.

## Technique 45: an added detection/trace hook can itself be heavy enough to change which bug reproduces - don't trust a trace captured under instrumentation load until reproduced with a light one too

A live trace hook that's cheap in isolation (Technique 1/29's guidance) can still become expensive
enough, once several are stacked together in the same per-instruction hot path (a raw undeduped
ring-buffer append, a multi-hundred-cell VRAM literal-text scan, a modecheck heartbeat, prior
fix code all sharing the same loop), to measurably slow real-time-to-emulated-time throughput on an
interpreted CPU core. Since several of this project's own fixes (Technique 41's PIC-IMR/DMA-refresh
timing fix chain in particular) are themselves calibrated against real-time-vs-instruction-count
ratios, sufficiently heavy added instrumentation can push that ratio back into the failure regime
the fix was built to correct - resurfacing the *original* bug the instrumentation was added to
investigate a *different, downstream* symptom of, not because the fix is wrong, but because the act
of observing it closely enough disturbed the exact timing condition it depends on.

**2026-08-22 case**: after tightening a VRAM-literal-scan hook (added to backward-trace `301`) from
a 500-instruction throttle to every-instruction (to fix Technique 44's coarse-resolution false
positive), the *same* build, same config, produced a plain `101` on the next run instead of `301`
or a clean boot - the original PIC-IMR/DMA-refresh self-test failure this session's Technique 41 fix
was built to resolve, reappearing intermittently under heavier-than-normal per-instruction overhead.
**Lesson**: when stacking multiple live-trace hooks for a deep investigation, periodically verify
the target machine still exhibits its *expected* baseline behavior (with lighter/throttled
instrumentation, or none) before trusting a trace captured under the heaviest instrumentation load -
if the symptom itself changes between instrumentation levels, the heavier instrumentation is now
part of the experiment, not a neutral observer of it, and any conclusion drawn purely from that run
needs re-verification under lighter load before it's trusted.

## Technique 46: hook the single shared choke point for a whole category of runtime behavior (not the guest CS:PC) to compare two builds' *emulator-side* behavior directly, when guest-code tracing has stopped narrowing things down

When exhaustive source-file diffing between a working and a non-working build comes back clean
(every relevant `.c`/`.h` file, every config value, every ROM checksum identical) and guest-side
CS:PC tracing (Technique 1/29/44) keeps landing on plausible-but-inconclusive addresses, step back
one level: hook the single shared *emulator-side* function that some whole category of runtime
behavior funnels through (e.g. `device_add_common()` in `device.c`, the one function every
`device_add*()` variant calls internally) and log its arguments across a full startup, for both
builds, to the same file format - then a plain `diff` of the two logs is a direct, unambiguous
answer to "does this build take a different code path here at all," with none of the interpretation
burden that guest-instruction tracing carries (Technique 44's static-vs-live gotcha doesn't apply -
this is host C code, not guest ROM bytes).

**2026-08-22 case**: after config, ROMs, and every plausibly-relevant source file were confirmed
identical between a working local build and a non-working upstream-clone-plus-fixes build, and two
rounds of guest CS:PC backward-tracing (Technique 44) failed to pin down `301`'s trigger, a single
`fprintf` added to `device_add_common()`'s entry (logs `dev->name` + `inst`) on both builds,
diffed directly, showed **zero differences** - identical 19-device list, identical order, identical
instance numbers. This is a strong, cheap, unambiguous negative: no device is being silently
skipped, added out of order, or added with different parameters between the two builds. Combined
with the exhaustive file-diff work, this shifts the most likely remaining explanation away from "a
missing code path" entirely and toward Technique 45's timing-margin hypothesis (identical code,
different real-time performance characteristics due to accumulated debug-hook overhead in one
build and not the other) - not confirmed by direct measurement yet, but now the best-supported
remaining explanation after ruling out every discrete code-path difference this technique and
Technique 41-44 could check.

**General lesson**: this "hook the shared host-side choke point, diff the log" pattern generalizes
well beyond device init - the same approach would work for I/O port registration order
(`io_sethandler`), timer registration (`timer_add`), or any other startup-time API with a single
funnel function, whenever the open question is "do these two builds do the same *host-side* setup
work," as distinct from "do they execute the same *guest* code" (which needs Technique 1/29/44's
CS:PC-based tools instead).

## Checkpoint, end of 2026-08-22 session: `301` is deterministic and has a strong, specific, dated lead - `vid_ati_mach8.c`'s independent upstream evolution

**Confirmed 100% reproducible**: three consecutive clean runs (light instrumentation, `86box_clone.cfg`,
real hardware config) all produced `301` at effectively the same point in boot. This is a
deterministic bug at this instrumentation level, not a race condition - a much more tractable
target for a focused session than an intermittent one would have been.

**Exhaustively ruled out** (all confirmed identical or fixed, see Techniques 41-46 above): every
config value, every ROM checksum (system BIOS, Mach8 ROM - both `roms/video/mach8/BIOS.BIN` and
`roms/video/ATI_MACH8.bin` match the real `113-11504-002` dump), the single shared disk image file
(not a copy), `machine.c`, `machine_xt_common_init`, the full device-init call order/names/instances
(Technique 46 - zero diff across 19 devices), and every XT-keyboard-specific file (`kbc_xt.c`,
`keyboard.c`, `keyboard_xt.c`). `inboard386.c`, `dma.c`, `pic.c`, `cpu.c`, `cpu.h`,
`x86_ops_io.h`/`x86_ops_jump.h` all functionally identical. `hdc_xtide.c` byte-identical.

**Best lead, not yet pursued**: `src/video/vid_ati_mach8.c` was never touched by this project (no
project fingerprints, not in PR #7626's file list) but has had substantial, *targeted* upstream
development since this project's fork point - not generic churn. Most notable:
`e19b15a7` (2026-08-17, five days before this session): "Actually enable the 8514/A/XGA side when
prompted to when going to port 0x3c3 of the VGA" - a change to exactly when/how the card's
accelerator side activates, in the same subsystem this session's `0x7B16` PIT-delay-loop fix (self-
test entry, self-test exit into 8514/A mode) directly interacts with. Also relevant: `5f77486b`
(2026-04-24, "Large overhaul in the mode switches of the Mach8/32") and `fc7a7bcd` (2026-05-24,
"9001st fix for mode switches"). **Next step for a future session**: pull `e19b15a7`'s actual diff
(`gh api -H "Accept: application/vnd.github.v3.diff" repos/86Box/86Box/commits/e19b15a7`) and check
whether it changes behavior around the exact `0x7B16`-family self-test window, using the same
backward-CS:PC-trace (Technique 44) and device-choke-point (Technique 46) tools already proven this
session - this is a concrete, bounded starting point, not a fresh open-ended search.

**Timing-margin hypothesis (Technique 45) status**: still plausible but now secondary to the
`vid_ati_mach8.c` lead above, since that lead is a specific, dated, targeted code change in the
directly-relevant subsystem, while the timing-margin theory remains unconfirmed by direct
measurement. Worth keeping in mind but not the first thing to chase next.

**BREAKTHROUGH, same session, after the checkpoint above**: `301` is confirmed to have nothing to
do with Mach8/8514A at all - reproduced identically with plain CGA (`gfxcard = cga`, everything
else in the config unchanged), ruling out the `vid_ati_mach8.c` lead above entirely. This actually
simplified the trace enormously (no Mach8 option-ROM code interleaved).

**Root string/call-chain found, via the technique this session kept re-deriving (hook the actual
print subroutine, not the symptom-in-VRAM)**: the BIOS's generic "print CS:SI until 0x0A" routine
lives at `F9CA-F9D7` (loops: read `cs:[si]`, `inc si`, `push ax`, `call 0xF99C` (the true character-
output primitive), `pop ax`, `cmp al,0xA`, loop until linefeed). Hooking this routine's *entry*
(not the delayed VRAM-scan symptom, which kept landing on unrelated later code - Technique 44's
lesson) with a small always-append raw ring buffer gave a clean, exact backward trace to the true
first entry: `E3B7 -> E3D7 -> E3DA -> E3DB -> F9A9 -> F9CA`, with `SI=0xEC4C` pointing at a literal
`" 301\r"` string embedded in the ROM at that exact offset (confirmed live, not from the static
file - matches character-by-character with the actual `f99c_hits` print log: ' ','3','0','1',CR).

**This is the exact same E3A6-E3DE self-test region already investigated in this project's own
history** (the port-0x61 pulse / port-0x60 readback "keyboard click-type test", previously
concluded to be a false lead for `1801` because that investigation's specific run showed the JE at
`E3D2` being taken, i.e. passing). This session's run reaches the print via `E3D7`/`E3DB` instead -
consistent with the *other*, previously-undiagnosed branch of the same test actually firing this
time. **Not yet fully closed**: the exact register/state difference that makes this branch trigger
now (vs. passing historically) hasn't been isolated - next step is a register dump right at `E3D2`
(the actual `JE` decision point) on this exact config, comparable against the historical live-traced
"AL=0, JE taken" result, to see what differs. Given the extensive Technique 41-46 elimination work
already done (config/ROMs/every plausible file confirmed identical), the remaining candidate is
almost certainly *upstream state* at the exact moment this check runs - e.g. residual keyboard
controller/PPI state left over from something earlier in POST behaving subtly differently - not a
missing fix in a file this session hasn't already checked.

**Immediate next step for a future session**: hook `CS:PC==0xF000:0xE3D2` (the `JE` itself) and log
`AL`/flags there directly, on this exact `86box_clone_cga.cfg` config, then compare against what a
clean run of the local working build shows at the same address (same technique, same config,
already-proven infrastructure - `rawring`-style small ring buffer + one address-triggered dump, no
new methodology needed, just point it at `0xE3D2` instead of `0xF9CA`).

## RESOLVED, 2026-08-22 (later the same day): `301` was a genuine bug in this project's OWN ported
## fix, not a missing upstream fix or CPU-emulation mystery - full root cause below

Everything above this point in the `301` investigation (the `E3D2`/`E080`/`CX`-residual-value
chase, the timing-ratio hypotheses, the exhaustive file-by-file diffing) was real, valid
elimination work, but it was chasing the wrong layer. The actual bug was much simpler and was
found by going back to first principles: **is the ported self-test fix's own exit-condition
address list actually complete for this exact ROM path?**

**Root cause**: the `E362-E3AC` IRQ1-suppression fix (`in_irq_selftest`) only treated landing on
`F000:E3AE` or `F000:E38E` as "self-test passed, stop suppressing IRQ1". A raw, non-deduped,
per-instruction trace (Technique 49 below) showed this exact run's real passing path lands on
`F000:E3AD` instead - one byte adjacent, almost certainly a data-dependent micro-branch a few
instructions earlier resolving to a slightly different but equally-valid "passed" address. Since
`0xE3AD` was never in the check, `in_irq_selftest` (and its `picintc(2)` IRQ1 suppression) **never
cleared for the rest of execution** - silently breaking keyboard/IRQ1 delivery from that point on,
eventually surfacing as the `301` keyboard-error POST code much later in boot. A second, identical-
class bug was immediately hiding behind the first: once `E3AD` was accepted, the follow-on
`in_negative_test` phase was being wrongly entered too (original logic: enter it whenever exiting
via anything other than `E38E`) - live trace showed `E3AD`'s own continuation never touches the
negative-test's own exit address (`E3C6`) at all before calling into an unrelated subroutine, so
`E3AD` needed to be treated like `E38E` (no negative phase), not like `E3AE`.

**The fix** (in `386_dynarec.c`'s `E362-E3AC` self-test block):
```c
if ((CS == 0xF000) && ((cpu_state.pc == 0xE3AE) || (cpu_state.pc == 0xE38E)
                        || (cpu_state.pc == 0xE3AD))) {
    in_irq_selftest  = 0;
    in_negative_test = (cpu_state.pc == 0xE3AE);   /* NOT "!= 0xE38E" */
}
```

**Confirmed working live**: clone build (fresh upstream + all ported fixes + this correction) no
longer shows `301`. Execution proceeds from what had been a permanent stall (previously capped at
~21M instructions, stuck forever) out to 68M+ instructions, reaching realistic late-boot device
ports (COM2, keyboard controller command port 0x64, DMA page register) never touched before, and a
POST-completion beep was heard. A separate, pre-existing, already-documented CGA text-rendering
glitch (garbled/interleaved on-screen text, data confirmed fine underneath) remains and is
unrelated to this fix.

**Why this class of bug is worth remembering**: when re-deriving/porting an address-gated self-test
fix from a working reference build, the reference build's own behavior can silently blind you to
alternate-but-equally-valid landing addresses your reference never happened to take. The original
author's local build always lands on `E3AE` (confirmed via its own log), so the fix was written to
check only that - never anticipating an adjacent address on a differently-built binary. **Don't
assume an address-gated fix's exit-condition list is complete just because it was "confirmed
working" on one specific build/config** - verify it against a live raw trace on every build/config
combination you actually intend to ship for, especially after a big upstream rebase.

## Technique 47: "the Holmes method" - resolve which exact device source files are touched during
## boot by hooking the I/O dispatch layer, not by guessing from a whole-tree diff

When a whole-tree diff between two builds turns up dozens of differing files and it's unclear which
ones are even reachable during the boot phase in question, don't keep guessing address-by-address -
directly instrument the shared I/O dispatch choke point (`io.c`'s `inb()`/`outb()`, all byte/word/
dword call sites) to log every distinct device-handler **function pointer** the first time it's
invoked. Since the running process's load address is ASLR-relocated and won't match what `nm`/
`addr2line` know from the static `.exe`, also log the *runtime* address of the logging function
itself once - `nm <exe> | grep <that function>` gives its file-static address, and
`runtime - static = slide`; subtract that slide from every other logged address before calling
`addr2line -f -C -e <exe> <adjusted-address>`, which resolves straight to `function_name
file.c:line`. This needs only the debug symbols already present in a normal `-g` build - no
coverage/profiling rebuild required - and gives a precise, unguessed map from "this port got
touched" to "this exact source file is involved."

**Caveat proven this session**: comparing the resulting touch-lists by *wall-clock time* is
misleading if the two builds carry different amounts of per-instruction debug overhead (one much
heavier than the other runs slower in real seconds for the same amount of guest progress) - a
"only touched in build X" conclusion from a fixed real-time window can be pure timing skew, not a
real behavioral difference (confirmed by re-testing with a much longer window and watching the
"only in X" file eventually appear in the other build too). Always tag entries with an instruction-
count index (Technique 48) instead of wall-clock time before trusting a "file only touched in one
build" conclusion.

## Technique 48: a global, unconditional per-instruction counter makes cross-build comparisons
## immune to relative execution-speed differences

Add one `uint64_t` global (e.g. `holmes_instr_count`), incremented once per guest instruction at a
single fixed point in the interpreter's hot loop, declared in the same file as the interpreter and
`extern`'d wherever else needs it (e.g. `io.c` for Technique 47's touch log). Tag every diagnostic
log line with its current value instead of (or alongside) wall-clock time. Two builds with wildly
different real-time execution speed (due to different accumulated debug-hook overhead, different
optimization levels, whatever) can then be compared at genuinely equal amounts of guest progress -
this is what actually made Technique 47's file-touch comparison trustworthy, and what let this
session directly measure where two builds' instruction counts diverge (and by how much) at any
given milestone, independent of how many real seconds each build took to get there.

## Technique 49: a RAW (non-deduped), index-aligned per-instruction trace starting from a *known-
## identical* entry point finds the exact first divergent instruction - dedup'd traces can't

The existing dedup-on-change ring-buffer/forward-trace techniques (Technique 1/29 and this
session's `[forwardtrace]`) are excellent for surveying a large instruction range cheaply, but they
throw away exactly the information needed to find a single divergent instruction: consecutive
repeats of the same address collapse to one entry, so two builds' dedup'd traces can drift out of
alignment the moment ANY loop runs a different number of iterations, making a line-by-line diff
meaningless past that point. When two builds are confirmed to have byte-identical register/flags
state at some fixed entry address (verified separately first), instead log every single instruction
UN-deduped, indexed by a simple incrementing counter (not `holmes_instr_count`, a fresh per-capture
one), for a fixed bounded window (a few thousand is usually enough) starting at that entry point, in
both builds, and diff the two logs directly by index. The first index where `CS:PC` (or any register
you're tracking) differs is the exact, unambiguous first divergent instruction - no guessing, no
address-offset math. This is what found both the `E3AD`-vs-`E3AE` landing-address mismatch (Technique
above) and the `F9CA`-vs-`F40F` wrong-print-routine-address false assumption earlier the same
session. A repeated single address in this raw trace (e.g. `E37C` or `FA31` appearing hundreds of
times in a row) is the unmistakable signature of a `REP`- or `LOOP`-based instruction whose `PC`
doesn't advance until its internal counter reaches zero - don't mistake it for a hang without
checking whether it eventually terminates within your capture window.

## Technique 50: forcing register/CX values at a fix's own entry point to "known-working" values is
## a fast, cheap way to falsify (not just support) a "wrong input state" hypothesis

Before spending more time hunting for *why* a register differs between builds, just force it (and
anything else suspected) to the known-good value at the exact address in question, address-gated,
same pattern as this project's other self-test fixes, and rerun. If the downstream outcome doesn't
change AT ALL (same instruction count reached at the next milestone, same failure mode), that's
strong, cheap, direct evidence the forced register(s) were never actually causally relevant to the
downstream divergence - redirecting effort away from a plausible-looking but wrong lead much faster
than continued static reasoning would. This session forced `AX` at `F000:E080` and separately forced
`AX`/`CX`/`SI` at `F000:E362` to match the known-working build exactly; neither changed the outcome
at all, which correctly redirected the investigation away from "wrong register content" and toward
"wrong exit-condition address" (Technique 49's finding) - the actual root cause.


## ⚠️ CRITICAL, 2026-08-22: the IBM XT 1982 BIOS ROM is INCOMPATIBLE with the Inboard 386/PC —
## and the wrong ROM can be selected SILENTLY. Check this FIRST on any Inboard boot failure.

**This one root cause burned an entire multi-hour session** in which a fresh upstream clone build
"mysteriously" ran POST faster than this project's own working build, then hung booting Windows 95,
while every timing/config/device audit came back byte-identical. It was not a timing bug at all.

### The incompatibility (must be documented for 86Box users)
`INBRDPC.SYS` v1.1 (02/17/89) — the Inboard's own required DOS driver — hardcodes a 3-byte reference
signature at a fixed BIOS offset (`F000:E05B`) as part of its ROM-shadow self-verification. **The
1982-dated 5160 ROMs do not contain that signature at that offset.** This is a genuine ROM-revision
mismatch, not an emulation bug (originally documented in `INBOARD_86BOX_PORT_PLAN.md`, 2026-07-26).
Real Inboard installations from the 1989 driver era used a later ROM revision.

**Therefore: the `ibmxt_inboard386` machine MUST be run with a 1986 ROM revision**
(`ibm5160_050986` = "1501512 (05/09/86)", or `ibm5160_011086` = "5000026 (01/10/86)").
With a 1982 ROM (`ibm5160_1501512_5000027` etc.) the machine will POST at visibly the wrong speed,
produce spurious POST errors (`301` among them), and **cannot boot Windows 95** — it hangs at the
splash screen with the CPU still executing. Every timing fix in this project is calibrated against
the 1986 ROM's POST code; the 1982 ROM's POST is *different code doing a different memory test*,
which is why its RAM count visibly races compared to a correct run.

### The silent-failure mechanism — this is what made it so hard to see
The 1986 ROM entries are **not part of stock upstream 86Box's `ibmxt_config` BIOS list**; this
project *added* them (see the dated comment block in `m_xt.c`). The `ibmxt_inboard386_device`'s
`.config` field points at `ibmxt_config`, which it *shares with the plain `ibmxt` machine*.
So on any tree where those two entries are missing:
- `bios = ibm5160_050986` in the `.cfg` is **not a valid option**, so it is **silently ignored**
- selection falls back to `.default_string = "ibm5160_1501512_5000027"` → **the 1982 ROM**
- there is **no warning, no log line, and no visible error** — the machine boots and looks plausible

This is this file's own **Technique 4** ("config value silently ignored") in its most expensive form
to date, and the fix is to ensure the 1986 entries exist in whatever BIOS list the Inboard machine's
`.config` actually points to.

### How to check this in under a minute, before investigating anything else
Two independent checks, either of which catches it immediately:
1. **Window title.** 86Box puts the machine's own `.name` string in the title bar. A build whose
   device definition differs will say something different — e.g. `IBM XT (Inboard 386/PC)` vs
   `IBM XT (1982) w/ Intel Inboard 386/PC`, and `[386DX]` vs `[386SX]`. **A differing title bar
   between two builds you believe are equivalent is a red flag that the machine/device definition
   itself differs, and therefore its BIOS list may differ too.** This was visible in every single
   screenshot for an entire session and was never questioned.
2. **Live ROM-content check (decisive, no guessing).** Read the actual bytes the CPU is executing
   and compare against the raw ROM file. The 1986 and 1982 ROMs diverge at a convenient, early,
   already-known spot — physical `0xFE07E` (i.e. `CS:PC = F000:E07E`; note the address math is
   `CS*16+PC`, NOT `0xF0000+PC`):
   - **1986 ROM (correct):** `D2 EC 72 29 D0 E4 70 25` (`SHR AH,CL` …)
   - **1982 ROM (wrong):**  `B1 05 D2 EC 72 29 D0 E4` (an extra `MOV CL,05h` first)
   Verify ground truth straight from the file with
   `xxd -s 0x607E -l 8 roms/machines/ibmxt86/BIOS_5160_09MAY86_U18_*_F800.BIN`
   (file offset `0x607E` = `0xFE07E - 0xF8000`, since U18 loads at `0xF8000`).

**Do NOT conclude "same ROMs" from matching file hashes.** Both builds had byte-identical ROM *files*
on disk (verified MD5) — that says nothing about **which one the machine actually selected and
loaded**. Verify the loaded content, not the available files.

### Knock-on consequence for the PR — re-examine the "E3AD" self-test fix
The `301` investigation that produced the `E3AD` addition to the `E362-E3AC` IRQ1-suppression fix
was carried out **on a clone build that was unknowingly running the 1982 ROM**. The observation that
"this run's passing path lands on `F000:E3AD` instead of `E3AE`" was almost certainly an artifact of
executing *a different ROM revision's code*, not a real alternate landing point in the 1986 ROM.
With the correct 1986 ROM the build reaches the Windows 95 desktop. **Before submitting: re-verify
whether the `E3AD` branch is reached at all on the 1986 ROM.** It is additive and harmless if it
never fires, but shipping it without checking would add misleading dead code to the PR — and the
`301` symptom it was written to fix was itself a consequence of the wrong ROM.

### The fix that shipped: give the Inboard machine its OWN BIOS list
Rather than adding the 1986 entries to the shared `ibmxt_config` (which would also change the plain
`ibmxt` machine's options - out of scope for an Inboard PR), `ibmxt_inboard386_device` now points at
a dedicated `ibmxt_inboard386_config[]` containing **only** the two compatible 1986 revisions
(`ibm5160_050986` as default, plus `ibm5160_011086`), along with the same `enable_5161`/`enable_basic`
options. **This makes the incompatible 1982 ROMs unselectable by construction** - the silent-fallback
failure mode becomes impossible rather than merely documented. Verified: clone build boots to a full
Windows 95 desktop with this change, reproducibly.

**For the 86Box submission**: call this incompatibility out explicitly in the PR description, so
maintainers understand why this machine does not share `ibmxt_config` - it is a hardware-fidelity
constraint (INBRDPC.SYS's own ROM-signature check), not an arbitrary restriction.

## Companion finding, same session: "the clone runs too fast" was actually "local runs too slow"

A large amount of session time went into chasing an apparent wall-clock timing discrepancy - the
clone build's POST/RAM-count visibly racing compared to this project's own long-standing build. Part
of it was genuinely the wrong ROM (above; the 1982 ROM's memory test is different code). But the
*residual* difference after the ROM fix has a much more mundane cause, and it is the **opposite** of
how it presents:

Measured directly (`awk` the body of `exec386()` in each tree, count debug I/O sites):
- **local's `exec386()`: ~2310 lines, ~148 `fprintf`/`fopen`/ring-buffer-write sites**
- **clone's `exec386()`: ~470 lines, ~12 sites** (nearly all temporary session diagnostics)

`exec386()` is the emulator's innermost per-instruction loop, so ~148 instrumentation points there is
enormous overhead. Consequences to remember:
- **86Box's title-bar percentage is the ground truth for this.** It reports how well the host is
  keeping up with the *configured* emulated speed. A build showing 100% is running the machine at its
  configured rate; a build dipping to 1%/20%/94% is failing to keep up and therefore running the
  guest **slower than it should in wall-clock terms**. Local routinely dips; clone holds 100%.
- Therefore **clone is the timing-accurate build and local is the artificially slow one.** Do not
  treat the heavily-instrumented local build as a wall-clock speed reference - it never was one.
  Both builds were verified to have byte-identical `cpu_busspeed` (27833333.333), `cpu_waitstates`
  (31), `cpu_multi` (3), `cpu_dmulti` (3.000), `is386`, and `cpu_16bitbus` at runtime.
- If the *configured* speed itself is felt to be wrong versus real hardware (e.g. the RAM count still
  looking too quick on a clean 100% run), that is a **calibration question about `cpu_speed`/
  waitstate values that affects BOTH builds equally** - it is not a difference between them, and
  chasing it as a build-vs-build divergence will waste time. Measure it against real hardware with a
  stopwatch on a clean build only.

**Also cosmetic, don't mistake it for an emulation difference**: the two builds render at different
window sizes (local 640x400 video area with menu+tool bars and a `<vmpath> - 86Box 7.0` title; clone
426x266 with no chrome and a `86Box vX - N% - [CPU] <machine>` title). That is 86Box UI mode/scale/DPI
handling, not video emulation - the guest's actual video mode is identical.

## Technique 51: never gate a CPU-core fix on an exact exit ADDRESS — always add a range-based
## safety net, because the exact address varies with POST timing

This project has now been bitten by the same failure shape **four separate times** (`E3D2`, `F9CA`,
`E3AD`, and the generic-VGA keyboard error below). The pattern:

An address-gated fix in `exec386()` **arms** a state flag at a known entry address, then **disarms**
it on a small set of enumerated exit addresses. The exit addresses are reached via a *data-dependent
micro-branch*, so **which one is taken varies with POST timing** — and POST timing varies with
things that have nothing to do with the fix, e.g. **whether a large video option ROM ran first**.
Concretely: the `F000:E362-E3AC` IRQ1-suppression fix boots clean with `gfxcard=mach8_vga_isa` (big
option ROM, lots of POST time burned before the keyboard test) but produces a **keyboard POST error
requiring F1** with `gfxcard=vga` (no comparable option ROM, so the keyboard controller's own
~1ms-after-start self-test IRQ1 lands at a different point relative to the test window). The exit
address taken differs, doesn't match the enumerated set, **the gate never disarms, and `picintc(2)`
fires on every instruction for the rest of the session** — silently killing the keyboard.

**A stuck gate is far worse than an early disarm**: an early disarm merely risks re-exposing the
original (intermittent, POST-only) bug; a stuck gate breaks a whole subsystem for the entire run and
presents as a completely unrelated symptom much later. So always bound it:

```c
/* Safety net - disarm if execution leaves the self-test's own address range by ANY path we
   didn't enumerate. Can only ever shorten suppression, never extend it. */
if ((in_irq_selftest || in_negative_test) &&
    ((CS != 0xF000) || (cpu_state.pc < 0xE362) || (cpu_state.pc > 0xE3C6))) {
    in_irq_selftest  = 0;
    in_negative_test = 0;
}
```

**Generalised rule for any future address-gated fix in this project**: enumerate the known exits for
precision, but *always* pair them with "or execution left the region at all" as a backstop. Write
the backstop at the same time as the fix, not after a mystery bug surfaces.

**Corollary for testing**: a fix validated on only ONE video card is not validated. Video card
choice changes POST timing enough to change which micro-branch a BIOS self-test takes. Always
re-test address-gated POST fixes across at least one card WITH a big option ROM (Mach8) and one
WITHOUT (generic `vga`).

## Technique 55: read the guest OS's OWN detection/setup logs off the real machine before writing any instrumentation

Windows 95 writes a detailed record of what it thought your hardware was, and on this project that
file has been sitting on the CF card the whole time. `C:\DETLOG.TXT` (hardware detection),
`C:\SETUPLOG.TXT`, `C:\BOOTLOG.TXT` and their `.PRV`/`.OLD` predecessors are plain text, pulled in
seconds over COMrade's `file_read` with `dest_path` (bytes bypass the model context, CRC-verified).

**This is a primary source describing the exact machine under investigation** - not a manual, not a
theory, not an emulator approximation - and it costs nothing. Check it before building a trace hook
for anything that smells like "why does Windows think X".

**2026-08-23 case - root-caused two open issues in minutes, with no instrumentation at all:**
- Issue #6 ("PS/2 mouse in Device Manager"): `DETECTPS2MOUSE` returned a positive and registered
  `*PNP0F0E\0000 = Standard PS/2 Port Mouse` on **IRQ 12**. That device cannot exist here twice
  over - there is no 8042 (ports `0060-0063` are PPI, `0x64` does not decode), and IRQ 12 lives on
  an AT's slave PIC, which this machine does not have.
- Issue #2 (`#` instead of backslash): the same log shows
  `Detected: *PNP030B\0000 = PC/AT Enhanced Keyboard (101/102-Key)` on a machine with an **83-key XT
  (Model F)** keyboard.

**The unifying insight, which neither issue revealed on its own:** Windows 95's detection routines
false-positive AT-class hardware on this XT, in more than one subsystem. Two issues previously
tracked separately are two symptoms of one condition. Reading the log is what made that visible -
each issue in isolation looked like its own unrelated bug.

**Corollary:** `DETLOG.TXT`'s resource lists are also worth reading for what they *omit*. The Mach8
is detected correctly but claims only the VGA ranges (`3b0-3bb`, `3c0-3df`) - none of the sparse
8514/A accelerator ranges (`02E8`/`06E8`/`0AE8`/`0EE8`). That is a lead for #4, though **not proof**:
a 16-bit display driver can legitimately program registers that were never enumerated as PnP
resources, so absence here is not a defect by itself.

**Issue #2's own root cause, for the record** (derived from `keyboard_xt.c` plus the live
`AUTOEXEC.BAT`): on a UK 102-key layout the backslash lives on scancode `0x56`, the extra key that
exists only on 102-key European keyboards. 86Box's XT table (`scancode_xt`, used for the default
`KBD_83_KEY`) has `{ .mk = { 0 }, .brk = { 0 } }, /* 056 */` - it emits **nothing**. Scancode `0x2B`
(left of Enter) does exist and is `#` under `KEYB UK`, which is correct UK behaviour. So the key is
not mis-mapped; the key that would produce backslash does not physically exist. `ALT`+`9`+`2` on the
numpad is the practical workaround. Not a project bug.

## Technique 56: an emulator flag meaning "is this an AT?" derived from CPU type is WRONG for an accelerator card in an XT - grep every consumer of it

86Box derives `dma_at` from `is286`, which is `cpu_type >= CPU_286`. That is a reasonable proxy on
ordinary hardware and **wrong by construction** for this project's entire premise: a 386-class CPU
bolted onto a genuine XT board. The CPU is 386; the motherboard's DMA page latches are still the
XT's 4-bit ones.

Consequence found 2026-08-23 in `src/dma.c`: `dma[addr].page = dma_at ? val : val & 0xf` gave the
Inboard an **8-bit** page register - 24-bit DMA reach where the real 5160 has 20-bit. A DMA buffer
above 1 MB therefore *works under emulation and silently truncates on real hardware*. That is
precisely the shape of bug that lets a fix pass in the emulator and fail on the bench, which had
already happened once on issue #5's `vmad` byte-patch.

**The fix pattern already existed in this codebase** - `dma_force_xt`, set by `inboard386_init()`
and never touched by `dma_reset()` (unlike `dma_set_at()`, which loses a race against a reset that
runs after `device_reset_all()`). It fed only `dma_xt8237_active()`. Added `dma_page_is_xt()`
(`dma_force_xt || !dma_at`) and routed both the page width and the XT reset mask through it.

**General lesson: when you add a force-flag for one consumer of a wrong global, grep every other
consumer of that global in the same file before moving on.** `dma_at` had five consumers; only one
had been corrected, and an uncorrected one was the one that mattered for a real open bug.

Still unreviewed: `_dma_writeb`'s `mem_invalidate_range` and the `refreshread()` call are also
`dma_at`-gated. Believed benign, but nobody has actually checked.

## Technique 57: verify a fidelity fix actually CHANGES behaviour, then delete the hook that proved it

Technique 28 says a patch script must assert it changed something. The same applies to a conditional
fix in emulator source, and it is easy to skip because "the boot still works" feels like evidence.
It is not: if the new condition never fires, the boot works *identically*, so a silent no-op is
indistinguishable from a working fix.

Cheap procedure: add a capped `fprintf` at the changed line logging **both the inputs and the branch
taken**, run only as far as the first few hits (POST is usually enough - no need for a full boot),
confirm, then **remove the hook in the same session**.

2026-08-23, `dma_page_write`: `[xtpage] ch=1 val=00 force_xt=1 dma_at=1 is_xt_path=1` - proving in
one line that the device really does set the flag, that `dma_at` really is wrongly 1 (confirming the
diagnosis live rather than from source reading), and that the new XT branch is really taken.

**Then remove it, per Technique 21** - and take that rule seriously, because the same session
produced a concrete example of the cost. The `[a0a1trace]` hook (added 2026-08-02, uncapped until
20,000 hits, `fflush` to disk on **every** port-0xA0 access, arming at t+90s) was still live long
after its question was answerable, and the user independently noticed the emulator had become slower
to initialise. Its question - "do the Inboard's `port_a0` shadow and the NMI mask conflict?" - was
resolved the same day (they do not: 86Box chains I/O handlers so both receive every write, and
`apply_waitstates()` computes from `dev->speed` and never reads `port_a0`). Removed.

## Technique 58: establish provenance BEFORE repeating a claim - the PRIMARY/AI-SOURCED tags only work at intake

This project already tags sources `[PRIMARY]` / `[AI-SOURCED]`. 2026-08-23 showed the tagging is
worthless if applied retroactively. Finding `DMABufferIn1MB=True` / `DMABufferSize=64` in the user's
*working* Windows 3.11 `SYSTEM.INI` was reported (by Claude) as "empirical real-hardware
confirmation" that the Inboard requires the setting - a strong claim that shaped the plan for issue
#5. The user then pointed out those lines were **Google AI suggestions added as performance tweaks**,
not part of the original working build, which had merely never broken anything.

What the file actually establishes is much narrower: the setting is **tolerated** on this hardware.
Not that it is needed, and not that it fixes anything.

**The test to apply before repeating any config value found in a working build: does this file record
a decision someone made *because it was necessary*, or a change someone made *and kept because
nothing broke*?** Those look identical on disk. If you cannot answer, ask, or mark it unverified.

The same file *did* contain genuinely primary material, which is the useful contrast: Intel's own
shipped choices - `keyboard.drv=ibkbd.drv`, `keyboard=ibvkd.386`, and notably `device=*vdmad` (the
**stock** virtual DMA device, *not* Intel's own `IBVDMAD.386`, even though that file ships in the
same bundle). That last one is real evidence and it *lowers* the priority of disassembling
`IBVDMAD.386`, because the configuration that actually works on this hardware does not load it.

**Derive values from evidence instead of inheriting them.** For `DMABufferSize`, 386MAX's own XT
path (`MARK_XT`) selects `@DMA_DSK` = **64 KB** over its own 16 KB default (`@DMA_DEF`), bounded by
min 8 / max 128 - and `QMAX_EVM.ASM` gives the reason not to exceed it: a buffer <= 64 KB need only
sit within a 64 KB boundary, while > 64 KB must land on a 128 KB boundary. So 64 is the largest
value avoiding the harder alignment rule. Same number the AI suggested, now for a defensible reason.
`HardDiskDMABuffer` was **dropped** rather than copied across: this machine's disk path is XT-IDE
(PIO) and a polling T130B, so a hard-disk DMA buffer buys nothing.

## Technique 59: before calling a POST stop a *stop*, prove the CPU is not moving - and read the
## address it is actually at, not one you inferred

**This technique was rewritten on 2026-08-23 because its original case study was wrong in every
particular.** The corrected version is more useful than the original, and the way it was wrong is
the real lesson.

### What was claimed, and what was true

The original said: fitting `sbprov2` (0x220 / IRQ 5 / DMA 1) to `ibmxt_inboard386` stopped POST dead
at `F000:E12B`, the byte there is `F4` = `HLT`, so the BIOS was deliberately halting on a failed
8237 register test - and a clean upstream build did it too, so it was an upstream defect.

Measured properly the next day, on a matched disk image:

| Claim | Reality |
|---|---|
| POST stops dead | POST **completes**. Windows ring-0 code first appears at **t+113s** |
| It is halted at `F000:E12B` | It is cycling `F000:ECAC`-`ED4A`. `E12B` was never observed - it was inferred from a theory and then "confirmed" by reading the ROM at that address |
| A clean upstream build halts too, so upstream is at fault | **Invalid control.** PR #7626 is merged, so upstream *contains* this machine. A clean upstream build was never a control for our machine code |
| A recent local `dma.c` change was ruled out | It was ruled out for the right reason but on a false premise, since there was no halt to explain |

The byte at `F000:E12B` really is `F4`. That is what made the wrong answer so convincing: a
verifiable fact about an address the machine was never executing.

### What `F000:ECAC` actually is - worth knowing for its own sake

```
ECA8: out 0xc, al      ; clear the DMA byte-pointer flip-flop
ECAA: pushf / cli
ECAC: in  al, 0        ; DMA channel 0 CURRENT ADDRESS, low byte
ECAE: and al, 0feh
ECB0: cmp ah, al
ECB2: mov ah, al
ECB4: in  al, 0        ; read it again
ECB6: je  ECAC         ; unchanged? spin here.
ECB8: popf / ECB9: loop ECAA
```

On an XT, **DMA channel 0 is the DRAM refresh channel** and its address counter cycles continuously.
This loop spins until it sees the counter move, i.e. it is the BIOS waiting for refresh to be
running. Any machine that wedges here has stopped refresh - a genuinely useful thing to recognise.
It takes ~9 s of wall time on an instrumented build and is passed through normally.

### The discipline that would have caught it

1. **A single sample is not a state.** 0% CPU in the 86Box title bar, or one `[modecheck]` line, is
   an instant. Sample it repeatedly and see whether CS:PC *moves*. A stop means the same address
   twice, minutes apart - not one reading.
2. **Never read a byte at an address you inferred.** Read the address the heartbeat actually
   reported. Confirming a theory's address against the ROM feels like evidence and is not.
3. **Know what a slow build looks like.** This tree's `exec386()` carries ~148 `fprintf`/`fopen`
   sites and runs **3.45x fewer guest instructions/sec** than a clean build. A POST that takes ~110 s
   instead of ~30 s looks exactly like a hang if you only wait 45 s. Both Inboard PRs are merged, so
   **build clean unless you specifically need a hook.**
4. **Check that your control is a control.** Once your work is upstream, "clean upstream build" stops
   being a control for it. The valid control here is a build from *before* the change, or a
   different machine type in the same build.

### The A/B discipline is still right - it was just applied to a phantom
Four runs, one variable each. In particular: **when you have recently touched the subsystem a failure
points at, rule yourself out before blaming anything else.** That instinct was correct. Just
establish that the failure exists first.

## Technique 60: a binary patch is only "verified" against the file's REAL instruction stream —
## and on Win9x a VxD replaced after the VMM32 combine never loads at all

Two separate traps, both hit on the same bug (issue #5's Sound Blaster Pro BSOD), both of which made
a wrong answer look confirmed for weeks.

**(a) Never verify an instruction by re-disassembling from a guessed start.** `patch_vdmad.py`
scanned for raw `E4 xx` / `E6 xx` opcodes, then "confirmed" each hit with a helper that tried start
offsets until one decoded an `IN`/`OUT` at the target. Such a start *always* exists — x86 is a
variable-length encoding, so any byte can be made to look like the head of an instruction. Fed

```
OBJ1:0x1660   80 E4 C0        AND AH, 0C0h
```

it matched the `E4 C0` in the middle, overwrote two bytes, and produced

```
OBJ1:0x1660   80 B0 00 A8 20 74 06     XOR byte ptr [EAX+7420A800h], 6
```

a wild write to an unmapped address. The BSOD said `VDMAD(01) + 00001660` — the fault offset was a
byte-exact match to the corruption, and never moved across attempts, which should itself have been
the clue. **A fault offset that is stable across unrelated "fixes" is pointing at a constant, not a
race.**

Do it this way instead (`vxd-patches/vxdstream.py`): decode each executable object's stream **once**,
linearly from the object's own start, and require the candidate to sit on a boundary in it.

**The Win9x wrinkle that breaks naive disassembly:** a VxD service call is `CD 20` followed by an
**inline 4-byte service ID** — 6 bytes total, not a 2-byte `INT 20h`. Any disassembler that doesn't
know this desyncs after *every* service call and stays desynced until it happens to resynchronise.
A first pass at this audit wrongly flagged `VPICD` file `0x616a` as corrupt for exactly that reason;
the bytes were `CD 20 F3 00 01 00` four bytes earlier. Handle it explicitly, or every verdict in a
VxD is noise.

**(b) A patched VxD dropped into `WINDOWS\SYSTEM\VMM32\` after Setup's combine step does nothing.**
Windows 95 Setup combines the staged VxDs into a single `VMM32.VXD`. That combined file has a **`W4`**
signature at `e_lfanew` — it is *compressed*, so it cannot be byte-patched in place and searching it
for opcodes finds nothing whether or not the code is in there.

`BOOTLOG.TXT` tells you which copy actually loaded, and it is the only thing that does:

| Log line | Meaning |
|---|---|
| `Loading Vxd = VDMAD` | came from the bundled, combined `VMM32.VXD` |
| `Loading Device = C:\WINDOWS\SYSTEM\VMM32\VDMAD.VXD` | came from the file |

**A bundled VxD added after the combine is not read** (owner, 2026-09-26): every patched VxD this
project runs was put into the pre-monolith image before Setup combined it. `\patched_files\` on the
card is a leftover backup folder - nothing in it is loaded and it was never a deployment route.
**Before drawing any conclusion from a VxD change, prove the new file loaded.** The route is to
apply patches to a *pre-monolith* image — one where `WINDOWS\SYSTEM\VMM32\` still holds the individual VxDs and
`VMM32.VXD` is still the stock 411,132-byte copy — and let Setup's own combine bake them in.
`vxd-patches/deploy_premonolith.sh` does this and refuses to run against a post-combine image.

**The generalisation:** both halves are the same failure — *a step that silently succeeds at doing
nothing*. The project already had this rule for patch scripts that write a byte-identical output
(memory: "always confirm `Patched: N` with N>0"). Extend it: confirm the patch is **correct**, and
confirm the patched artefact is **the one actually loaded**. A negative result from an unverified
deployment is not a negative result — it is no result, and it will send you off chasing theories.
Consequence here: the `DMABufferIn1MB=Yes` test was **void, not negative**, so the contributor lead
it was meant to settle stayed untested while everyone believed it had been ruled out.

## Technique 61: "screen black, machine alive" on a Graphics Ultra is a display-PATH switch, not a crash

Issue #7's stall - Windows 95 Setup going black around the "Windows Help" step - has this signature:

- CPU executing **varied** ring-0 addresses (`0028:C0003xxx`, `C0036Exx`, `C0037xxx`)
- PIT channel 0 in **mode 2** with `clocks=` advancing - Windows' own VTD timer is installed and running
- `A0000` checksum **frozen** - nothing writing to VGA memory
- **Ctrl+Alt+Del is handled** (reported on real hardware) - input path, VKD and Windows' handler all alive
- A plain **reboot clears it**
- The point of failure **moves between runs on hardware**, but is deterministic in the emulator
  (two independent twins froze with the identical checksum `00003E8C`)

Ruled out by direct experiment, not inference: **it is not waiting for a mouse.** A twin with
`mouse_type = msserial` fitted and COM1 free stalls with the identical signature. (The hypothesis was
attractive because the real machine has a single serial port shared with COMrade, so the mouse is
usually unplugged - a real shared variable, and still wrong.)

**The mechanism to check instead.** An ATI Graphics Ultra is a mach8 accelerator *and* a VGA core,
two output paths sharing one monitor. `vid_8514a.c`:

```c
case 0x4ae8:
    WRITE8(port, dev->accel.advfunc_cntl, val);
    dev->on = dev->accel.advfunc_cntl & 0x01;   /* <- who drives the screen */
```

Port **`0x4AE8`** is Advanced Function Control; bit 0 hands the display to the 8514. Enable it
without valid 8514 timings and you get every symptom above: black screen, live machine, working
Ctrl+Alt+Del, and a reboot that fixes it because the card resets to the VGA path. The 8514 registers
are **sparse across `02E8`/`06E8`/`0AE8`/`0EE8`/`4AE8`** - easy to miss when tracing.

**Not yet proven** - stated as a mechanism that fits every observed symptom, not a verified cause.
Proving it needs a trace build: `ibm8514_log()` compiles to nothing unless the log is enabled.

## Technique 62: on a 4-bit page latch, audit every driver's `_PageAllocate` - a DMA buffer above
## 1 MB does not crash, it transfers against the wrong address

**The class of bug.** An Inboard 386/PC in a 5160 keeps the XT's **4-bit DMA page latch**: 20-bit
reach, 1 MB. Every ISA-era driver assumes **24-bit**, 16 MB. Allocate a DMA buffer above 1 MB and
there is no fault - the page register drops the high bits and the 8237 runs against a different
physical address entirely. **Silent wrong data, not a crash**, which is why it survives normal
testing and looks like something else (for issue #5 it looked like a video-driver problem, because
the same machine's Windows 3.11 install sounded fine).

**How to see it.** `dma.c` carries a gated trace (`INBOARD_DMA_TRACE=1`, capped, inert otherwise)
that logs page-register writes and flags truncation:

```
[dmapage] ch=1 val=4E -> page=0E *** TRUNCATED, buffer is above 1MB ***
     intended 0x4E0000 = 4.875 MB (top of RAM)   actual 0x0E0000 = 896 KB (adapter ROM)
```

**Where the address comes from - and where it does NOT.** `DMABufferIn1MB=Yes` will not fix this,
and measuring that saved a wrong conclusion. In stock `VDMAD.VXD` at `OBJ3:0x162` it clamps
`[0x2100]`, the **size** of VDMAD's own bounce buffer. VDMAD is not naive - it already switches masks
on machine class (`cmp byte ptr [0x211a], 2`). A Windows 95 32-bit driver allocates its **own**
buffer and hands VDMAD the physical address, so nothing bounces. (Windows 3.11 works on the same
hardware precisely because its 16-bit `.DRV` does go through the bounce buffer.)

**The real lever.** `_PageAllocate` = VMM service **`0x00010053`**, eight dwords pushed right to
left, caller balances `add esp, 0x20`:

```
_PageAllocate(nPages, pType, hVM, AlignMask, minPhys, maxPhys, PhysAddrPtr, flags)
```

`maxPhys` is a maximum **page number**. `0xFFF`/`0x1000` = 16 MB = the ISA assumption. Change it to
`0xFF` = 1 MB. `push 0xfff` and `push 0xff` are both `68 imm32`, so **one byte moves and no
instruction boundary shifts** - Technique 60's corruption mode cannot occur here.

**Read `maxPhys` as intent, not just a number:**

| `maxPhys` | Meaning | Action |
|---|---|---|
| `~0xFFF`/`0x1000` (16 MB) | driver deliberately declaring an ISA DMA constraint | **patch to `0xFF`** |
| `0xFFFFF` (4 GB) | "anywhere" - an ordinary allocation that never touches DMA | **leave alone** - forcing it low wastes the only DMA-capable RAM |
| `<= 0xFF` | already XT-safe | nothing to do |

A blanket patch gets that middle row wrong.

**Tools:** `tools/vxd_dma_audit.py` (read-only, any VxD), `vxd-patches/patch_vxd_dma_maxphys.py`
(refuses a no-op, post-checks its output), `tools/fatls.py` (pull files out of a raw image when the
CF is in the machine). **Caveat:** VxDs bundled inside `VMM32.VXD` cannot be audited - it is `W4`
compressed. Use their pre-monolith staging copies.

**CONFIRMED ON REAL HARDWARE 2026-08-24.** Emulator twin first, then the 5160. Clean audio on both:

```
before:  [dmapage] ch=1 val=4E -> page=0E  *** TRUNCATED, buffer is above 1MB ***
after:   [dmapage] ch=1 val=09 -> page=09  ok
```

**Sweep the WHOLE install, and sweep the PRE-MONOLITH image.** `tools/sweep_image_dma.py <image>`
does the walk. Two lessons from doing it properly on 2026-08-24, both of which a narrower pass had
missed:

- sweeping the whole volume rather than the drivers you suspect found **`VFINTD.386`** and
  **`SCSIPORT.PDR`** as well;
- sweeping the **pre-monolith** image found three more that are *invisible* on a combined install
  because `VMM32.VXD` is `W4` compressed: **`IOS.VXD`** (the I/O Supervisor), **`VFAT.VXD`**,
  **`VFBACKUP.VXD`**.

These are *Microsoft's own* drivers, so this is a machine-class bug, not one install's misconfiguration.

**Then do NOT patch everything the sweep lists.** Tier by deployment cost and blast radius, and let
a measurement decide the expensive tier:

| Tier | Files | Why |
|---|---|---|
| patch freely | plain files in `WINDOWS\SYSTEM` (`MSSBLST`, `LPT`, `QIC117`) | dynamically loaded, deploy by file copy, revert by file copy |
| check relevance first | `IOSUBSYS\SCSIPORT.PDR`, `C:\DOS\VFINTD.386` | only load under conditions this machine may never meet |
| leave alone unless measured | anything inside `VMM32` (`IOS`, `VFAT`, `VFBACKUP`) | needs a pre-monolith rebuild to deploy, and the boot path is in the blast radius |

On this machine the runtime trace across a full verified boot showed the page register programmed
**six times, all channel 1** - nothing but the SB Pro does ISA DMA here at all. That is the argument
for not touching `IOS.VXD`: it fixes something that is not happening, at real risk. Note also that
~20 files supply `maxPhys` **in a register** (`VDMAD`, `V86MMGR`, `IFSMGR`, `NDIS`, `HSFLOP`,
`DOSMGR`); those are not statically decidable and need tracing, not disassembly.

**A refinement deliberately not made:** `0xFF` is a 1 MB ceiling, but 386MAX's `MARK_XT` sets
`@DMA_PA_XT = 0x000A0000` - the true XT ceiling is **640 KB**. `0xFF` is safe in practice because
pages `0xA0`-`0xFF` are not RAM so `_PageAllocate` cannot return them. `0x9F` is strictly correct.
It was left at `0xFF` because that build is verified on hardware, and re-cutting a proven artefact
needs a re-test rather than a rationale.

## Technique 64: `NODIAGS` fixes the memory diagnostic and then exposes the shadow-RAM failure

**Verified 2026-08-24 on the reporter's own image** (upstream #7638), converted from their dynamic
VHD with `qemu-img convert -f vpc -O raw`, their `CONFIG.SYS` with one flag added:

```
DEVICE=INBRDPC.SYS NOPAUSE EGACACHE NODIAGS
```

| | before | after |
|---|---|---|
| functional extended memory | 0k | **2048k** |
| bad extended memory | 128k | **0k** |

So `NODIAGS` genuinely works as a workaround, and the RAM was never the problem. **But it then
surfaces a second panel** - *"The Inboard 386/PC's ROM BIOS shadow RAM failed"* - so it is not a
clean answer to give a reporter. Their `INBRDPC.SYS` is byte-identical to our stock
(`c25b951a0a6093dcfa5138d89159cbf6`); the difference was only ever the missing flag.

**New measurement, and it matters:** with `INBOARD_MEM_TRACE=1` on their config -

- **0** accesses to our high BIOS-shadow alias at or above 1 MB, and
- **0** `INT 15h AH=87h` calls (`[int1587]`), where the port plan's 2026-07-26 trace found **two**
  on our own 5120 image.

**Our emulator-side shadow fix is not engaging on their machine at all.** The alias is placed at
`0xF0000 + mem_size*1024` - `0x3F0000` for their 3072. If the driver derives its alias target from
its *own* notion of installed RAM rather than the configured `mem_size`, our mapping is simply at the
wrong address for any configuration that is not the one it was derived on (5120). That is the next
thing to test, and it is cheap: run the same image at 1024 / 3072 / 5120 and see whether the alias
is ever hit.

Related but **not the same root cause**: SuperFury hit the identical message in UniPCemu and
attributed it to `F0000+` landing in a memory hole, needing the ROM mirrored at both `FFFF0000` and
`F0000` (vogons t=52651). The port plan's own conclusion was different again - a genuine
`INT 15h AH=87h` emulation gap, with an all-zero GDT descriptor table at the call so no copy happens.
Three explanations, one symptom; do not assume any of them without re-measuring on the config in
front of you.

## Technique 63: "bad extended memory: 128k" - CONCLUSION CORRECTED 2026-08-24, see Technique 67
##
## > **The measurements below are all correct. The conclusion drawn from them was wrong.**
## > This is NOT "the driver's own preliminary check" and NOT something to work around with
## > `NODIAGS`. **It is our bug.** The two mark-bad hits at offset `9D2E` with `EBP=FFFFFFFF` are
## > the driver probing the card's 128 KB reserved block through its two high windows -
## > `0x5E0000` and `0x5F0000` - and reading `0xFF` because we never mapped them. Read
## > **Technique 67** instead. Keep this section only for its measurement technique.

**Recognise it instantly.** `INBRDPC.SYS` shows a scare screen - *"Some extended memory on the
Inboard 386/PC or Piggyback board has failed"* - with:

```
extended memory detected:  2048k     <- correct
extended memory diagnosed: 2048k     <- it tested all of it
functional extended memory:   0k     <- does not add up
bad extended memory:        128k     <- CONSTANT, whatever the RAM size
```

**The tells that it is not a real memory fault, and not a config problem:**

- the numbers do not reconcile - `diagnosed != functional + bad`. The driver aborts and zeroes the
  total rather than reporting 128 KB bad and using the rest;
- `bad` is **exactly 128k regardless of `mem_size`**. A genuine fault scales with the array;
- it is **independent of BIOS revision, CPU family and RAM size**. Confirmed 2026-08-24 by A/B on a
  reporter's own disk image: i386dx/16 MHz vs ibm486bl3/83.5 MHz, superega vs mach8 - identical.

**Root cause, already traced** (port plan lines 1302-1307): the only mark-bad hits are **2 hits at
INBRDPC.SYS code offset `9D2E`**, the very first block/pair, both a *complete* mismatch
(`EBP=FFFFFFFF`, every bit wrong). Exactly **2 x 64 KB = 128k**. That block runs twice, not in the
64-iteration per-chip loop - a one-time preliminary sanity check, separate from the real per-board
test, which passes cleanly on its own.

**The fix is Intel's own, documented in their manual (Table D-2):**

```
DEVICE=C:\INBRDPC.SYS NODIAGS NOPAUSE
```

`NODIAGS` turns off the extended memory diagnostics. At 3072K the result is then
`detected 2048k / functional 2048k / bad 0k`.

**Why this keeps coming back:** every image this project builds already carries `NODIAGS`, so the
screen is invisible here - but any *user-built* image will show it, and it looks exactly like a
port bug. Reported as one on upstream issue [#7638](https://github.com/86Box/86Box/issues/7638).
**Check `CONFIG.SYS` before touching `86box.cfg`** - the diagnostic running at all proves `NODIAGS`
is absent, so there is nothing to bisect in the machine config.

### CORRECTION 2026-08-24: `NODIAGS` is a workaround, and the driver is RIGHT

The section above was written believing the check was simply buggy. It is not. **Real hardware
passes this diagnostic** - the user runs `NODIAGS` only to speed up boot, on hardware already known
good. So a failure here is *our* gap, and the driver is correctly reporting missing memory.

Confirmed by reproducing it on this project's own reference image: put stock `INBRDPC.SYS` back
(ours is `INBRDPC_selftest_skip.SYS`) and drop `NODIAGS`, and we fail identically. **Our images hide
this two ways at once** - that is why it stayed invisible for so long, and why neither workaround
should be treated as a convenience that can be dropped.

**Root cause, quantified.** Same `mem_size = 5120` config:

| | conventional | reserved | extended | total |
|---|---|---|---|---|
| real 5160 + Inboard | 640K | **128K** | **4352K** | 5120K |
| this emulator | 640K | **384K** | **4096K** | 5120K |

128K is exactly **two 64 KB shadow windows** - system BIOS at `F0000`, video BIOS at `C0000`. That is
all the real card reserves. We reserve the whole 384 KB `A0000-FFFFF` hole and return 256 KB less
extended memory. Independently corroborated by 386MAX: `Available Shared memory` 3840 KB real vs
3568 KB ours.

**The missing feature:** the card remaps the unused part of its 1 MB base RAM into extended space -
UniPCemu's `MoveLowMemoryHigh` / `inboard_remapVideoAndBIOSROMhigh`, gated on port `0xA0` bit 7.
This port implements none of it and ignores `0xA0`'s value for memory purposes entirely.

**Two theories killed by measurement**, recorded so nobody re-runs them (`INBOARD_MEM_TRACE=1`):
- *A20 desync* - no. The driver's first A20 op is `DF` (enable), so `mem_a20_state` syncs at once and
  all 40 later `DD`/`DF` transitions flip `rammask` correctly between `FFFFFFFF` and `FFEFFFFF`.
- *The high BIOS-shadow alias being hit during the probe* - no. Zero accesses at or above 1 MB.

**TWO FIXES ATTEMPTED 2026-08-24. NEITHER FIXES THE 128k. Read before trying either again.**

**Result first: the 256 KB accounting gap and the `bad 128k` report are SEPARATE problems.** I
assumed one caused the other. It does not. Reclaiming the hole changed the diagnostic not at all -
still `detected 2048k / functional 0k / bad 128k`. The driver's *detection* number never moved
either, because it comes from the A20-wrap probe, not from what the emulator maps. Whatever the
preliminary check is comparing, it is not "is there RAM at the top".

**Attempt 1 - `ram_remapped_mapping` (86Box's own 256 KB window at `mem_size*1024`, backed by
`ram + 0xa0000`). SEGFAULTS** during the A20 probe: with `rammask = FFEFFFFF` an address inside the
window is pulled below the window's own base while that mapping is still selected, so the callback
indexes `ram + 0xa0000` negatively. AT chipsets never hit this because their BIOS settles A20 long
before such a window exists. **Do not put a RAM window at the top of memory on this machine.**

**Attempt 2 - UniPCemu's actual approach, and it is address TRANSLATION, not a window**
(`mmu/mmuhandler.c`, `MMU_calcmaplocpatch`):

```c
if ((MoveLowMemoryHigh & 1) && (memloc))
    address += (LOW_MEMORYHOLE_END - LOW_MEMORYHOLE_START);   /* 0x100000 - 0xA0000 = 384 KB */
```

Everything above the hole indexes RAM 384 KB lower, so the RAM behind `A0000-FFFFF` is used instead
of wasted and extended becomes `mem_size - 640K`. In 86Box that is re-pointing `ram_high_mapping` at
`ram + 0xa0000` and growing it by 384 KB. **Stable, no crash** (no top-of-memory window, so no A20
interaction) - and it correctly reclaims the memory: `extended now 2432 KB (was 2048 KB)`. It just
does not touch the diagnostic. Shipped opt-in behind `INBOARD_BACKFILL=1`, default off.
⛔ **Superseded 2026-10-05 by 86Box#8216.** That opt-in reclaimed 384 KB (128 KB too many) and only
moved the exec pointer: `mem_read_ram()` indexes `ram[addr]` by raw address, so reads and writes disagreed.
#8216 adds the 256 KB with `mem_remap_top_ex_nomid()` instead (`docs/inboard_memory_layout_2026_09_30.md`).

**Where to start next time:** stop theorising about the memory map and hook the driver's own compare.
The port plan pins the mark-bad site at `INBRDPC.SYS` code offset `9D2E`, and live traces show the
driver running at `CS:PC = 0020:00009Dxx`, so a Technique 12 CS:PC hook there dumping the operands
gives the failing address directly instead of another inferred mechanism. That is the one thing
nobody has actually measured.

---

**Original note, superseded in its conclusions but kept for the mechanism:** 86Box already
carries the exact mechanism: `mem_init()` creates `ram_remapped_mapping`, a **256 KB** window at
`mem_size * 1024` backed by `ram + 0xa0000`, then disables it - the standard "relocate the shadow
hole to the top of memory" feature. Right size, right place, right backing. Enabling it for the
Inboard (`INBOARD_BACKFILL=1`, opt-in, off by default) **segfaults 86Box during the A20 probe**.

Mechanism of the crash: with A20 masked (`rammask = FFEFFFFF`) an address inside the remapped window
is pulled *below* the window's own base while that mapping is still selected, so the remap callback
indexes `ram + 0xa0000` at a negative offset. The AT chipsets that use this mapping never hit it
because their BIOS manages A20 before any such window exists. **Placing a RAM window exactly at the
top of memory on a machine that actively toggles A20 needs the masking handled explicitly** - that
is the real work, and it is not a switch flip.

Corroboration that this is the right area, from SuperFury's own Vogons thread
(https://www.vogons.org/viewtopic.php?t=52651, 3 pages): UniPCemu hit the *same class* of symptom
while developing this - "5120K extended memory with 704K assumed bad", later "5504K with 960K bad
RAM" - explicitly attributed to memory-hole calculation during the diagnostic. The feature is
`MoveLowMemoryHigh` / `applyMemoryHoles()`, set by `initInboard()` and by port `0x670` writes
(`case 0x670: MoveLowMemoryHigh = 1;`). **Our `inboard386_write_670` handles speed, ROM shadow,
wait states and prefetch, but not the memory move at all.**

~~**Do not test this by raising `mem_size`.**~~ ⛔ **RETRACTED 2026-10-05.** This said `INBRDPC.SYS`
bails on a `3328` config. QuantumByteRider ran exactly 3328 on 86Box#7638 and got 2304k extended - the
right figure for a 3 MB board. Raising `mem_size` by 256 is a valid workaround. The proper fix maps the
card's 256 KB in the device instead (`inboard-ext-256k`, `docs/inboard_memory_layout_2026_09_30.md`).

## ✅ FINAL VALIDATED FIX SET (2026-08-22) — 5 files, all needed
1. `machine/m_xt.c` — dedicated `ibmxt_inboard386_config[]`, 1986 ROMs only, default
   `ibm5160_050986`. **Fixes the reported POST 101.**
2. `device/inboard386.c` — `cpu_waitstates = 0` (Technique 53).
3. `cpu/386_dynarec.c` — fix block extracted into `inboard_post_fixups()`; `E3AD` exit + range
   safety net (Technique 51).
4. `cpu/cpu.h` — prototype for the shared helper.
5. `cpu/386.c` — call the helper from `exec386_2386()` (Technique 52).
6. **`device/inboard386.c` + `cpu/cpu.h` + both call sites — `inboard386_present` gate (Technique
   54).** Added last, after validation; keeps the shared helper from touching every other machine.
Plus already-ported: `cpu/cpu_table.c` (83.5 MHz entry), `device/kbc_xt.c` (blockedtimeout), and the
standard parallel port in `machine_ibmxt_inboard386_init()`.

**Validated to a Windows 95 desktop**: 09MAY86+Mach8; 10JAN86+Mach8; **default BIOS (no `bios=`
line — the PR reporter's exact scenario)**; **`i386dx`/25 MHz+Mach8**. Generic `vga` boots but stops
for F1. Untested: `am386dx`, `ibm486bl2`, `ibm486slc3`, ET4000/ATI28800/Trident.

**Re-validated after the Technique 54 gate was added**: rebuilt and booted to a Windows 95 desktop,
title bar steady at `100%` — the gate is a no-op on the Inboard machine itself (flag is always 1
there), so the earlier validation carries over.

## ✅ MERGED UPSTREAM, 2026-08-23 — 86Box/86Box PR #7749 (was: submitted 2026-08-22)
Branch `inboard386-fix-post101` on `Mike1978uk/86Box`, one commit, 7 files. PR body kept in
`docs/PR_description_inboard_post101_fix.md` (edit that file, then `gh pr edit 7749 --body-file`).
PR #7626 (the original submission) is **merged**, so this is a follow-up against `master`, not an
update to it. The reporter's two items — POST 101 and the duplicate `(1988) i386SX` entry — are
answered in a closing comment on #7626; the duplicate was already fixed in-tree by someone else.

**MERGED 2026-08-23T14:43Z**, merge commit `3fedf529de1a`. It carries one extra commit beyond the
original submission: `d6fbb9e88`, adopting **Michal Necasek's `F000:FF53`** in place of the
`0x3C0` IRET stub (see boot-fix inventory item 6). **Both Inboard PRs are now upstream** - #7626
(the machine itself) merged 2026-08-06, #7749 (POST 101 + non-486BL CPUs + F000:FF53) merged
2026-08-23. Anything further is a NEW PR against master, not an update to either.

**MERGED 2026-08-25 as [#7771](https://github.com/86Box/86Box/pull/7771)**: the `dma_page_is_xt()`
DMA page-width fidelity fix (Technique 56). Nothing emulator-side remains local-only.

**Upstream issues raised from this project, both now closed**: #7638 (RAM configuration, closed
2026-08-08 by our merged PRs) and #7805 (settings dialog rounded RAM to an invalid size — reported
by @andrew-hoffman, diagnosed here, fixed by OBattler in `9ee5197` and closed 2026-08-28).

## Technique 65: on this XT, a Win95 device failure is usually an UNCONFIGURED device node, not a
## wrong driver - read the hive for `ForcedConfig` vs `BootConfig` before touching any driver file

**Established 2026-08-24, on real hardware, and it resolved issue #4 (Mach8) while explaining #6
(phantom PS/2 mouse) as the same bug one step behind.**

Windows 95 assigns resources to a non-PnP ISA device by *automatic configuration*. On this machine
that frequently has nothing to work from, so the node is left with no usable resources and whatever
driver you bind to it fails - looking exactly like a missing or wrong driver. The fix is
Device Manager -> the device -> Resources -> uncheck **Use automatic settings** -> pick a
configuration -> reboot. Users call this "set configuration manually".

**It leaves a fingerprint in the registry, so you can tell which devices have had it done.**

| Value on the `Enum\Root\...\0000` node | Means |
|---|---|
| **`ForcedConfig`** | a human set the configuration manually - this device has had the fix |
| **`BootConfig`** | the configuration came from a **detection routine** at setup time |
| **`DetFunc = *:DETECTxxx`** | which detection routine produced it |

A `BootConfig` with no `ForcedConfig` is the failure state, and **Device Manager greys the resources
out** in that state - which is what "IRQ 12 isn't changeable" means. It is not a locked setting, it
is a device Windows believes it detected.

**Working Mach8 config, for reference** (`Services\Class\Display\0000`, verified against a live card
running video + sound + network simultaneously):

```
InfPath     msdisp.inf          <- MICROSOFT's bundled driver, section [ATI8]
InfSection  ATI8
DriverDesc  ATI Graphics Ultra (mach8)
DevLoader   *vdd                ->  ATIM8.DRV + ATI.VXD
Settings\   BitsPerPixel 8  |  Resolution 1024,768
node:       HardwareID *PNP090B, CompatibleIDs *PNP090A, Mfg ATI Technologies, + ForcedConfig
```

Two traps this kills:

- **There IS a Windows 95 driver for the mach8.** ATI never wrote one, but Microsoft shipped
  `ATIM8.DRV`/`ATI.VXD` in the retail box. Do **not** install the Windows 3.1x driver
  (`MACHW3.DRV`/`.3GR`/`MACHW3V.386`) under Win95 - it was tried first and failed. Leftover MACHW3
  files in `WINDOWS\SYSTEM` and a stale `[boot.description] display.drv=ATI mach8: ...` line in
  `SYSTEM.INI` are cosmetic; `[boot] display.drv=pnpdrvr.drv` is normal and the real driver comes
  from the hive.
- **Changing a device's driver does not clear its configuration.** Re-driver'ing the phantom PS/2
  mouse to "Standard Serial Mouse" rewrote `DeviceDesc` and `HardwareID` (`*PNP0F0E` -> `*PNP0F0C`)
  and left `DetFunc = *:DETECTPS2MOUSE` and the PS/2 `BootConfig` (IRQ 12, I/O 310-311 - neither
  exists on a 5160) in place. **Remove** the node and reinstall via Add New Hardware **declining
  autodetect**, or `DETECTPS2MOUSE` re-runs and the phantom returns (Technique 55 / issue #6).

**Reading the hive without booting the guest.** `SYSTEM.DAT` is `CREG`, not NT `regf`, so libregf and
friends will not open it. A plain printable-run scan is enough for this job and needs no parser -
value records are stored as `<name><data>` back to back, so grepping for a value name and printing
~400 bytes of context reads out the whole node. `strings` is absent from this environment; use Python
`re.finditer(rb'[\x20-\x7e]{5,}', data)`. Beware that adjacent records bleed together in the output
(`MouseTypeSerialial0` is `MouseType`=`Serial` plus the head of the next record) - do not read a
value off a run boundary. The 12 bytes before a name are its header, ending
`type(2) namelen(2) datalen(2)`, if you need to delimit exactly.

## Technique 66: the high BIOS-shadow alias belongs at a FIXED 0x5F0000 - and proving it needs a
## config where the formula and the constant DISAGREE

**Established 2026-08-24 on Fenix770's own disk (issue #11 / upstream #7638).**

`inboard386.c` places the alias at `0xF0000 + mem_size*1024`. That formula was fitted to a **single**
live trace taken at `mem_size = 5120`, where it evaluates to `0x5F0000` - so "derived from installed
RAM" and "a fixed constant" are **indistinguishable at that one size**. Every later reading inherited
the wrong one.

| `mem_size` | formula gives | driver writes there | driver's own shadow self-test |
|---|---|---|---|
| 2688 | `0x390000` | **0** | fails |
| 3072 | `0x3F0000` | **0** | fails |
| 4096 | `0x4F0000` | **0** | fails |
| 5120 | `0x5F0000` | **40**, ROM content from offset 0 | **passes** |
| 4096 + `INBOARD_ALIAS_BASE=0x5F0000` | `0x5F0000` | **41** | **passes** |

That last row is the whole experiment: it is the only configuration where the two candidate readings
predict **different** addresses, and the driver goes to `0x5F0000`. Al Williams' driver for this card
hard-codes the same number - `MINBRDPC.ASM`: `inbrd_romram equ 5f0h ; high speed ram to replace the
pc's [ROM]`, a "starting physical bank number", and `0x5F0 * 4 KB = 0x5F0000`.

**The crash you will hit first - and it is the prerequisite, not a side quest.** Whenever the
alias is actually *used*, 86Box dies, and it dies **before the driver prints its verdict**, so
the alias fix looks like it changed nothing:

```
exit code 0xC0000005 (ACCESS_VIOLATION)
#0 mmutranslatereal_normal (addr=3963, rw=0)  mem/mem.c:291   temp = temp2 = rammap(addr2);
#1 mmutranslatereal   #2 readmembl   #3 exec386
#define rammap(x) ((uint32_t *)(_mem_exec[(x) >> MEM_GRANULARITY_BITS]))[...]
```

`_mem_exec[]` is NULL for physical pages with no RAM-backed mapping, and `rammap()` dereferences it
unchecked. With the self-test satisfied the driver gets **further than it ever had**, enables paging,
and lands `CR3` above the top of installed RAM. **This is also a general 86Box bug worth reporting on
its own: a guest can kill the emulator by pointing CR3 at unbacked physical memory.**

### RESOLVED the same day - both fixed, and one conclusion recorded here was WRONG

Fixed by pinning the alias (`#define INBOARD_SHADOW_ALIAS 0x5f0000` in `inboard386.c`) **after**
fixing `rammap()` in `mem.c` to substitute a shared all-`0xFF` page when `_mem_exec[]` is NULL.
Keeping `rammap()` a macro preserves its use as an lvalue, which matters because nine callers do
`rammap(x) |= ...` for accessed/dirty bits.

| `mem_size` | 1024 | 2688 | 3072 | 4096 | 5120 |
|---|---|---|---|---|---|
| before | - | fail | fail | fail | pass |
| after | pass | pass | pass | pass | pass |

Stock `INBRDPC.SYS` at 3072 now ends `The iNBRDPC.SYS device driver is installed.`

**Retracted:** the claim that a bare 64 KB window is the wrong model because the driver's sizing
probe "sees the island" (`detected: 2752k` vs `3072k` at 4096). **It does not.** `detected` and
`functional` are **byte-identical** before and after the fix (`2048k` at 3072 both ways). The `2752k`
was a mid-count snapshot - which is a trap in its own right:

### Technique 66b: that panel's memory figure is a COUNTER, and it stops pausing once the test passes

`extended memory detected:` **counts up while the driver probes**. While the self-test was failing the
panel paused, so any screenshot caught a settled value. The moment it passes, the panel is on screen
for about **four seconds** and boot moves on - so every slow capture samples the counter mid-flight
and reads like a regression:

- one frame per 10 s -> caught `512k` at 3072
- a frame frozen by the crash -> caught `2752k` at 4096
- both were wrong, and each produced a confident wrong conclusion before being re-measured

Spawning a fresh `pwsh` per screenshot costs ~1 s and cannot sample a 4 s window. `tools/shadow_burst.ps1`
does the `PrintWindow` capture **in-process at 4 fps**. Take the *last* full-panel frame, and confirm it
has settled by looking for `Press any key to continue:` or the driver's own success line.

### Two methodology traps this cost real time on, both about inferring from indirect signals

1. **A null result from a run that never reached the guest code is not a null result.** The previous
   session's `vm_alias_1024/3072/5120` recorded "0 alias hits at every size" - and every one of those
   runs was sitting at the POST `ERROR. (RESUME = "F1" KEY)` prompt, having never booted DOS. Check a
   screenshot before believing a zero. Drive F1 with the build's own `inject_key.txt` channel
   (`386_dynarec.c`, `[injectfix]`; XT scancode 59) **on a timer** - the moment POST stops varies with
   `mem_size`, so a single injection at a guessed time misses.
2. **Do not diagnose a crash from stderr size, a missing screenshot, or an absent log tag.** All three
   lied here, in both directions: the failing runs emit a ~1M-line `[ringshadow]` ring dump so
   *smaller* stderr looked like a crash; `shot.ps1`'s single probe reported "no window" while the VM
   was alive; and `ringshadow=0` looked like "the test passed" when it actually meant "crashed before
   the verdict was printed - the panel's `diagnosed`/`functional`/`bad` lines were still blank".
   Get the exit code (`Start-Process -PassThru` → `$p.ExitCode`) and a `gdb` backtrace.

Harness: `tools/shadow_run.ps1` (one config-controlled run), `tools/shadow_exit.ps1` (exit code +
live frames), `tools/shadow_gdb.ps1` (backtrace), `tools/vhd2raw.py` (dynamic VHD → raw; there is no
`qemu-img` on this box, and reporters attach VHDs).


---

## Technique 67: the Inboard reserves **128 KB**, not 64 - and UniPCemu's memory model lives in
## `mmuhandler.c`, NOT in `inboard.c`

**The single most expensive mistake in this port**: treating `UniPCemu/hardware/inboard.c` (257
lines) as "the reference implementation". It is only the *ports and wait-states* half. The **memory
map** - where every shadow/alias/reserved-block behaviour actually lives - is in
`UniPCemu/mmu/mmuhandler.c`. Two sessions burned on `bad extended memory: 128k` would have ended in
minutes with one grep of that second file.

**Grep the whole UniPCemu tree for the flag, not the device file:**

```bash
grep -rn "inboard_remapVideoAndBIOSROMhigh\|MoveLowMemoryHigh" "$U" --include=*.c --include=*.h
```

### What it says

```c
/* mmuhandler.c ~910 */
translatedaddr += 0x20000; // Apply reserved memory as well (this is placed at the beginning) of 128KB!

/* mmuhandler.c ~824, ~841 */
if (((precalcposvirt == 0x5F) && inboard_remapVideoAndBIOSROMhigh) || (precalcposvirt == 0xF)) // BIOS ROM
if (((precalcposvirt == 0x5E) && inboard_remapVideoAndBIOSROMhigh) || (precalcposvirt == 0xC)) // "Second 64K of reserved memory (EGA ROM as documented)"
```

The card reserves **128 KB at the bottom of RAM**, normal RAM is shifted up past it, and the block is
visible through **two** 64 KB windows: `0x5F0000` (BIOS ROM) and `0x5E0000` (video/EGA ROM). The low
views are `0xF0000` and `0xC0000`. `memoryhole = 0xFF` marks it "manually managed".

**This port only ever implemented `0x5F0000`.** Reads of `0x5E0000` hit no mapping and returned
`0xFF`. **That is the 128k.** Adding a plain-RAM window at `0x5E0000` takes it `128k -> 64k`,
measured on a reporter's disk at 3072 with diagnostics enabled. Shipped: fork `f0480f9`, upstream
PR #7761.

Note this is NOT the same thing as caching the video ROM at `0xC0000` - Intel's opt-in `EGACACHE`,
which this file correctly leaves alone. The card reserves the window regardless, which is also why
the panel prints `EGA BIOS: 32-bit RAM` on machines that never enable EGA caching.

⛔ **`EGACACHE` does not shadow `C0000` - it moves `INT 10h` onto a RAM copy** (static read,
2026-09-28, `docs/egacache_static_read_2026_09_28.md`). It checks `C000:0000` for `AA55` and a
length byte of at most `0x40`, copies the ROM into 32 KB of the driver's own resident memory, and
points `INT 10h` at the copy. Any VGA passes - the Mach8 BIOS is exactly 32 KB - and other option
ROMs play no part. So the 2026-09-20 A/B below measured the ROM's bus cost, which the switch never
touches. It helps DOS `INT 10h` text output only and costs 32 KB locked under Windows: keep it off.
Raised by @andrew-hoffman on [#35](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/35)
(signature/size check - right; another ROM blocking it - no).

| | byte | word | dword |
|---|---|---|---|
| baseline | 1746 | 1476 | 1340 |
| `EGACACHE` on the line | 1746 | 1478 | 1336 |

±2 ticks is the harness's own noise and `0xC0000` stayed at 2.858 us/byte. The owner removed the
switch from `CONFIG.SYS` on 2026-09-21.

⭐ **The general lesson, corrected 2026-09-26.** This section used to say a mechanism "closes
it permanently" and to not re-propose the lever. The mechanism was a plausible reading of
the manual, not a measurement, and it shut out two alternatives a contributor then raised.
**A null A/B with an untested explanation is still an unexplained null.** Say which it is.

⚠ **And know which state is the baseline before calling a change "unproven".** Removing
`EGACACHE` was described here as an untested edit awaiting a boot. It is the opposite: the line
**without** it is the configuration this machine has run since 2026-07-26 and booted hundreds of
times, and `EGACACHE` was the temporary addition made to measure it. Taking it off restores the
proven state.

The check that avoids this costs nothing: before calling a config change unproven, ask **which
of the two states has the boot history**. A revert to a long-standing line is not a new variable.

### `0xFF` / "every bit wrong" is an UNMAPPED signature, not a memory-fault signature

Technique 63 recorded the mark-bad hits as `EBP=FFFFFFFF`, "a *complete* mismatch, every bit wrong",
and read that as a driver quirk. All-ones is what 86Box returns for **no mapping at all**. When a
guest's memory test reports a region bad and the readback is all-ones, **stop looking at the test and
go find what should be mapped there.** A real failing DRAM array gives you *some* bits wrong, not all
of them, and not the same byte count at every RAM size.

### Two things our own source comments get wrong - do not trust them

1. `inboard386.c`'s note blames gating on **port 0xA0 bit 7**. In UniPCemu's actual source **that
   block is commented out**. The live gate is **port 0x670 bit 0** (the cache/shadow-enable bit),
   inverted: bit clear -> ROMs mapped **high** (the `0x5E`/`0x5F` windows exist); bit set -> mapped
   **low only**. That is the same bit our port already reads as
   `dev->rom_shadow_enabled = dev->speed & 1;`, so our high alias is permanently enabled where
   UniPCemu's is conditional. **Fixed 2026-10-05: 86Box#8216 gates both windows on that bit.**
2. UniPCemu also clamps `MMU.maxsize = MIN(MMU.size, 0x500000)` (XT) / `0x300000` (AT) and recomputes
   it on every `0xA0` / `0x670` / `0x674` write. We never do.

### Recorded dead end - do not re-attempt blind

Making the high BIOS window plain RAM (matching UniPCemu, whose ROM flags apply only to the low
`0xF0000` view) **does** give `bad: 0k`. It also **resets the guest** a few seconds after the driver
loads. Reproduced on **two consecutive runs** - resample before blaming the intermittent POST flake
this machine has at 2688/3072 (issue #14), but do not stop at one clean run either.

**Working hypothesis for why** (untested): the diagnostic's test patterns land in `bios_shadow_ram`
and destroy the ROM copy this port *pre-populates at init*, after which the low `0xF0000` window
serves that garbage as executable code. On real hardware the driver tests the block and *then* copies
the ROM in; our pre-population may be letting it skip the copy. **Measure before coding** - the fork
already has `INBOARD_MEM_TRACE` with `[inbmem] ALIAS read/write` logging; use it to establish the
*order* of the driver's test writes vs its shadow copy rather than guessing again.

### Practical notes that each cost a run

- **You cannot drive 86Box's keyboard from the host. All three methods fail SILENTLY.**
  Corrected 2026-08-24 after I claimed `keybd_event` worked - it does not. Tested and failed:
  `WScript.Shell.SendKeys`, `WM_KEYDOWN`, and `keybd_event` via P/Invoke (with
  `SetForegroundWindow` first). Each returns success and changes nothing, so the guest sits at a
  prompt looking exactly like a hang. The fork's `inject_key.txt` hook did not advance an F1 prompt
  either, and it does not exist at all in an upstream build.
  **What actually works:**
  1. **Ask the user to press the key** - the only method confirmed to work here.
  2. **Engineer the prompt away**: `NOPAUSE` on `INBRDPC.SYS`, and **clear `<vm>/nvr/`** - a stale
     NVR makes GLaTICK stop at `RTC [...] ERROR. (RESUME = "F1" KEY)` *before* `CONFIG.SYS`, which
     silently costs you the entire run and looks like the driver never ran.
  `tools/sendkey86.ps1` exists but should be assumed non-functional until someone proves otherwise.
- **The "press any key to display the location" page is a CHIP MAP, not addresses** - *"Failed chips
  are highlighted and labeled 'BAD'"*, a physical package layout. It will not give you a failing
  address. Do not spend runs on it.
- **`NODIAGS` blanks two fields.** `conventional memory initialized:` and `extended memory
  diagnosed:` render **empty** under `NODIAGS`. They are real value fields (`640k` / `2048k`); the
  flag just skips the pass that fills them. Never read a `NODIAGS` screenshot as evidence that those
  values are missing.
- **`functional 0k` with `bad 128k` is not a contradiction** - the driver rejects the **entire** pool
  over any bad block. A 64 KB gap costs the user *all* extended memory, which is why this matters
  more than the number suggests.
- **A pre-#7749 `86box.cfg` boots to a black screen, no POST, no message.** The machine now carries
  its own BIOS list with only `ibm5160_050986` / `ibm5160_011086`; an older
  `bios = ibm5160_1501512_5000027` matches nothing. Both upstream reporters' attached VMs hit this.
  Check `bios =` before diagnosing anything else.

---

## Technique 68: the accelerator's CPU is an **IBM Blue Lightning**, so Cyrix tools do not apply

Recurring dead end when chasing the cache / clock-multiplier work (issue #9). The real machine's
`revto486.sys /BL /CN /CCM /2` line and our own `cpu_family = ibm486bl3` both say **IBM BL3**.

- **Cyrix `CX486DRX` disk** (`CX486.EXE`, `CXID.EXE`) - **Cx486DRx/SRx only.** `CXID.EXE` returns
  errorlevel **255** on anything else and Cyrix's own installer aborts on it. Wrong family.
- **Gortmaker `cyrix.exe`** - DLC/SXL only. Wrong family.
- **BL3 needs** `revto486.sys` / `lght486.sys` (multiplier `/1` `/2` `/3`) or **`CTCHIP34 IBM486`**
  for the registers. CTCHIP34 runs from `AUTOEXEC.BAT` and exits (needs `%%` there, `%` at the
  prompt).
- The two Cyrix disk versions in circulation are **identical for DOS**: `HD/CX486.EXE` is
  byte-identical (MD5) between the "3.0" and "3.3" downloads; only `CX486WIN.EXE` differs.

**Reference**: feipoa, *"Register settings for various CPUs"*,
<https://www.vogons.org/viewtopic.php?t=45756> - all 4 pages read 2026-08-24. Load-bearing points:

- **`-cd` does NOT clock-double a plain DLC.** On SXL2 it enables 2x; on Cyrix/TI **486DLC the same
  register selects direct-mapped vs two-way L1 instead**. An easy way to think you enabled doubling.
- **BARB vs FLUSH with a DMA controller**: *"If you are using a DMA-capable SCSI controller ... you
  may need to use the BARB method ... If using BARB, and your motherboard has enabled FLUSH, disable
  flush."* An XT planar never drives `FLUSH#`, so the Cyrix disk's shipped default `CC_0=13`
  (FLUSH on, BARB off) is an enabled cache with **no DMA invalidation** - silent corruption, not
  errors. Relevant to the T130B.
- **The Win95-only halt has a documented match** (replies 64-67): cache enabled -> Win95 will not
  boot, GPF in text mode then shutdown; disabling L1 lets it boot; **`win /d:x` boots it with the
  cache on**. `/d:x` == `EMMExclude=A000-FFFF` in `SYSTEM.INI`. Same signature as issue #9 - fine in
  DOS 6.22 and Win3.11, dies only on the Win95 boot.
- **HIMEM for BL3**: feipoa - *"Normally I only need to experiment with `/machine:1` or `/machine:3`
  when using a BL3 chip"*, plus `/CPUCLOCK:ON` and `/TESTMEM:off` if it errors. Two people cleared
  "unable to control A20" with `/machine:13`.

  > ### DO NOT APPLY THE `/MACHINE:` PART ON THIS MACHINE
  >
  > It is good advice generally and **wrong here**, and we have already paid for it once.
  > `INBOARD_86BOX_PORT_PLAN.md:1290`: *"`HIMEM.SYS /MACHINE:12` was tried as a faster workaround
  > before finding the real cause - had no effect (still failed identically), and was reverted...
  > **`HIMEM.SYS` should stay switchless in the working config.**"* That entry also retracts an
  > earlier memory note claiming `/MACHINE:12` means "A20 always on, hardware never touched" -
  > that characterisation is **wrong**, do not reuse it.
  >
  > **Why switchless wins here:** HIMEM's *default* AT-method auto-detect computes the correct
  > value on the real 5160+Inboard "by a fortunate accident of the flag logic", but only because
  > port `0x64` reads back `0x00` on this board - measured on real hardware via COMrade's `io_in`.
  > A `/MACHINE:` override replaces a detect that already happens to work. (The emulator-side
  > counterpart of the same fact: `kbc_xt.c` claims only `0x60-0x63`, so `0x64` fell through to
  > 86Box's open-bus `0xFF` instead of the `0x00` the real board shows - that port-`0x64` fix is
  > the real, verified fix, not a HIMEM switch.)
  >
  > `/CPUCLOCK:ON` and `/TESTMEM:off` are unaffected by this and remain fair game.
  >
  > **Consequence for issue #9:** prefer `CTCHIP34` from `AUTOEXEC.BAT` (next section) over any
  > `CONFIG.SYS`/HIMEM change. It sets the same silicon without touching a working A20 path.
- Load `revto486.sys` / `lght486.sys` **before** HIMEM, and use `DOS=HIGH,UMB` - plain `DOS=UMB`
  causes soft-reset failures and hangs that disappear with `HIGH,UMB`.

### The clock multiplier IS reachable without `revto486.sys` - `CTCHIP34` + `IBM486.CFG`

This is the answer to "how do we get clock doubling back when the resident driver halts under
Win95". `CTCHIP34`'s own `IBM486.CFG` (`NAME=486DLC3 ; (oder 486SLC2) IBMs Blue Lightning`,
dated 1993-12-07) documents the register directly:

```
INDEX=1002:3     ; Clock Control Register Byte 3
BIT=5            ; EDFS:   External Dynamic Frequency Shift
BIT=4            ; DFSRDY: Dynamic Frequency Shift Ready
BIT=3            ; DFSREQ: Dynamic Frequency Shift Request
BIT=210          ; Clock Mode Selection
                   000= 1:1 Clock Mode
                   011= 2:1 Clock Mode
                   100= 3:1 Clock Mode
```

So:

```
CTCHIP34 IBM486 /1002h:3:=%%xxxxx011     REM 2x   (%% in AUTOEXEC.BAT, single % at the prompt)
CTCHIP34 IBM486 /1002h:3:=%%xxxxx100     REM 3x
CTCHIP34 IBM486 /1002h:3:=%%xxxxx000     REM back to 1x
```

**Why this matters for issue #9:** `CTCHIP34` is a real-mode EXE that runs from `AUTOEXEC.BAT` and
exits. It is not a `CONFIG.SYS` resident driver, so it sidesteps the Win95 load-time halt that both
`revto486.sys` and `lght486.sys` hit, while still setting the same silicon.

Other BL3 registers worth knowing from the same file:

| Index | Bit | Meaning |
|---|---|---|
| `1000h:0` | 7 | `CE` - **Internal Cache enable** |
| `1000h:0` | 2 | `A20M` - A20 mask. Relevant: this card does A20 its own way (port `0x60`, `0xDF`/`0xDD`) |
| `1000h:0` | 1 | `CPC` - Cache Parity Checking |
| `1000h:1` | 7 | `CNPX` - Cachability of NPX operands (feipoa: set **1**, FPU perf) |
| `1000h:0` | 4 | Flush snooping. Clearing it (`82`) leaves the per-I/O cache flush unchanged on the 5160 |
| `1000h:0` | 3 | `SNP` snoop invalidate. **Do not set: `8A` hangs the 5160** at the first cached loop (2026-09-27) |
| `1000h:1` | 4 | `XTOUT` - wait for READY after every OUT. **Shipped clear (`8C`)**: FastDoom 1.1% faster, Windows stable (#40, 2026-09-28) |
| `1001h:0/1` | all | `LMCR` - **1 MB Cacheable** region mask, lo/hi byte |
| `1001h:2/3` | all | `LMROR` - **1 MB Read-Only** region mask, lo/hi byte |
| `1001h:4` | all | `CMLR` - 1..16 MB cache memory limit |
| `1001h:5/6` | all | `ECMLR` - extended (to 4 GB) cache memory limit |
| `1004h:3` | 4 | `CLP` - Cache Low Power (disable cache when not in use) |

`1001h:0-3` are the adapter-region cacheability bits - i.e. the same `A000-FFFF` range that Win95's
boot-time memory scan trips over. That is the register-level equivalent of the `EMMExclude=A000-FFFF`
/ `win /d:x` workaround in Technique 68, and the more precise fix if the workaround proves too broad.

Pack location on this machine: `C:\Users\lycet\Downloads\CPU_Register_Control_Apps\CTChip34\`
(`CTCHIP34.EXE`, `IBM486.CFG`, `CTCHIP_English.doc`). Sourced from feipoa's
`CPU_Register_Control_Apps.rar` attached to the vogons thread above.


### Technique 67b: the last 64 KB is a TRADE-OFF, not a missing line of code

Measured 2026-08-24, three states, same disk, `mem_size = 3072`, diagnostics enabled:

| high BIOS window at `0x5F0000` | `bad` | `functional` | shadow self-test | stable |
|---|---|---|---|---|
| ROM-steered, shared buffer **(shipped)** | `64k` | `0k` | **pass** | yes |
| plain RAM, **shared** `bios_shadow_ram` | `0k` | `2048k` | (not reached) | **NO - guest resets** |
| plain RAM, **own** buffer | `0k` | **`2048k`** | **FAIL** | yes |

> **CORRECTED, same session.** I first wrote this up as an unavoidable trade-off. It is not.
> A fourth state - **shared `bios_shadow_ram` + plain-RAM reads on the HIGH window only** - passes
> **both** checks: `bad 0k`, `functional 2048k`, no shadow-failure box, boot continues past the
> driver into ILIM386. It is an 11-line change (one extra read handler, one mapping argument).
> **But it resets the guest intermittently** - roughly half of runs, a few seconds after the driver
> loads, always after the panel has printed. That is a *separate* bug newly exposed by the driver
> getting further, exactly the pattern that produced #7760. Kept as
> `docs/patches/inboard_shared_plainram_alias.patch`. **Root-cause the reset, then ship it** - do
> not treat the tension below as fundamental.

The naive readings of the two checks look like they conflict:

- the **memory diagnostic** needs this window to behave as plain RAM (write a pattern, read it back);
- the **shadow self-test** needs it to share storage with the low `0xF0000` window;
- sharing it *and* making it plain RAM lets the diagnostic's test patterns overwrite the shadowed
  BIOS, which the low window then serves as executable code - hence the reset.

**Do not try to solve this with another buffer** - the own-buffer variant breaks the shadow test,
because the low `0xF0000` view and the high window genuinely must share storage: this file's own
comment records the mechanism as *"Write RAM, Read=PCI/ROM"* - writes always land in the underlying
RAM so the driver can copy the ROM in *before* flipping reads over. Share the buffer, and steer only
the READ. The remaining gap is that this port collapses two
distinct concepts into one flag: `dev->rom_shadow_enabled = dev->speed & 1;` conflates "cache/shadow
enable" with "what the low `0xF0000` view serves". UniPCemu keeps them separate - `inboard_mapF0000`
is tri-state (`0` unmapped / `1` RAM / `2` ROM) and is what decides the low view, independently of
the high windows. Model that, and both checks can pass at once.

**Which state to ship meanwhile:** the shipped one. With Intel's documented `NODIAGS` - the
configuration this project and both reporters actually run - the memory diagnostic never executes, so
`bad`/`functional` are moot and only the shadow test is visible. Without `NODIAGS`, the own-buffer
variant is better for the user (a non-fatal, `NOPAUSE`-suppressible warning beats losing all extended
memory). Judgement call, not a clear win either way - which is exactly why it should not be shipped
silently.

The own-buffer variant is kept as `docs/patches/inboard_split_alias_buffer.patch` so it does not have
to be re-derived.


### Technique 67c: the reset is a PMODE triple fault - and the real bug is the missing 128 KB shift

Root-caused 2026-08-24 by making the reset name itself. There are five distinct paths into
`softresetx86()` in 86Box and guessing between them is hopeless, so tag them:

| file | site | meaning |
|---|---|---|
| `src/cpu/386_common.c` (~1619) | `idt.limit < 35` | real-mode triple fault |
| `src/cpu/386.c` (~341) | double fault aborts again | **protected-mode triple fault** |
| `src/cpu/x86seg.c` (~1553) | `pmodeint` vector > IDT limit | pmode triple fault (other path) |
| `src/cpu/x86_ops_misc.h` (~724) | `hlt_reset_pending` | reset deferred to the next `HLT` |
| chipset/kbc files | port writes | deliberate guest-requested reset |

With the shared+plain-RAM alias fix applied, the answer is unambiguous and repeatable:

```
[resetdiag] PMODE triple fault pc=00000C7D
[resetdiag] softresetx86 pc=00000C7D mask=0
```

Same `pc` on both captures. Not real-mode, not a deferred HLT reset, not guest-requested.

**What this most likely means.** #7760's write-up says the driver "enables paging and lands CR3
above the top of installed RAM". That framing is probably wrong. UniPCemu puts the card's reserved
128 KB at the **bottom** of RAM and adds `0x20000` to every normal RAM access
(`mmuhandler.c`: `translatedaddr += 0x20000;`). This port never implemented that shift, so **every
guest physical address is offset from what the driver expects by 128 KB**. The driver's page tables
then land where we have no RAM, and #7760's all-ones fill makes a bogus page-directory entry read as
`0xFFFFFFFF` - present bit **set**, frame `0xFFFFF000` - so the walk succeeds into garbage, faults,
double-faults, and triple-faults.

If that holds, the 128 KB reservation shift is the single proper fix for the whole family: the
memory diagnostic, the shadow windows, and the CR3 placement all fall out of it. It also means
#7760's scratch page should arguably fault rather than return all-ones - a page of `0x00` (present
bit clear) would surface this class of bug instead of hiding it. Worth raising if a maintainer asks.

**Not yet implemented or verified.** Next step is to model the reservation properly rather than
keep bolting windows on: allocate the 128 KB, shift normal RAM past it, and map the two halves at
`0x5E0000`/`0x5F0000` and `0xC0000`/`0xF0000` as views onto it - which is what UniPCemu does and
what this port has been approximating one window at a time.

### CONFIRMED ON REAL HARDWARE 2026-08-25 - issue #9 CLOSED

CTCHIP34 from AUTOEXEC.BAT replaces revto486.sys/lght486.sys. Booted to Windows, stable, speed
visibly improved. Applied set: `1000h:0=92` `1000h:1=9C` `1001h:0=FF` `1001h:1=03` `1002h:3=03`.
Win95 had been at **1:1 clock with LMCR=0000** - half clock, no cache, nothing cacheable.

Retires the vogons "needs protected mode / V86" theory: REVTO486 1.04 dumps `CR0=0000FFF0` (PE
clear), `CR3=0`, and hooks no INTs or IRQs. It runs in **real mode** - which is exactly why a
run-and-exit EXE can replace it.

Gotchas that each cost a run: `CD` to the CTCHIP dir first (IBM486.CFG is looked up in the CURRENT
directory); run from real-mode DOS not a Win95 DOS box (port 22h/23h is V86-trapped); `&` is the
batch-safe binary prefix.

---

## Technique 69: a config key in a section 86Box does not read is SILENTLY IGNORED - and machine
## config lives under the machine DEVICE's `.name`, not the machine-table name

**This has now produced two confidently-wrong conclusions on this project. Check it FIRST whenever
a config-driven test "rules something out".**

Machine device config is read here (`src/device.c`, `machine_get_config_int`):

```c
const device_t *dev = machine_get_device(machine);
...
return config_get_int((char *) dev->name, str, cfg->default_int);
```

So the `86box.cfg` section header must match **`ibmxt_inboard386_device.name`** -
`[IBM XT (Inboard 386/PC)]`. It is **not** the machine-table `.name`
(`[386DX] IBM XT (Inboard 386/PC)`), and it is not the internal name.

If the header does not match, **every key in that section is ignored and the compiled-in
`default_int` is used instead** - with no warning, no log line, nothing on screen.

### The two times this has bitten

1. **POST 101 / the 1982 ROM.** `bios = ibm5160_050986` was ignored; the machine used the list
   default, which was then the 1982 ROM. See the 1982-ROM section.
2. **POST 1801 / the 5161.** In July 2026 the "phantom 5161" theory was tested by setting
   `enable_5161 = 0`, got an identical result, and was written into
   `INBOARD_86BOX_PORT_PLAN.md` as *"fully ruled out [...] Do not re-test this theory in a future
   session; it's closed."* The key was in a stale section. **The variable was never changed** -
   every "5161 disabled" run still had the 5161 attached. It was the cause all along
   (commit `9ace07f`).

### How to check, in one line

Do not trust the config file. Trust the runtime:

```
grep "\[m_xt\]" stderr.txt
[m_xt] machine_ibmxt_inboard386_init: bios=ibm5160_050986 enable_5161=1   <-- says 0 in the cfg
```

That `fprintf` exists precisely because of #1. **Print the value the code actually received.**

### The trap in general form

A config-driven negative result is only as good as proof the config took effect. "I set X=0 and the
symptom persisted" is worthless without evidence X was read as 0. Prefer changing the **default in
code** for a test - it cannot be silently ignored.

---

## Technique 70: verify the BINARY, not the source tree, before trusting any measurement

`stat` the exe against `git log` on the file you changed. If the exe predates the commit, every
number from that run is from a different program.

```bash
stat -c '%y' 86box_full/build/phase1_mingw/src/86Box.exe
git log -1 --format='%h %cd' --date=iso -- 86box_full/src/device/inboard386.c
```

**2026-08-25:** an entire five-memory-size sweep, plus the claim "#7638 fully fixed", came from a
binary built at 22:50 from `f0480f9` - before the A31 commit `4e28733` at 00:20. The results were
internally consistent and completely meaningless. Cost: most of a morning.

A ninja/cmake build that says `[2/2] Linking` is *not* proof either - confirm which sources it
recompiled.

---

## Technique 71: an auto-keypress harness HIDES POST errors - log what you pressed F1 *for*

Every unattended harness here presses F1 on a timer to clear
`ERROR. (RESUME = "F1" KEY)`. That prompt only appears **because POST reported an error**. For
weeks the harness cleared `1801` before anyone read it, and it was found only when the human
watched an un-harnessed boot.

Rules:

- A harness that clears prompts must **log the screen it cleared**, not just clear it.
- The clean (uninstrumented) build has **no `inject_key.txt` hook** - it does not exist in the
  source. Host-side keys need `AttachThreadInput` to the current foreground thread *before*
  `SetForegroundWindow`; the latter alone is refused across processes and the guest never sees the
  key. See `tools/quiet_run.ps1`.
- **`INBRDPC.SYS`'s memory diagnostic is abortable by a keystroke.** A harness that keeps tapping
  reads out a stopped counter - `functional + bad = 128k` at *every* board size - which looks
  exactly like a memory map and is not one. Send keys only until the BIOS prompt clears, then stop.
- When picking a frame from a capture run, take the **last** frame showing the panel, never the one
  with the most ink: the counters tick upward and "most ink" catches a mid-count value that reads
  like a regression. (See Technique 66b.)

---

## Technique 72: one shared read handler cannot serve two windows with different semantics

`inboard386_bios_shadow_read()` served both the low `F0000-FFFFF` BIOS code-fetch window and the
high `0x5F0000` bank-alias off a single `rom_shadow_enabled` flag. They need opposite answers:

| window | shadowing off | why |
|---|---|---|
| low `F0000-FFFFF` | **ROM** | the CPU fetches BIOS code here |
| high `0x5F0000` | **shadow RAM** | not a code-fetch window - it is the card's bank-alias, used to *load* the shadow and probed by the diagnostic |

Writes were never gated, only reads - so the diagnostic wrote its pattern through the alias, read
it straight back, got ROM, and marked the block bad. `INBRDPC.SYS` then rejects the **entire**
extended pool over one bad block: `functional extended memory: 64k` on a 2048k board.

Fix: branch on `addr >= 0x100000` **before** consulting the flag (commit `4b570de`, upstream
[#7765](https://github.com/86Box/86Box/pull/7765)).

The earlier attempt made the window plain RAM in **both** directions - which also clears the
diagnostic, but breaks the code-fetch path and resets the guest. **When one handler serves two
address ranges, ask what each range is FOR before making them agree.**

### Downstream symptoms worth recognising

A starved extended pool shows up far from the driver:

- `ICACHE /S:256` - *"There is not enough free memory in your system"*
- `ILIM386`/386MAX - *"Total available = 0 KB [...] Memory manager NOT installed"*
- Windows 3.0 [Inboard 386] enhanced mode faulting after the splash screen (`WIN386.EXE` has
  nowhere to build page tables)

If a guest memory manager refuses to install, read the INBRDPC panel before suspecting the manager.

## Technique 73: the Mach8 accelerator has no bank concept in 86Box (open)

**Status: hypothesis, blocked on information.** Recorded so it is not re-derived.

Issue #8 — the Graphics Ultra option ROM prints `14207 7B6A 0007  RAM Addressing` in 86Box where
the real card prints `Testing........Ok`. Reproduced on **stock upstream 86Box**, so it is not
this fork's doing.

**What is known.** @TC1995 (86Box's Mach8 maintainer) clarified that the self-test exercises the
**Mach8 accelerator's** memory, not the VGA side: bitblt tests, then a rectangle fill, then a
PIXTRANS read expecting `0xAAAA` / `0x5555` — an alternating pattern, i.e. an address-line test.

Checking `vid_ati_mach8.c` against that: `mach->bank_r` / `mach->bank_w` are computed from regs
`0xB2` / `0xAE` and used in **exactly one place in the file** —

```c
svga->read_bank  = mach->bank_r << 16;
svga->write_bank = mach->bank_w << 16;
```

— the **VGA aperture**. The accelerator path addresses `dev->vram` directly
(`dev->accel.dest + offset & dev->vram_mask`) with **no bank applied**. If the self-test walks
banks, they would all alias in emulation. That is what "RAM Addressing" detects.

**What is NOT known**, and could not be answered from any source checked:

| Question | Status |
|---|---|
| Which register selects the accelerator-side bank | unknown |
| Bank-relative addressing vs a 64 KB window on `dest` | unknown |
| The exact self-test sequence between stages | unknown |
| Meaning of `0007` in the diagnostic | unknown |

**Sources checked, and what they yielded — do not re-check these expecting more:**

- **Wim Osterholt, *XT, AT and PS/2 I/O port addresses*** — documents the 8514/A port block
  (`02E8`…`E2E8`) but at one line per port. `E2E8` is listed **write-only** ("pixel data
  transfer"); the read side the ROM uses is undocumented. **The word "bank" does not appear in
  the file at all.**
- **dosdays, ATI Graphics Ultra** — confirms the dual-memory architecture ("The VGA controller had
  its own memory, completely separate from the Mach8 accelerator's memory") and the BIOS part
  numbers (`113-11504-002`, Aug 1992 — matches our card). **No aperture, banking or self-test
  detail.**
- **ardent-tool 8514/A page** — states plainly that *"IBM never published the hardware register
  information for the 8514/A"*. **Lead not yet followed:**
  [`8514A_Registers.pdf`](https://www.ardent-tool.com/video/8514A_Registers.pdf), from
  *Harnessing the 8514/A*, MIPS, January 1990 — the one primary register reference identified.

**The rule this illustrates:** when a maintainer says "not that one, this one", re-read the
original wording before checking anything. Two wrong turns here — checking whether the memories
were *allocated* separately (they are; the request said "banks", not "size"), then guessing at
`svga->read_bank`/`write_bank` (still the VGA side). Both were answerable from TC1995's own
sentence.

## Technique 74: prove a driver LOADS before measuring what it does

**Cost of not doing this: three discarded probe runs and a shipped patch that does nothing.**

Issue #3. `HSFLOP.PDR` was patched (`maxPhys 0x1000 -> 0xFF`), deployed to the CF, and md5-verified
on the card. The controller was installed (`PNP0700` in `SYSTEM.DAT`). Three attempts to measure
the DMA page register produced nothing and were each written off as "the probe run was invalid".

The probe was fine. **The driver was never loaded.** One grep would have said so:

```bash
grep -ic hsflop /d/BOOTLOG.TXT        # 0
```

### The check, in order

```bash
grep -i "Dynamic load" BOOTLOG.TXT     # what IOS actually loaded
ls WINDOWS/SYSTEM/IOSUBSYS/            # what was available to load
```

Diff the two. Anything present but absent from the log never ran, and **nothing you measure about
it means anything**.

### The specific signature to look for: a real-mode storage stack

```
Dynamic load success C:\WINDOWS\system\IOSUBSYS
mm.pdr
INITCOMPLETESUCCESS = RMM
```

`RMM.PDR` is the **Real Mode Mapper**. If it loads — especially with `ESDI_506.PDR` *not* loading —
Windows is driving storage through **real-mode BIOS**, not 32-bit drivers. On this machine that is
true for the hard disk **and** the floppy.

Consequences, all of which were being missed:

- Every `.PDR`/`.MPD` patch in `IOSUBSYS` is inert. Patch the real-mode path instead.
- A DMA-reach bug still applies, but to the *real-mode* transfer buffer, not the PDR's
  `_PageAllocate`.
- The absence of `IOS.LOG` is **not** reassurance. IOS writes it for failures it considers
  notable; declining to load a driver whose hardware it does not claim is not one.

**@andrew-hoffman predicted this from the symptom alone** before any of it was measured, and named
the cheaper test: *"If Windows is using real mode access for any disk drives there will be an error
message in the Performance tab of the System control panel."* That is a GUI check taking seconds.
Prefer it to reading `BOOTLOG` when the machine is in front of you.

**Generalises to:** any "the fix didn't work" on this project. Before theorising about why a patch
had no effect, prove the patched code executed. `Patched: N>0` says the file changed; `BOOTLOG`
says the file *ran*. They are different claims.

### Technique 73, addendum 2026-08-25 — architecture settled, register names still open

**[PRIMARY] Michal Necasek, OS/2 Museum, *The 8514/A Graphics Accelerator*:**
<https://www.os2museum.com/wp/the-8514a-graphics-accelerator/>

Two facts that change the shape of issue #8:

1. **The 8514/A is not memory-mapped at all.** *"Unlike MDA/CGA/EGA/VGA, the 8514/A was not mapped
   into the host system's memory space at all and the framebuffer could not be accessed directly."*
   VRAM is reachable **only** through I/O, via `PIX_TRANS`. So @TC1995's "Mach8 RAM banks" cannot be
   a VGA-style memory window, and `mach->bank_r`/`bank_w` -> `svga->read_bank`/`write_bank` is
   definitively the wrong layer. **Do not look for an aperture; there isn't one.**
2. **Memory is plane-organised, and the engine processes 4 or 8 bits at a time depending on whether
   512 KB or 1 MB of VRAM is fitted.** 86Box models this (`config1 |= 0x20` at >=1024; `dev->bpp`
   branches in the `PIX_TRANS` macros).

**FREE UNTRIED EXPERIMENT that follows directly:** run the Mach8 at **512 KB** instead of the 1 MB
default. If the self-test passes at one size and fails at the other, the defect is the 4/8-bit width
handling and **no register documentation is needed at all**. Config change only.

**[PRIMARY] Best remaining sources** (Necasek cites them; IBM never published 8514/A register docs):
- **Chips & Technologies 82C480 datasheet, August 1991** — an 8514/A-compatible chip, so a real
  register-level document. Best lead by some distance.
- *Graphics Programming for the 8514/A*, Richter & Smith, M&T Books 1990.

**Observed directly in our own source** (not from any secondary claim): the accelerator path
already uses `mach->accel.dst_ge_offset` and `mach->accel.dst_pitch` in the `PIX_TRANS` read macros.
Whatever the correct addressing turns out to be, it runs through those, not through the VGA banks.

**Open questions for @TC1995 or the 82C480 datasheet** — unchanged, and still the way to settle it:
which register selects the accelerator-side bank; how it combines with the address; the self-test
stage transitions; and what `0007` means in `14207 7B6A 0007`.

## Technique 75: a stock driver's chipset probe is a destructive write on an XT - audit
## fixed-port I/O before installing anything

**CONFIRMED on real hardware 2026-08-28**, root-causing issue #22 (LS-120 install killed keyboard
input). Write-ups: `docs/xt_io_aliasing_gotcha.md` (shareable) and
`docs/ls120_keyboard_root_cause.md` (detail).

### The measurement - this is the load-bearing fact

COMrade (Kevin Moonlight; Win95 port by Ahmad Byagowi), read-only, at the DOS prompt on the 5160.
**This measurement is only possible because that tool exists** - no emulator models the alias:

| port | `0x21` | `0x23` | `0x25` | `0x31` | `0x3F` |
|---|---|---|---|---|---|
| value | `0xAC` | `0xAC` | `0xAC` | `0xAC` | `0xAC` |

### CONFIRMED BY PRIMARY SOURCES 2026-08-29 - this is documented, not a discovery

The measurement stands, but it did not need to be a measurement. Two sources, both from
@andrew-hoffman:

- **IBM PC/XT Technical Reference (6280089, MAR86)** - its own I/O Address Map lists *ranges*:
  8237A `000-01F`, **8259A `020-03F`**, 8253 `040-05F`, 8255 `060-06F`, DMA page `080-09F`.
  Eight 32-byte blocks covering the `000-0FF` system-board reservation.
  <https://archive.org/details/IBMPCXTIBM51555160TechnicalReference6280089MAR86>
- **DubaiXTClone** KiCAD schematics - the I/O decoder's nets are `XA5 XA6 XA7 XA8 XA9` + `~AEN`
  in, `~DMACS ~INTRCS ~T/CCS ~PPICS ~WRTDMAPGREG ~WRTNMIREG` out. **`XA0`-`XA4` never reach it.**
  <https://github.com/spencer-uk/DubaiXTClone/>

Consequence for 86Box: `pic.c`'s `io_sethandler(0x0020, 0x0002, ...)` contradicts IBM's published
map. That makes the upstream fidelity report a documentation citation, not a claim about our board.

Checked and unhelpful for this question: **NuXT** uses the Faraday FE2010A, so the decode is inside
an ASIC - no discrete decoder to read.

**The 8259 answers across the whole `0x20`-`0x3F` block**, `A0` alone selecting command vs data.
`out 23h,al` *is* `out 21h,al`. The other XT blocks alias the same way (8237, PIT, PPI, DMA page).
**The DMA page registers are write-only** - reading returns `0xFF`, so that alias cannot be measured
non-destructively. Do not test it by writing.

### The bug class

AT-era drivers probe for host chipsets by writing a known value to a config port pair and reading
it back. On an XT the alias returns what was written, so **the probe always succeeds**, the driver
concludes a chipset is present, and its configuration writes reprogram the interrupt controller.

`SD120PPD.MPD` does this three separate ways:

- **`0x22`/`0x23`** - config writes leaving the mask at `0x06` (IRQ 1 + IRQ 2 masked), no restore.
  `push eax`/`pop eax` preserves the *register*, not the *port*.
- **`0x24`/`0x25`** - a second pair; `mov al,61h / out 24h / in 25h / or al,01h / out 25h` masks
  **IRQ 0, the timer**. Another site ORs `0x08` (IRQ 3).
- **`0x94`** - PS/2 system-board setup register, written `0x7F` then `0xFF`; on an XT that is inside
  the DMA page block.

**Diagnostic signature: one interrupt-driven device dies and the others do not.** Keyboard gone,
serial mouse fine, no error anywhere. Read the 8259 mask before touching the driver stack.

### Three traps that cost time here

1. **A raw byte scan is not evidence.** `E4`-`E7` occur constantly in data and mid-instruction. The
   first scan reported 283 candidates; 29 were real. Confirm each by its idiom (`cli`, `mov al,imm8`,
   `eb 00` I/O delays, `push`/`pop`).
2. **Do not only look for `E6`.** 19 of the writes were **word-width** `E7` (`66 e7 22` =
   `out 22h,ax`), which on an 8-bit bus splits into two byte writes and hits *both* registers of the
   pair. Worse, not lesser.
3. **86Box cannot reproduce any of this.** `src/pic.c` maps the XT PIC as
   `io_sethandler(0x0020, 0x0002, ...)` - two ports, no alias; only `pic_init_pcjr()` maps eight. A
   clean emulated run proves nothing. Inverts this project's usual "test in emulation first" rule,
   and is itself a fidelity gap worth reporting upstream - but measure on real hardware first.

### The tools

- **`dist/post-install-fixes/scripts/xt_port_audit.py`** - scan any `.MPD`/`.VXD`/`.PDR`/`.SYS` for
  fixed-port writes landing in the XT device blocks. Confidence-scored. Run it **before** installing
  anything. Cannot see `DX`-addressed I/O; nothing static can.
- **`dist/post-install-fixes/scripts/patch_sd120ppd_chipset.py`** - NOPs all 98 offending writes
  across `0x22`/`0x23`/`0x24`/`0x25`/`0x94`, byte and word forms. Leaves reads (harmless, and
  detection then finds nothing - what `/ni` does in the DOS build). Leaves `out 21h` alone: those
  are paired save/restore and already neutral.

### Deploying to the CF: two traps that both produce a SILENT no-op

**2026-08-29. Between them these voided a real test result** - a "v4 didn't fix it" was reported to
the owner and written up, when the card still held v3. Check both before believing any negative.

**1. A `.BAT` written from bash is LF, and `COMMAND.COM` cannot parse it.** The symptom is the
batch printing `OFF` (from `@ECHO OFF`) and then doing nothing. `REGEDIT` tolerates LF, so a `.REG`
written the same way imports fine - **do not infer one from the other.** The repo's
`.gitattributes` already forces CRLF for `*.BAT` (Andrew's suggestion, issue #3); writing straight
to the card bypasses it entirely. Convert explicitly:

```python
raw = open(p,'rb').read()
if b'
' not in raw:
    open(p,'wb').write(raw.replace(b'
', b'
'))
```

**2. A driver in `IOSUBSYS` is open and locked while Windows is running.** `COPY` over a loaded
`.MPD`/`.PDR`/`.VXD` fails with a sharing violation, and a batch window closes before anyone reads
the error. Two routes that work:

- **from the host**, CF in the card reader - the reliable one, and it lets you verify the md5 in
  the same breath;
- **from real-mode DOS** - `F8` -> *Command prompt only*. On this machine that is available even
  when the fault under investigation has killed the keyboard under Windows, because the keyboard
  works until the miniport loads.

**The rule that catches both:** after any deployment, `md5sum` the file *in its destination* and
compare against the artefact you meant to ship. Not the staging copy - the destination. This is
Technique 74 applied to your own tooling, and the tooling is exactly where it is easiest to skip.

### Always round-trip a binary patch before deploying it

`--revert` must reproduce the original md5 **exactly**. Two attempts here did not, and both bugs
would have been invisible on inspection: the site map recorded the offset but not the original
opcode (so byte vs word forms were guessed), and then the revert restored the opcode byte while
leaving the port byte as `0x90`. Record every byte you change, and prove the round-trip.

### Read the vendor's README before disassembling the vendor's binary

**2026-08-29, and it cost two patch rounds.** The Imation package ships a 166-line `README.TXT`.
It had been on the CF at `D:\SD120PPD\README.TXT` since 2026-08-23 - **six days before anyone
opened it** - and the installer drops a byte-identical copy into
`C:\Program Files\Imation\SD120PPD\`. In that time this project disassembled the miniport three
times, wrote two binary patches, and deployed both to real hardware.

The README documents the supported way to do what the patches were trying to force:

> On machines like the NEC 9800 series, the MPD requires to be explicitly supplied with the parallel
> port IRQ and port base values. In the Device Manager [...] select the Settings tab, and type the
> port base and IRQ values as follows: `PORT=0xYYY IRQ=Z`. The 0x prefix is mandatory.

It also documents how to stop the driver loading at all (Device Manager -> Properties -> uncheck
**Original Configuration [Current]** -> reboot, red X appears) - the exact bisection test that was
otherwise going to be improvised.

**Two conclusions I had already published were wrong because of this**, both stated as fact:
`[DriverSettings] Flags=""` dismissed as dead boilerplate, and "the miniport binary contains no
switch-parsing strings at all". The second came from grepping for `/ni`-style switch text; the real
format is `PORT=`/`IRQ=`, the strings `'port'` and `'irq'` are right there at `0x010674`/`0x0106b4`,
and the device node already carried `AdapterSettings = " /W95"` put there by the installer.

**The rule:** a vendor `README.TXT`, `.HLP` or `.DOC` shipped alongside a driver is a **primary
source about that driver**, in the same category as `BOOTLOG.TXT` under Technique 55. Read it before
any static analysis. Grepping a binary for the strings you *expect* is not a substitute - it only
finds the mechanism you already guessed at, and a confident negative from that search is worse than
no search, because it closes the question.

Corollary that also held here: check whether the package you are about to reverse-engineer is
**already staged somewhere on the machine** from an earlier session. It was.

### ⛔ `/ni` IS NOT THE ONLY PROBE SUPPRESSOR - the EPP check kills the keyboard too

**Measured 2026-09-19, by doing it.** `SD120PPD.SYS`'s documented switches are
a FAMILY of probe suppressors, and removing any one of them re-opens this
bug class:

| switch | help text |
|---|---|
| `/ni` | Skip chipset initialization |
| **`/de`** | **Disable Epp check** |
| **`/db`** | **Disables Eppbios check** |
| `/sf` | Skips fast mode detection |
| `/dp` `/fp` | PS/2 DMA arbitration (writes `0x94`, inside the XT DMA page block) |

The owner's working line carries **all** of them. To test whether EPP was
viable on this machine, `/de /db /sf` were removed and `/ni` kept - on the
reasoning that `/ni` covered the destructive-probe hazard. **It does not.**
The boot produced `No Devices connected. Driver not installed` *and killed
keyboard input*, which is technique 75's exact signature.

The tell was available and missed: the same binary ships `/fe` (force 386sl
EPP initialization) and `/fev` (force VLSI chipset EPP initialization). A
driver that offers to *force* chipset-specific EPP init is one whose EPP
**detection** pokes chipset registers on its own account, separately from the
init `/ni` suppresses.

**Rules:**

- **Treat every `/d*` and `/skip*` switch in a vendor driver as load-bearing
  until proven otherwise**, not just the one whose help text mentions the
  hazard you already know about.
- **Technique 58's question, answered for this line:** `/de` and `/db` are
  NECESSARY, not inherited. The vendor's auto-detect cannot safely run here.
- **Consequence for #22: EPP IS CLOSED as a direction.** Not on theory - the
  one implementation known to work on this machine refuses EPP, and its
  detection path is actively destructive on this bus. Do not re-propose it
  without new evidence about the *hardware*, not the driver.
- **Recovery, when a CONFIG.SYS line kills the keyboard:** the keyboard works
  until the driver loads, so **F8 -> Step-by-step confirmation -> decline that
  line** still works. Safe Mode does not (it drops `INBRDPC.SYS`). Fastest of
  all is the card in a reader and the file restored from a capture taken
  BEFORE the edit - which is why one is taken before every edit.

### And check the DOS driver for switches first

A DOS driver often has a documented escape the Windows driver lacks. `SD120PPD.SYS` carries its own
help text in its strings: `/ni` "Skip chipset initialization", `/de`, `/db`, `/sf`, `/dp`, `/fp` -
all in use on this machine. The miniport exposes none of them, no `AdapterSettings`, nothing. Pull
the strings from the DOS binary: it documents which probes are optional and what safe looks like.

## Technique 76: two diagnostic routes that do not exist on this machine - stop proposing them

Both were proposed on 2026-08-28 and both are dead ends. They look obvious, which is why they keep
coming back.

**1. Safe Mode is unavailable.** Windows 95 Safe Mode skips `CONFIG.SYS`, so `INBRDPC.SYS` never
loads and the Inboard card is not initialised. `CLAUDE.md` already says never to treat
`INBRDPC.SYS` as an optional test variable; **Safe Mode is that rule in disguise.** So the standard
"boot clean and bisect" move is not available here.

*What works instead:* **F8 -> Step-by-step confirmation.** It walks `CONFIG.SYS` line by line, so
`INBRDPC.SYS` can be accepted and everything else declined. It only bisects the DOS side, so it is
useless for a Windows-side fault - but it is the one bisection route that exists.

**2. COMrade and the mouse compete for the serial port.** Running COMrade means the serial mouse is
disconnected. So under Windows you have **either input or introspection, never both**:

- Keyboard broken + COMrade attached = no way to drive the GUI at all.
- Keyboard broken + mouse attached = can drive Device Manager, but cannot read a port.

This is why "just launch `COMR95.EXE` with the mouse and read the PIC mask" is not a plan. Any
Windows-side measurement has to be arranged **before** the fault is triggered, or captured to a file
that can be read later from DOS.

**Consequence for planning:** on this machine, a Windows-side fault that costs you keyboard input is
close to undiagnosable in place. Get the evidence written to disk during the failing boot - `IOS.LOG`
and `BOOTLOG.TXT` survive a reboot and can be read from DOS afterwards - or accept that reverting to
a known-good image is cheaper than diagnosing. That is a legitimate outcome, not a failure.

**And bisect installs.** The 2026-08-28 keyboard loss was unattributable because DirectX 7.0a,
WinZip, InfoPro, SIV and the LS-120 driver all went on between working boots. One install, one boot.
## Technique 77: when a bisect proves WHICH component, stop patching and cost the target

**2026-08-29, issue #22. Six binary patches, six nulls, on a convenience feature.** The record is
worth keeping because every individual step was defensible and the sequence as a whole was not.

### The one test that worked, and why it took all day to reach

The decisive bisect was **renaming the driver out of `IOSUBSYS`**. `SD120PPD.MPD` -> `SD120PPD.MP_`,
nothing else touched: keyboard returned instantly, drive gone. Device node, registry, `Program
Files` payload and IOS binding all exonerated in one boot, with a one-character rename and no
reinstall.

It took all day because the two *obvious* routes were both blocked - Device Manager had no "Original
Configuration [Current]" checkbox for this device, and *Remove* costs a reinstall. **A file rename
from the card reader was the third route and nobody thought of it.** When the GUI will not let you
disable a component, take its file away instead.

### What six patches bought, and what they cost

Eliminated by measurement, which is real value: chipset/PIC config writes; PS/2 DMA arbitration at
`0x94`; a **Micro Channel double-registration** (`DriverEntry` calls `ScsiPortInitialize` twice, the
second with `AdapterInterfaceType=3` on a machine with no MCA bus); SCSIPORT **polling**;
`AdapterSettings` (`HwFindAdapter` hardcodes and probes all three LPT bases, so `PORT=` is a hint,
not an override); VMM32/VKD replacement; registry changes; IRQ conflicts; and a second VxD that
ships 27 destructive-write candidates and **never loads**.

The cost was a day on a parallel-port floppy that already worked under DOS. **Both the owner and
@andrew-hoffman independently asked "why so much focus on this driver" within an hour of each
other.** They were right. The rule that was missing:

> **Once a bisect tells you WHICH component is at fault, price the component before hunting the
> mechanism inside it.** "We know exactly where the bug is" is the moment to ask whether the fix is
> worth having - not a licence to keep going. A confirmed cause on a low-value target is a good
> place to stop.

### Amendment: "cost the target" is not "stop at the feature's value"

The rule above is about **making the choice explicitly**, not about always stopping. The project
owner's own framing, on [#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22#issuecomment-5464167418),
and it is the better statement of it:

> It's not explicitly about getting the ls120 working. I know it does and DOS real mode driver is
> sufficient [...] But understanding why it broke, this can lead to better understanding break
> points, weak areas in the build and things that could bite us with other driver attempts [...]
> if I can build a none real mode driver later using the compare between the driver and knowing the
> differences I have potentially the capability to fix it properly.

So a low-value **feature** can still be a high-value **probe**. The LS-120 hunt produced the DX-addressed
I/O gap in our own audit tool, the CREG checksum rule, two silent deployment traps, the vendor-README
rule, and the proof that polling is not what kills the keyboard - which is what de-risked `T130.MPD`
for #19. None of that came from the feature.

#### The receipt, 2026-08-30 - one day later, on a different driver

The paragraph above was a claim when it was written. It is now evidenced. Phase 0 of the XT-IDE
port driver (#21) reached "IOS loads and calls our code on real hardware" in a single session, and
almost every step that went right came out of the LS-120 diversion:

| from #22 | used in #21, one day later |
|---|---|
| Renaming `SD120PPD.MPD` to `.MP_` | The free A/B that proved **IOS binds port drivers to device nodes, not by scanning `IOSUBSYS`**. `SCSIPORT` left the `INITCOMPLETE` list when its miniport did. This killed a null result that would otherwise have looked like "our driver does not load" |
| IRQ 1 lost to a driver that had no business touching it | Why the DDK sample's `Port_Set_IRQ_Handler` was **removed before the file went near the machine** - on a devnode with no IRQ it registers zero, i.e. the system timer |
| The LS-120's `OEM0.INF` as a binding pattern | Copying it was **wrong** (SCSIAdapter is for `.MPD` miniports under SCSIPORT) - but having it to compare against `MSHDC.INF` is what got the class right, `hdc`, before install rather than after |
| `AdapterSettings` on the LS-120 node | One of the two precedents for making the new driver's **transport selectable by registry override** instead of hardcoded |
| Technique 75, port aliasing | Why the COMrade pass stayed **read-only**, and why re-measuring the `0x21`/`0x23`/`0x25` alias was worth doing |
| md5 at the destination; CRLF on `.INF`/`.BAT` | Both applied to tonight's deployment. The md5 check is what proved the INF's own `CopyFiles` installed the driver rather than an earlier hand-drop |
| "Polling is not what kills the keyboard" | De-risked `T130.MPD` (#19) *and* the XT-IDE driver, which must poll - the card is jumpered without an interrupt |

**The lesson to carry forward is not "always keep digging".** It is that the owner named the switch
out loud - *this is a probe, I am buying knowledge* - and that made a day on a parallel-port floppy
a deliberate purchase rather than a sunk cost. Name which one you are doing, and a diversion can be
the cheapest infrastructure you ever build.

**What the rule actually asks for:** say out loud which one you are doing. *"This is a probe, I expect
no fix, I am buying knowledge"* is a legitimate answer and changes nothing about the work. What is not
legitimate is drifting into a sixth patch while implicitly believing you are still chasing a fix. The
failure on 2026-08-29 was not the investigating - it was never naming the switch.

Corollary the owner also makes, and it is right: **real hardware yields data the emulator structurally
cannot.** This exact bug is invisible in 86Box because `kbc_xt.c` auto-clears the XT keyboard latch
after ~50 ticks when nothing acknowledges it (see Technique 37) - real XT hardware has no such escape.
A session that only ran in emulation would have concluded there was no bug at all.

### Measure whether a patch changed anything, not just whether it deployed

A logged boot (`F8` -> Logged) gives per-driver init cost straight from `BOOTLOG.TXT` timestamps:

```
Initing hsflop.pdr    -> Init Success     7 ticks
Initing sd120ppd.mpd  -> Init Success   895 ticks     (whole Windows load ~1790)
```

That one driver was **half the Windows load**. The final patch aimed at exactly that, and re-measuring
gave **896 ticks** - verifiably deployed, and inert. Without the re-measurement it would have been
filed as "tried it, did not help", implying the theory was tested. It was not; the patch never
altered the behaviour it targeted. **Diff the measurement across the patch, not just the md5.**

### Cheap eliminations that should come first next time

All of these are minutes, need no patch, and each killed a live theory:

- **Diff the config files against a known-good image.** `CONFIG.SYS`/`AUTOEXEC.BAT`/`SYSTEM.INI`/
  `WIN.INI` came back identical bar two REM'd lines, collapsing the problem to one variable.
- **String-diff `SYSTEM.DAT` against the same image.** 70 additions, none keyboard-related - killed
  every "the installer changed something else" theory at once.
- **md5 `VMM32.VXD` against the pre-install image.** Killed the best-fitting theory of the day (a
  recombine replacing our custom `VKD.VXD`) in two minutes.
- **Read the Device Manager IRQ list.** Free, and it showed IRQ 1 correctly held with no conflict.


---

## Technique 78: time the failure before explaining it, and re-read every port address after a call

Phase 1 of the XT-IDE port driver (issue #21) returned `Init Failure port.pdr` on the real 5160.
Three causes were written down in advance, each with its own check. **The bootlog settled it before
the machine was touched again**, and the answer was none of the three.

### The measurement that did it

```
[00109829] Initing port.pdr
[0010982B] Init Failure port.pdr      <- 2 ticks
```

The driver's status polls are `XT_SPIN = 400000` iterations of `in al,dx`. On a 4.77 MHz 8-bit bus
that is roughly 0.6 s. **⚠ MEASURED 2026-09-10 and that figure is wrong - it is 2.2 s.** See
technique 109: one 8-bit I/O cycle on this machine costs **5.55 us**, not the ~1 us assumed here
and everywhere else in this file. The conclusion below is unaffected, and in fact strengthened -
a single timeout costs even more than claimed, so "the whole failure cost two ticks" rules out a
spin loop by an even wider margin. The same log calibrates a tick: `sd120ppd.mpd` took 895 ticks and was half the
Windows load (~1790 ticks total). **One timeout would have cost tens of ticks; the whole failure cost
two.** No spin loop ran. That eliminates "the drive never went ready" outright, and it also
eliminates every explanation in which the code reached a transfer.

Cost a loop in ticks before accepting a timeout as the story. It is arithmetic, not machine time.

### The actual bug: EDX survived a call it was documented not to survive

```asm
	movzx	edx, bx
	add	edx, XT_DRVHD		; edx = base+6, Drive/Head
	out	dx, al			; select master

	call	XTIDE_WaitNotBusy	; "Uses: EAX, ECX, EDX"
	jc	xti_fail

	in	al, dx			; <-- reads base+0Eh. Alternate status.
	test	al, 10h			; "DEV bit as selected?"
	jnz	xti_fail
```

`XTIDE_WaitNotBusy` returns with `EDX = base + XT_ALTSTAT`. The read-back sampled alternate status,
**measured at `50h` the day before**. `50h XOR A0h = F0h`, bit 4 set, fail - on both transports, in
microseconds.

What made it survive review is that the wrong port returns a *plausible* value: **DSC in alternate
status occupies the same bit as DEV in Drive/Head.** A garbage read would have been obvious. A
neighbouring register that happens to alias the exact bit under test is not.

- A helper's "Uses:" line is a contract you have to honour at every call site, not documentation.
- Reload the port address after any call, even one that looks like it only reads a status bit.
- When a bit test fails, print the whole byte before theorising. `50h` names its own port.

### A reference driver proves the part it proves, and no more

`drivers/xtide_cdrom/xtidecd.asm` (OBattler's XT-IDE port, via @andrew-hoffman) gave three things:

| what | verdict |
|---|---|
| Port map `dw 320h..327h, 32eh` - alt status at **base+0Eh** | Confirms ours. Use it. |
| Write order: `+8` (high) before `+0` (low, commits the word) | Confirms ours. Phase 2 depends on it. |
| `ATARepInswXT` / `ATARepOutswXT` - the transfer loops | **Broken. Do not copy.** |

The read loop does `in al,dx` / `add dx,8` / `mov es:[di+1],al` - it advances DX to the high latch and
never issues the second `in`, so every high byte is a copy of the low. The write loop has the mirror
bug (`mov ds:[si+1],al` stores instead of loads). That is the byte-duplication signature, and it is
why the shipped binary is the broken one.

A source can be authoritative about a register map and wrong about the code around it. Say which half
you are relying on.

### Corollary: a check whose only outcome is a silent failure costs information

The Drive/Head read-back exists to tell an absent slave from one that mirrors the master. Applied to
the master, in a phase with no readback channel, it could only ever turn a working probe into an
unexplained `Init Failure`. It is now slave-only. **Before adding a test to code you cannot instrument,
ask what you will do with a failure you cannot see.**

## Technique 80: after TWO failed fix-and-run cycles, stop fixing and start bisecting

2026-09-01, phase 2c of the XT-IDE port driver. A Windows protection error the moment the driver
claimed a device. It took **six emulator runs**, of which one was a bisect and five were guesses.
The one bisect - build the same driver claiming nothing - answered the question the five guesses
were groping at, in a single run.

Each run here costs six minutes and a boot. A guess tests one hypothesis out of an unknown number.
A bisect halves the space whatever the answer is. **The moment a second fix-and-run fails, the
next run must be a bisect, not a third fix.** Write the switch that makes bisecting cheap - here it
was `build.ps1 -ClaimMask`, one integer - *before* you need it.

### The four things that were guessed at, and what each actually needed

| guess | what would have settled it, first time |
|---|---|
| INF rejected: line endings, then the install path | diffing against `MSHDC.INF` in the same install |
| protection error: stack args, sample's `mov esi,edi` | a claim-nothing bisect |
| DCB fields to fill at inquiry | `NEW95DOC/STORAGE.DOC`, which documents it in one paragraph |
| offsets of `DCB_apparent_*` | reading `dcb.inc` - they are in a **different structure** |

Three of those four are "read the thing that already exists". The DDK ships design guides
(`DOCS/DESGUIDE/`, `NEW95DOC/`) and a second sample (`BLOCK/SAMPLES/MINIPORT`) that went unopened
for a whole session. This is Technique 75's vendor-README rule again, one level up: **the DDK's own
documentation is a primary source about the DDK's own sample.**

### Two structures with a shared prefix will silently accept each other's offsets

`dcb.inc` defines `DCB_COMMON`, `DCB_BLOCKDEV` and `DCB`. `DCB_apparent_sector_cnt` belongs to
`DCB_BLOCKDEV` - the Int13h/BlockDev view - and `DCB_actual_sector_cnt` to `DCB`. MASM resolves
`[esi].DCB_apparent_sector_cnt` against whichever structure declared that name, applies it to
whatever `ESI` holds, and assembles cleanly. The write lands on `DCB_bus_type` / `DCB_scsi_*` /
`DCB_inquiry_flags` and the machine dies later, somewhere else.

`DCB_apparent_blk_shift` is safe only by luck: it is in `DCB_COMMON`, which is the first field of
`DCB`, so its offset happens to be right.

**Before writing any field of a DDK structure through a pointer, confirm which STRUC declares that
field.** `grep -n "STRUC|ENDS|<field>" the .inc` is one command and it is not optional.

### And do not hand-write stack-offset arithmetic

The same session wrote `push ebx / push edi / push eax` then read the pushed value back as
`[esp+8]` - which is the saved `EBX`. It then used it as an array index and copied from the
resulting wild pointer. That code existed *specifically* to avoid a register-clobber bug class
(technique 78), and introduced a worse one.

If a value is still live in a register, use the register. If it is not, spill it to a **named
module variable**, not to the stack. This file already holds every port address in its own
variable for exactly this reason; the rule applies to arguments too.

## Technique 79: a write/read-back self-test verifies the TRANSPORT, not the ADDRESS - check the
## disk from outside, for the exact pattern at the exact block on the exact device

Phase 2b of the XT-IDE port driver (#21) wrote a known pattern to LBA 100, read it back, compared
512 bytes, and reported success. The pattern had gone to **the boot disk**, not the scratch disk it
was aimed at.

`XTIDE_ProgramTaskfile` built Drive/Head from `DRVHD_LBA` (`0E0h`), which has the DEV bit **clear**.
`XTIDE_TryIdentify` had selected the slave; the taskfile programmer silently re-selected the
master. Both halves of the round trip went to the same wrong drive, so the comparison passed.

**A round trip cannot detect a wrong address, because the error is applied twice and cancels.** It
also cannot detect a wrong *device*, a wrong *partition offset*, or an off-by-N in a block
translation. What it does prove is the data path: bit order, latch order, transfer length.

The check that works costs one command and needs no guest cooperation:

```bash
python -c "
exp = <the pattern>
for name in ('scratch.img','boot.img'):
    d = open(name,'rb').read()
    i = d.find(exp)
    print(name, ('LBA %d' % (i//512)) if i>=0 else 'not present')"
```

Two images, not one - *absence* from the disk you did not mean to touch is half the result.

**Corollary for any self-test in this project**: state what the test cannot see, in the comment,
next to the test. The write self-test's own comment correctly claimed it would catch a high/low
latch swap - and it does, because the read path is separate code making a different mistake. It
said nothing about addressing, which is where the bug was.

**And keep the rollback.** `tools/pdr_loadtest.ps1 -Restore` copies the image back from
`xtide_base.img` before every run, so a driver that writes to the wrong disk costs one file copy
rather than a Windows reinstall. Build that before the first run that writes, not after.

### Technique 78, addendum 2026-08-31 — two registers that must alias, disagreeing, kills a map

The DOS probe (`docs/archive/xtide_pdr_retired/source/tools/XTPROBE.BAS`) died on an unrelated QBASIC bug, but its first
line had already invalidated the driver:

```
taskfile sweep +1=0 +2=0 +3=0 +4=0 +5=0 +6=92 +7=92 +8=8F +9=8F +A=1 +B=1 +C=E0 +D=E0 +E=50 +F=50
```

Under the map the driver was written to, `+07` is **Status** and `+0E` is **Alternate Status**. Those
are the same register in every ATA device. They read `92h` and `50h`. **One contradiction, and the
whole map is wrong** - no further measurement needed to know that, whatever the truth turns out to be.

Look for a pair of addresses your map claims must agree, and read both. It is one `in` each, and it
falsifies an entire assumption rather than one register.

The pairing `(6,7) (8,9) (A,B) (C,D) (E,F)` and the sane values on a two-byte stride - `+0E=50h` is
`DRDY|DSC`, `+0C=E0h` is `LBA|master`, `+06/+08/+0A` are a plausible boot LBA - say A0 is not decoded.
**Inference, not yet measurement.** v2 of the probe settles it by writing distinct values to `+02..+05`
and reading the window back, which residue cannot fake.

### The crash site was the diagnosis

QBASIC raised `Overflow` on `FOR t = 1 TO 60000` - `DEFINT A-Z` had made the counter a 32767-max
integer. But the loop only ran to exhaustion **because the IDENTIFY opcode had gone to the sector
number register and been ignored**. A trivial language bug and the real fault surfaced at the same
line. Read where a crash happened before fixing why.

## Technique 81: when a DDK sample misbehaves, diff it against a driver that WORKS before
## theorising about the packet you are handing the OS

2026-09-01. Phase 2c of the XT-IDE port driver (#21) threw a Windows protection error the moment
it claimed a unit. A handover listed five suspects inside the ISP calldown-insert packet, ranked,
with the "most likely single cause and the cheapest to fix" first. **All five were wrong, and the
top one was wrong on a checkable fact** - it claimed the sample filled "only five fields" of
`ISP_calldown_insert` and left the rest as stack garbage. It fills all seven.

The whole space was closed by reading `zikolas/cfu1-win9x`'s `ios_config_dcb` - a **working**
Win9x IOS port driver doing the same `ISP_INSERT_CALLDOWN` - and comparing member by member.
Every value matched. That took minutes and would have cost five emulator runs to establish by
bisection.

The two real bugs were both visible in the same diff, as things the reference does and the sample
does not:

1. **The sample's request routine destroys the callee-saved registers its own header promises to
   preserve.** `Port_request`: *"Destroys: C call compatible, can only destroy eax, ecx, edx"* -
   and it clobbers EBX, ESI and EDI. `CFU1_IosReq` pushes and pops all of them. Harmless in a
   skeleton that is never called; a protection error the first time the OS calls it.
2. **It splices itself into every DCB the OS broadcasts**, with a header claiming it *"examines a
   DCB to determine if we want to work with this device"* and no examination anywhere in the body.
   The reference keeps a table of the DCBs it claimed and refuses a second insert on one, with a
   comment saying re-broadcasts loop back.

**The rules:**

- **A vendor sample is a skeleton, not a driver.** Its unexercised paths have never run, so its
  bugs are exactly the ones that surface the moment you make it do real work. Treat every comment
  in it as a specification the code may not meet - both bugs here are the header comment and the
  body disagreeing, in plain sight.
- **A working third-party implementation outranks the vendor sample and the vendor docs as
  evidence**, because it has been executed. Find one before designing an experiment.
- **A ranked suspect list from a previous session is a hypothesis, not a finding** (Technique 7).
  Check the cheapest falsifiable claim in it first - here, "only five fields are set" was
  refutable by counting `mov` instructions.
- **Read what a bisect actually isolates.** `-NoIo` was recorded as exonerating "the transport and
  the request path". It stubbed only the transport; the handler still walked the IOP and unwound
  the callback stack - which is where bug 1 lives. A bisect switch's scope belongs in the same
  note as its result.

### Technique 81, CORRECTION 2026-09-01 - the fix above was never exercised

**The claim "the protection error is fixed" was wrong, and the way it was wrong is the lesson.**

Both bugs in Technique 81 are real. But the clean boot that "confirmed" them came from a build in
which a *second* bug - introduced in the same commit - stopped the code path running at all. The
new `XTIDE_WantDcb` guard identified "our" DCB by comparing the pointer against the one seen at
`AEP_DEVICE_INQUIRY`. `NEW95DOC/STORAGE.DOC` says the IOS "creates a real DCB and fills it with
information supplied by the driver" once config completes - so the config-time DCB is a different
object at a different address, and the guard declined our own device every time.

The calldown was therefore never inserted. That build was, functionally, the `-NoCalldown` bisect
which was **already known** to boot clean. `Init Success` plus a desktop proved nothing new, and
was reported as a fix.

With the guard corrected to test `DCB_unit_on_ctl` instead of the pointer, the insert succeeds
(`ISP_result 0`) and the Windows protection error returns.

**The rule: a green result is only evidence if the thing you changed actually ran.** Technique 74
says prove a driver LOADS before measuring what it does; this is the same rule one level down -
**prove the specific code path executed before crediting a fix with the outcome.** The tell was
available and ignored: the passing run's tick count (523) was *identical* to the `-NoCalldown`
run's. Two builds that are supposed to differ, agreeing to the tick, is a warning, not a
reassurance.

**Corollary on guard clauses.** A guard added to make code safer is itself a new failure mode, and
its failures are silent by construction - it does nothing, quietly, which is indistinguishable
from having nothing to do. Any guard that can reject work needs a counter for how often it
rejected, wired at the same time as the guard. Here that was five minutes of work and it is what
eventually produced `cfg=1 claimed=0` and named the bug in one line.

### The measurement channel that settled it - build this FIRST, not third

A driver with no debug output can still report to the host: **have it write a marker sector to a
scratch disk, and read it from outside the guest** (technique 79's discipline, used for
instrumentation rather than verification). `-ReqMarker` in `docs/archive/xtide_pdr_retired/source/build.ps1`, read back
by `tools/pdr_reqmarker.py`. One 512-byte sector on the claimed unit carries a counter per stage:

```
AEP_CONFIG_DCB calls   1     <- IOS offered us a DCB
...claimed by us       1     <- our guard accepted it
ISP_result of insert   0     <- IOS accepted the calldown
Port_request entries   0     <- the calldown was never called
XTIDE_StartRequest     0     <- ...so nothing reached the transport
```

Five stages, one boot. The first attempt instrumented only the last stage, got a null, and cost
two further runs to find out the null was three stages upstream. **Counters at every stage of the
path cost the same single run as a counter at the end of it.** Write the whole ladder first.

Two mechanics worth copying:

- **Address the marker at the unit YOU claimed, never at the unit named in the DCB you are
  inspecting.** A DCB you are about to decline belongs to someone else, and its `DCB_unit_on_ctl`
  will aim the write at their disk - which on this machine is the boot volume.
- **Clear the marker sector from the host before every run, and check every image afterwards, not
  just the one you aimed at.** Nothing in the harness resets a scratch disk, so a stale marker
  reads exactly like a fresh success (technique 23's stale-log trap, in a new place).

### Geometry belongs in AEP_CONFIG_DCB - and that is a separate change from the one above

`STORAGE.DOC`: the driver processes `AEP_CONFIG_DCB` "by setting the various members of the DCB
structure to values specifying geometry information, such as cylinder count and sector count".
Inquiry sets `DCB_product_id`, `DCB_vendor_id`, `DCB_rev_level` and nothing else. Written at
inquiry, geometry describes a DCB the IOS then replaces, so the disk TSD sees a zero-length device
and declines it - zikolas/cfu1-win9x carries a comment saying exactly that, from having hit it.
Moved to `XTIDE_ConfigDcb`. **It was not the blocker**, and was shipped in the same run as the
guard fix, so it has no independent evidence behind it yet - recorded as documented-correct, not
as measured.

## Technique 82: a macro-built stack frame can be silently omitted - check the LISTING, because
## the source looks correct either way

The Windows protection error that cost 2026-09-01 was this, in Microsoft's own DDK port-driver
sample:

```asm
BeginProc	Port_request
ArgVar	IOP_ptr
	EnterProc
        mov     ebx, IOP_Ptr         ; point to the iop.
```

That is textbook, and it is broken. `VMM.INC`'s `EnterProc` only emits `push ebp / mov ebp,esp`
when `??_pf_ArgsUsed` is **already** set - and that flag is set by *referencing* an ArgVar, which
happens on the next line, after the macro has expanded. Outside a `DEBUG` build the prologue is
therefore never emitted, and `IOP_Ptr` resolves to `[ebp+8]` against **whatever EBP the caller left
in the register**.

The listing says it in one line:

```
Port_request proc near
        EnterProc                        <- no bytes emitted
00000003  8B 5D 08    mov ebx, IOP_Ptr   <- mov ebx,[ebp+8]
```

Offset 3, and the only three bytes before it were this project's own `push ebx/esi/edi`. **A
prologue that is not there occupies no bytes, so its absence is invisible in the source and obvious
in the listing.** `ML -Fl<file>` costs one command and no machine time.

Downstream, the garbage pointer read as an IOP gave `IOP_callback_ptr = 0`, and the sample's
completion path does `sub eax, size IOP_CallBack_Entry` then `call dword ptr [eax]` - a call
through `[0FFFFFFF8h]`. That is the protection error, four layers from its cause.

**Rules:**

- **Read the listing for any routine an external caller enters.** Not the source. Prologue and
  epilogue are macro-generated in this codebase and both can vanish on a build-flag condition you
  did not know existed.
- **Prefer an explicit `[esp+N]` load over a macro ArgVar** in a routine called by the OS. It cannot
  be silently rewritten by a macro's internal state, and the offset is checkable by counting pushes.
- **The same sample uses `BeginProc ..., esp` for the routine that IS called** (`Port_Async_Request`)
  and the EBP form for the one that never was. Where a sample uses two conventions for the same job,
  the one on the exercised path is the one that works.
- **Near-null does not fault in Win95 ring 0.** Linear page 0 is the V86 low-memory mapping, so
  `mov edi,[edi.DCB_cd_ddb]` through a NULL pointer quietly returns BDA bytes instead of trapping.
  Do not expect a null dereference to announce itself; the fault surfaces later, somewhere else.

### The instrumentation lesson underneath it - dump raw bytes before interpreting them

Four runs were spent reading fields *through* the assumption that the pointer was an IOP:
`IOP_physical_dcb` said one thing, `IOP_calldown_ptr` said zero, `DCB_unit_on_ctl` said 0. Every one
of those was fiction, and each looked plausible enough to build a theory on. What ended it was
copying the first 32 bytes verbatim and printing them:

```
+00 IOP_physical      59504C52      <- 1.5 GB "physical address" on a 16 MB machine
+10 IOP_calldown_ptr  00000000
+14 IOP_callback_ptr  00000000
```

`+00` cannot be a physical address on this machine, so the structure is not an IOP, so **no field
read from it means anything**. One dump, one glance, question closed.

**When a structure's fields disagree with each other, stop reading fields and dump the bytes.** A
field read through a wrong base is not a wrong value, it is not a value at all - and a plausible
wrong value is far more expensive than an obviously wrong one, because it survives review.

## Technique 83: a dynamically registered IOS driver gets its own config pass and NOTHING else

2026-09-01, and it explains three separate dead ends at once. A Win9x port driver that must set
`DRP_FC_DYNALOAD` to load at all is registered *dynamically*, and IOS then runs **only that
driver's** `AEP_CONFIG_DCB`. Consequences, all measured:

- **Windows' own disk TSD never engages the DCB.** So nothing parses the partition table into a
  logical volume and no drive letter is ever assigned. Symptom: a freshly formatted FAT16 volume
  draws exactly three requests - LBA 0, then the partition's boot sector twice - and then silence.
  That looks exactly like "the driver returned bad data" and is not.
- **`AEP_BOOT_COMPLETE` never arrives.** A routine hung off it never runs. Instrument the *entry*
  of any handler before concluding anything about what it did.
- The fix is to **be your own TSD**: read the MBR in ring 0, `ISP_CREATE_DCB` a logical DCB, give
  it its **own** calldown node, fill `DCB_Partition_Start` and the actual geometry, then
  `ISP_ASSOCIATE_DCB` a drive number. zikolas/cfu1-win9x's `vol_create` is a working MIT-licensed
  implementation and its comments state the reason outright.
- **Do not share the physical DCB's calldown node with the logical one** (cfu1's warning):
  `ISP_DCB_DESTROY` frees a DCB's nodes, so a shared chain leaves the physical DCB pointing at
  freed memory.
- **And it cannot be done inline.** `ISP_ASSOCIATE_DCB` notifies IFSMGR and broadcasts device
  arrival; called from `AEP_CONFIG_DCB` - i.e. inside `IOS_Register`, inside
  `SYS_DYNAMIC_DEVICE_INIT` - it publishes the volume successfully and then kills the boot. It has
  to be deferred until registration has returned.

### The instrumentation rule this cost a run to learn

**Never let a status field's "not set" value collide with its success value.** Every ISP result in
the marker defaulted to 0, and 0 is also "the call succeeded" - so a run in which the routine never
executed was indistinguishable from one in which it executed perfectly. Both printed zeroes. A
separate `step` field whose 0 means *"this routine never ran"*, stamped at every bail-out, answered
in one boot what the result fields could not answer at all.

Corollary, and it generalises past this project: **a counter is worth more than a result code.**
Result codes report the last thing that happened; counters report whether anything happened.

### A raw surface is not a test fixture

Two runs were spent reading meaning into "Windows issued one request and stopped". The scratch disk
had no partition table, so one read and a stop was the **correct** behaviour and proved nothing
either way. `tools/mkfatimg.py` now builds a real partitioned FAT16 volume host-side, and the
project's own `fatls.py` verifies it before the run. **Build the fixture the OS expects before
concluding anything from how the OS treats it** - and keep the diagnostic marker outside the
partition, or a filesystem write will destroy the only channel the driver has.

### Technique 83, addendum: the ISP volume services are APPY-TIME ONLY

The reason publishing inline kills the boot is not that it is early - it is that it is the wrong
execution context. From zikolas/cfu1-win9x's `sched_volup`: *"the ISP volume services are
appy-time only; the supervisor tick is not."* `ISP_CREATE_DCB` / `ISP_ASSOCIATE_DCB` therefore
cannot be called from an AEP handler, an interrupt, or a timer tick.

The mechanism, which works in a shipping driver, is `_SHELL_CallAtAppyTime` with **`CAAFL_RING0`**
(flags = 1) so it still runs before the GUI is up during boot, guarded by a busy flag so only one
request is queued, and retried if queueing fails.

**The general rule: when a service kills the system rather than returning an error, ask what
context it requires before assuming the call itself is wrong.** Ours succeeded - every ISP result
was 0 and the drive letter was assigned - and *then* the machine died. A call that works and then
kills you is a context problem, not a parameter problem.

## Technique 84: residual findings, 2026-09-01 — test design, and one self-inflicted tax

### This machine is single-disk, and that is settled

A second drive would have to be another CF, and CF is the worst case for it: CF-to-IDE adapters
are commonly **master-only** in True IDE mode, and two CF cards on one channel are unreliable even
on ordinary hardware. Master/slave is a jumper on the device, not the cable (cable-select needs a
CSEL-wired cable *and* both devices set to CS, which 8-bit XT-IDE cabling generally is not), and
XTIDECFG would need reconfiguring on top. So a slave could cost power, mounting, cabling and a ROM
reflash and still not enumerate.

**The safety net is a host-side image, and for CF it is strictly better than a second drive**: the
card comes out, goes in the reader, and the exact tested state is captured and restorable. Design
tests around imaging, not around a scratch device.

Consequence for the port driver: the first hardware run targets the **boot** volume, because
there is no secondary-disk halfway house on this machine. That raises the stakes and is why the
boot path must be proven in emulation first.

### What emulation can and cannot prove here — split the risk deliberately

- **86Box proves the IOS-side logic**: registration, calldown, request path, volume publishing,
  the real-mode-mapper handoff. Every bug on 2026-09-01 lived here, and they present as protection
  errors four layers from their cause - the hard kind.
- **86Box cannot prove the transport on the real card.** Its `xtide` is **stride 1**, so a stride-2
  build has never executed at all; it does not model the card's high-byte latch, XT bus timing, or
  the `0x20-0x3F` port aliasing (Technique 75).

So expect hardware to surface transport faults, not logic faults - and that is the right way
round, because transport faults are legible: wrong bytes, a timeout, a status that will not clear.

### A timeout tuned to a failure hides a slower success

`pdr_loadtest.ps1` defaulted to 150 s, chosen when every run died early. The appy-time volume
callback fires later than that, so a **fully working** build reported
`XTIDE_VolCreate NEVER RAN`. Raising it to 260 s produced a mounted volume with no code change at
all. **When a harness timeout was set during a failing phase, re-examine it before trusting the
first null of a new phase.**

### Do not write regex-bearing Python inside a bash heredoc

Backslash escapes (`\n`, `\[`, `\r?\n`) get mangled between the heredoc and the interpreter, and
the result is a file that either fails to parse or - worse - silently contains a regex that cannot
match. This happened **five times** on 2026-09-01, and one instance produced a `\[` that matched a
literal backslash and failed an anchor assertion at build time.

Use the Edit/Write tools for anything containing backslashes, or `chr(92)`/`chr(10)` concatenation
if a script must generate it. Reserve heredocs for plain text.

## Technique 85: a pointer field can mean two different things depending on a flag - and the
## READ path can be the one that never sees the second meaning

2026-09-02, issue #21, and it is the first bug in this driver that reached the disk.

The Win95 IOS `IOR_buffer_ptr` is a data buffer **only while `IORF_SCATTER_GATHER` is clear**. The
DDK says so outright, in `NEW95DOC/STORAGE.DOC`'s own field table:

> *"IOR_buffer_ptr - Points to either a linear buffer space, unless IORF_SCATTER_GATHER is set, in
> which case it points to a list of linear (logical) scatter-gather descriptors."*

`BlockDev_Scatter_Gather` (`INC32/BLOCKDEV.INC`) is two dwords, **sector count first and buffer
pointer second** - the reverse of the order most people guess.

Our port driver read the field blind. VFAT then wrote through it and we transmitted the descriptor
list into the volume's root directory. The bytes on the disk were their own diagnosis:

```
LBA 126:  01 00 00 00  00 e4 69 c1  ...    BD_SG_Count = 1, BD_SG_Buffer_Ptr = C169E400
```

**Why it survived every earlier test, and this is the transferable part:** VFAT's mount-time reads
are single-buffer and its writes are scattered. So

- the read path exercised only the *first* meaning of the field and worked perfectly - it mounted a
  filesystem, enumerated a directory and read a file;
- the write path met the *second* meaning on its first real request;
- and technique 79's round-trip self-test could not catch it either, because a write/read-back
  applies the same misreading twice and cancels.

**The rule: when a structure field's meaning is switched by a flag, a path that never sets the flag
is not evidence about a path that does.** Enumerate the flags that change the meaning of anything
you dereference, and count how often each arrives - `scatter/gather requests 0 read, 3 write` is
one line of output and it is what turned this from a theory into a measurement.

### Corollaries this cost a run each

- **A counter beats a captured value for "does this ever happen".** The first snapshot caught the
  first write, which was single-buffer, and read as "scatter/gather never occurs". The scattered
  ones came later. Technique 83 already says this; it keeps being true.
- **Check the filesystem, not only the instrumentation.** The marker correctly reported a WRITE
  reaching the transport. The volume was destroyed. Both were true.
- **A green run of a non-deterministic bed is weak.** The corrupting binary, rebuilt byte-identical
  (`md5` compared, technique 70) and re-run on the same fixture, killed the boot at `Initing
  port.pdr` rather than corrupting anything - same input, different damage. Neither run alone
  characterises it. Repeat before concluding.
- **A wall-clock harness window is part of the experiment.** Two runs that differed only by a
  diagnostic counter published the volume and did not, because the volume is published from an
  appy-time callback near the end of the window. Technique 84 said this about 150 s; it was still
  true at 260 s. Raise it, and do not run builds on the host during a run.

### And the DDK's own docs outrank reasoning about the DDK's own sample

The whole answer was in `STORAGE.DOC` and `BLOCKDEV.INC`, and independently in a working
third-party driver (`zikolas/cfu1-win9x`, `rr_sg`/`rw_sg`, whose comment says *"logical SGD: ptr is
SECOND"*). Technique 80's "read the thing that already exists" and technique 81's "a working
implementation outranks the vendor sample" both applied, and both were reached only after guessing
first.

## Technique 86: `Initing foo.pdr` means IOS TRIED - and a real-mode driver elsewhere in
## `CONFIG.SYS` can be why it then refused

2026-09-01/02. This is the one that unblocked the XT-IDE port driver (#21) after it had looked
like a driver bug for weeks, and every part of it is cheap.

### `Initing` is not `ran`

`BOOTLOG.TXT` prints `Initing <name>` **before** IOS dispatches anything. A previous session read
that line as *"IOS loads and calls our .PDR"* and recorded phase 0 as passed. Nine hardware boots
then went `Initing port.pdr` -> `Init Failure port.pdr` in 1-4 log units, and eleven boots were
spent debugging driver logic - a register clobber, a transport, a register map - inside code that
**had never executed a single instruction on that machine.**

Technique 74 says prove a driver LOADS before measuring what it does. This is the same rule one
level deeper: **prove the driver's own code RAN.**

### How to prove it, with no readback channel and an unknown clock

Scale your instrumentation and see whether the answer moves. The probe reported its result by
burning `N x TIMEBASE` loop iterations, so a **tenfold** increase in `TIMEBASE` must show up in any
time base whatsoever:

| build | boot log gap |
|---|---|
| 1x | 4 units |
| 10x | 3 units |

It did not move, so the loop never ran. **A ratio test is immune to a clock you have not
calibrated** - which mattered, because the calibration I had taken from the emulator was wrong for
this machine by a large factor and I quoted it confidently before checking. Prefer a ratio to an
absolute whenever the unit is not yours.

The same trick decodes a value later: build a **calibration binary** that skips the work entirely
and reports a *known* code, run it, and compare gaps directly. Known-30 gave 506 units; the real
probe gave 506 units; the card's own partition type independently predicted 30. Three agreeing
lines, no arithmetic, no estimate of what a log unit is.

### `IOS.LOG` names the blocker, and the emulator gives you the control

`C:\WINDOWS\IOS.LOG` is written by IOS itself and is a primary source (technique 55). Hardware:

```
Unsafe driver     MODISK2  controlling unit 03
Monolithic driver MODISK2  controlling unit 03
Unit number 00..05 going through real mode drivers.        <- all six
```

The **same Windows install, in the emulator**: one real-mode unit, nothing flagged - because the
MO/Zip devices are not attached, so `MODISK2` controls nothing. REM that one line and IOS stops
refusing: `Init Failure` becomes the boot log ending *inside* our load, and after the whole
real-mode SCSI/ASPI chain came out, `Init Success` and 6 real-mode units -> **1**.

**An unrelated real-mode block driver can stop IOS initialising a port driver that has nothing to
do with it.** Read `IOS.LOG` before suspecting your own code. Note `hsflop.pdr` succeeded in the
same log throughout, so this is not IOS blanket-refusing - which is exactly why it was invisible.

### Build the emulator bed from the REAL disk on the REAL machine profile

The `.PDR` test bed was a Deskpro 386, on the reasoning that "whether a VxD loads is
machine-independent". That is false, and it cost the whole investigation its control. Copying the
card's own image into an `ibmxt_inboard386` profile (`vm_xtide_inboard/`, `86box.cfg` cloned from
`vm_golden`) takes ten minutes and splits every subsequent question in half: same binary, same
image, same `CONFIG.SYS` - if it works there and not on the bench, the difference is the hardware
or its resident drivers, and `IOS.LOG` will usually say which.

That bed is also where anything touching the boot volume gets developed, because a mistake costs a
file copy. It is the clone the runbook had been demanding since before it existed.

### Four setup traps met while building it, all of which look like driver results

- **86Box rewrites `86box.cfg` on every load, including after a failed one.** A run that died on a
  missing ROM was normalised down to a plain `ibmxt`, 8088, 256K - and *written back*. The next run
  booted a stock XT trying to start Windows 95 and showed a black screen. Keep an
  `86box.cfg.master`, restore it every run, and **assert the machine name before booting**
  (technique 43, in its most expensive form yet).
- **A new VM directory needs its own `roms/`.** `vm_golden/roms` is a symlink to the repo tree;
  a fresh directory without one fails with ROM errors and then poisons its own config as above.
- **The guest stops for prompts nobody is there to answer** - POST's `162-System Options Not Set`,
  the Windows 95 Startup Menu after repeated forced kills, and `TSLCD ... Press [return]` when no
  CD answers. Each produces *no* `BOOTLOG.TXT`, which reads exactly like a driver that killed the
  boot. Tap the key, and make the harness print "read the screenshot, this run is VOID".
- **The harness window is part of the experiment.** The volume is published from an appy-time
  callback near the end of the boot, so two builds differing only by a diagnostic counter published
  it and did not. Technique 84 said this at 150 s; it was still true at 260 s.

### A readback channel can be loud enough to look like a crash

The 10x delay build, once it finally got past IOS, sat burning its loop with interrupts masked -
Ctrl+Alt+Del dead, screen frozen, indistinguishable from a lockup, and reported as a hang. VxD
initialisation runs with interrupts off; a long delay there **is** a hang as far as anyone watching
can tell. Keep the diagnostic delay short enough to survive being watched, and say in the
instructions how long a healthy pause looks.

### And on a single-disk machine, remove the capability rather than trusting the guard

The probe's write self-test targets LBA 100 of whichever unit answered, gated only on a DEV-bit
read-back. On the 5160 that unit is the boot CF, and the gate had never executed on a stride-2 map.
`-NoWriteTest` skips the slave probe entirely, confirmed unreachable in the **listing** (`EB 48`
jumping the call) rather than asserted. Likewise `-ReadOnly` refuses every `IOR_WRITE` at the
request handler's door before any addressing is computed.

That pair is what made a claiming run on somebody's only disk a reasonable thing to attempt: a
wrong read costs a reboot, a wrong write costs the volume, and technique 79 already established
that a round trip cannot see a wrong address.


## Technique 87: a modal dialog at shell start makes every shell-dependent test
## impossible - and it presents as "the harness cannot send keystrokes"

2026-09-03. Cost two full emulator runs, and the second one produced a confident
wrong conclusion that was about to be written down as a finding.

### What happened

The `vm_xtide_inboard` bed had `mouse_type = none`. Windows 95 answers that with a
**modal** dialog at shell start - *"Windows did not detect a mouse attached to the
computer"*, one OK button. Explorer does not finish starting behind it, so:

- there is no taskbar, so `Ctrl+Esc` opens no Start menu;
- **nothing in the StartUp folder ever runs**;
- anything else that waits on the shell being up waits forever.

Every test on that bed that depended on the shell was silently impossible, and had
been for as long as the bed existed.

### The two tells, and both were on screen the whole time

1. **Desktop icons with NO TASKBAR.** That combination is not "still drawing" - it
   is Explorer blocked. Look for it before theorising about input.
2. Three screenshots taken ten seconds apart that are **byte-identical in size**.
   A live Windows desktop is not static to the byte.

### The wrong conclusion it nearly produced

A `Ctrl+Esc`/`U`/`Enter` sequence changed nothing, so the session concluded that
host-side keystroke injection does not reach 86Box - which is close enough to this
file's own long-standing warning about `SendKeys`/`WM_KEYDOWN`/`keybd_event` to
look confirmed.

It was wrong, and the disproof was already in hand: an EARLIER run of the same bed
had reached a desktop with icons. That run tapped Enter every 5 s for 300 s. Enter
is OK on that dialog. **The harness had been dismissing the blocker as a side
effect, and nobody knew.** Two runs differing only in whether Enter was tapped -
one past the dialog, one stuck on it - is a clean natural experiment proving the
keys DO land.

### The harness lesson underneath it, which is the transferable one

That Enter tap was added to clear `TSLCD`'s *"Driver aborting... Press [return]"*.
**`TSLCD` had been REM'd out of `CONFIG.SYS` since 2026-09-01.** So the tap's
documented job no longer existed, and its real job had silently become "dismiss the
mouse dialog" - load-bearing work nobody had written down, in a harness everyone
believed was a neutral observer.

Technique 71 says a harness that clears prompts must log the screen it cleared.
Extend it: **a prompt-clearing harness must be re-justified whenever the thing it
clears changes.** A tap that clears nothing is not harmless - it is an undocumented
dependency waiting to be removed, and when it is removed the failure lands
somewhere else entirely.

### What to do instead

**Configure the prompt out of existence; do not clear it with keystrokes.**
`mouse_type = msserial` removes this one at the source, and makes the bed MORE
faithful rather than less - the real 5160 has a serial mouse. Same family as this
file's existing advice to use `NOPAUSE` and to clear a stale `nvr/` rather than
racing an F1 prompt.

Then drive whatever the test needs **from inside the guest**, where no focus is
involved at all: a batch in the StartUp folder, with a `CHOICE /T` settle and a
stage ladder written to a file on C:. `SHUT.BAT` +
`tools/pdr_inboard_run.ps1 -Shutdown -InGuest` is the worked example -
`C:\SHUTLOG.TXT` says whether the trigger fired, and `BOOTLOG.TXT`'s
`Terminate=`/`EndTerminate=` pairs name the stage a shutdown died in.

### And do not take focus on a machine somebody is using

The harness grabbed focus every 5 s for 300 s so its taps would land. That makes
the host unusable for whoever is sitting at it, and the owner said so. The fix is
to grab focus **once**, at launch, when the VM has it anyway, and afterwards send a
key only if the VM **still** has it - counting and reporting the skips, so a run
that missed its prompts is recognisable as VOID rather than as a result.

### Bonus, cheap and real: TaskStop kills the emulator with the harness

86Box is started with `Start-Process` without `-Wait`, which reads as detached and
is not: stopping the background harness task killed the VM with it and threw away a
13-minute boot. If you want the guest to outlive the script, do not rely on
`Start-Process` alone.


## Technique 88: bisect by REMOVING the component before you theorise about it -
## and a polling Win9x port driver must not block

2026-09-03. The Win95 shutdown hang on the XT-IDE port driver (#21). The answer was found, but
the route to it wasted most of an evening, and the waste is the reusable part.

### The rule, first

**When a symptom might belong to your component, take the component away before you write
anything.** `PORT.PDR` renamed to `PORT.PD_` in `IOSUBSYS`, nothing else changed: Windows shut
down cleanly. Put it back: hangs. One character, one boot, and it converts "probably ours" into
"ours" with no code written.

That test was *set up twice and spent on neither* while two fixes were written and shipped on
theories. Both fixes were correct on their own terms and neither was the cause. Technique 77
already says a rename is the decisive move; this is the second time it has been the cheapest
thing available and the last thing tried.

**Then keep bisecting with switches, one variable per build.** Five builds settled it:

| build | claims unit | fills DCB | inserts calldown | publishes volume | shutdown |
|---|---|---|---|---|---|
| absent | - | - | - | - | clean |
| claim mask 0 | no | no | no | no | clean |
| no calldown | yes | yes | **no** | no | clean |
| no volume | yes | yes | **yes** | no | **HANGS** |
| no volume + stubbed request handler | yes | yes | yes | no | clean |

Four halvings, no guesswork in the chain. The claim, every DCB field, the published volume and
the whole completion path came out innocent; the transport body did not.

### Two bisects that were themselves void - both avoidable

- **A bisect switch must not break normal operation.** `-ReadOnly` (refuse every write at the
  request handler's door) was tried as "is it a write?". The guest never reached a desktop -
  Windows needs to write to boot. A switch that stops the system working cannot isolate a
  behaviour that only happens at shutdown. `-ReadOnly` is a *safety* flag for a hardware run;
  it is not a bisect.
- **Instrumentation must not share state with the thing it measures.** The on-disk request
  marker writes its sector through the same `XTIDE_ReqLba` / `ReqCount` / `ReqBuf` globals the
  in-flight request is using, so it clobbers the request and the boot hangs on the splash
  screen. Technique 45 in its purest form: the observer became the experiment. Give a diagnostic
  its own state, or it is not a diagnostic.

### And do not read meaning into where a log ENDS

`BOOTLOG.TXT` stops after `EndTerminate = KERNEL`. That was written up as "the hang is located
in the phase after KERNEL, which is where `AEP_SYSTEM_SHUTDOWN` is broadcast", and two theories
were built on it. **A run that shuts down cleanly logs the identical ladder** - the file just
ends there either way. **Before an end-of-file is evidence, check where the file ends on a
SUCCESSFUL run.**

### The actual cause, and a contract this project did not know about

From **Microsoft's I/O Supervisor Guide for Windows 9x/Me** (@andrew-hoffman, #21; archive.org,
originally a Microsoft download - it is NOT in the Win95 DDK, and the DDK's own `STORAGE.DOC`
says nothing about any of it):

> "If the hardware polling method is used (instead of waking up when an interrupt arrives), the
> driver then calls **Set_Global_Time_Out or Set_Async_Time_Out** so that the driver's timeout
> (polling handler) routine gets called back later, for example in 10 milliseconds. **Immediately
> after this Set_Global_Time_Out call, simply return (WITHOUT doing a JMP to the IOP_callback_ptr
> routine). This releases the system from your driver, so the system can run normally for a
> while.**"

The required shape:

1. start the I/O;
2. `Set_Global_Time_Out` ~10 ms;
3. **return without completing**;
4. poll from the timeout handler, re-arming while the device is busy;
5. when done, **CALL** (not JMP) `IOP_callback_ptr`;
6. `ILB_dequeue_iop` and start any queued IOP, else return.

**A card jumpered without an interrupt makes this contract yours, not optional.** The XT-CF has
no IRQ, so the driver polls - and it was spinning inline inside `Port_request`, 400000 `in al,dx`
holding the whole system, roughly 0.6 s per wait on a 4.77 MHz bus. It survives normal operation
because the drive answers; it wedges at `System_Exit`, where the scheduling and time-out context
a blocking driver leans on is being torn down.

⚠ **Correction, 2026-09-04: those spins are BOUNDED.** `XT_SPIN = 400000` with `dec ecx / jnz`,
in both `XTIDE_WaitNotBusy` and `XTIDE_WaitDrq`; each returns `CF=1` on expiry, and the driver
does not retry. So the driver **cannot** spin forever, and "hang" was assumed, not measured.
0.6 s per wait, several waits per sector, many sectors in a shutdown cache flush is *minutes* -
which is indistinguishable from a hang to anyone who did not wait. **Before designing a fix for
a hang, establish that it is one:** watch 86Box's XT-IDE access log during the freeze. Accesses
still arriving means a timeout storm, not a wedge, and the two want different fixes. Nobody has
recorded how long the machine was left.

Note also `Port_iop_timeout` (`AEP_IOP_TIMEOUT`) is an **empty stub** that returns the preset
`AEP_SUCCESS` - telling IOS we own the timed-out IOP and have handled it, having done nothing.
A second missed contract, independent of the polling one.

**The transferable point:** "it works in normal use" says nothing about whether the structure is
right. A blocking driver looks fine until the system needs to run something else while it waits.

### Where to look when the DDK is silent

The Win95 DDK is not the only vendor documentation for this layer, and for IOS it is not the
useful one. The **I/O Supervisor Guide** covers request flow, the calldown chain, polling, the
IOS data area and the `.IDUMP` / `.IDCB` / `.ILDCB` debugger commands. Read a binary `.DOC` with
a printable-run scan - the same trick used on `SYSTEM.DAT` (technique 65) - no parser needed.

### Confirming it from the binaries: diff the VxD service calls against Microsoft's own drivers

2026-09-04. The contract above was read out of a document. It can also be **measured**, in
minutes, off the CF card - and measurement is what turns "we appear not to meet a requirement"
into a fact.

Every `INT 20h` VxD service call in a `.PDR` is `CD 20` followed by `dw service, dw device_id`.
Scan for it, keep `device_id == 0001` (VMM), and resolve the ordinals by counting `VMM_Service`
declarations in the DDK's own `INC32/VMM.INC` in order from zero. Anchor the count on
`Get_VMM_Version` = 000 and `Get_Cur_VM_Handle` = 001 before trusting any other number.

Against the three Microsoft port drivers in `D:\WINDOWS\SYSTEM\IOSUBSYS`:

| driver | timeout / event services used |
|---|---|
| `ESDI_506.PDR` | `Set_Global_Time_Out` x1, `Set_Async_Time_Out` x2 |
| `SCSIPORT.PDR` | `Set_Global_Time_Out` x1, `Cancel_Time_Out` x3, `Set_Async_Time_Out` x1, `Schedule_Global_Event` x3 |
| `HSFLOP.PDR` | `Set_Global_Time_Out` **x5**, `Cancel_Time_Out` x1, `Schedule_Global_Event` x3, `Create_Semaphore` x2, `Wait_Semaphore` x4, `Signal_Semaphore_No_Switch` x1 |
| **our `PORT.PDR`** | **none - zero VMM service calls of any kind** |

Copies kept as `roms/xtcf_card/{ESDI_506,SCSIPORT,HSFLOP}_reference.PDR`; the scan is
`tools/pdr_vxd_services.py`, which self-checks its ordinal table against the two anchors and
refuses to run if they do not hold. None of the three are compressed - the service calls scan in
plaintext, so RLoew's IO8 decompressor is not needed here.

**`HSFLOP` is the better model than `ESDI_506`, because it shows blocking done legally:**

- `0x1853` / `0x1865` - two `Create_Semaphore` at init.
- `0x2D95` `Set_Global_Time_Out` ... `0x2DBE` `Wait_Semaphore`, 43 bytes apart, and exactly one
  `Signal_Semaphore_No_Switch` elsewhere in the file. **That closes the loop:** arm a timeout,
  block on a semaphore, and let the timeout handler signal it. A port driver *may* block, as long
  as something asynchronous can free it. That is a far smaller change than the full state-machine
  restructure, and it is the first thing to try.
- `0x2DE0` `Set_Global_Time_Out` immediately followed by `5E FF 67 0C` (`pop esi; jmp [edi+0Ch]`):
  arm, then tail-jump out. The "return without completing" shape, in situ.
- `ESDI_506` at `0x1B56` is the same idiom (`Set_Global_Time_Out`, then `jmp` back).

Those byte reads are from a scan, **not from a disassembler** - confirm them before building on
them. `ESDI_506` is also the weaker reference for our case: IDE has IRQ 14, so it completes from
an interrupt, and only the floppy driver has to survive a device that may simply not answer.

**The reusable move:** when a spec says your driver must do X, grep the vendor's own drivers for
X before designing anything. If they all call it and you call nothing, you have your answer
without a boot.

### Left-field reading has to be triaged, not followed

The same day, a batch of ten links was collected on XTIDE/Win9x. Nine were the wrong problem -
capacity patching (`137GB`, LBA48, the RLoew bundle), a jumpers-and-cables forum thread, general
protected-to-real-mode material. **But they named `ESDI_506.PDR`, and that pointer produced the
table above.** Scattering wide is cheap and occasionally lands; reading all ten in full is not.
Triage by *what problem is this about*, follow the one that names a file you can open, and say
plainly which ones were dead ends - see `docs/resources_and_sources.md`.

### The freeze is NOT in the transport - measured 2026-09-04, and it cost three re-derivations

**Read Techniques 3, 12 and 13 before instrumenting a hang. This session re-derived all three.**
Technique 3 already prescribes a CS:PC heartbeat to tell a freeze from slow progress; Technique 12
already gives the hook site (`exec386()`), the register macros and the `cpu_use_dynarec = 0`
caveat; Technique 13 already gives the offline distinct-address analysis. A session that built all
of it from scratch instead spent two rebuild-and-reproduce cycles arriving where the file already
was. **The skill is only cheap if it is loaded before the approach is chosen, not after.**

What the measurement found, on `vm_xtide_inboard` with the hang reproduced:

| question | answer |
|---|---|
| is our driver spinning? | **no** - 3,582 alternate-status reads across the whole shutdown, against `XT_SPIN` = 400000 for a single expiry |
| did it stall mid-transfer? | **no** - the last command (`READ SECTORS`, 8 sectors, LBA `0x0EC9A8`) drew exactly 2048 word-reads, its full length |
| was it doing real work? | **yes** - 262 commands, 1376 sectors read, 153 written, all after the shutdown began |
| is the guest alive? | **yes** - 86Box at 107-117% of a core, sustained |
| where is it? | **VMM**, ring 0, PM: `C0003178`-`C0003257` and `C0008E27`-`C0009077`. Never enters IOS or our driver |

So the timeout-storm reading in the correction above is **also wrong**, and the fast-fail clamp
built the same morning is inert for this bug - the clamp arms on an expiring wait, and none expire.

### Technique 88b: a device log's SILENCE is ambiguous - add a heartbeat, then diff it against a HEALTHY sample from the same run

Two additions to Technique 3 that made the above decidable rather than suggestive.

**1. `pclog` folds identical consecutive lines into `*** N repeats ***`.** So a per-instruction or
per-timeslice `CS:EIP` sample is cheap even in a tight spin - one line and an exact count - and the
fold itself is a signal. Sample from `exec386()` (`386_dynarec.c`), and dump the 16 bytes at
`cs + cpu_state.pc` via `readmembl()` so paging is honoured, saving and restoring `cpu_state.abrt`
around the reads. Verified correct by checking a known site: the sample at `F000:ECB6` returns
`74 F4` = `je ECAC`, matching the DMA-refresh loop disassembled in Technique 59.

**2. Take the control from the SAME run, before the failure.** Mark the log's byte offset while the
machine is healthy, then compare the distinct-EIP sets either side of the mark:

| | desktop idle | the freeze |
|---|---|---|
| distinct EIPs | 24 | 72 |
| spread | broad - our driver, several VxDs, `C0FCE1`, `C0380B`, `C03615` | 70 of 72 inside two VMM ranges |
| **addresses in common** | — | **1** |

A wedge and a healthy idle both look like "the same few addresses cycling", which is all Technique
13 asks for. **The discriminator is the overlap with a known-good sample, not the shape of the
freeze alone.** One address in common is a wedge; a large overlap would have meant Windows was
simply idle and waiting, and the whole investigation would have been aimed at the wrong layer.

Costs nothing: the same logfile, one `wc -c` at a known-good moment. Do it on every hang.

### Enabling a device log can be a silent no-op - `ENABLE_XTIDE_LOG` alone logs nothing

`hdc_xtide.c` gates its five `xtide_log()` sites on `ENABLE_XTIDE_LOG`, but calls
`log_open()` **only in `jride_init`**. The plain XT-IDE card's init never opens one, so with the
define set the driver emits a single `WARNING: Logging called with a NULL log pointer` and no
access lines at all. One `log_open("XTIDE")` in `xtide_init` fixes it.

Technique 28's rule for patch scripts applies to emulator diagnostics too: **an instrumentation
switch that appears to work and produces nothing is worse than one that fails loudly.** Check the
log has the lines you expect before spending a reproduction on it - here, `grep -c '\[R\]'` on a
12-second boot answers it.

Both edits are marked `DIAGNOSTIC, not for upstream` in `86box_upstream`, which is its own repo.

### RETRACTED 2026-09-04: the hang was in a binary nobody can rebuild

**Everything in technique 88 above about the polling contract is diagnosis of a defect in an
artefact that does not exist any more.** Read this before acting on any of it.

Four shutdowns on 2026-09-04, three binaries built from committed source, all **clean**:
`71a2620c` (clamp + counters), `a0032294` (counters only), `996f25b7` (neither). The binary
that hung - md5 `70298a8f`, 3/3 that morning - **cannot be rebuilt from any commit.** It came
from an uncommitted working tree on 2026-09-03, went straight into the emulator image, and that
source state is gone.

Eliminated before concluding it, in this order, each one cheap:

| candidate | test | result |
|---|---|---|
| non-deterministic toolchain | build the same source twice | same md5 - deterministic |
| line endings (`.gitattributes` normalises `.ASM` to CRLF) | build the same source as LF and as CRLF | **byte-identical** - not it |
| it was a bisect build | `-Release` refuses `-NoVolume`/`-NoCalldown`/`-NoDcb`/`-NoIo`; release is 20,619 bytes, bisect builds 20,675; `70298a8f` is 20,619 | not a bisect build |
| it matches the committed tree | `3b85848` + `-Release` | right SIZE, wrong content (`4e2dd46c`) |

So the hang was real - it reproduced three times out of three - and it is now **unattributable
and unbisectable**. A day went into diagnosing it, and the diagnosis cannot be checked.

**CORRECTED, same day, by the project owner:** the shutdown hang **was** also observed on the
real 5160, with the CF's own `0fe2431a` - and that binary IS tracked
(`docs/archive/xtide_pdr_retired/binaries/PORT_claim_master_stride2_rw.pdr`). So the hang is NOT merely an artefact of
the unreproducible `70298a8f`, and the retraction above must not be read as "there is no bug".

What the retraction does still establish: the diagnosis in technique 88 was derived from a
binary that cannot be rebuilt, so it is unverified; and three binaries built from committed
source shut down cleanly in the emulator, which `0fe2431a` has never been tested against there.

**That is the repair, and it costs one emulator run:** deploy `0fe2431a` - tracked, reproducible,
and known to hang on hardware - into the emulator bed. If it hangs there, the control that was
missing all along exists, and the bisect becomes possible for the first time. Do that before any
further theorising.

**The real machine was never running `70298a8f`.** The CF holds `0fe2431a` (2026-09-01,
`docs/archive/xtide_pdr_retired/binaries/PORT_claim_master_stride2_rw.pdr`), which is tracked and reproducible.

### Technique 89: an artefact under test must be traceable to a commit, or its results are not evidence

Technique 70 says verify the BINARY, not the source tree - `stat` the exe against `git log`.
That is necessary and it is not sufficient. The binary here was newer than every commit and
still corresponded to none of them, because the tree it was built from was dirty and the changes
were never committed. A timestamp check passes cleanly in that case.

**The rule: before you deploy a binary anywhere you will later draw a conclusion from, make it
rebuildable.** Commit first, or record the exact source state. The emulator-image loop is where
this slips, because deploying to an image feels like a test rather than a release - the md5 gets
checked against the *staging copy* (technique 75's rule, correctly applied) and never against a
commit.

Enforced rather than remembered, since remembering it did not work:

- `build.ps1` prints `commit <hash>  tree clean|DIRTY` next to the md5 on every build, and
  prints a loud block naming the dirty files when the tree is not clean;
- every build appends `utc, md5, bytes, commit, tree, flags` to `docs/archive/xtide_pdr_retired/source/build_ledger.tsv`,
  which is tracked. **Any binary found later on a card or in an image can then be identified by
  its md5 alone** - which is precisely the question that could not be answered here.

The ledger is seeded with every binary this project knows about, including `70298a8f` marked
`UNREPRODUCIBLE`, so the next person who finds it does not repeat the archaeology.

### 89a: an md5 identifies a LINK, not a BUILD - record the code hash too

**A PE file carries a `TimeDateStamp` in its header that the linker writes on every link.** So
the same source, rebuilt from the same commit, produces a **different md5 every time** and
identical code. Measured 2026-09-18 on the LS-120 miniport - three links of byte-identical
source gave code `a98157ec` each time and md5 `3c98b759`, `87ced927`, `ac5cf686`.

This does not weaken the ledger, but it changes what each column is *for*:

| column | answers |
|---|---|
| **md5** | "which specific FILE is this, and which ledger row produced it" |
| **code hash** | "which BUILD is this, and can I regenerate it" |

Consequences, both of which were stated wrongly here before being measured:

- **"Rebuild from the commit and you get the artefact back" is false.** You get the same code,
  not the same file. So anything whose exact bytes were tested - a `dist/` deliverable, a
  binary a hardware result is attributed to - must be **kept as bytes**, not treated as
  regenerable. `CLAUDE.md`'s "`dist/` is byte-identical to what was tested" depends on this.
- **Never diff two builds by md5 to decide whether the code changed.** Two links a minute apart
  differ. `build.ps1` prints both hashes for exactly this reason; use the code hash.

`tools/pe_codehash.py` is what makes the code hash stable, and **its docstring is the primary
record** - it names the exact nine bytes that move between two links of one source
(COFF `TimeDateStamp`, the optional header `CheckSum`, a `TimeDateStamp` in each
`IMAGE_DEBUG_DIRECTORY` entry - which lives inside `.rdata`, so excluding a `.debug` section
does not catch it, and that mistake was made first - and trailing debug data past the last
section). It zeroes those and hashes the rest.

⚠ **This applies to PE files only.** For an **LE VxD**, MASM+LINK do produce a byte-identical
file from identical source, so md5 is a stable identity there and the distinction above does
not arise. `.MPD` and PE `.PDR` are affected; `.VXD` and `.386` are not.

A ledger without a code-hash column can identify files and cannot identify builds.

**Corollary for a long debugging session:** commit at each verified iteration, which `CLAUDE.md`
already asks for. The reason is not tidiness. It is that a bisect needs a control, and a control
you cannot rebuild is not one.

## Technique 90: if a bug will not reproduce in the emulator, check the emulator models the CARD

2026-09-04, and it repairs the whole shutdown investigation. **REPRODUCED - read this before
acting on the retraction above.**

### The symptom that wasted the morning

The XT-IDE port driver's shutdown hang would not reproduce in 86Box. Four shutdowns, three
binaries built from committed source, all clean; the same binary hung 3/3 on the real 5160. The
natural readings were all wrong: a phantom binary, non-determinism, instrumentation timing.

**The real answer: 86Box was not modelling the card.** `hdc_xtide.c` decoded `port & 0xf` -
stride 1 - and did a 16-bit `ide_readw` per data access. The real Lo-tech XT-CF rev 3 does not
decode A0 (registers at `base+2N`, 32 ports) and its BIOS sends `SET FEATURES 01h` to put the CF
into **8-bit PIO**, where the data register is byte-wide with no high latch.

So in the emulator our driver silently fell back to the stride-1 path, could not properly claim
the disk, `RMM.PDR` stayed and served it, and **the defect never triggered because our driver was
never really doing the job.** On hardware it is the disk, so it does.

### The tell was in `BOOTLOG.TXT`, and it is free

| | emulator, stride-1 card | real 5160 |
|---|---|---|
| `INITCOMPLETE = RMM` | present | **absent** - RMM loads then unloads, having claimed nothing |
| `INITCOMPLETE = PORT` | - | **present** |
| `IOS.LOG` | present, names a real-mode unit | **file does not exist** |

**A driver that `Dynamic load success`es and then never reaches `INITCOMPLETE` found nothing to
claim.** Diff the `INITCOMPLETE` list between bed and hardware before trusting any bed - it is one
grep of a file both machines already write, and it would have shown the divergence on day one.

### What the fix was

`hdc_xtide.c`: a `Register stride` option (default 1, so every existing config is unchanged) with
`reg = (port >> shift) & 0xf` and a 32-port range; 8-bit PIO tracked from `SET FEATURES 01h/81h`
with the data register alternating low/high halves; and a BIOS entry for the XT+ r638 image read
back off the card. `Mike1978uk/86Box` branch `xtcf-lotech-stride2`.

Verify it took effect rather than assuming (technique 69) - the device now logs
`XTIDE: base 0300 stride 2 bios xtcf_lotech`, and the access log shows our driver reading
alternate status at **`031C`** (`base + 14*2`) where it previously used `0307`.

### The reproduction, and why it is the control everything else needed

With the faithful bed the hang appears immediately, on the binary that is actually on the CF
(`0fe2431a`, tracked as `docs/archive/xtide_pdr_retired/binaries/PORT_claim_master_stride2_rw.pdr`):

| | 2026-09-04 morning, `70298a8f`, stride-1 bed | faithful bed, `0fe2431a` |
|---|---|---|
| clusters | `C00031xx`-`C00032xx`, `C0008Exx`-`C00090xx` | identical distribution |
| `C0003178` / `C0003257` / `C0008E27` | present | **all three present** |
| shape | ring-0 VMM spin, driver idle, guest alive | same |

The duplicate volume reproduces too - `C:` and `D:` from one CF, on both machines.

**So the bug is real, consistent, and now bisectable at emulator cost.** Technique 89's retraction
stands on the *diagnosis* only: the polling-contract explanation was derived from a binary that
cannot be rebuilt, and is now testable for the first time.

### The transferable rule

**"It does not reproduce in the emulator" is a claim about the emulator, not about the bug.**
Before concluding a fault is hardware-specific, list what the emulator does *not* model about the
part in question - register decode, transfer width, timing - and check whether the code under test
takes the same path in both. Here it did not, and nothing measured in that bed was evidence about
the hardware. Technique 84 already said 86Box could not prove the transport on this card; what was
missed is that this also makes it unable to reproduce anything *downstream* of the transport.

### Technique 90b: the cause - our driver stops a VMM routine running at all

2026-09-04, on the faithful bed, and it is the first result on this bug that names a **cause**
rather than a location.

The freeze spins on two VMM globals, visible in the heartbeat's instruction bytes:

```
C0003184:  8B 6B 08              mov ebp,[ebx+8]
           39 05 F4 E9 00 C0     cmp [C000E9F4], eax
           75 ED                 jne  -19            <- ~19-byte spin, EAX never reloaded
C0008FA4:  66 83 3D F0 E9 00 C0 00   cmp word [C000E9F0], 0
```

A linear-write watchpoint on `C000E9F0-C000E9F7`, run twice on the same bed with one variable -
`PORT.PDR` present, then removed (technique 88's rename):

| | driver removed | driver present |
|---|---|---|
| shutdown | **clean** | **hangs** |
| writes to the range | **213** (141 during shutdown) | **zero, ever** |

```
79x [0028:C00032B4] w2 C000E9F0 = 0      35x = 1      6x = 2      2x = 4
76x [0028:C00032E1] w2 C000E9F2 = 0
 1x [0028:C0002F6F] w2 C000E9F0 = 0Ah
```

**The writers sit inside the cluster that spins** (`C00031xx`-`C00032xx`), so one VMM component
both advances this state and polls it; the values look like a state enum. With our driver loaded
that component **never executes at all** - not "runs and stalls", zero writes - and the shutdown
then waits forever for a transition nothing is alive to make.

**So the fault is not inside our transport.** It is whatever our driver's presence does to stop
VMM reaching `C00032B4`. That kills the polling-contract diagnosis on evidence, and it makes the
next question specific: what calls `C00032B4` on a clean shutdown, and why is that path not taken
when our calldown is inserted?

### Two mechanics worth reusing

- **Hook every width AND the pre-translated variants.** The first watchpoint covered only
  `writemembl` / `writememll` and reported zero - which read like a finding and was a hole: every
  one of these writes is **word** width. `mem.c` has six linear write entry points
  (`writemem{b,w,l}l` and their `_no_mmut` twins) and a watch is worthless until all six are
  hooked. A zero from a partial hook is technique 19's gate artefact in a new place.
- **A watchpoint needs a control run, and the control is the component removed.** "Nothing writes
  it" means nothing until you know what a *working* run does. The same bed with `PORT.PDR` deleted
  gave 213 writes and a clean shutdown, and that contrast is the entire result.

Both hooks are `DIAGNOSTIC, not for upstream` in `Mike1978uk/86Box`: the watchpoint in `mem.c`
(armed from `inboard386_init`, `INBOARD_MEMWATCH=0` disables) and the CS:EIP heartbeat in
`386_dynarec.c`.

### ⚠ 90c IS WRONG - CORRECTED BELOW, read 90d instead

The section that follows concluded "VMM enters the wait holding a null handle". It was built on
misreading a backward `jne` as a loop head. Kept only as a worked example of the mistake.

### Technique 90c: closed to one register - a NULL handle enters the wait

2026-09-04. The caller trace (a raw 96-entry ring dumped on reaching `C00032B4`) shows the whole
path on a **clean** shutdown:

```
C0002657..C0002665 -> C0002795 -> C000352E..C0003559
-> C0001300..C0001354                                   (dispatcher; C0001300 is the return addr)
-> C000317F C0003181 C0003182 C0003184 C0003187 C000318D C000318F   <- THE LOOP THAT HANGS
-> C0003190..C0003268 -> C0001359 C0001360 -> C000329A..C00032B4    (the state write)
```

**The loop that hangs is ordinary code that a healthy shutdown passes straight through**, and only
then reaches the state write. So it is not an exotic deadlock primitive - it is a wait whose exit
condition our driver prevents.

```
C0003184:  8B 6B 08            mov ebp,[ebx+8]
           39 05 F4 E9 00 C0   cmp [C000E9F4], eax
C000318D:  75 ED               jne -19        ; loop while they differ; EAX never reloaded
```

| | EAX | EBX | outcome |
|---|---|---|---|
| clean | `C0FCE28C` (a VMM pointer) | `C15200E8` | falls through; `C00032B4` runs; shutdown completes |
| hung | **`00000000`** | `C15200E8` - **the same object** | spins forever |

`[C000E9F4]` is **never written in either run**, so the global is not the variable - the clean run
exits because EAX already matches. **With our driver loaded, VMM enters this wait with a null
handle where a valid pointer belongs.** "The VMM routine never runs" (technique 90b) is the
consequence; this is the cause.

Next: EAX is set before `C000317F`, so it comes from the dispatcher at `C0001300`-`C0001354` or is
passed in. Trace backwards from there to find what returns 0, and the answer will be something our
calldown insert changes about an object VMM asks for at `System_Exit`.

**Method note worth keeping:** a raw undeduped ring (technique 49) dumped at a *target* address,
run on the **working** case, is what made this legible - it showed the loop is normal, which no
amount of staring at the failing case could establish. When a spin looks pathological, capture the
same addresses on a run that succeeds before concluding anything about them.

### Technique 90d: a backward `jne` is not a loop until you read its TARGET

2026-09-04, correcting 90c. Dumping the live bytes around the "spin" showed it is not one:

```
C000317C:  48 5E C3            dec eax / pop esi / ret        <- FAILURE RETURN
C000317F:  33 C0 56 33 F6      xor eax,eax / push esi / xor esi,esi
C0003184:  8B 6B 08            mov ebp,[ebx+8]
C0003187:  39 05 F4 E9 00 C0   cmp [C000E9F4], eax
C000318D:  75 ED               jne -19   ->  C000317C
```

`C000318F - 19 = C000317C`, which is `dec eax / pop esi / ret`. **The branch returns; it does not
loop.** And at the wedge `[C000E9F4] = 0` with `EAX = 0`, so the branch is not even taken - the
routine falls through and returns normally.

`C0003184` is a short leaf being **called ~2,000,000 times** by an outer loop. Every heartbeat
landed there because it is hot, not because it is stuck. Live globals at the wedge:
`C000E9F0 = 2`, `C000E9F2 = 1`, `C000E9F4 = 0`.

The real retry loop is in the callers, from the approach ring:
`C002BED7 -> C002EA48 -> C002CA56 -> C0001430..C0001444`.

**The rules, and this cost three reproduction runs:**

- **Compute a relative branch's target and read what is there before calling anything a loop.**
  A backward `jne` into a `ret` is a failure exit. Technique 44 already warns that a plausible
  reading of code you have not dumped can be self-consistent and wrong; this is that, on four
  bytes.
- **Registers sampled inside a hot leaf describe the leaf, not the bug.** `EAX = 0` was real and
  meant nothing - it is that routine's own `xor eax,eax` two instructions earlier.
- **A heartbeat concentrating in one address range means "hot", not "stuck".** To tell them apart,
  exclude that range from a raw ring (technique 49) and see what is still there. Doing so here
  produced the caller chain in one run - and note the first attempt failed because the counter was
  reset on leaving the range, so it never accumulated: the wedge cycles through *two* regions.
- **Dump the code at the address, from the running guest.** Everything above came from 80 bytes
  read live at the moment it wedged. Reading them earlier would have skipped 90b and 90c entirely.

## Technique 91: identify a list node by its SIGNATURE before deciding whose it is — and
## compute your own load base before calling an address yours

2026-09-04. The XT-IDE port driver's shutdown wedge was recorded in commit `8fe1609` as *"VMM
waits for a list our driver is still on"*, with the queued node `C1032D1C` described as *"inside
our driver's own address range"*. Both halves were wrong, and each was wrong in a way this file
already warns about.

### The node was never ours — dump the object, do not infer from the address

Extending the linear write watchpoint to dump 32 bytes at every pointer it saw queued gave the
answer in one boot:

```
+00  00510801
+04  C001080C   <- back to the list sentinel
+08  C0FD0F4C   <- prev
+0C  54 48 43 42  =  "THCB"
+14  C15200E8   <- the same value on EVERY node: the System VM handle
```

**`THCB` is the Windows 95 VMM Thread Control Block signature.** All 211 queued nodes carried it.
`C001080C` is not a driver queue at all — it is the **VMM thread list**, and `C0008F8A`'s
`cmp [C0010810], C001080C / jne` is VMM waiting for every thread in the System VM to exit before
shutdown can finish. `C15200E8`, the constant in `EBX` through every wedge heartbeat, is that VM.

A struct signature at a fixed offset settles ownership in one line where an address never can.
**Dump 32 bytes of any object you are about to attribute to something.** It costs one `readmembl`
loop in a hook you already have.

### The address looked like ours because heap blocks neighbour the image that was loading

Our object 1 loads at `C1030D40`. The queued node was `base+0x1FDC` in one run and `base-0xEC` in
the next — TCBs allocated either side of our module, because they were created around the time our
driver loaded. **Proximity in a heap is not ownership.**

### How to compute the load base of a Win9x VxD from a live log, exactly

Three independent families of anchor, and they must be reconciled because they disagree by one:

| anchor | what it gives |
|---|---|
| an I/O site: find the `in al,dx` / `out dx,al` byte inside a routine in the FILE, add the routine's `.map` offset | 86Box logs `pc` **after** the one-byte instruction, so this family reads base+1 |
| a heartbeat's 16 instruction bytes at some `CS:EIP` | matched against the file, this gives the offset **exactly** — `pc` is at the instruction start |
| register values in that same heartbeat | `ESI`/`EDI` holding your own buffers resolve straight to `.map` symbols |

Reconciling the off-by-one is what pins it. Object 1 offset O sits at file offset `datapages + O`
(`datapages` from the LE header, 0x1000 here) — `tools/ledump.py` prints it.

**Then check the offset against the object's own `vsize`.** Ours was `0x1B88`, the whole module
packed `0x1E21`; `0x1FDC` is past both. An offset outside every object is the tell that the address
is not in your image at all, before you go looking for a symbol that cannot exist.

### The service scan that said "zero VMM service calls" was true and misleading

Technique 88's table scanned `CD 20` records and kept `device_id == 0001`. Our driver makes no VMM
calls — and does make seven others, including the one that mattered:

```
0017:000E   _SHELL_CallAtAppyTime      <- one call site, publishes our volume
0010:0007   IOS
0003:xxxx x4,  0033:xxxx x2
```

**Filter a service scan by device only to answer a question about that device.** To answer "what
does this driver talk to", print every device ID and resolve afterwards.

### Negative, measured on the faithful bed: the published volume is not the cause

`-NoVolume` (commit `ebb9a9b`, md5 `2f7c8f4e`) removes the `call XTIDE_SchedVol` at the end of
`Port_cfg_device`, so no appy-time event is queued, no logical DCB is created and no drive letter
is associated. **It still wedges**, identically — same VMM addresses, same pinned `EDI`, thread
list still non-empty. So the logical DCB, the drive-letter association and the un-cancelled
appy-time event are all exonerated. (The same row in Technique 88's old bisect table said this on
the stride-1 bed and happened to be right for the wrong reason.)

### What survived: the VRP imbalance is exactly 1, in BOTH configurations

The AEP census, decoded from the driver's own debug-port stream (`DBGPORT tag=10`):

| | startup | shutdown | `CREATE_VRP` | `DESTROY_VRP` |
|---|---|---|---|---|
| with volume | `21 4 12 18 17 · 21 4 18 18 19 18 17` | `21 16 19 4 · 21 16 19 4 · 15 14` | **4** | **3** |
| no volume | `21 4 12 18 17 · 21 4 18` | `21 16 19 4 · 21 16 · 14` | **2** | **1** |

Removing the volume removed two creates *and* two destroys and left the same single orphan. And in
the no-volume run the second teardown pass **stops after `AEP_DCB_LOCK`** — IOS pend-unconfigures a
DCB, locks it, and never sends `DESTROY_VRP` or `UNCONFIG_DCB` for it.

One volume record live, one thread that cannot exit, VMM spinning on the thread list. **Start four,
close three — the project owner's own framing, and the only asymmetry left standing.**

### Method note that made the difference: bisect by REMOVING, but measure the census either way

Three fixes were shipped on strong theories in this investigation — handling `AEP_UNINITIALIZE`,
restoring the `AEP_FAILURE` default, the fast-fail clamp — and all three were negative. What moved
it was one hook that dumped raw bytes (the THCB signature) and one build that removed a feature
rather than adding a fix. **When a symptom has resisted three fixes, the next change must remove
something or print something, not fix something.**

### Technique 91a: match hex CASE-INSENSITIVELY, or a zero result will look like a finding

2026-09-04, three times in one evening. A log you did not format yourself mixes cases, and a
mismatched grep returns **nothing** - which is indistinguishable from "this never happened".

```bash
grep -abo "DBGPORT tag=10 val=0000000e" run.log   # 0 hits: the log writes 0000000E
b=$(... | cut -d: -f1)                            # b is empty
tail -c $((tot-b)) run.log > slice.txt            # silently the WRONG slice
```

That slice appeared to show the card's option ROM at `D000`, real-mode segments and our own
driver all executing during the shutdown wedge - a spectacular finding, and pure contamination
from the DOS boot phase. Re-run with the right case: 73 samples after `SYSTEM_SHUTDOWN`, **all**
selector `0028`, nothing else.

**Rules:**
- `grep -i` for any hex or symbol you did not print yourself in this session, or normalise both
  sides (`tr a-f A-F`). Cheaper than being wrong.
- **A shell variable built from a grep must be checked before it is used in arithmetic.**
  `$((tot-b))` with `b` empty does not fail loudly; it produces a slice you will then interpret.
  `[ -n "$b" ] || { echo "MARKER NOT FOUND"; exit 1; }`.
- Same family as technique 19 (a gated hook showing zero) and technique 28 (a patch script that
  "succeeds" by doing nothing): **whenever a zero result is itself the interesting answer, prove
  the query could ever have matched.**

### ⚠ Technique 91 CORRECTED, same evening: the thread list is EMPTY at the wedge

Technique 91 above establishes that the queued nodes are `THCB`s - Thread Control Blocks - and
that stands, it came from a signature dump. **The conclusion drawn from it does not.** Commit
`8fe1609` ("VMM waits for a list our driver is still on") is retracted.

Walking the list at the wedge, from inside the emulator:

```
THREADWALK sentinel C001080C  +0=51494157 +4=C001080C +8=C001080C
THREADWALK end: 0 nodes, last=C001080C (sentinel=C001080C)
```

`[C0010810] == C001080C`, so the `cmp/jne` at `C0008F8A` **passes**. VMM is not waiting for the
System VM thread list to drain; that list is already empty. The 107 writes were ordinary thread
churn during the session, and the last value written was simply the last thread to be linked -
not a leftover, and never ours.

**The lesson is technique 90d's, one level up.** There, a backward `jne` was called a loop without
computing its target. Here, a list-empty test was called a wait without ever reading the list.
**Both times the fix was to dump the actual state instead of reasoning about what the instruction
implied - and both times the dump took one hook and one run.**

### The real loop, and the next target

The non-terminating walk is the OTHER cluster, and it hangs off a thread:

```asm
C0003221:  8B 47 6C     mov  eax,[edi+6Ch]    ; EDI = C159F068, a THCB
C000323C:  8D 50 04     lea  edx,[eax+4]
           8B 42 FC     mov  eax,[edx-4]      ; eax = eax->next
           85 C0        test eax,eax
           85 48 08     test [eax+8],ecx      ; ecx = 80000082
C000324D:  EB F0        jmp  back
```

`EAX` revisits `C0FCF51C`, `C0FCF0F8`, `C0FCEB50`, `C0FCF120`, `C10CD860`, so the walk does not
terminate. **Next measurement: dump the full TCB at `C159F068` and walk the list at `+6Ch`.**

### Still standing after eight boots, and worth not re-deriving

- The orphan is named: VRP `C0FD65C8`, **drive 2 = `C:`**, created after `AEP_ASSOCIATE_DCB` on our
  DCB `C0FD6490` and never destroyed. `A:` (`C0FD2C6C` -> `C0FD2C38`) is created and destroyed on
  the same machine in the same second. Destroys report the VRP **0x34 below** the create's pointer;
  pair on that offset.
- IOS abandons our teardown after `AEP_DCB_LOCK`: `A:` runs `21·16·19·4` on one DCB, ours runs
  `21` on `C0FD6490` then `16` on a *different* object and stops.
- Windows is genuinely 32-bit on this disk: after Windows starts, **5,039,676 XT-IDE accesses, every
  one from selector `0028`, zero from `D000`**. The real-mode INT 13h traffic is all DOS boot.
- **Four DDK contract fixes made tonight are correct and changed the teardown by not one AEP** -
  answering `AEP_PEND_UNCONFIG_DCB` (21) instead of `AEP_FAILURE`; answering `IOR_FLUSH_DRIVE` and
  the other honest no-ops instead of `IORS_INVALID_COMMAND`; quiescing data movement on code 21;
  and declaring `DRP_ESDI_PD` instead of the sample's `DRP_MISC_PD`. Keep them all; none is the bug.
- Our load group was the sample's `'Generic Port Drv'`. Read the DRP straight out of the binaries:
  `ESDI_506` = `ESDI_PD`, `SCSIPORT` = `NT_PD`, `HSFLOP` = `NEC_FLOPPY`, ours was `MISC_PD`. The
  `DRP` struct is `eyecatcher[8], LGN dd, aer dd, ilb dd, name[16]` - scan for a single-bit LGN
  followed by a printable name.

### Two ways a change failed to reach the artefact tonight - check the BUILT thing, always

1. **Unreachable dispatch.** A new `cmp si,AEP_PEND_UNCONFIG_DCB` block was inserted *after* the
   `jne pa_not_unconfig` whose label sat below it, so nothing ever reached it. It assembled, it
   linked, and its "negative result" was not a test. Read the generated `.ASM`/listing for the
   label order, not the source you wrote.
2. **A regex that hit a comment.** `edit()` uses `count=1`, and `PORT.ASM` mentions `DRP_MISC_PD`
   in a comment *before* the `DRP <...>` initialiser - so the patcher reported success having
   rewritten prose. The md5 was unchanged and that is what caught it. **Anchor a patch on the
   syntax it must change, and diff the md5.**

---

## ⭐ Mining Microsoft's own port drivers, 2026-09-04 late — what a clean driver has that we don't

The owner's call, and the right one: *"we have something for a regular IDE disk and other drivers
that can be used as almost a template - all the answers of what we need has to be in them."*
`ESDI_506.PDR` does **exactly our job** and tears down cleanly on this machine seconds before we
fail to. No boots were spent on any of what follows.

Tooling now in the repo, because a scratchpad does not survive:
`tools/vxd_disasm.py` (handles `CD 20` + inline 4-byte service id, which desyncs every naive
disassembler), `tools/vxd_drp.py`, `tools/vxd_aep_audit.py`, `tools/vxd_isp_audit.py`.
Requires `capstone` (5.0.7 present).

### ESDI_506's entire AER — disassembled, not inferred

```asm
0611  mov  word ptr [ebx+2], 0        ; preset AEP_SUCCESS
0617  mov  ax, word ptr [ebx]         ; AEP_func
061A  cmp ax,2  je BOOT_COMPLETE      0624  cmp ax,0   je INITIALIZE
062E  cmp ax,0Fh je UNINITIALIZE      0638  cmp ax,6   je DEVICE_INQUIRY
0642  cmp ax,3  je CONFIG_DCB         064C  cmp ax,5   je IOP_TIMEOUT
0656  mov  word ptr [ebx+2], 0FFFFh   ; AEP_FAILURE to everything else
065C  ret
```

**Six codes. `AEP_FAILURE` for the rest — including `AEP_PEND_UNCONFIG_DCB` (21) and
`AEP_DCB_LOCK` (16).** `HSFLOP` dispatches six too, and also ignores 21. We dispatch fifteen.

**This retires the whole "we answer the teardown wrongly" family.** Windows' own IDE port driver
refuses exactly the codes tonight's fixes were written to answer, and shuts down cleanly. Four
builds went into that theory and every one changed the teardown by not a single AEP - which is
consistent, and now explained.

### The verified ISP service comparison

Counts below are **disassembly-verified**, not scanned - see the trap below.

| ISP service | ours | ESDI_506 | HSFLOP | SCSIPORT |
|---|---|---|---|---|
| `CREATE_DDB` | 1 | 1 | 1 | – |
| `INSERT_CALLDOWN` | 2 | 1 (+1 conditional, same packet reused) | 1 | – |
| **`CREATE_DCB`** | **1** | – | – | – |
| **`ASSOCIATE_DCB`** | **1** | – | – | – |
| **`DESTROY_DCB`** | **1** | – | – | – |
| `DEALLOC_DDB` | 2 | 1 | – | – |
| `CREATE_IOP` / `ALLOC_MEM` / `DEALLOC_MEM` | – | 2 / 1 / 1 | – | 1 / 1 / 3 |
| `GET_DCB` | – | – | 2 | – |
| `DEVICE_REMOVED` / `DEVICE_ARRIVED` | – | – | 1 / 1 | – |

**No Microsoft port driver creates, associates or destroys a DCB.** That is TSD work. We are the
only one doing it - the "be our own TSD" edifice from technique 83, whose premise (a dynamically
registered driver gets no TSD engagement) is already known to be false on the faithful bed, since
DiskTSD assigns `C:` on its own.

**Caveat that stops this being the hang:** in the `-NoVolume` configuration none of that code
executes, and it still wedges. Our *executed* ISP set there is `CREATE_DDB` + one
`INSERT_CALLDOWN` + `DEALLOC_DDB` - near-identical to ESDI_506's.

### The calldown packet, field by field

`ISP_insert_calldown` is `hdr(4), dcb, req, ddb, expan_len(w), flags(dd), lgn(b)`.

| field | ESDI_506 | ours |
|---|---|---|
| dcb / req / ddb / lgn | set, `lgn` from `AEP_lgn` | same |
| **expan_len** | **`24h`** - 36 bytes of per-IOP scratch | **`0`** |
| **flags** | `0`, or `DCB_dmd_phys_sgd` (`800h`) on a capability test | `DCB_dmd_small_memory` (`10h`), unconditional |

Both packets are well-formed, so an earlier worry that the sample left fields as stack garbage was
unfounded. `ISP_i_cd_flags` legitimately takes `DCB_dmd_*` values - `STORAGE.DOC`: *"a layer driver
that satisfies a specific demand stipulated in the DCB dmd flags must turn off the demand bit"*.

**The one difference that is at least coherent with a known contract gap:** per-IOP scratch is what
a driver needs to carry state across a **deferred** completion. ESDI_506 asks for 36 bytes; we ask
for none, because we complete inline. That is self-consistent with our design and different in kind
from how every Microsoft port driver is built - see technique 88's polling contract. **Not a proven
cause. Recorded as a design difference.**

### ⚠ The trap that produced a false lead, and the constraint that kills it

A byte scan for `mov word ptr [reg+disp], imm16` reported `ISP_DISASSOCIATE_DCB` in both working
drivers and none in ours - a beautiful "start four, close three" story that was **completely
wrong**. Disassembling the site:

```asm
0000075F  mov word ptr [edi + 0x68], 0xf     ; a DCB field store. Not an ISP packet.
```

`0Fh` is `ISP_DISASSOCIATE_DCB` *and* an ordinary field value. Worse, the "verify it by checking an
indirect CALL follows" heuristic **also passed it**, because an unrelated call happened to be 44
bytes later.

**`ISP_func` is at offset 0 of the packet, so only a ZERO-displacement store can be one.** With
that constraint the false positive disappears and the table above is stable. `tools/vxd_isp_audit.py`
enforces it.

Generalise: technique 75 already says a raw byte scan is not evidence and each hit must be confirmed
by its idiom. **Add: confirm it against the STRUCTURE's own layout.** A field's offset is a hard
constraint that a plausibility heuristic is not.

---

## ⭐⭐ THE GAP, 2026-09-04 — ESDI_506 returns without completing. We never do.

Read out of `ESDI_506.PDR`'s own request routine (the calldown target named in its
`ISP_insert_calldown` packet, `+8 = 284h`, i.e. object 1 + 284h = file 884h). No boots.

```asm
0884  mov  ebx,[esp+4]              ; the IOP
0888  mov  edi,[ebx+10h]            ; IOP -> DCB
088B  mov  edi,[edi+8]              ; -> the controller object
0891  cli
...                                 ; link this IOP into the controller's queue
08DD  bts  dword ptr [edi+2Eh], 9   ; TEST-AND-SET a busy bit
08E2  jb   98Ah                     ; already owned? -> branch away
08E8  xor  ebx,ebx
08EA  xchg dword ptr [edi+6Ah],ebx  ; atomically take the queue head

098A  sti
098B  ret                           ; <-- RETURNS WITHOUT COMPLETING
```

**A working Win9x port driver serialises the controller with a lock bit, queues the request, and
returns without touching `IOP_callback_ptr`.** The owner of the lock completes it later.

`XTIDE_StartRequest` has exactly one exit. Every path - success, invalid command, quiesced,
bad sector, I/O error - falls through to `xsr_complete`, which calls `IOP_callback_ptr` inline
before returning. **We have no queue, no lock, and no deferred path whatsoever.**

This is the I/O Supervisor Guide's contract, quoted in technique 88: *"Immediately after this
Set_Global_Time_Out call, simply return (WITHOUT doing a JMP to the IOP_callback_ptr routine).
This releases the system from your driver, so the system can run normally for a while."*

### Why this is different from the retracted version of the same idea

Technique 88 reached the polling contract from a binary that could not be rebuilt, and that
diagnosis was correctly retracted - the evidence was void, not the contract. It is back now for a
different reason: **it is what remains** after eliminating, by measurement or by construction:

- both VMM list-waits (`C001080C`, `C0010C98` - walked, both empty at the wedge)
- the per-thread chain at `TCB+6Ch` (walked, terminates at NULL after one node)
- the published volume and the appy-time event (`-NoVolume`, still wedges)
- **the entire own-TSD path** (stripped from the image, verified absent, still wedges)
- every AEP answer (ESDI_506 answers `AEP_FAILURE` to 21 and 16 and shuts down cleanly)
- the load group, the IOR command set, the DDB retention

Our ISP profile now matches ESDI_506's exactly: `CREATE_DDB`, `INSERT_CALLDOWN`, `DEALLOC_DDB`.
The remaining measured differences are all facets of one thing:

| | ESDI_506 | ours |
|---|---|---|
| VMM service calls | **48**, incl. `Set_Global_Time_Out` / `Set_Async_Time_Out` | **0** |
| calldown `expan_len` | `24h` - 36 bytes of per-IOP scratch | `0` |
| completion | queue + lock bit, return without completing | inline, always |

Per-IOP scratch is what a driver needs to carry state across a deferred completion. We request
none because we never defer. All three are the same design decision seen from three angles.

### It is still NOT proven, and here is what would prove it

A driver that holds the system inline works perfectly while the drive answers - which is why
3527/3527 IOPs complete and the desktop is fine. `System_Exit` is precisely where the scheduling
context an inline driver leans on is torn down. That fits, and "fits" has been wrong six times.

**Bisect it, do not build it.** The full restructure is large. The cheap first step is to prove
IOS tolerates a deferred completion at all: on ONE request, arm `Set_Global_Time_Out` and return
without completing, then complete from the timeout handler. If that boots, the model is viable and
the restructure is worth doing. If it hangs the boot, we have learned that for one build.

`HSFLOP.PDR` is the better template than `ESDI_506` for this machine: it is the driver that must
survive a device which may simply not answer, and technique 88 already records its idiom -
`Set_Global_Time_Out` at `2D95h` then `Wait_Semaphore` 43 bytes later at `2DBEh`, with a single
`Signal_Semaphore_No_Switch` elsewhere. Arm a timeout, block on a semaphore, let the timeout
handler signal it. **A port driver MAY block, as long as something asynchronous can free it** -
and that is a far smaller change than a full state machine.

### The DCB declaration gap — ESDI_506's CONFIG_DCB vs ours

Its handler starts at file `3617h` (`AEPHDR` is 12 bytes, so `AEP_d_c_dcb` is `[ebx+0Ch]`):

```asm
361A  mov  ecx,[ebx+0Ch]                   ; the DCB
3620  cmp  byte ptr [ecx+0BAh], 1          ; DCB_unit_on_ctl - master or slave
362C  mov  [edx], ecx                      ; link the DCB into the DDB
362E  or   dword ptr [ecx+20h], 0C0000000h ; DCB_device_flags, top two bits
3635  mov  dword ptr [ecx+50h], 0FFFFFFFFh ; DCB_max_xfer_len   = unlimited
3649  mov  byte ptr [ecx+77h], 11h         ; DCB_max_sg_elements = 17
```

Offsets resolved from `BLOCK/INC/DCB.INC`. **Careful with that file**: `DCB` embeds
`DCB_COMMON DB SIZE DCB_COMMON DUP (?)`, so a naive offset walk is short by `4Fh` for every
field after it - `DCB_COMMON` is `50h` bytes, not one.

| field | ESDI_506 | ours |
|---|---|---|
| `DCB_device_flags` | `or C0000000h` | set (`PHYSICAL`/`WRITEABLE`) |
| `DCB_max_xfer_len` | `FFFFFFFFh` | set |
| **`DCB_max_sg_elements`** | **`11h` (17)** | **never written - stays 0** |

**We declare support for zero scatter/gather elements and are handed scatter/gather lists anyway.**
Technique 85 is the record of that: `IORF_SCATTER_GATHER` requests do arrive, and misreading them is
what wrote a descriptor list into the volume's root directory. The read path never sees them because
VFAT's mount-time reads are single-buffer; its writes are scattered.

Not claimed as the shutdown cause. It is a verified declaration gap of exactly the class worth
hunting, it is one byte to fix, and it is testable in one build.

### ⚠ CORRECTION, and the lead is BETTER for it — read Andrew's IOS Guide, it has the code

**I dismissed `C:\IOSGuide\IOS_Guide.doc` earlier this session as "a dead end for these codes".
That was wrong** - based on four exact tokens (`DCB_LOCK`, `CREATE_VRP`, `DESTROY_VRP`,
`PEND_UNCONFIG`) not appearing. A plain printable-run scan in latin1 extracts **194,000
characters**, including 488 mentions of `DCB`, 21 of `calldown`, 12 of `semaphore` and 8 of
`IOP_callback_ptr`. It contains what we spent the evening reverse-engineering from binaries.

What is actually in it:

1. **The polling procedure, step by step**, naming `ILB_enqueue_iop` / `ILB_dequeue_iop`, and
   quoting **ESDI_506's own source**: `cli` / `push esi` / `push ebx` /
   `call [esdi_ilb].ILB_enqueue_iop`. That matches the `bts`/queue/`ret` shape disassembled out of
   `ESDI_506.PDR` at `08DDh`/`098Ah`, so document and binary agree.
2. **Full assembly source of `IOS_serialize` and `IOS_serialize_callback`** - a working
   serialisation implementation, including the callback-stack insertion
   (`mov [edx.IOP_cb_address], offset32 IOS_serialize_callback` /
   `add [eax.IOP_callback_ptr], size IOP_callBack_entry`).
3. A semaphore worker-thread variant, described as a *"reportedly successful implementation of an
   IOS port driver"*: `CreateSemaphore` / `VWIN32_CreateRing0Thread` / `Wait_Semaphore` / dequeue /
   callback, with the IO handler doing enqueue-signal-return.

**And a correction to the gap itself.** I wrote that we "complete inline, always - no queue, no
lock, no deferred path". False. `PORTREQ.ASM` in our own build already does:

```asm
call XTIDE_WantIop                 ; ours?
call [port_ilb].ILB_enqueue_iop    ; queue it
bts  [edi].DDB_port_flags, DDB_BF_ACTIVE_BIT
jc   Port_rq_ret                   ; already active -> return, no completion
call Port_Start_Request            ; else drain the queue
...
call [Port_ilb].ILB_dequeue_iop
```

**The queue, the lock and the return-without-completing are all present, from the sample.** They
are the same shape ESDI_506 uses. What is missing is only the step *inside the wait*: the Guide
requires `Set_Global_Time_Out` and a return, with the polling handler finishing later. We instead
busy-wait `XT_SPIN` = 400,000 `in al,dx` **while holding `DDB_BF_ACTIVE_BIT`**, so the queue's lock
is held across the whole wait and the system is not released.

That is a far smaller change than the restructure feared in technique 88, and the Guide gives the
shape for it. `Port_iop_timeout` (`AEP_IOP_TIMEOUT`) is also still an empty stub that answers
`AEP_SUCCESS` having done nothing - it is the natural home for the polling handler.

**Method note worth keeping:** a keyword miss is not a document review. Extract the text, measure
how much came out, and grep for the *concepts* (`polling`, `calldown`, `semaphore`) before
concluding a primary source has nothing. This one had the answer for a day and a half.

## 🛑 THE RULE THIS SESSION PAID FOR — read every source you are given

**When someone hands us a source, read it and decide whether it is useful. Each one, at intake.**

@andrew-hoffman posted the *I/O Supervisor Guide* on 2026-09-03. It was downloaded to
`C:\IOSGuide\IOS_Guide.doc` the same day. On 2026-09-04 twelve emulator boots and most of a
session went into reverse-engineering, from binaries, the polling contract and the serialisation
shape **that document states in plain English and supplies as assembly source.** It was on disk
the whole time. I opened it once, grepped four tokens, got no hits, and wrote it off.

- A **keyword miss is not a document review.** Extract the text, print how much came out, and grep
  for the *concepts* before concluding anything.
- **When @andrew-hoffman names a document, read it before writing code.** The IOS punt, the `.INF`
  class, the vendor README, the RAM-granularity bug, the published XT I/O map, and now this - a
  strong enough hit rate that a pointer from him is worth an hour of reading on sight.
  **Corrected at his own request, 2026-09-05:** an earlier version of this line said he "has not
  been wrong yet". He asked for that removed - *"I've been wrong lots of times, and I did waste
  some of your time not realizing about the difference between the 8 bit XT-CF and the full XT IDE
  interface."* The rule was never about him being infallible, and stating it that way makes it
  easier to follow a steer without checking it. **Read the source he names; then verify it against
  the machine like any other source.**
- The project already had this rule for vendor READMEs (technique 75, which cost two patch rounds
  on the LS-120). **It applies to every source, not just READMEs.** Add it at intake, with a note
  saying whether it was read and what it contained - including "nothing relevant", which is a
  result worth recording.

---


---

## Technique 92: read the STRUCT VARIANT before reading a field by offset

2026-09-05. Four runs on the faithful bed chasing the XT-IDE port driver's shutdown wedge. The
location narrowed; the cause did not. What generalises is how the numbers misled.

### Our driver holds nothing - measured twice, and it retires a theory

| | run 3 | run 4 |
|---|---|---|
| Offered / Accepted / Started / Done | `3267` x4 | `3359` x4 |
| our DCB freeze / io_pend / lock | `0 / 0 / 0` | `0 / 0 / 0` |

Balanced both runs. **Nothing of ours is outstanding when the teardown stalls**, which kills the
polling-contract diagnosis *as the cause* (technique 88's "THE GAP") on measurement rather than
argument. The contract violation is real and worth fixing for responsiveness - @zikolas's
`ASYNC-ENGINE.md` records that his synchronous polled engine works, freezes the UI, and tears down
cleanly - but it is not what wedges the shutdown.

### The teardown always stops in the same place

```
21 PEND_UNCONFIG C104D9FC -> 16 DCB_LOCK C104D9FC -> 19 DESTROY_VRP -> 4 UNCONFIG   completes
21 PEND_UNCONFIG C104E1A0 (ours, quiesce matched) -> 16 DCB_LOCK C104D8F4 -> stops
14 SYSTEM_SHUTDOWN -> wedge
```

The one field that IS valid on a logical DCB says why that matters: at the wedge `C104D8F4`'s
`DCB_vrp_ptr` still holds `C104CCEC` - the same VRP announced at `AEP_MOUNT_NOTIFY`. **The volume
was never unmounted.** IFSMGR takes the exclusive lock and does not complete.

### Dead on data, not on opinion

`AEP_d_l_drives` (hdr+16, the bitmap IFSMGR reads back from `AEP_DCB_LOCK`) is `00000000` on the DCB
that tears down cleanly AND on ours. Not the discriminator. Settled in one run, because the driver
already emitted hdr+16 for every AEP.

### The trap: an offset is only valid for the struct VARIANT it belongs to

`DCB_queue_freeze` / `max_sg_elements` / `io_pend_count` / `lock_count` are four consecutive bytes at
`76h`-`79h`. Confirmed three ways - `BLOCK\INC\DCB.INC`, `ESDI_506.PDR`'s own
`mov byte ptr [ecx+77h],11h`, and three live `.IDCB` dumps in the I/O Supervisor Guide. All correct,
and all about the **DCB physical data extension**, which the Guide's dump labels by name.

A **logical** DCB has no physical extension. Reading those offsets off one gave
`freeze=4, sg=193, lock=253` - numbers that look like counters, are not, and are plausible enough to
theorise on. A physical DCB that was not ours read `io_pend=244` in both runs while `freeze` moved
`1 -> 9`: a value identical across runs while its neighbour changes is a tell that you are not
reading what you think.

**The rule: establish which struct VARIANT an object is before reading any field by offset.**
`INC32\AEP.H` gives it free - `AEP_assoc_dcb` +12 is a **physical** DCB, `AEP_lock_dcb` +12 is a
**logical** DCB, `AEP_vrp_create_destroy` +12 is a **VRP**, and `AEP_sys_shutdown` has no field after
the header at all, so `[ebx+12]` there reads off the end. Record which AEP named an object and let
the decoder label it. Technique 91 said identify by signature, not address; this is the same lesson
one level in - identify by *declaration*, not by offset arithmetic.

### Size the capture for the interesting event, not the first one

The first table had 8 slots, filled during startup, and missed `C104D8F4` - the one object the
teardown stops on. A capture that runs out of room before the event is not a measurement.

---

## Technique 93: a diagnostic can throttle the emulator into looking correct

2026-09-05. `hdc_xtide.c` logged one formatted line, with CS:EIP, per **PIO byte**. The Lo-tech
XT-CF's data register is 8-bit, so one 512-byte sector is 512 lines before any status polling:
**11,096,197 lines and 438 MB per boot-and-shutdown**, with 86Box reporting **2-14%** of configured
speed. Gating it behind `XTIDE_TRACE` (default off; the device prints which mode it is in) took the
same bed to a steady **100%**.

- **The title-bar percentage is the ground truth, and it was there the whole time.** This file has
  said so since the "clone runs too fast" write-up. Nobody looked, because the runs "worked".
- **Removing a brake exposes what it hid.** With the trace off the owner immediately saw the BIOS RAM
  count now runs *faster than the real 5160*. That is a genuine `cpu_speed`/waitstate calibration gap
  the logging had been masking. It is not new, it is newly visible - do not put the brake back.
- **Technique 21 again**: that hook's question (does our driver reach the card, at what stride) was
  answered on 2026-09-04. It taxed every boot afterwards.

### Every run gets a fresh image, restored from a master that is never booted

Two runs were abandoned by force-killing 86Box while Windows was running and writing. The next boot
**froze on the Windows splash**, IO.SYS looping at `0070:0465` into the BIOS at `F000:ACxx`, in real
mode - i.e. before our driver loads, so the driver could not be the cause. There was no backup of
that bed's image, and **ScanDisk is not a recovery route: it misbehaves under emulation here.** An
image damaged by a kill is gone.

Technique 23 warned that repeated forced kills poison the next boot. What it did not say:
**the recovery has to exist BEFORE you need it.** `tools/pdr_inboard_run.ps1` now restores
`<image>_master.img` over the working image every run, refuses to start without it, and takes
`-Deploy` so the driver goes in *after* the restore instead of being wiped by it.

Not tidiness: a harness you cannot safely abandon pressures you into keeping a bad run alive - which
is exactly what happened, at 2% speed, for forty minutes.

### Build gotcha, because it costs a full cycle every time

`cmake --build` on `86box_upstream` exits **1 with no diagnostic at all** unless
`/c/msys64/mingw64/bin` is on `PATH`. The same command by hand compiles cleanly, so it looks like a
locked file or a stale object.

```bash
PATH=/c/msys64/mingw64/bin:$PATH cmake --build build -j 8
```

### A documentation-backed "cheap, certain" change still needs measuring

`DCB_max_sg_elements = 17` is what the Guide states, what `ESDI_506` writes, and what three live
`.IDCB` dumps show. Shipped as certain. Measured after, on matched 60 MB windows of protected-mode
traffic - same bed, same image, that byte the only difference:

| | max_sg=0 | max_sg=17 |
|---|---|---|
| `[R] 0300` data bytes | 1,149,041 | 975,008 |
| `[W] 0005/6/7` taskfile commands | 603 | **1,104** |
| bytes per command | 1,906 | **883** |

**1.8x the commands for the same data** - IOS hands us scatter/gather lists and the transport issues
one taskfile command per descriptor instead of one per request. Now behind `-DXT_SG=1`, default off,
until the request path coalesces descriptors.

**Three sources agreeing on what a field MEANS is not evidence about what it DOES to this
transport.** It also shipped in the same binary as an unrelated diagnostic change, so even a clean
run would have attributed nothing. One variable per build, which this file already says.

---

## Technique 94: substitute a KNOWN-GOOD component as a control, before rewriting your own

2026-09-05, and it settled the XT-IDE port driver's shutdown wedge (#21) in one evening after
four sessions of narrowing.

Technique 88 says bisect by **removing** your component. That answers "is it ours?". It does not
answer the question you actually need before committing to a rewrite: **"does the thing I am
about to rewrite it as even work on this machine?"** For that, put someone else's working
implementation of the same job in the same place and watch it.

`T130.MPD` — Adaptec's Trantor T130B SCSI miniport, 10 KB, polling with no IRQ — installed on
the same Windows image the wedge reproduces on, with our `PORT.PDR` removed from `IOSUBSYS` and
its device node removed in Device Manager:

| arm | device held | shutdown |
|---|---|---|
| CD-ROM only | D: | clean |
| CD-ROM **+ FAT16 disk, read and written** | D: + E: | clean |

So the wedge is not a property of this machine's Win95 storage teardown, and the SCSIPORT stack
— DiskTSD, VFAT, IFSMGR, the volume lock, the cache flush — is sound here. That justified the
miniport port on measurement instead of argument. Full costing: `docs/scsi_miniport_costing.md`.

**Two arms, not one.** The CD-ROM arm proves the driver loads and claims; it does **not** exercise
DiskTSD/VFAT/IFSMGR, which is where our wedge lives. A control that does not reach the failing
layer is not a control. Escalate to the device class that matches the bug.

**Verify the control from OUTSIDE the guest.** The owner wrote a file; it was read back out of
`scsi_test.img` on the host, proving the write reached the medium and the shutdown flushed the
cache. Technique 79's discipline, used on someone else's driver.

**And do not read a clean shutdown out of the boot log alone.** Technique 88 already records that
`EndTerminate = KERNEL` is the last line whether the shutdown completed or hung. The evidence is
the safe-to-turn-off screen; the log corroborates. What the log *does* settle unambiguously is
whether every stage that started also closed - count `Terminate` against `EndTerminate` and name
any unpaired stage.

### The prerequisite everyone skips: prove the driver RAN, not that it INSTALLED

The first shutdown of the evening was clean and meant nothing. The driver had been installed but
the machine had not been rebooted, so it had never loaded - the run was the already-known empty
baseline. `BOOTLOG.TXT` said so, and said it in the most misleading way available: it was **stale**,
still naming `port.pdr` from a boot two images ago (technique 23). Delete the log before the run,
then require `Initing <driver>` / `Init Success <driver>` in the new one. Technique 81, one level
down: a green result is only evidence if the thing you changed actually ran.

### A bed whose config names an image that does not exist boots to ROM BASIC

Copying a bed's config and renaming its image left `hdd_01_fn` pointing at the old name. 86Box
**created a blank 2 GB image** at that name - no MBR signature - and the machine fell through to
ROM BASIC. Nothing errored: the file existed, the machine name was right, every harness check
passed. `pdr_inboard_run.ps1` verifies the image file exists but never that the **config points
at it**; that is technique 69's silently-ignored-config in a new place. Assert
`hdd_01_fn` resolves to a real file with an MBR before booting, and delete blank images 86Box
invents - they look like real beds afterwards.

### Structural facts about miniports, checked against binaries

- **A `.MPD` is a PE file, not an LE VxD** - i386, subsystem NATIVE. None of the `.DEF` /
  LE-page / dynamic-load-flag / `W4`-combine problems that cost sessions on the `.PDR` apply.
- **Buildable with the toolchain already in use**: `ML.EXE /coff` + the DDK `LINK.EXE`
  `/SUBSYSTEM:NATIVE` against `BLOCK/LIB/SCSIPORT.LIB`. The DDK ships `SRB.INC` / `SCSIPORT.INC` /
  `MINIPORT.INC` for exactly this. There is no `CL.EXE` in the DDK and none is needed.
- **SCSIPORT owns the polling contract**: `ScsiPortNotification(RequestTimerCall, …)`, and
  `PollingSupportNeeded` is a literal registry value inside `SCSIPORT.PDR`. The contract technique
  88 found us violating is the OS's job in this model.
- **`AdapterSettings` gives a miniport a GUI Settings tab**, passed to `HwFindAdapter` as
  `ArgumentString` - confirmed present on the installed T130B. Base address, stride and transport
  mode become user-settable without hand-edited registry keys.

### ⚠ The DDK ships debug builds WITH SYMBOLS of the whole storage stack - `Windows95_ddk/DEBUG/`

`IOS.VXD` + `IOS.SYM` (named entry points at real offsets), `SCSIPORT.PDR` debug (83 KB vs 23 KB
retail) + `SCSIPORT.SYM`, `DISKTSD`, `DISKVSD`, `CDTSD`, `CDVSD`, `VMM.VXD` + `VMM.SYM`, plus
`WDEB386.EXE` and `DEBUGCMD.TMP` - which provides `.pthcb` (dump a thread control block), `.psem`,
`.pmtx` and `.ps` (ring-0 stack with labels).

Technique 91 spent a session identifying TCBs by dumping bytes for a `"THCB"` signature. `.pthcb`
prints them. Technique 92's struct-variant disaster is what a symbol file exists to prevent.

**It has been on disk since 2026-08-23.** This is the "read every source you are given" rule again,
and this time the source was the DDK we build with daily. **Untested:** the binaries are dated
1996-06-06 (OSR2 era) against an OSR1 build-950 guest, and the `950/951/952/953` per-build
subdirectories are empty. Check version compatibility on the bed, never on the 5160.


## Technique 95: an autodetect that stops at the first success is not evidence about the branches it never ran

`XTIDE_TryTransport` tries PIO8, then LATCH, and keeps whichever validates first. On 2026-08-31 it
validated PIO8 against the real card, and the session wrote down **"the real card answered 8-bit
PIO with no latch."** The first half is measured. The second half is not: the device on the cable
is a CF card, and a CF card accepts `Set Features 01h` 8-bit PIO whether or not the board carries
a high-byte latch. The LATCH branch was never reached, so nothing was learned about it. Our own
transport says so in a comment - *"the CF is in 8-bit mode (the XTIDE BIOS puts it there)"* - and
nobody read it as the confound it was.

The inference then hardened. "D8-D15 unconnected" went into **four** documents, three of them
saying *permanently*, and closed ATAPI/CD as a subject for five weeks. It also stranded a question
already open in the same tree: `bDevice = 0x0A` names *either* XTIDE rev 2 (latched) *or* Lo-tech
XT-CF, and the note raising it said "Phase 1's autodetect may answer it first." It could not, by
construction.

**The rule.** A first-match probe reports which branch succeeded. It reports nothing about whether
the others would have. To learn the hardware's capability rather than the probe's outcome, force
each branch and record every result. One run per branch, paid once.

**Two smells that this has happened:**

- A property of the **test article** has been written down as a property of the **board**. Here a
  CF card's 8-bit mode became the card's data-bus width.
- A conclusion is stated as permanent, in a document, with no measurement that could have come out
  the other way. Ask what result would have falsified it. If there is none, it is an inference.

### How it actually ended, and the second lesson

The conclusion was **correct**. On 2026-09-05 the owner photographed the card: silkscreen
`XTIDE Universal BIOS / Adapter Type XT-CF`, `IO: 300-31Fh`, and the whole logic complement is two
`CD74HCT688` comparators, an `SN74HCT139` and a buffer. No 74x373/573/574. No latch. ATAPI is out
on this card, `bDevice = 0x0A` is XT-CF, and the stride-2 decode is corroborated by the port range
on the silkscreen.

So the technique above did not overturn a wrong answer - it found a right answer being held for a
reason that could not support it. That is still worth the write-up, because the same defect will
one day sit under a wrong one. But the sharper lesson is the cost: **five weeks, and then most of
an evening arguing from documents, ended by one photograph.** Nobody had looked at the board.
CLAUDE.md already says read the machine before theorising; a photo of a card is the cheapest read
there is, and it should come before any argument about what the card does.

Third lesson, the one that produced the wrong turn. The reopening rested on the vendor's copy for
this exact card (TexElec, <https://texelec.com/product/isa-compactflash-adapter/>): *"cut the data
in half and send it one byte at a time to the bus instead of two"* and *"will also work with ATA-2
compliant hard drives"*. Both true, and both about **the device on the cable**, not the board -
the CF card splits the data in its own 8-bit mode, and the hard-disk claim holds only for drives
implementing that optional mode. **Marketing copy describes a system, not a component.** It is not
a schematic and must not be weighed against one.


## Technique 96: the INF's LogConfig decides where the driver LOOKS - and CONFIGMG need not take the first entry

2026-09-05. The XT-CF SCSI miniport (#21) loaded, was called, and reported `Init Failure` in
**one boot-log tick**. The driver was correct throughout. The INF was not.

```
[*XTIDEMP.LogConfig]
IOConfig=300-31F(3FF::), 320-33F(3FF::), 340-35F(3FF::), 360-37F(3FF::)
```

Copied in shape from `T130-XT.INF`, which offers four bases. **CONFIGMG took the second one.**
`HwFindAdapter` read `0320-033F` out of `PORT_CONFIGURATION_INFORMATION.AccessRanges`, probed
there, found no card, and returned `SP_RETURN_NOT_FOUND` - which is a handful of `IN`
instructions and therefore one tick. Technique 78's arithmetic named the shape of the failure
before the cause was known: a timeout costs tens of ticks, so nothing had waited on anything.

**Resource assignment happens BEFORE the driver runs.** CONFIGMG allocates from the INF at
install time; the miniport is not loaded and is not consulted. So no amount of autodetection
inside the driver can correct a mis-assigned node at install time - which is the whole reason
technique 65 exists, where the fix is a human setting the configuration by hand.

**The alternatives are only legitimate if the CARD can answer on all of them.** The T130B's
four bases are jumper-selectable, so its INF is right to list them. The XT-CF's base is set in
the XTIDE Universal BIOS. Listing ranges the card cannot answer on is not flexibility; it is an
invitation to be assigned one of them.

### Read the ASSIGNED resource out of the hive - free, and it beats guessing

The owner said "I think it assigned to 0320 on install". That is checkable without a boot.
`SYSTEM.DAT` is `CREG` (technique 65), and a printable-run scan finds the node; the binary blob
that follows the `ForcedConfig` value name carries the range as little-endian word pairs:

```
our node   ForcedConfig ... 20 03 3f 03 ...   = 0x0320-0x033F   <- assigned
           LogConfig    ... 00 03 1f 03 ...   = 0x0300-0x031F   <- offered, not taken
floppy     ForcedConfig ... f2 03 f5 03 ...   = 0x03F2-0x03F5   <- sanity check, correct
```

**Always decode a known-good node in the same pass.** The floppy's `3F2-3F5` is what proves the
decode is right; without it, four bytes that happen to look like a range are just four bytes.

### The fixes, and which one is the fix

- **The INF offers one range.** That is the real fix.
- **A `-Base` build switch** pins the base and ignores the node. That is a *test* instrument -
  it proved the driver in one file swap, with no reinstall and no Device Manager (which was
  crashing on the failed node anyway) - and a way out if a node is ever mis-assigned on a
  machine nobody can reach. Verified in the emitted code, not assumed: `mov eax, 0x300` followed
  by a jump past the AccessRanges read. Technique 91's unreachable-dispatch trap is one `ifdef`
  away at all times.
- **A base scan in `HwFindAdapter` is the proper end state** and is not done yet. The DDK's own
  `PC2X` sample does exactly this in `PC2xDetermineInstalled`, and our `XTIDE_DetectStride` is
  already the right shape for it: reads only, never writes, and rejects all-ones and all-zeroes,
  which is what an absent card returns. Deliberately deferred - at the time of the fix there was
  one confirmed cause and no proof the driver worked at all, so the first build changed one thing.

**Symptom to recognise:** a driver that IOS loads and calls, that fails in one or two ticks, with
a device node that looks perfectly healthy in the registry. Check what the node was ASSIGNED
before reading a line of driver source.



## ✅ #21 RESOLVED, 2026-09-05: the XT-CF miniport claims the boot disk and shuts down cleanly

Four sessions of the `.PDR` wedging Windows at shutdown, closed by replacing the layer rather
than debugging it. Technique 94 justified the port with a control; this is the outcome.

```
XTIDEMP.MPD  10,752 bytes  md5 d916a551  (built -Base 0x300)
Init Success xtidemp.mpd
INITCOMPLETESUCCESS = SCSIPORT / DiskTSD / VFAT / IFSMGR
RMM.PDR   Dynamic load success ... and NEVER reaches INITCOMPLETE
shutdown  7 stages started, 7 closed, unclosed: none
IOS.LOG   does not exist
```

**RMM loading and then never reaching `INITCOMPLETE` is the boot-disk takeover**, and it is
technique 90's own discriminator read in the good direction for the first time: the real-mode
mapper found nothing to claim because the miniport already owned the disk. `C:` is served
guest -> IFSMGR -> VFAT -> DiskTSD -> SCSIPORT -> our miniport -> XT-CF.

Confirmed by the owner at the machine: desktop, `C:` navigable, both SCSI drivers present with
no exclamation mark, and a normal shutdown to "It's now safe to turn off your computer". That
last is the primary evidence - `EndTerminate = KERNEL` is the last line on a hung shutdown too
(technique 88), so the log corroborates and does not prove.

**`RealModeInitialized` is FALSE.** The one genuinely open field in the costing turned out not
to be needed at all.

What the port deleted, and why each mattered:

| | `.PDR` | `.MPD` |
|---|---|---|
| polling contract | ours, and violated (technique 88) | SCSIPORT's, via `Polling=1` |
| DCB lifecycle, volume publishing | ~1,500 lines of ours | SCSIPORT + DiskTSD |
| scatter/gather | ours - misread the list and wrote a descriptor list into a root directory (technique 85) | SCSIPORT's, via `MapBuffers = TRUE` |
| file format | LE VxD, `.DEF`, LE page size, `W4` combine | plain PE - none of it applies |

**Not yet proven:** the write path under real load (booting and browsing is mostly reads); a
clean install from the fixed INF, since this build has the base pinned; and the real 5160.

### CORRECTION, same evening: that was measured in a configuration that cannot ship

Both clean shutdowns above ran with the device node assigned **`0320-033F`** while the driver was
**pinned** to `0300` and ignored it. The node's claim was wrong, the driver had a build-time crutch,
and neither is a state any user would install. "It works end to end" was reported on that basis and
was too strong. The write-path result stands - the bytes were verified host-side and that is
independent of all of this. The clean teardowns were not the whole story. What followed is
technique 97.



## Technique 97: do not "fix" a configuration that is working - and count the variables you change

2026-09-05, the evening the XT-CF miniport was first made to work, then broken by the person who
had just made it work.

### The regression

CONFIGMG assigned the miniport's device node `0320-033F` - the **second** of four ranges the INF
offered - while the card is at `0300`. The driver was pinned to `0300`, found the card, claimed the
boot disk and shut Windows down cleanly, twice, including after 5.9 MB of verified writes.

I read the `0320` assignment as a defect and narrowed the INF to a single range so the node would
land on `0300`. **Nothing was broken.** That change produced a resource-conflict callout on the next
install, the owner resolved it by forcing the configuration by hand, and every shutdown from that
point wedged VMM - five times, across two builds, including the exact binary that had shut down
cleanly an hour earlier.

Six hypotheses died before the cause was found, every one of them about driver code:

| hypothesis | killed by |
|---|---|
| unbalanced `ScsiPortGetDeviceBase` - we imported Get, `T130.MPD` imports Free as well | removed the call, still hung |
| dual ownership with `RMM` | boot log: `RMM` never reaches `INITCOMPLETE`, we own `C:` alone, exactly as on the clean bed |
| a regression in the newer build | the **proven** binary hangs on the same bed |
| the file the owner moved | hung with nothing touched at all |
| the bed, or the image | control re-run: the same binary is clean on the original bed |
| the node's I/O range | confounded, see below |

**The rule.** A configuration that is working is a measurement, not a draft. Before changing it,
say what you predict will improve and how you will know. "That value looks wrong" is not a defect
report, and here the value that looked wrong was carrying a working system.

### The confound, and it is still open

Every clean run had the node **auto-assigned** to `0320`. Every hung run had it **manually forced**
to `0300`. Those two moved together in every single run, so the evidence cannot separate them:

| node | assigned how | teardown |
|---|---|---|
| `0320` - wrong address | auto | clean |
| `0300` - correct address | **forced** | hung, 3 of 3 |
| `0300` | auto | **never tested - the cell that decides it** |
| `0320` | forced | never tested |

The test meant to settle it changed *both* at once - a new INF **and** a fresh auto-assignment -
which is the same mistake one level up. **When you finally design the decisive experiment, count
the variables in it.**

### Why this is probably the `.PDR` bug as well

`PORT.INF`, the IOS port driver's own INF, carried the same single-range `IOConfig=300-31F`. On this
machine that produces the same conflict callout and therefore very likely the same manual force.
And the wedge addresses match: `C0003187`, `C000318D`, `C000323C`, `C000324D`, `C0003257`,
`C0008FA4`, `C0009073/7` appear in both the `.PDR` investigation (techniques 90b/90d) and in the
miniport hangs. Four sessions of bisecting IOS glue held the device node constant throughout, so no
run in any of them could have seen it. **Probably one bug, not two.**

### The resolution, and it came from the owner

Not a probe and not a pinned build - **ask**. The XT-CF's base is set in the XTIDE Universal BIOS,
so whoever installs the driver already knows it. `AdapterSettings` puts a Settings tab in Device
Manager and hands the string to `HwFindAdapter` as `ArgumentString`; the driver parses `PORT=0x300`,
drives that port, and **never touches the node's resources**. Imation's own miniport documents this
convention for this exact problem (technique 75), and it had been sitting in the costing document
since the port was designed.

That decouples the two things that were fighting: the node can be auto-assigned to anything and the
driver still finds the card. It also restores the multi-range LogConfig, and with it the owner's
ability to reconfigure at all - a single-range LogConfig makes Device Manager report **"resources
cannot be modified"**, because with one possible configuration there is nothing to choose between.
Narrowing an INF takes technique 65's manual fix out of the user's hands.

Result on a clean install with nothing forced: node auto-assigned `0320`, `Init Success`, `RMM`
stands down, `C:` served 32-bit, 7 teardown stages started and closed. The first clean shutdown in
a configuration that could actually ship.

### It is not finished

The node lands on `0320`, which is empty on the bed and is the **3C509B** on the real 5160. The
correct address for the node is still `0300`, and `0300` is still the only address ever seen to
wedge. The escape hatch - change it in Device Manager - *is* forcing, which is the thing under
suspicion. Run the untested cell before hardware.


## Technique 98: a result the user would not tolerate is a failure, whatever the CPU is doing

2026-09-05, and it is the owner's rule, not mine.

I spent an evening distinguishing "wedged" from "slow" - distinct EIP counts, cluster membership,
whether new addresses were still appearing - and used "it is still executing" to ask for more
patience. The owner ended it:

> *"you're letting things run longer than a user has patience for - if it sat like that on real
> hardware then a user would switch it off"*

That is the correct standard and it is not the one I was applying. A shutdown that takes long enough
for the owner to reach for the power switch **is a failed shutdown**. Whether the CPU is retiring
instructions is a debugging detail, not an acceptance criterion.

It has a direct engineering consequence. `XtStartIo` completes every transfer **inline**, so a
registry rewrite at teardown blocks the machine for its whole duration - minutes, on an 8-bit PIO
path at 386 speed. That was written into the source as an acceptable trade with async deferred to
"the next build". It is not a performance footnote; it is the difference between a driver somebody
keeps and one they uninstall. SCSIPORT provides the mechanism - `ScsiPortNotification` with
`RequestTimerCall` - and it is half the reason the miniport was worth doing.

**Practically:** state a time budget before the run, measure against it, and call the run failed if
it exceeds it, rather than interpreting heartbeats live while somebody waits at the machine.


## Technique 99: SYSTEM.DAT cannot be byte-edited - CREG validates more than length

2026-09-05. Technique 77's summary lists "the CREG checksum rule" among the things the LS-120
diversion produced. **The rule itself was never written down**, only referenced. So when a device
node's I/O range needed changing and Device Manager refused, editing the hive by hand looked
reasonable: five four-byte range records, identical length, no structural change.

Windows 95 answered *"Not enough memory to load the registry"* - its message for a damaged
`SYSTEM.DAT` - and would not boot. The length was preserved and the edit was still rejected, so
CREG checksums or indexes those records. The exact mechanism is not established here, and this is
not an invitation to find out on a live card.

**Do not edit `SYSTEM.DAT` in place.** To change a device node's resources, either reinstall from an
INF offering the range you want, or change it in Device Manager. Both are slower; neither destroys
the hive.

Recoverable here only because an image snapshot was taken immediately before the edit. Take it.

**Meta-rule: a dangling reference to a rule is itself a warning.** The skill said a CREG rule
existed and did not say what it was. That is the moment to stop, not to proceed carefully. Now
written down, at the cost of one corrupted registry.

---

## ✅ #21 CONFIRMED ON THE REAL 5160, 2026-09-06 — and technique 97's open question is MOOT

The XT-CF SCSI miniport claims the boot disk, serves it in protected mode, and releases it
cleanly at shutdown, on the real machine. Evidence read off the CF afterwards rather than
reported from the screen:

```
[001612B7] Initing xtidemp.mpd      [001612CE] Init Success xtidemp.mpd
INITCOMPLETESUCCESS = DiskTSD / SCSIPORT
rmm.pdr   Dynamic load success ... never reaches INITCOMPLETE   <- boot-disk takeover
shutdown  7 stages started, 7 closed, none unpaired
IOS.LOG   absent
```

`XTIDEMP.MPD` md5 `561fb45b598ef5985e5a803016321f76`, byte-identical to the published
`dist/xtide_mpd/XTIDEMP.MPD`.

### The open question did not get answered — it stopped applying

The previous handoff demanded the untested auto-assigned-`0300` cell. It was never run. The
installed node holds a **forced** `ForcedConfig 0300-031F` — the exact cell that hung 3/3 on the
bed, on two builds — and the teardown was clean.

That is not "forcing is safe". This build takes its base from `AdapterSettings` (`PORT=0x300`)
and **never reads the node's assigned resources**, so the variable the bed hangs correlated with
was removed from the driver's inputs entirely.

**The transferable rule: prefer removing a variable from your code's inputs over deciding which
value of it is correct.** Four sessions went into which resource assignment the node should hold.
The fix was to stop consulting it. A bisect tells you which input matters; it does not oblige you
to keep depending on that input.

### A conflict callout can be a claim not yet released — reboot between remove and install

Installing without rebooting after removing the old `PORT.PDR` node had CONFIGMG skip `0300` and
assign `0340`, then object when `0300` was set by hand. Measured afterwards, from two directions:

- the owner's Device Manager resource list showed **nothing** owning `0300`;
- the hive shows exactly **one** node claiming `0300-031F`, ours, with no surviving `hdc` node.
  The two `PORT.PDR` strings left in `SYSTEM.DAT` are filename entries in Setup's own inventory,
  not a device node with resources.

So the conflict was very likely phantom. **Unproven, and say so** — the hive is post-reboot state
and cannot show what CONFIGMG believed at install time. Recommended order: remove the old node →
**reboot** → Add New Hardware. It also removes the manual-force step from the supported path,
which is worth having whether or not the mechanism is ever confirmed.

### Verify a hardware pass off the medium, not off the report

The owner reported a clean run. Everything above was then confirmed independently with the CF in
a reader: the boot log, the `INITCOMPLETE` list, the absent `IOS.LOG`, the paired teardown
stages, the node's own `ForcedConfig` and `AdapterSettings` bytes, and the driver's md5 in its
installed location. That took minutes and turned a report into evidence.

It also caught what a report never would: `BOOTLOG.TXT`'s own timestamp is proof of a write that
reached the medium through the driver under test.

**And `EndTerminate = KERNEL` still appears on a hung shutdown** (technique 88). The
safe-to-turn-off screen is the evidence; the paired-stage count corroborates.

### A published artefact must be byte-identical to the one that ran

`dist/xtide_mpd/XTIDEMP.MPD`, the working-tree build output, and the copy in the guest's
`IOSUBSYS` all hash the same. Check this at the moment you write up a pass — it is the difference
between publishing a fix and publishing a file with the same name.

**Caveat carried forward:** the build ledger records this binary's tree as `DIRTY` at commit
`6869455`, so it is not provably rebuildable from a commit (technique 89). The owner declined the
rebuild check, reasonably, because the artefact itself is tracked and published — but the ledger
entry is the reason that is a defensible call rather than a lucky one.

### Stale-claim sweep found by the same pass

`drivers/trantor_t130b/README.md` still said "Nothing here has been installed or tested, on
hardware or in emulation" — written before technique 94 used `T130.MPD` as the control that
justified this entire port. A document that was true when written goes stale silently. The
repo-hygiene tidy pass is what catches it; run it when a result lands, not only when `git status`
drifts.

## Technique 100

**A "stride" is an assumption about how a card decodes, not a property of cards in general. Check
whether the real map is a scaling or a permutation before shipping a driver that only scales.**

Established 2026-09-07, from the
[minuszerodegrees XT-IDE register map](https://minuszerodegrees.net/xtide/XT-IDE%20-%20Register%20map.jpg)
that @andrew-hoffman linked on issue #21. Full table and consequences:
`docs/xtide_register_maps.md`.

`XTIDEMP.MPD` computes every port as `base + index * XTIDE_Stride`, stride 1 or 2. That was derived
from this card and measured on it — A0 is not decoded on a Lo-tech XT-CF, so register N is at
`base + 2N` (technique 78). Correct here, and it shipped.

What it missed is that **the XT-IDE family has a third map, and it is the default on Rev 2/3/4**.
'Hi-Speed' mode swaps the **A3 and A0 address lines**, which sends register index `b2 b1 b0` to
offset `8·b0 + 4·b2 + 2·b1`. Even-indexed registers do not move; odd-indexed ones scatter. Data-low
and status land where our stride-2 map puts them and *nothing else does*. No multiplier produces
that arrangement — it is a permutation, and a `stride` variable cannot express one.

Three lessons, in order of how much they cost:

1. **Measuring one card tells you that card.** The write/readback that established stride 2 was
   good work and is still right. It licensed a generalisation it never supported: that other cards
   in the family differ from this one *by a scale factor*. They differ by a wiring change.
2. **"Supported in code, never executed" was an overclaim** and it had been in the README and the
   submission drafts for a day. The stride-1 path really is the Compatibility map, so that part
   held — but the drafts told people the binary covered "a stock XT-IDE card", and on a stock Rev
   2/3/4 in its default mode it covers nothing. Caught before anything was sent.
3. **The read-only probe is what makes this survivable.** `XTIDE_DetectStride` compares Status and
   Alternate Status and writes nothing, so on a map it cannot drive it declines the card instead of
   issuing commands into the wrong registers. The earlier decision not to probe by writing
   (recorded in `XTIDETR.ASM`, because `0ECh` into a device-control register asserts `SRST`) is
   what turns an unsupported card into a no-op rather than someone else's hung drive.

**Residual risk, named rather than assumed away:** the stride-2 candidate reads Alternate Status at
`base+1Ch`. On a card decoding narrowly, that aliases back inside the window — and this project
measured the 5160's own 8259 answering across `0x20-0x3F`, so partial decode is a demonstrated
behaviour on this bus, not a hypothetical. If it aliased onto something that happened to equal
Status, the probe would pass on a map we would then drive wrongly. No card here to test it on;
it is one of the questions in the submission.

### The general form

When a driver parameterises a hardware difference with a single number, ask what the number is
*standing in for*. If the underlying difference is an address-line change, a number is the wrong
shape for it and a lookup table is the right one. That question is cheap to ask at design time and
expensive to discover from a stranger's corrupted disk.

### Technique 100, addendum 2026-09-07 — the stride-1 path passed, and the bed already existed

Same day the gap was found. `XTIDEMP.MPD`, the **shipped binary unmodified**, autodetected stride 1
on a bed set to `stride = 1` / `bios = xt_plus`, claimed the boot disk, and shut down cleanly.
Full evidence on issue #24 and in `docs/xtide_register_maps.md`; log at
`docs/bootlogs/BOOTLOG_2026-09-07_stride1_emulation.TXT`.

```
XTIDE: base 0300  stride 1  bios xt_plus      <- bed verified at runtime, not from the cfg
[00000228] Init Success xtidemp.mpd
rmm.pdr  Dynamic load success ... never reaches INITCOMPLETE
C:\HELLO.TXT  5 bytes  'hello'                <- read off the image, host-side
7 teardown stages started, 7 closed, none unpaired      IOS.LOG absent
```

**The lesson is where the test came from.** The submission asked strangers with other cards to run
this path. The bed to run it on was already in the tree: 86Box's own `hdc_xtide.c` models `reg 0x8`
as the high-byte latch and `reg 0xe` as alternate status, which at stride 1 **is** the Compatibility
map — so the emulator had been able to test it the whole time, and the stride option added for the
XT-CF work (technique 90) made it a one-line config change.

So the general form of technique 90 cuts both ways. That technique says *"it does not reproduce in
the emulator" is a claim about the emulator*. The mirror: **before declaring a code path untestable
without hardware, enumerate what your emulator already models.** Here the answer was "all of it
except bus timing", and the cost was one config file and one boot.

It also cleared the **16-bit high-byte-latch transport** in the same run — the other never-executed
path — because at stride 1 the card only goes byte-wide when the BIOS sends `SET FEATURES 01h`.
Two unproven paths, one boot, no hardware.

**Technique 70 caught a stale binary on the way in**, and by one minute: the built `86Box.exe` was
timestamped 20:18 and the "default the XT-IDE access trace off" commit was 20:19:36. Running that
exe would have re-enabled the 438 MB/boot trace (technique 93) and dropped the bed to 2-14% speed
while looking, from the source tree, entirely correct. `stat` the exe against `git log` even when
the tree is clean and the build is "obviously" current.

**And what it does not prove, stated in the public post as well as here:** a faithful *register map*
is not a faithful *card*. No XT bus timing, no real option ROM, no partial address decode. The ask
for a physical Compatibility-mode card stands — what changed is that a stranger's disk is no longer
the first thing that code will ever touch.

## Technique 101: before walking an interrupt chain on the machine, ask which of the ROMs you
## already have would answer it - option ROMs intercept services that are "not theirs"

2026-09-07, issue #25. The handover's FIRST ACTION was to walk the `INT 13h` chain from
`0575:0122` on the real 5160 to find who answers `AH=08h` with 720K for both floppies. That
needs a boot and live memory reads. **It was answerable from files already in the repo**, in
one session, with no machine time at all.

The move: every ROM in the chain is a file here, and `cmp ah,<fn>` is one grep.

| ROM | `cmp ah,08` present? |
|---|---|
| 1986 system BIOS, U18 (`F800`, where the diskette BIOS lives) | **no** - and the call returned success, so not it |
| Sergey Multi-Floppy BIOS 2.2 | **yes**, dispatch `0x1119` -> handler `0x98f` |
| XTIDE Universal BIOS 2.0.4, dumped off the card at `D8000` | **yes**, at `0x1460` |

That is three candidates reduced to two in about a minute, and it named a candidate the
handover had not considered at all.

### The finding worth carrying: an option ROM answers services for drives it does not own

XTIDE Universal BIOS, both revisions on this card, identical logic:

```asm
1436  jb   0x145c        ; this drive is NOT ours
...
145c  test ah, ah
145e  je   0x1438        ; AH=00h -> OUR OWN function table
1460  cmp  ah, 8
1463  je   0x1438        ; AH=08h -> OUR OWN function table
1465  ...                ; everything else chains to the previous handler
```

A hard-disk BIOS intercepting `AH=00h`/`AH=08h` for **floppy** drives is not a bug - it is how
it corrects the drive count in `DL`. But it means "whose drive is it" does not tell you "whose
handler answers", and a chain walk that stops at the first ROM claiming the vector will get the
wrong answer. **Enumerate every ROM's dispatch, not just the one that owns the device.**

### Two corroborations that cost nothing and are worth copying

- **Match the returned register values against the ROM's own literal.** Sergey's type-3 branch
  is `mov cx, 0x4f09` - the exact `CX` measured. A hardcoded immediate in a ROM is a fingerprint;
  grep for the measured value before theorising about who produced it.
- **Diff a returned pointer's target against every ROM you hold.** `ES:DI = F000:EFA0` is an
  11-byte diskette parameter table, and XTIDE carries a **byte-identical copy** at its own
  `0x166d`. Identical data in two ROMs says they are in the same business; it does not by itself
  say which one answered.

### And read the ROM's own configuration table before assuming it is misconfigured

Sergey's per-drive config sits at `0x1f81`, 4 bytes per drive (type, FDC, unit). In the image
here it reads type 4 (1.44 MB) for A: and type 2 (1.2 MB) for B: - **correct**. So the ROM is
not merely innocent of the mechanism, it is innocent of the configuration too, which is what the
owner had asked to be checked rather than assumed. Caveat stated in the write-up: the live
EEPROM can differ from a ROM image, so this narrows the field, it does not close it.

### What this does NOT do

It does not replace the measurement. The skill's core principle stands - static disassembly has
produced confident wrong answers here repeatedly (techniques 29, 44, 63, 81), and one loose end
survives (`ES:DI` fits neither candidate cleanly). What the static pass bought is that the next
thing to do at the machine is **two read-only utility screens** - `XTIDECFG` (already on the CF)
and Sergey's own F2 configurator - instead of a live chain walk followed by routes 1-3.

**The general rule: when the next step is "measure it on the machine", first list what you can
already read - ROM dumps, config files, the driver binaries - and ask which of them the answer
must pass through.** Machine time is the owner's evening; a grep is not.

### Technique 101, addendum 2026-09-07 - read the SAME call on both vectors before tracing either

The static pass above narrowed #25 to "who owns INT 13h". The measurement that finished it was
not a chain walk. It was issuing the identical `AH=08h` on **INT 13h and INT 40h**, both drives,
in one boot, with a six-line DEBUG script:

| vector | A: | B: |
|---|---|---|
| INT 13h | `BL=03` 720K `CX=4F09` `ES:DI=F000:EFA0` | identical |
| INT 40h | `BL=04` **1.44M** `CX=4F12` | `BL=02` **1.2M** `CX=4F0F` |

**The correct answer was already on the machine, one vector away.** No trace, no disassembly of
the chain, no patch - two DEBUG scripts and one boot.

When an interrupt service returns wrong data and the service has a documented *alternate* vector
(the diskette handler's INT 40h, a relocated handler, a driver's private entry), **call both
before tracing either.** A disagreement names the layer instantly and a match rules the whole
question out just as cheaply.

**It also validated the static pass exactly.** The predicted ROM literals - type 4 at `0x9f3`
(`lea di,[0x13e3] / mov cx,0x4f12`) and type 2 at `0x9e8` (`lea di,[0x13c9]`) - came back
byte-for-byte as `DI=13E3 CX=4F12` and `DI=13C9 CX=4F0F`, from `ES=D000`, the ROM's own segment.
A hardcoded immediate in a ROM really is a fingerprint (technique 101 above), and here it
identified the answering ROM with no ambiguity at all.

### And check that the tempting fix cannot break something already working

The obvious fix was to move the floppy card earlier in the option-ROM scan order, so its own
install rule (`cmp word ptr [0x4c], 0xec59` / `cmp word ptr [0x4e], 0xf000` - take INT 13h only
if it is still the stock IBM diskette handler) would fire. **Reading the handler's entry killed
it:** `0x10d6` never chains `DL >= 0x80`; `DL>7` falls through to `mov ah,1 / stc`. On INT 13h it
would fail every hard-disk call on the machine - including the XT-CF that #21 had just got
serving `C:` in protected mode.

Two minutes of disassembly against a fix that would have taken a working system down. **Before
promoting a handler onto a busier vector, read what it does with the requests it was never
written to receive.** A handler that is correct on a narrow vector is not thereby safe on a
wide one.

**One prediction on record was wrong, and worth keeping.** I predicted `INT 1Eh` would read
`F000:EFA0`, which would have explained the returned `ES:DI` as the standard parameter-table
pointer being handed back. It reads `0000:0522`. The prediction cost nothing because it was
written down before the run and checked against it - which is the only reason it is visible as
an error rather than quietly absorbed into the story.

## Technique 102: walk an interrupt chain live over COMrade - two reads per hop, and read
## whether a hook ANSWERS or WRAPS before suspecting it

2026-09-07, #25. The chain walk that four earlier sessions treated as expensive is **two
`mem_dump` calls per hop** on the DOS COMrade build, and the whole thing took minutes.

### The mechanical recipe

1. `mem_dump 0000:0040 208` - one read gives `INT 10h`-`INT 1Fh` **and** `INT 40h`-`INT 43h`.
   Decode each dword little-endian as `offset, segment`.
2. `mem_dump <seg>:<off> 96` at the handler. Disassemble.
3. The chain-out is almost always `jmp far cs:[xxxx]` (`2E FF 2E lo hi`) or
   `call far cs:[xxxx]` (`2E FF 1E lo hi`). **The operand is a DATA offset in the same
   segment, not the target.** Read that offset to get the next hop:
   `mem_dump <seg>:<xxxx & ~0xF> 32` and index in.
4. Repeat.

Reading the whole handler is what makes step 3 safe - decoding only the first few bytes gets
you the filter and not the exit.

### The distinction that mattered

A hook can **answer** or it can **wrap**, and they look identical from the vector table:

```asm
; WRAP - transparent, cannot be the culprit
mov dx, 0670h / out dx, al      ; do something
call far cs:[004B]              ; call the ORIGINAL
mov dx, 0670h / out dx, al      ; undo it
retf 2

; ANSWER - a suspect
cmp ah, 8
je  our_own_handler
```

`INBRDPC.SYS` is the wrap form, with **no `AH` filtering at all** - so it is transparent for
every floppy function. That exonerated, by measurement, the one resident this project would
always suspect first, and it cost one read. **Before theorising about a hook, read whether it
has any branch on the function code. If it does not, it is not your bug.**

### Two decoding notes worth keeping

- **`test dl,80h` / `jz`** jumps when the drive is a **floppy** (`ZF=1` means the bit is
  clear). Getting that inverted flips which branch you think is the chain-out.
- **`FFFF:xxxx` targets are the HMA**, not a wrap to low memory - `DOS=HIGH` puts the kernel
  there. A chain that ends `jmp far FFFF:2585` has gone into DOS, not off the rails.

### And read the whole vector table while you are there

The same single read that answered the question also gave `INT 11h = F000:F84D` and
`INT 12h = F000:F841`, which match the AMI 98 Technical Reference's published entry-point map
byte for byte - free corroboration that the stock BIOS entries are where the documentation says
- and `INT 41h = 0000:0000`, a null hard-disk parameter-table pointer nobody had looked at.
Neither cost an extra round trip.

## Technique 103: an interrupt handler that does not IRET must restore IF itself - and never
## install an untested INT 13h hook from AUTOEXEC.BAT

2026-09-07. `FD08FIX.COM` v1 - 104 bytes, forwarding `INT 13h AH=08h` for floppies to `INT 40h`
(#25) - was assembled, disassembled instruction by instruction against its source, verified
byte-identical out of git, md5-checked at its destination on the card, and it **hung the machine
at boot**.

### The bug

The `AH=08h` path ended with `retf 2`. An `INT` clears IF; **`IRET` is what restores it**, from
the FLAGS word the `INT` pushed. `retf 2` *discards* that word, so the handler returned with
**interrupts still disabled**. The first `AH=08h` during boot killed the timer and keyboard.

`retf 2` is a genuine interrupt-handler idiom, which is exactly why it survived review - it is
only correct when the handler restores IF some other way. The fix is to leave the stacked FLAGS
in place, patch just the bit you mean to change, and `IRET`:

```asm
        push    bp
        mov     bp, sp          ; [bp+0]=BP [bp+2]=IP [bp+4]=CS [bp+6]=FLAGS
        jc      .setcf
        and     word [bp+6], 0FFFEh
        jmp     short .done
.setcf: or      word [bp+6], 1
.done:  pop     bp
        iret
```

**Rule: if a handler returns by anything other than `IRET`, say out loud what restores IF.**
If the answer is "nothing", that is the bug.

### The deployment lesson, which is the bigger one

Every verification above was of **the binary against its design**. None of them could catch a
design error, and none of them was a test. The artefact was correct and the idea was wrong.

**Never install an untested `INT 13h` hook from `AUTOEXEC.BAT` on this machine.** The failure mode
is an unbootable machine recoverable only by pulling the CF and editing it in a reader.

The equivalent test costs one reboot:

1. leave `AUTOEXEC.BAT` alone - the next boot is then clean **by construction**;
2. boot normally, start COMrade;
3. run the `.COM` **by hand from the prompt** and test it there;
4. wire it into `AUTOEXEC.BAT` only after it has survived that.

An `IOS.INI` `[SafeList]` entry can go in early - it is inert unless the driver actually loads.

This generalises past `.COM` files: **when a change can make the machine unbootable, find the
variant of the same test that cannot.** Technique 94 says substitute a known-good component as a
control; this is its mirror - stage the unknown component somewhere a failure is cheap.

---

## Technique 104: "it DOES reproduce in the emulator" is also a claim about the emulator

Technique 90 says *"it does not reproduce in the emulator" is a claim about the emulator, not about
the bug*. The mirror is equally true and was never written down: **a bug that reproduces in 86Box
and does NOT reproduce on hardware with every variable pinned may be an emulation artefact.**

The project owner made this point on 2026-09-08 about issue #18. `README.md` offers *"Reproducible in
86Box, so anyone can work on it"* as evidence the bug is real and workable. But #18 was reported from a
**contributor's 86Box setup** (Monster Floppy, the patched HSFLOP, a disk change; Andrew, 2026-09-09), not
from hardware, and has not reproduced on the owner's 5160; the bed matching his setup was never built (10-21). Three
distinct loci then exist and need different evidence:

1. the contributor's hardware (a genuine fault in their drive/controller/media),
2. **86Box** (an emulation artefact),
3. the guest software (a real bug needing particular conditions).

**Say whose hardware an investigation is about, in the issue and in every write-up.** A session that
tests the wrong machine produces a real measurement of an irrelevant thing - and "works on my
machine" is never a close for somebody else's bug report.

**Corollary that cost a wrong claim the same day:** before calling a run a re-test, check it
exercises the **documented trigger**. #18's recorded mechanism is *"a media change can flush a stale
cache page to the wrong disk"*. The harness run on 2026-09-08 copied twice to one disk with **no
media change**, so it tested steady-state write integrity - real, useful, and not #18. It was
reported as a #18 re-test before the README was re-read.

## Technique 105: a harness timeout is not a result - check the screen before concluding anything

COMrade's `run_command` polls for console output and gives up after 8 s. On this machine that
expires constantly on commands that **complete perfectly** - `DEBUG < script` typically runs 2-3 s
after the timeout is reported. Several conclusions on 2026-09-08 were nearly drawn from "the command
failed" when the command had succeeded and printed its answer.

- **`run_command` timing out says nothing about the command.** Always `screen_read` afterwards.
- ⚠ **A DEBUG script written with `file_write` is LF-only, and DEBUG cannot read it.** Added
  2026-09-10 after doing exactly this. `file_write`'s `data` parameter does not translate line
  endings, so the whole script arrives as **one line**; DEBUG then truncates at its ~128-character
  buffer, rings the BEL continuously (the owner hears the speaker and reasonably asks whether to
  reset), executes whatever partial command landed, and carries on interpreting the remaining bytes
  as commands. The tell is arithmetic: our script's first two lines were 53 characters each, and it
  stopped mid-way through the third at exactly 132. **Always send DEBUG scripts as
  `encoding='base64'` with explicit `0D 0A` line endings** - a CRLF file is exactly 1 byte per line
  larger than the LF one, which is a free check that the translation happened (ours went 304 -> 313
  for 9 lines). This is technique 75's `.BAT` trap in a second place, and the general rule stands:
  check the bytes on the artefact you are about to deploy.
- **Recovering a DEBUG wedged this way:** `{Ctrl+C}` breaks the current command but stdin is still
  the file, so it keeps consuming. `dos_status` is the honest health check - it answered at 39 ms
  RTT throughout, proving the machine was never wedged even while the console looked dead. File I/O
  kept working the whole time too, so the corrected script can be staged before the console
  recovers.
- Redirecting a command's output to a file guarantees the timeout, because there is nothing on the
  console to poll. Let it print, and read the console.
- **A `DEBUG` input line longer than ~128 characters overflows its buffer**, rings the BEL and takes
  a truncated command - which then `g`-executes whatever partial bytes landed. Split `e` commands to
  16 bytes per line (~53 chars). One over-long line cost a wedged box and a reboot.
- Keystroke injection stalls mid-command under load (observed repeatedly, ~11 chars in 8 s). If the
  screen shows a partial command line, finish it with `keys_send` rather than re-issuing.
- File I/O and console I/O fail **independently**: out-of-band `file_read`/`file_write` returned
  `DOS stayed busy` for long stretches while `run_command` worked fine, and vice versa. Test the
  other channel before concluding the link is down. `dos_status` pinging is not proof either - it
  answered at 28 ms RTT while the foreground was wedged in DEBUG.

## Technique 106: read the WHOLE flow before replaying any of it - and look for a register OFFSET MAP

2026-09-08, issue #22. An entire day of hardware probing was spent reading parallel-port bridge
registers **0x00-0x1F** directly, in every transfer mode, with and without various latches, all
returning uniform `00` or `FF`. The connect handshake was verified correct on the first attempt and
re-verified a dozen times.

**The registers were never there.** The Shuttle EPAT bridge addresses register spaces through an
offset map: internal bridge registers at `0x00`, IDE control at `0x10`, **the IDE task file at
`0x18`**. ATA status is `0x18 + 7 = 0x1F`, not `7`. One read at the right offset returned `0x50`
(DRDY|DSC) and `0xA0` (drive/head) immediately.

The tell was available from the start and ignored: **the driver's own code never touches registers
0-7.** Every register access in the binary uses `0x09`, `0x0C`, `0x0D`, `0x0E`, `0x0F`, `0x12` or
higher. A five-minute call-graph pass over the whole file would have shown that before any hardware
was touched.

- **Build the call graph and read the complete operation flow before replaying fragments.**
  Disassembling the connect, then the handlers, then the mode tables *separately* produced a correct
  understanding of each and a wrong composite.
- **When a protocol has register "numbers", ask whether they are offsets into a map.** Any bridge or
  adapter presenting more than one register space almost certainly has one.
- **A driver's cached register shadows are readable state.** `SD120PPD.SYS` keeps the bridge's
  configuration bytes at `[0D34]`-`[0D37]` and writes them back; reading those out of live memory
  removes any need to perform read-modify-write against registers you cannot yet read.

## Technique 107: use every source you already hold, at intake - not after the hardware fails

Technique 75 says read the vendor README before disassembling the vendor binary. The 2026-09-08
session proved the rule generalises, and that this project keeps breaking it.

Sources held **for the entire session** and not used: the vendor's **Windows miniport**
(`SD120PPD.MPD`, a second independent implementation of the same protocol) and Linux's **`epat.c`**.
The owner explicitly authorised consulting `epat.c` twice and reminded a third time; it was deferred
each time over a licence concern the owner had already settled. When finally fetched it answered the
blocking question - the `cont_map` offset table - **in a single request**, and independently
corroborated the connect sequence byte-for-byte (`22 AA 55 00 FF 87 78` + mode, control toggled
`4 -> 5 -> 4`), which had cost hours to derive from the binary.

- **Licence caution is about copying code, not about reading it.** Register maps, port sequences and
  protocol facts are not copyrightable. Read the GPL implementation, write your own code. Refusing to
  *read* it buys nothing and costs the answer.
- **When the owner authorises a source, use it in that turn.** Deferring an authorised source is a
  decision to work with less information than you were given.
- **Two independent sources agreeing on a protocol is the strongest evidence available** short of a
  bus trace, and it is usually one fetch.
- **Inventory every artefact you hold before the first experiment.** For #22 that inventory was:
  DOS driver, Windows miniport, Linux driver, live hardware. Two of the four went unopened while the
  other two were used to guess.

## Technique 108: the speed path and the control path are different code

Per-register ECP reads on the EPAT bridge time out permanently: a register read has no data phase, so
the reverse FIFO never fills. That was briefly written up as "ECP is unavailable, ship nibble" -
which the owner correctly rejected, since an ECP-capable card exists precisely for throughput.

Both facts are true, because they are different paths. Registers move a handful of bytes per command
and nibble handles them; **sector data moves through `rep insb` / `rep outsb` on the ECP FIFO**
(`0x4465`, `0x4BD3` in `SD120PPD.SYS`) after setting the control direction bit, with the ECP hardware
performing the handshake. That is where every byte actually travels.

**When a fast transport appears not to work, check whether you are testing it on the control path.**
The right architecture here is nibble task file + ECP block transfer - which also leaves a portable
SPP-only fallback in the same binary for machines with no ECP hardware.

WARNING - **audit the fast path for fixed-port writes before adopting it.** The vendor's DMA-assisted
block variant opens `out 23h,al` / `out 22h,al` - ports that **alias onto the 8259 on this XT**
(technique 75). That is the issue #22 keyboard-killer, and it lives in the *block transfer* path, not
merely in the chipset init that `/ni` skips. Patching init writes alone would still be bitten on the
first transfer.

---

## Technique 109: MEASURED - one 8-bit I/O cycle on this machine costs 5.55 us, not 1 us

Every performance argument in this file before 2026-09-10 assumed an 8-bit ISA I/O cycle costs
about 1 us on the 4.77 MHz bus. **It is 5.55 us.** Measured on the real 5160, twice, agreeing to
0.4%.

### The method - reusable, read-only, no hardware risk

Time N reads of the XT-CF's **alternate status** register against PIT channel 0, then time an
**identical loop with `nop` in place of the `in`** and subtract. Everything is read-only: latching
the PIT (`out 43h, 0`) is the standard non-destructive read-back, and alternate status is
side-effect-free by design - which is exactly why the driver polls it rather than status proper.
`cli` around the pair so no timer ISR lands mid-run.

| loop | N | ticks | per iteration |
|---|---|---|---|
| `in al, 031Ch` | 8000 | 54,876 | 5.75 us |
| `nop` control | 8000 | 1,928 | 0.20 us |
| `in al, 031Ch` | 1000 | 6,878 | 5.77 us |
| `nop` control | 1000 | 258 | 0.22 us |

**Pure I/O cost = 5.55 us.** One PIT tick is 0.8381 us.

Two things that make this trustworthy, and both are cheap to repeat:

- **The nop control is not optional.** Without it you measure loop overhead plus bus, and on this
  machine that is a 4% error you would never notice - but it is also the only way to learn that the
  loop overhead is 4%, which is the whole finding.
- **Run it twice at different N so the counter cannot have wrapped.** The 8000 run wrapped the
  16-bit counter exactly once, and one wrap is indistinguishable from two - 5.75 us or 12.6 us. The
  1000 run cannot wrap and settled it. **A counter that reads higher at the end than the start has
  wrapped; you cannot tell how many times from the counter alone.**
- Free consistency check: loop A's end and loop B's start are 20-22 ticks apart in both runs, which
  is exactly the few stores between them. If that gap is large, something interrupted the run.

### What it changes

- **A 512-byte sector costs 2.84 ms**, so 8-bit PIO on this machine caps at about **180 KB/s**. No
  software change beats that ceiling; only fewer bus cycles help.
- **A transfer is 96% bus, 4% our loop.** So `rep insb` is worth at most ~4%, not the 10-15%
  claimed when it was written. **The only lever that matters is reducing the NUMBER of bus
  TRANSACTIONS** - fewer commands (scatter/gather coalescing), fewer status polls, and see the
  correction below, fewer and wider data accesses.
  > **CORRECTED 2026-09-10, same day - see technique 109e.** This bullet originally continued
  > "instruction-level optimisation of the transfer loop is close to pointless here". **That was
  > wrong, and it nearly cost a 35% win.** The 96/4 split is real but it measures *loop overhead*,
  > and I read it as "access width cannot matter". It can: about **3.9 us of the 5.77 us is fixed
  > per-ACCESS synchronisation**, so a word access pays it once for two bytes. Changing width is
  > not instruction tuning - it halves the transaction count, which is exactly what this rule
  > asks for. I did not see that, quoted the owner ~2%, and was talked into measuring it anyway.
- **`XT_SPIN = 400000` was never 0.6 s, it was 2.2 s.** Technique 88's arithmetic used the wrong
  constant throughout. Its conclusions survive - they were all of the form "no spin loop ran", and
  a longer spin makes that firmer - but any *new* reasoning from that section must use 5.55 us.
- The paced-poll constants added the same day were sized against the 1 us figure and were **5x
  out**: `XT_SPIN_SLOW` gave a 5.65 s timeout rather than the intended ~1 s. Corrected to 20000.

### The general rule

**A timing constant nobody has measured is a guess with a number on it.** This one was carried in
source comments, in this skill and in three sessions of reasoning, and it was wrong by 5.5x in the
direction that made every polling decision look cheaper than it was. Measuring it took two DEBUG
scripts and about ten minutes on hardware that was already switched on.

### Technique 109b: two timed reads separate per-sector cost from per-command cost

Same day, same method, one step up: time `INT 13h AH=02h` reading **4 sectors** and then **8
sectors**, and fit a line. Two points split the two costs that a single measurement conflates.

| read | ticks | elapsed | per sector |
|---|---|---|---|
| 4 sectors | 22,320 | 18.71 ms | 4.68 ms |
| 8 sectors | 39,678 (one wrap) | 33.25 ms | 4.16 ms |

**slope = 3.635 ms per sector - intercept = 4.17 ms per command.**

- Pure data is 512 x 5.55 us = **2.84 ms**, so the extra **0.79 ms per sector is status polling** -
  about **142 poll cycles per sector**, 22% of every sector spent asking "ready yet?".
- **A command costs 4.17 ms, more than moving a whole sector.** Taskfile programming is only ~8
  register writes (~44 us), so almost all of it is the initial wait and command latency. Technique
  93 measured that `max_sg=17` produces **1.8x the commands for the same data** - at 4.17 ms each,
  that is the single most expensive mistake available.
- Achieved **123 KB/s** against a **180 KB/s** pure-data ceiling, so **32% is overhead we can
  attack**, all of it polls and command count.

**Disambiguating the wrap without a second run:** the 8-sector read wrapped the counter once, and
one wrap is indistinguishable from two - except that two wraps force a **negative intercept**, which
is unphysical. A two-point fit is self-checking that way; a single measurement is not.

**And keep the inter-run gap as a free sanity check.** The counter reading at the end of run A and
the start of run B differed by 24 ticks here (20-22 in the earlier pair), which is exactly the few
stores between them. A large gap means something interrupted the run and the numbers are junk.

⚠ **This is the XTIDE BIOS's INT 13h path, not our miniport.** It establishes the hardware's cost
structure and the available headroom. Our driver's shape (one `WaitDrq` per sector) suggests it
behaves similarly, but confirming *our* numbers needs counters inside the driver.

### What this settles about optimising the driver at all

Our drivers are already hand-written assembly with no compiler, runtime or library beneath them, so
"could it be faster in machine code" has no room left in it. The measurement says the instruction
stream is **4% of a transfer** and the bus is 96%. The lever is not how fast the loop runs - it is
**how few times the bus is touched**, which is a code question about command count and poll count,
not about cycles per instruction.

> ⛔ **CORRECTED 2026-10-10 (XTLAT, `docs/captures/2026-10-10_xtlat/`): the 0.79 ms per sector and the
> 4.17 ms per command above are the XTIDE Universal BIOS's INT 13h path, NOT the CF.** Reading the card
> directly (READ SECTORS, 8 sectors, 64 commands): command to first DRQ **232-313 us** (median 238), and
> **every sector after the first is ready on the first poll** - the CF has the next sector buffered while
> the previous one transfers. 109d's "that wait is the drive's own think time" is therefore wrong too.
> The BIOS's extra per-sector cost fits its byte-wide transfer (512 x 5.77 us = 2.95 ms), not polling.
> Writes (flash commit) are still unmeasured.

### Technique 109c: the 5.55 us is the MACHINE, not the card - measured on two cards at once

Timed 1000 reads of an XT-CF register (`031Ch`) and a Trantor T130B register (`0344h`) **in the same
DEBUG run**, so there is no drift between them, with the T130B's **zero-wait-state jumper ENABLED**:

| port | card | ticks | per read | value read |
|---|---|---|---|---|
| `0344h` | T130B, 5380 bus status | **6880** | 5.766 us | `80h` |
| `031Ch` | XT-CF, alternate status | **6880** | 5.766 us | `50h` |

**Identical tick counts.** The XT-CF figure also reproduces the standalone run (6878 ticks), so the
method is good to 0.03% across separate runs. Both values are real reads, not floating bus - `50h`
is `DRDY|DSC`, the correct idle ATA status - so neither number is an undecoded-port artefact.

**Conclusions:**

- **Per-cycle I/O cost is set by the machine** - the Inboard synchronising a fast CPU down to the
  4.77 MHz bus - and is the same for every 8-bit ISA card. **No card-side choice changes it.**
- **Moving the boot disk to SCSI would be slower, not faster.** Same cycle cost, same 8-bit width,
  plus SCSI's arbitrate/select/message/command/status phases before a byte moves - and a command
  already costs 4.17 ms (technique 109b). Note also there is no SCSI hard disk on this chain.
- **`T130.MPD` imports `ScsiPortRead/WritePortBufferUshort`** - it transfers 16 bits at a time. That
  is a real win on an AT and **nothing on this machine**: the XT's 62-pin bus has no `IOCS16`, so a
  16-bit I/O access is split into two 8-bit cycles. Same cost per byte.
- **Idle SCSI devices cost nothing.** Contention needs two devices transferring at once.

⚠ **What this does NOT say:** it does not say `/0WS` is inert. The owner has observed the jumper
making the difference between the SCSI tape working and failing under Windows 3.11 - a real,
first-hand result, and a tape is throughput-sensitive enough to be a fair test. What is measured
here is narrower: **`/0WS` does not shorten 8-bit I/O reads to a 5380 control register.** It may
affect writes, DMA, or signal timing margin rather than PIO read cycle length. Do not cite this as
"the jumper does nothing".

### Technique 109d: IDENTIFY word 47 killed READ MULTIPLE before a line was written

The obvious next lever after paced polling was `READ MULTIPLE` (`0C4h`) - one DRQ per block instead
of per sector, predicted at ~24%. Issuing `IDENTIFY DEVICE` by hand and draining all 512 bytes
(confirm `DI` advanced by exactly 200h, or the drive is left with DRQ asserted) settled it:

```
word 47 = 8001h   -> max sectors per block = 1
word 59 = 0101h   -> setting valid, current block = 1
```

The card is a **Transcend CF**, firmware `20100323`, 3949/16/63, LBA capacity `3CBD30h`, PIO mode 2.
**One sector per block means READ MULTIPLE is byte-for-byte identical to plain READ SECTORS.** The
lever does not exist on this hardware, and the capture cost two minutes against several hundred
lines of assembly.

**It also reframes the poll count.** Technique 109b measured ~142 poll cycles per sector. If the
drive can only ever produce one sector per DRQ, that wait is the **drive's own think time**, not
avoidable polling. Paced polling therefore takes those cycles off the *bus* - freeing bandwidth and
CPU - but **does not make the disk faster**. Do not claim it as a throughput gain.

**The rule:** before building a lever, capture the one value that says whether it exists. A
capability bit is cheaper than an implementation, every time.

### Technique 109e: the per-access cost is mostly SYNCHRONISATION - wider accesses amortise it

The 5.77 us of technique 109 is not one indivisible bus cycle. Timed 512 bytes off `031Ch` two ways
in one DEBUG run, same port, same byte count:

| loop | ticks | elapsed | per byte |
|---|---|---|---|
| `rep insb` (512 x byte) | 3,588 (one wrap) | 3,007 us | 5.87 us |
| `rep insw` (256 x word) | 2,334 | 1,956 us | **3.82 us** |

**35% faster for identical bytes.** Two equations, two unknowns:

```
sync + 1 byte-cycle  = 5.77 us
sync + 2 byte-cycles = 7.64 us      (= 1956/256)
  -> byte cycle ~= 1.87 us,  fixed per-access sync ~= 3.90 us
```

**Two thirds of the per-access cost is the Inboard synchronising to the 4.77 MHz bus, and a wider
access pays it ONCE.** That reframes the whole cost model: it is not "bytes cost 5.77 us", it is
"accesses cost 3.9 us plus 1.87 us per byte in them".

**Why it is safe on this card, and only this map.** Stride 2 means A0 is not decoded, so `base+1`
IS the data register - a word access lands two cycles on it and yields two sequential FIFO bytes,
low first. Proven byte-correct, not assumed: drained `IDENTIFY` with `rep insw` and diffed against
the `rep insb` capture from an hour earlier. **Identical**, model string and word 47 intact.

- **NEVER on stride 1** - `base+1` is the Error register there, and every second byte would be
  garbage. Gate on `XTIDE_Stride`, and regression-test the stride-1 bed (#24) too.
- **32-bit stays dead** - `base+2`/`base+3` are Error, because stride 2 still decodes A1. The
  arithmetic would favour it (~2.85 us/byte); the register map forbids it.
- Note this is the same effect XT-IDE **Hi-Speed** mode was designed to exploit - adjacent data
  ports so one instruction fetches a word. Our card gets it free by not decoding A0. Different
  mechanism, same opcode. And it means Hi-Speed was never a *bus* win on an XT, only a
  transaction-count win.
- **Writes are NOT verified.** `rep outsw` is the same trick by symmetry and has never been tested;
  a wrong write destroys a volume (issue #18's territory), so it sits behind `XT_WORD_WRITE`,
  default off. Clearing it needs technique 79's discipline: write a pattern, read the sector back
  from OUTSIDE the guest, because a round trip inside applies the error twice and cancels.

**The lesson, and it is the expensive one:** I derived a model from one good measurement, drew a
sweeping conclusion from it ("width cannot matter"), and stated a number (~2%) I had not measured.
The owner pushed for the measurement anyway. **A model built on one measurement predicts the thing
you measured, and nothing else.** Measure the lever you are about to reject.

### Technique 109f: test a WRITE transport with zero risk - ATA WRITE BUFFER / READ BUFFER

An unverified write path is the hardest thing to test on a single-disk machine: there is nowhere
safe to write, and technique 79 warns that a same-path round trip cannot detect the fault anyway.
**ATA has a way out that costs nothing.**

`WRITE BUFFER` (`0E8h`) and `READ BUFFER` (`0E4h`) move 512 bytes in and out of the drive's
**internal sector buffer** and **never touch the media**. So:

1. Fill a host buffer with an **incrementing** pattern - a byte-order fault then reads `01 00 03 02`
   and is unmissable.
2. `WRITE BUFFER`, wait DRQ, send it with the transport under test (`rep outsw`).
3. `READ BUFFER`, wait DRQ, read it back with a **known-good, different** path (`rep insb`).
4. Compare, and check the status byte after each step for `ERR`.

Different code on each leg is what makes it valid - the error cannot cancel the way it does in a
same-path round trip. Verified `rep outsw` on 2026-09-10 this way: `00 01 02 ... 1F` exactly,
status `58 50 58`, no `ERR` anywhere, `SI` and `DI` both advanced exactly 200h.

**It times the write path too**, since the data phase crosses the bus identically to a real write:

| | 512 bytes | ticks | per byte |
|---|---|---|---|
| `rep outsb` | byte | 3,482 | 5.70 us |
| `rep outsw` | word | 2,328 | **3.81 us** |

**33% faster, and within 0.3% of the read side** - the write data phase costs exactly what the read
one does. What it does NOT measure is the media commit after the last sector, which on a CF is flash
program time and is why a real write gains less overall than a read.

**Reusable well beyond this card.** SCSI has the same pair (`WRITE BUFFER 3Bh` / `READ BUFFER 3Ch`),
so a Trantor transport rewrite can be validated the same way, on a chain with no scratch device and
nothing at stake. Reach for this before asking anyone for a sector they are willing to lose.

---

## Technique 110: a control you never remove is indistinguishable from a prerequisite

2026-09-08 solved the LS-120 transport and wrote it up as SOLVED. 2026-09-10 reimplemented that
recipe independently, ran the exact byte sequence the new driver emits, and got **`0x00`**. The
same script, on the same machine, minutes later, returned **`0x50`** - the correct ATA status.

The only difference: `SD120PPD.SYS`, the **vendor DOS driver**, loaded in `CONFIG.SYS`.

Every run on 2026-09-08 kept it loaded, using `DIR D:` as the control that the hardware was
healthy. That was good practice and it is what made the work possible. But **the control was
never removed**, so nothing distinguished "the drive is alive" from "the vendor driver has
initialised the bridge and our sequence rides on that". The transport was solved *with a
dependency inside the control*.

**The tell was available and read the wrong way round.** Section 4c had already found the vendor
configuring bridge registers `0x12` and `0x0D` right after connecting, and recorded the flags word
as untraced. Section 4e then declared the transport solved without that step, because the reads
worked - which they did, on a bridge the vendor had already configured.

### The rule

**Before calling a mechanism solved, remove the control and run it again.** If the result changes,
the control was a prerequisite and the mechanism is not solved - it is *hosted*.

Corollaries that generalise past this project:

- A control that is present in **every** run has never been tested as a variable. Vary it once.
- "It works on the real machine" needs the machine's **software** state stated as precisely as its
  hardware. `DIR D:` proving the drive is alive says nothing about who woke it up.
- A reimplementation is the cheapest way to find this class of error, because it strips the
  original's incidental state. Ours passed the connect checkpoints (`B8 58 F0`) in **both**
  conditions, which is what proved the gap is boot-time bridge state and not the handshake -
  a bisect the original work could not perform on itself.

**Cost of finding it this way:** one DEBUG script and two runs. **Cost of not finding it:** an INF
install, a device node, a Windows boot, and a driver that reports no device for a reason that has
nothing to do with its own code.


## Technique 111: a working register read does NOT mean the data path works

**2026-09-11, LS-120.** Task-file register reads through the EPAT bridge returned correct,
sensible values all evening - ATA status `50h`, error `00h`, byte count `24h` - while the ATA
**data** register returned 36 zeros. Both went through "the nibble read", so the working half
was cited for weeks as proof the transport was sound. It was not.

A bridge like this has **two different access paths**:

| | How it works |
|---|---|
| Single register | address the register, clock two nibbles, combine |
| **Block / data** | enter block mode **once**, then stream with an alternating **phase bit** on the control port, and announce the last byte |

`epat.c` mode 0, which is the authority:

```c
w0(7); w2(1); w2(3); w0(0xff);          /* enter block mode ONCE */
ph = 0;
for (k = 0; k < count; k++) {
        if (k == count-1) w0(0xfd);      /* announce the last byte */
        w2(6+ph); a = r1();
        if (a & 8) b = a;                /* both nibbles in one cycle */
        else { w2(4+ph); b = r1(); }
        buf[k] = j44(a,b);
        ph = 1 - ph;                     /* PHASE ALTERNATION */
}
w0(0); w2(4);
```

A loop of single-register reads cannot express any of that, and **fails silently by returning
zeros** rather than erroring.

**The rule.** Registers and bulk data are separate protocols on the same wire. Verifying one
says nothing about the other. Prove the data path with real payload - an INQUIRY reply you can
read as ASCII - before claiming a transport works.

**How it was finally caught, and the cheap move to repeat:** photograph the device's own
*phase* registers after a command - interrupt reason, byte count, status, error. The byte count
read `24h`: the drive had 36 bytes ready and had said so. That single value split "the drive
refused" from "we cannot collect it", which two sessions of guessing had not.

See also technique 110 and the LS-120 entry in `drivers/imation_ls120/TRANSPORT_SPEC.md`.

### 111a. Never write "correct" in a comment about code that has not run

The LS-120 block read carried the comment *"Nibble, one byte at a time out of the ATA data
register. CORRECT and SLOW."* It had never been executed. That word was then believed - by me,
repeatedly - and every later conclusion inherited it. Hours went into hypotheses that all
assumed the data path worked because a comment said so.

**Rule.** A comment may say what code is INTENDED to do. It may not assert that it works.
If a routine has never run against real hardware, the comment says so, in those words:
`UNVERIFIED - never executed`. `LS_CppFrame` did carry that discipline ("VERIFIED on the real
5160 2026-09-08") and it was worth having; the block routines did not.

### 111b. The bar for "this transport works"

Do not claim a transport works until **all** of these have happened, on hardware:

1. A register read returns a value that could not be a coincidence (a device signature, not `00`
   or `FF`).
2. A register WRITE has an observable effect (the ATA soft reset producing `80h` BSY).
3. **A block read returns real payload you can recognise by eye** - an INQUIRY reply with ASCII
   vendor and product strings in it. Not a length, not a status: bytes you can read.
4. A block write is accepted (the device acts on a command it could only have parsed correctly).

Items 1, 2 and 4 were all satisfied for the LS-120 days before item 3 was even attempted, and
1/2/4 were cited as proof the transport was sound. **Item 3 is the one that matters**, because
registers and bulk data are different protocols on the same wire (technique 111).

The probe for item 3 costs one DEBUG script and one DOS boot. Run it FIRST, not last.

## Technique 112: when a WORKING binary exists, disassemble it IN FULL, FIRST

**This is a starting point, not a last resort.** 2026-09-11 cost a full day, four hard
resets of the owner's machine, and several shipped builds with the wrong architecture,
because the vendor's own working driver was read in fragments - a function here, a string
search there - instead of dumped whole on day one.

The full dump of `SD120PPD.MPD` took **five commands and about ten minutes**:

```bash
python tools/pedis.py <file> sections          # FIRST - proves coverage
python tools/pedis.py <file> imports
python tools/pedis.py <file> all > out.asm
python tools/pedis.py <file> dis <rva> <n>     # then read the interesting parts
python tools/pedis.py <file> io                # every in/out with its port
```

It answered, unambiguously and with no hardware, questions that a day of
build-deploy-boot-observe had not:

| question | answer, from the dump |
|---|---|
| What does `HwInitialize` do? | **No device I/O.** 20 instructions, `mov al,1`, `ret 4` |
| Does it complete inline or defer? | **Defers** - a self-re-arming 1 ms timer callback |
| Which SRB functions does it answer? | Four. We answered one |
| What does it use for delays? | `ScsiPortStallExecution` for short ones; the timer for long |

Every timeout we tuned that day was a constant inside a **shape the OS does not expect**,
so each "allow more time" fix made the stall worse. No amount of iterating would have
found that; one disassembly did.

### The rules

1. **Dump the whole image before writing a line of your own.** If someone shipped a
   working driver for the hardware, its architecture is the specification.
2. **Prove the dump is complete.** Print the section table and check the sweep spans every
   section marked executable, end to end. A linear sweep stops at the first undecodable
   byte, so a partial dump looks exactly like a complete one.
3. **RVA is not the linked address.** `ImageBase + RVA` is what a pushed callback
   immediate contains. On `SD120PPD.MPD` (ImageBase `0x10000`) `push 0x148bb` means rva
   `0x48bb`; read as an RVA it appears to lie outside every section, and the real
   structure stays invisible.
4. **Identify import thunks before reading call sites.** `jmp dword ptr [<idata slot>]` is
   an import. Resolving `0x281a` to `ScsiPortNotification` turned an anonymous call into
   the whole polling contract.
5. **A self-referential push is a callback re-arm.** A routine that pushes its own linked
   address is registering itself for the next tick. That single instruction identified the
   command engine.

### It applies to the optimisation track too

The same pass is how to cost a driver before touching it - `T130.MPD`, `HSFLOP.PDR`,
`ESDI_506.PDR`, `SCSIPORT.PDR` are all on the card. `tools/pedis.py` takes the file as its
first argument for exactly this reason; it is not LS-120 tooling.
`io` gives every port access with its address, which is the bus-occupancy question asked
directly of the binary rather than inferred from a trace.

⚠ `pedis.py` is **PE only** (`.MPD`, and PE `.PDR`s). LE VxDs need the `CD 20` + inline
4-byte service id handling from `tools/vxd_disasm.py` (technique 60), and 16-bit DOS
`.SYS` drivers need `sysdis.py` started at the **strategy/interrupt offsets from the
device header** (bytes 6-9), not at offset 0 - the header is data and capstone stops dead
on it.

### Technique 112a: 8.3 means EIGHT dot THREE, and DOS truncates in SILENCE

Twice in one session (2026-09-11):

- `RAMTIME2B.OUT` - a **nine**-character stem. DOS truncated it to `RAMTIME2.OUT` and
  **overwrote the previous capture**, destroying the baseline half of an A/B measurement.
  It looked like the owner had mistyped; they had not, the name was impossible.
- `CONFIG.B4SF` - a **four**-character extension. Created fine from Windows over the card
  reader, mangled from DOS.

There is no error either way. The write succeeds, against a different name than the one
you asked for.

**Before writing any filename to the guest, count: stem <= 8, extension <= 3.** It costs
nothing and both failures above were silent and destructive. Watch especially for a name
built by appending a suffix - `RAMTIME2` + `B` and `CONFIG` + `.B4SF` were both generated
that way, and both overflowed.

**And never let a capture name collide with the one before it.** Name the two halves of an
A/B up front (`RMTMB4.OUT` / `RMTMAF.OUT`, both legal) rather than adding a letter to the
first.

## Technique 113: establish CURRENT STATE before proposing anything

2026-09-11. Three separate times in one session, work was done on questions that were
already answered, and the owner had to say so:

> *"you seem out of date or are reading out of date memories or notes"*
> *"we need you to be in the room with me on progress or it's like regressing days work"*
> *"especially important for the ls120 work we have to know what is done and not or you
> repeat and burn tokens doing so"*

**Stale state does not read as a small error. It reads as regression** - settled questions
reopened, and the owner spending their time correcting a machine that already worked.

### The three failures, and what each one actually was

| what happened | the mistake |
|---|---|
| `DRIVPARM` proposed for the floppy geometry problem | Read issue #25's **comment thread**, which ends before the fix. The issue's own state said **CLOSED** at the top of the same output |
| ECP capability "discovered" on hardware, costing a boot | `TRANSPORT_SPEC.md` §0 and §4f already recorded `port type = 0C` and the `ECP Read`/`ECP Write` pointers. The file had grown to 1,100 lines and was being **appended to without being read** |
| `epat.c` fetched from the web | It was in `reference_gpl/` |

### The check, before proposing or measuring anything

```bash
gh issue list --state open        # what is ACTUALLY open - not the comment thread
ls -t docs/next_session_*.md | head -1   # what the last session established
```

Then the component's own spec **index** - not the section you are about to append to.

**An issue's state line answers "is this still a problem" in one word.** A comment thread
answers "what did someone think in September", which is a different question and is often
out of date by its own final comment.

### And keep the repo's handoff trail current, not just memory

The trail here stopped at `next_session_2026_09_09.md` while two days of work existed only
in the assistant's memory files. Anyone cloning the repo - including a future session
without that memory - reads state two days stale. **Write the handoff doc into `docs/` as
work lands, not at some tidy-up later.**

### Specifically for a long-lived component spec

Give it a **⛔ READ THIS INDEX** block at the top: what is established (with section
pointers), what is still open, and which sources are held locally and must not be fetched.
`drivers/imation_ls120/TRANSPORT_SPEC.md` now has one, after duplicate section numbers
(two each of 5, 6, 8, 9, 10) made the append-without-reading habit visible in the file
itself.

For the LS-120 specifically, `drivers/imation_ls120_mpd/IMPLEMENTATION.md` is the single
build specification - architecture, command sequence, error handling, timing, transports,
and a known-wrong list. **Read it before writing driver code or running anything on
hardware.**

## Technique 114: for a new `.COM`, check the first instruction at `0100h` before anything else

2026-09-07, `FD08FIX.COM`. Two boot hangs on the owner's real machine, from a defect that
**disassembling the binary could not catch** - because the binary was a faithful rendering of a
wrong layout.

A `.COM` begins executing at `0100h`. v1 and v2 both put the resident *interrupt handler* there,
so DOS ran the handler as the program's entry point. `AH` was not `08h`, so it took the chain
path - `jmp far [cs:old13]` - while `old13` still held the file's zero bytes. A far jump to
`0000:0000`, executing the interrupt vector table as code. The machine died **before the handler
was ever installed**, which is why no banner ever printed.

```
If the first instruction at 0100h is not a jump to the setup code, nothing after it matters.
```

One line of disassembly. It would have caught this before the file ever reached the machine.

### The half of this that is a diagnosis failure, not a coding one

The first hang was written up as settled: `retf 2` discards the stacked FLAGS, so the handler
returned with IF clear and killed the timer. That explanation **fitted every symptom and was
never reproduced**. When v2 was finally run by hand it wedged the shell instantly *printing
nothing*, while COMrade stayed responsive at 25 ms RTT - interrupts were plainly fine, which by
itself disproves the IF theory, and "the banner never printed" rules out every theory downstream
of *the handler ran at all*.

That is technique 81 broken in the most ordinary way: **a fix credited without the failure being
reproduced is a guess.** The `retf 2` bug was real and the `IRET` fix stays in - it simply was
not this bug, and believing it was cost the second hang.

### And the deployment rule it earns

**Never install an untested `INT 13h` hook from `AUTOEXEC.BAT`.** The failure mode is an
unbootable machine that needs the card pulled and put in a reader. The equivalent test costs one
reboot: leave `AUTOEXEC.BAT` alone, boot normally, start COMrade, and run the `.COM` by hand from
the prompt. A hang then costs a power cycle and nothing else, because the next boot is clean by
construction.

Full writeup, retained with the retired driver:
`docs/archive/fd08fix_superseded/README.md`.

## Technique 115: an answer that is another question is a lead, not a dead end

The owner's framing, 2026-09-12:

> *"a question might not always lead to an answer but maybe another question and that's a lead
> if ever i see it - of course we answer the actual question and we measure and confirm or deny
> it but always take a lead on what could it point us towards"*

Two halves, and **both** are obligations. Skipping either one is a different failure:

1. **Answer the question that was asked.** Measure it. Confirm or deny it. A lead does not
   discharge the original question, and "that turned out to be interesting for another reason"
   is not an answer to the person who asked.
2. **Then ask what it points at.** The value of a question is not capped by its own answer.

### The worked example this was written from

@andrew-hoffman asked on #23 whether ISA DMA pays the same wait-state penalty as PIO. The
literal answer is **no lever**: the XT-CF is a PIO-only card with no DRQ/DACK, so the device we
most want faster cannot use DMA at all. Filed as closed, that is where it ends.

The owner refused the filing - *"perhaps DMA is a lever if we flip it on its head, not going
after the card itself but the machine it sits within"* - and the same question, asked of the
machine, produced three:

| | |
|---|---|
| **E5a** | DMA on *this* machine overlaps with CPU work, because the 386 runs from local RAM and cache while the 8237 holds the bus. On a stock XT the 8088 stalls. Inboard-specific, and it strengthens his case |
| **E5b** | Channel inventory: 0 refresh, 1 SB Pro, 2 floppy - **3 appears unused.** An idle resource on a machine whose bottleneck is the bus |
| **E5c** | ⚠ **A correctness problem, not a speed one.** E1 had just moved 384 KB of conventional RAM onto the Inboard. A bus master never consults the 386 page tables - which is why `$386.SYS` carries `maint_dmabank` and stages INT 13h transfers around remapped memory. So: can the 8237 still reach it? Sound and floppy allocate there **today** |

E5c is the point. Nobody asked it, it was not visible while the question was scoped to one card,
and it is the only one of the three where the answer could mean something is **currently wrong**
rather than merely slow.

### The discipline that keeps this from becoming drift

A lead is not a licence to wander, and this project has already paid for open-ended wandering
(see "How to spend a session" in `CLAUDE.md`).

- **Write the lead down; do not chase it now.** E5a/b/c went into the ledger with sizes and a
  measurement each. None was executed that session.
- **Say plainly which is measured and which is inferred.** E5a is marked unverified. E5b says
  "confirm the inventory" rather than asserting channel 3 is free.
- **Do not let a lead inherit unearned confidence from the question that spawned it.** E5c is
  explicitly *not* offered as the cause of #18 - #18 predates E1, so E1 cannot be its cause. It
  is recorded as the same bug class, worth excluding, and as the first thing to check if #18
  ever reproduces more readily after E1.
- **Rank it and move on.** It entered the agreed order as item 3, behind two levers that already
  have numbers.

### Related

- Technique 104 and the "both sides of the connector" section of `docs/bus_optimisation_plan.md`
  - the same move applied to the XT-IDE socket, which is where it first paid.
- [[feedback-optimise-for-bus-occupancy]] - never rank a lever out for being small. This is the
  companion rule: never rank a question out for having a boring literal answer.


## Technique 116: when a boot costs an hour, model the device - and drive it with the UNMODIFIED hardware probe

2026-09-11/12. The LS-120 had cost days at roughly one boot per iteration, with the owner a floor
away from the machine and no visibility into anything. Building an EPAT bridge model for 86Box
took part of a day and produced, on the first working run: a full ATAPI INQUIRY, a 512-byte
READ(10) verified byte-for-byte, and **the "media is not formatted" failure reproduced with the
same error register (`64`, sense key 6, UNIT ATTENTION) the real drive returns.**

Full writeup: `docs/epat_emulation_result_2026_09_11.md`.

### The rule that made it evidence rather than a demo

**Drive the model with the probe that ran on the hardware, byte for byte.** The emulation runs
`docs/captures/2026-09-11_ls120/INQ9.SCR` and `RD10.SCR` **unmodified**. If the probe is rewritten
for the bed, the two sides stop exercising the same path and the result proves nothing - this
project has already lost two sessions to exactly that (the probes wrote the CDB as register
writes while the driver used a block write, and the difference hid the real bug).

### ⚠ What a model will NOT show you

**Timing.** The bridge completes immediately and models no drive latency, so the spin-up timeout
- a real, open bug - **cannot** reproduce there. Tune timeouts on the bench, logic in emulation,
and say which is which.

### Make the bed's failures distinguishable from the device's

Three of the four failures during bring-up were the bed, not the code:

- the config section is `[Other removable devices]`, **not** `[Removable disks]` - the wrong name
  parses silently and creates nothing (technique 4 again);
- `-V` is `--vmname`, not verbose - it swallows the next argument and 86Box does nothing;
- `86box_upstream` **cannot boot Windows 95** - those fixes live in `86box_full`, exactly as the
  boot inventory warns, and `86box_full` has no heartbeat hook so there is no progress
  visibility. Pick the build for the layer you are testing.

And the one that cost most: **poison the output and drop stage markers.** `DEBUG` ran, exited,
and wrote nothing; an empty output file looked exactly like a probe that found nothing. Two
one-line markers either side proved it had run, which pointed at stderr - MS-DOS 6.22's `DEBUG`
refuses to run under DOS 7 and says so on a handle DOS cannot redirect. See
[[feedback-a-self-test-must-be-able-to-fail]].

## Technique 117: a fresh 86Box bed needs the device NVRAM, and the BUILD is a variable - read the run record, not the handoff

2026-09-12. Eight boots were spent bisecting disk images, the LS-120 driver, the EPAT bridge and
the ATI display VxD against a `Windows protection error`. **None of them was the cause.** Two
things about the *bed* were, and both are cheap to get right.

### 1. Copy `nvr/` from a configured bed, or NOTHING boots

A new VM directory starts with no `nvr/`, so 86Box creates blank device NVRAM. On this machine
that is fatal: `vm_xtide_mpd/nvr/mach8.nvr` is **128 bytes** of Mach8 configuration, and without
it Windows 95 dies with a `Windows protection error` during display init - **on every image,
including known-good ones**.

This is technique 65 one level out. There, a Win95 device *node* with no resources kills the
driver bound to it. Here, a *card* with blank NVRAM kills the VxD that drives it. Same shape,
different layer, and the symptom names neither.

```bash
cp vm_xtide_mpd/nvr/mach8.nvr <newbed>/nvr/
```

### 2. Which BUILD ran the successful boots is a variable - and the handoff can be wrong about it

`docs/next_session_2026_09_13.md` stated *"`86box_upstream` cannot boot Win95 (fixes live in
`86box_full`)"*. **The opposite is true.** Every successful Win95 run in this project used
`86box_upstream`, and `86box_full` reproduced the protection error on every image tried.

The evidence was free and already on disk - 86Box writes the emulator path into its own logfile
header, and `vm_xtide_mpd/stdout_wordxfer_stride2.txt` (a run that worked) says:

```
# Emulator path: C:/Users/lycet/RiderProjects/86Box-Inboard/86box_upstream/build/src//
```

**Before adopting a bed, grep the stdout/log of a run that is known to have worked and take the
exe path from it.** One `head -12` would have replaced eight boots. Technique 70 says verify the
binary against `git log`; this is the companion - verify *which* binary the working result came
from, because a project with several trees has several answers.

### The discipline that would have caught both in one run

**Run the known-good image FIRST, in the new bed, before testing anything you care about.** It
was run fourth. Technique 59 already says "check that your control is a control"; the addition is
that a *new bed* invalidates every control you think you have, so re-establish one before the
first real experiment. Until a bed has booted something known-good, every negative result from it
is void - it is technique 86's `Initing` trap applied to the harness rather than the driver.

### What the exonerations were still worth

Removing a component and seeing the symptom persist is a real result even when the component is
innocent. By the time the bed was fixed, the LS-120 driver, the EPAT bridge, the ATI VxD, the
SCSI chain and four disk images were all cleared **by measurement**, so none of them needed
revisiting. That is the consolation prize for a botched control, and it is not nothing - but it
cost seven boots to learn what one control run would have told us.

### And BOOTLOG cannot locate this crash - check the file LENGTH across runs

Three failing runs produced `BOOTLOG.TXT` of **byte-identical length (8361)** ending on the same
line. That is a buffer-flush boundary, not a death point. An early reading of "it died at
`ati.vxd`, the next line" was unsound and sent a boot after the display driver.

**When a log's last line is the evidence, compare its length across runs.** Identical lengths
mean you are reading where the buffer stopped, not where the machine did.

## Technique 118: a PROBE must not change state — and check what it leaves behind

2026-09-13, and it cost two boots and a false "we introduced a delay".

`LS_DetectEcp` tested for an ECP port by writing a mode byte to the ECR at `base+402h`,
reading it back, and **leaving it there**. On a port with ECP enabled, any ECR mode with
bits 7:5 set makes that port **bidirectional** - and the nibble transport reads ATA status
through exactly that path. So the probe silently broke the fallback it was probing for:
boot stalled with 12,588 status reads and **not one command issued**.

`LS_EcpLeave` had the identical flaw, restoring to byte mode rather than SPP mode, which
would have broken every register read after the first block transfer.

**The rule: read the old value, probe, put it back — and put it back before deciding**,
not after, so an early exit cannot skip the restore.

```asm
	in	al, dx
	mov	bl, al		; whatever it was
	mov	al, PROBE
	out	dx, al
	in	al, dx
	mov	ah, al		; the answer
	mov	al, bl		; RESTORE FIRST
	out	dx, al
	;  ...now decide, using AH
```

**Corollary, and it is the same bug one layer out:** an absent setting must not clobber a
default. `LsParseMode` returned 0 for "MODE= not stated" and the caller stored it
unconditionally, zeroing a build-time pin - so every `-Mode ecp` build silently ran the
fallback. Caught only by **measuring the transport** (nibble-read counts) rather than
trusting the build flag. Same family as technique 81.

## Technique 119: when a theory has failed twice, LOG IT — the cheapest line beats the third argument

Three separate times on 2026-09-13 a reasoning pass was wrong and one log line was right,
in a single boot each time. This is the core principle of this file restated where it keeps
being forgotten: **live evidence over static reasoning**, including reasoning about your own
code.

| the failing argument | the one line that settled it |
|---|---|
| "the ECP handshake must be wrong somewhere" | `[ECPDIAG]` in `lpt.c` case `0x0400` printed **zero ECR writes** - so the window did not exist at all. Registration-order bug, found instantly |
| "the driver is not sending write data" | per-command byte counts showed `WRITE(10)` supplying **0 bytes** where every read was exact |
| "the transport must be faster now" | nibble-per-byte was **unchanged** - the win was buried under 3,000 status polls per command |

**Make the diagnostic unconditional and narrow.** `lpt_log()` is gated behind
`ENABLE_LPT_LOG`, so those calls compile to nothing (technique 28's silent no-op) and
enabling it unleashes every LPT access (technique 93's firehose). `pclog()` gives one
unconditional line and nothing else.

**And count per operation, not in total.** "136,784 bytes moved" told me nothing; bytes
*per command* - INQUIRY 36, SENSE 14, READ CAPACITY 8, READ(10) 512 - proved every read
exact and isolated the write in one pass.

### Addendum to technique 112: prove the dump's coverage, with an example

`SD120PPD_SYS.asm` had been the project's DOS-driver disassembly for days and covered
**0x2074-0x4E50 - 21% of the file.** It began at the strategy entry and stopped at the
first undecodable byte; 44 KB was never read, including the four phase waits and the
complete timeout table. A full sweep with resync is 26,095 instructions over all 56,198
bytes. **Print the address range and compare it against the file size before reading a
line of it** - technique 112's rule 2 with a number attached.

---

## Technique 120: test with a GENUINE workload, and never instrument per byte

Four gotchas from 2026-09-13, all of which produced a wrong reading of the machine before
they were understood. Together they are one rule: **make the test resemble what somebody
would actually do, then keep the instrumentation small enough not to change the answer.**

### 120a. A per-byte trace is a stall, not a diagnostic

Technique 93 says a diagnostic can throttle the emulator into looking *correct*. It also
throttles it into looking **stalled**, which is worse, because the owner is watching a
progress bar that has stopped.

Two log lines were left in for a bulk file copy - one per byte supplied to an ECP read, one
per nibble of every register read. A folder copy through Explorer produced:

| lines | source |
|---|---|
| 1,140,876 | per-nibble register trace |
| 164,930 | per-byte ECP read |
| 150 | the per-second heartbeat |

**67 MB in twenty minutes, and the log then grew at ~1 KB per 15 s** - the log had become
the slowest thing in the machine. The owner reported the UI unresponsive and the copy
stalled, and he was right about the symptom and it had nothing to do with the driver.

- **Instrument per COMMAND, never per byte.** Bytes get counted into a census and printed
  once at the end of the operation (technique 119). One line per `CDB`, per data phase, per
  completion.
- **Before any bulk-transfer test, grep your own diagnostics for anything on a per-access
  path** and take it out. The question each one was added to answer is usually already
  answered.
- **Symptom to recognise:** the emulator alive, EPAT/device traffic present but minutes
  apart, and the logfile growing in kilobytes. Measure the log's growth rate before
  concluding anything about the guest.

### 120b. The owner's real-use test is the acceptance test

A scripted `COPY C:\COMMAND.COM D:\` verified a 92 KB write byte-exact and proved the
transfer cap worked. The owner then dragged a **folder** across in Explorer and found the
throttle above within minutes. His framing, and it is the right one:

> *"my tests are genuine use so it's why i do them"*

A synthetic single-file copy is not the same workload as a directory: different sizes, many
opens and closes, directory and FAT churn, a progress UI with its own expectations. Build
the automated test because it runs unattended and verifies from outside the guest - and then
**hand the bed back for a real one before believing the result**. Related: technique 98.

### 120c. A force-killed run loses the guest's write cache

The guest's own `DIR` listed a 92,870-byte file on the medium. `fatls.py` on the image said
**not found** - the harness had force-killed 86Box with the data still in Windows' cache.

**Verify from the host, and only after the guest has flushed.** A `DIR` inside the guest is
not evidence that anything reached the medium, and neither is an application reporting
success. Same family as technique 79, one layer out.

### 120d. Substitute the other transport before blaming the one you changed

A 30,720-byte `WRITE(10)` started and never completed on the new ECP path. The obvious
reading was that the new code broke it. Rebuilding the *same driver* with `-Mode spp` - the
proven transport, otherwise identical - stalled at the identical point.

That is technique 94's "substitute a known-good component" applied to a build switch rather
than a whole driver, and it cost one boot. The fault was the transfer SIZE: a transfer is
moved inline at one byte per port access, so 30,720 bytes is ~170 ms with the system held,
and the nibble path holds IF clear throughout. **When a driver has two selectable paths for
the same job, running the other one is the cheapest bisect available.**

### 120e. Corollary on "corruption"

An 8-byte change at offset 3 of a FAT boot sector is the **OEM ID field**, and Windows 9x
writes `"IHC"` there - CHICAGO reversed - as its Volume Tracker signature, on any access.
Not corruption. <https://www.os2museum.com/wp/the-ihc-damage/>, named by @andrew-hoffman.

The general rule: **a difference that lands exactly on a semantic field boundary is somebody
writing that field, not a transport dropping bytes.** A transport fault does not respect
structure. Before calling a diff corruption, check whether it fits a field.


---

## Technique 121: in a DEBUG script, an out-of-range short jump DELETES ITSELF

2026-09-14. Three reboots of the owner's machine, and the cause is four bytes.

`DEBUG`'s `a` command is not an assembler with error handling. When a line does not
assemble it prints its own message, **re-prompts at the same address, and carries on with
the next line**. The instruction is silently absent from the code and every later line
assembles at the address it would have occupied. Nothing fails; the program is just
missing a piece.

`gen_rw_probe.py` emitted:

```
a 1A00
jcxz 1AA0        ; +158 from the next instruction. A short jump reaches +127.
```

so the guard never existed. That guard's own comment: *"a device that offers nothing gives
cx=0, and without this the loop runs 65536 times and walks over the probe's own code. That
wedged the box once."* It then wedged it three more times.

**Rules:**

- **Compute every short jump's displacement before emitting a DEBUG script.** `jz`, `jnz`,
  `jb`, `jcxz` and friends reach -128..+127 from the *following* instruction. A generator
  that lays blocks out at fixed addresses will cross that as soon as a block grows.
- **When a target is out of reach, trampoline** - put a 3-byte near `jmp` in a nearby gap
  and jump to that. `tools`' own fix: `jcxz 1A2A` where `1A2A` holds `jmp 1AA0`.
- **Symptom to recognise:** a probe that hangs identically no matter what you change about
  its *timing*. Cutting the wait budget eightfold changed the runtime not at all, which is
  what finally proved the waits were never involved.

### 121a: a layout check must cover DATA against everything, not blocks against blocks

The same generator had three more bugs of the same family, all invisible to a check that
only compared each code block against the next block's start:

| | |
|---|---|
| `MARK` at `0580`, slots at `0600-067F` | inside a main block that had grown to `0716` - the probe wrote its results into its own instruction stream |
| inserting one CDB | pushed the media `READ(10)` CDB onto `1D00`, which was the slot base |
| `MARK` at `1EA0` | landed exactly on `SLOTS+0xA0`, the one result the run existed to collect |

**Check every pair that can collide:** code vs code, data vs code, data vs the constant
tables, and data vs other data. And **sort blocks by address, not by their order in the
emitted list** - blocks get appended in whatever order reads well.

### 121b: prove each guard fails on the bug it was written for

Every guard above was verified by putting the original broken value back and confirming the
generator refuses:

```
MARK (0580-0580) lands inside the code block at 0100-0716
SLOTS (1D00-1D9F) overlaps the CDB table at 1C00-1D1F
MARK (1EA0) is inside SLOTS (1E00-1EA7) - it will overwrite a result slot
1A00: jcxz 1AA0 is +158 away - short jumps reach -128..+127
```

This is [[feedback-a-self-test-must-be-able-to-fail]] applied to tooling. The third guard
was written believing it covered the fourth bug; it did not, and only the deliberate
failure test showed that.

### 121c: a generator that has never produced a working run is not a proven artefact

`gen_rw_probe.py` was treated as proven for three reboots. It had never run successfully -
there is no `RW.OUT` in `docs/captures/2026-09-11_ls120/` beside the INQUIRY and READ
captures, and its own `WRITE_TEST` still carried the comment *"set it true once READ(10)
returns a valid boot sector"*. **Before trusting a tool, look for its output, not its
source.** Technique 89 says an artefact under test must be traceable to a commit; this is
the same rule for the instrument rather than the subject.

---

## Technique 122: one timeout constant serving two different waits

Same session. The probe bounded every status wait with one constant. Cutting it to make a
*failing* run fail fast also cut the wait that settles the **ATA soft reset** - and a drive
coming out of SRST needs seconds, not milliseconds.

| budget | result |
|---|---|
| `--spin 2000` (~0.29 s) | every command after the reset returns status `C1`, error `04` (ABRT), **byte-identical across two runs** |
| `--spin FFFF` (~2.3 s) | the identical script reads LBA 0 correctly, first attempt |

The byte-identical repeat is what ruled out a spin-up race: a drive that was still starting
would have given a different answer the second time.

**The rule, and it is the same one the driver needs:** a **reset settle** and a
**per-command status poll** are different waits with different orders of magnitude, and
they must not share a budget. In a state-machine driver the long one is a state polled
across ticks; the short one is a bounded spin inside a step. Collapsing them into a single
constant guarantees that tuning for one breaks the other.

Corollary for this project: `LS_SPIN_RESET = 2000` (~92 ms) cannot work, and re-pulsing
SRST on every retry restarts the reset rather than waiting it out.

### 122a: a check that resets destroys what it is measuring

`FORMAT UNIT` runs inside the drive for minutes. Every probe run here begins with an SRST -
and **SRST aborts an in-progress format**. A format was fired and then "checked" 90 seconds
later by an ordinary probe, which would have killed it; the disk came back untouched and
the run proved nothing in either direction.

Technique 45 says heavy instrumentation can change which bug reproduces. This is the
sharper case: the instrument's *setup* undoes the operation. **Before polling a long
device-side operation, ask what your probe does on the way in.** A `--noreset` mode is one
line and makes the difference between a measurement and a void run.

---

## Technique 123: on a component with no readback, BUILD THE INSTRUMENT FIRST

2026-09-18, LS-120, and the owner's own words: *"debug code and logging should
have been considered before, especially with something already taking more than
a week to resolve."* He is right, and the cost is measurable - eight days of
one-boot-per-iteration on a driver nobody could see inside.

### The rule

**When a component can only be exercised by a slow cycle somebody else has to
drive - a boot on a machine a floor away - the first engineering task is a
readback channel, not a fix.** Not the second, not "once we have a theory".

Technique 80 says that after two failed fix-and-run cycles you stop fixing and
start bisecting. This is its companion: **if two cycles have produced no
information, the thing to build is a trace, not another bisect.** A bisect needs
a signal to bisect on. Without one you are measuring the same null repeatedly
and calling it elimination.

Count it honestly. On a five-minute cycle, an instrument that costs two hours
pays for itself in a morning. On a cycle that costs somebody else's evening it
pays for itself on the first use.

### A build switch is not an instrument - check the ARTEFACT

`build.ps1` offered `-DbgPort` and the ledger showed eight builds using it. The
source had not contained `LS_DBGPORT` for days. The flag added a `-D` nothing
consumed, the build succeeded, and the switch looked like working instrumentation
to everyone reading the build script.

That is technique 28's silent no-op in a new place. **Grep the source for every
switch the build script offers, and confirm the emitted binary contains the
code** - here, `mov edi, 0xb9000` and the ring magic, read out of the linked
`.MPD` with `tools/pedis.py`, not out of the `.ASM`.

### The channels available on THIS machine, and which are dead

| channel | verdict |
|---|---|
| COMrade `mem_read`/`file_read` | **DOS only** on real hardware. Useless while Windows runs |
| `-DbgPort` (port I/O the emulator prints) | bed only - there is no such port on the 5160 |
| `BOOTLOG.TXT` | IOS writes it; we cannot add to it. And `Init Success` is printed for a driver that merely LOADED (technique 86), so it says nothing about our code |
| `IOS.LOG` | only written for failures IOS considers notable |
| file I/O from a miniport | not available |
| speaker / port `0x61` | **do not** - bit 7 is the XT keyboard-latch acknowledge (technique 37) |
| **a ring-0 store to low physical memory** | **works** - see below |

### The channel that works, and why

Windows' VMM identity-maps the first megabyte, so a ring-0 store to linear
`0B9000h` **is** physical `0B9000h`. That is text-mode VRAM page 1: nothing in a
VGA graphics session writes it, DOS rewrites only page 0, and Ctrl+Alt+Del sets
`40:72 = 1234h`, which makes POST skip the memory test - so the contents survive
a warm reboot into DOS, where COMrade's `mem_read` can collect them.

Write **ASCII records** so nothing has to decode them - `TTTT=XXXXXXXX<CR><LF>`
reads correctly straight out of a `mem_read` dump. Keep a running record count
in the header so wrap is visible rather than silent.

Shipped as `-Trace` in `drivers/imation_ls120_mpd/build.ps1`, with
`LS_TRACE_BASE` overridable so a fallback address costs a flag, not a source
edit.

### ⛔ Prove the channel before believing one record

**A channel that silently drops writes is indistinguishable from a driver that
never ran.** A VGA in a graphics mode may leave `B8000` unmapped, in which case
every store goes nowhere and the trace is empty for the wrong reason.

The test, and it is one DOS boot: poison the address, boot Windows, warm-reboot,
read it back. If the poison is gone the page is not retained and the instrument
is worthless. This is
[[feedback-a-self-test-must-be-able-to-fail]] applied to the instrument rather
than the code under test, and technique 116's "drive the model with the
unmodified hardware probe" one step earlier.

**And test the instrument in the bed before hardware** - the bed proves the
records are written and the read-back procedure works. It does **not** prove the
retention question, because the bed's video is a model. Two different claims;
say which one a green bed run supports.

---

## Technique 124: a "measured facts" file launders inference into fact unless every row says which it is

2026-09-18. `drivers/imation_ls120/MEASURED_FACTS.md` opens with *"Every number
here was measured. None is inferred, and none should be measured again."* Two of
its rows were neither measured nor true, and because the file forbids
re-measuring, they were quoted back as settled for a whole session. The owner
had corrected the same point **in every session** before it was finally checked.

| row | what it actually was |
|---|---|
| "ECP block streaming - the bridge does not do it" | a run 23 minutes OLDER than the discovery that 1284 negotiation is mandatory, whose script contains no negotiation at all. Void by the file's own table |
| "An ECP register read is SLOWER than nibble" | an instruction COUNT off the vendor's binary. ECP and nibble have never been timed against each other on this hardware |

### The rules

- **A file that says "do not re-measure" carries a duty the row itself must
  discharge: say whether it was measured, counted, or inferred.** Without that,
  the file's authority attaches to every line equally, and the weakest line
  inherits the strength of the strongest.
- **Check a capture's TIMESTAMP against the discovery it depends on.** One `ls -l`
  ordered the ECP captures and settled it: the "failure" predated the
  prerequisite. Technique 110 says a result from a run missing its control is not
  a result; this is how you SPOT one after the fact.
- **A negative result needs its prerequisites listed next to it**, or it cannot
  be audited later. "Block streaming failed" is unfalsifiable; "block streaming
  failed, negotiation not attempted" is obviously void.
- **When the owner repeats a correction across sessions, stop and check the
  primary capture.** Repetition is the signal that a written record is wrong,
  not that the point needs explaining again. Reading `ECPNOW.SCR` took two
  minutes and overturned a claim that had survived a week.

### The handover at session start is a statement of CURRENT state

The worst part of this one: the session's own handover opened with the commit
subjects

    Gate every ECP read on the ECR, as the vendor does
    Terminate the 1284 phase, and ECP works

and the same line was in `git log` in the session context. A stale row in a
document was still allowed to override it, for a whole session, after repeated
correction.

**A handover, and the newest commit subjects, are a primary statement of where
the work actually got to.** When a document contradicts them, the document is
the thing that needs its provenance checked - not the handover. Technique 113
says establish current state before proposing anything; this is the failure mode
where current state was established, handed over, and then argued with.

### And do not let one component's behaviour become the bus's

The vendor's `ECP Read` at `3CCEh` is a REGISTER path that returns one byte. That
was written up as "ECP block streaming is not a thing on this bridge" - a claim
about the hardware drawn from a claim about one routine, and contradicted by the
vendor's own BULK path at `4458h` documented two lines away. Same shape as
technique 95: a property of the test article became a property of the board.

---

## Technique 125: a port your driver drives but does not CLAIM is a conflict no tool can show you

2026-09-18, LS-120. The owner reported an Explorer hang and, reasonably, looked
at the device node's I/O range - the one thing Device Manager offers. It was
`0278-027F`, then `03BC-03BF`, and the hang changed with it.

Neither is the port the driver uses. `LsFindAdapter` takes `AdapterSettings`
(`PORT=0x378`) in preference to `AccessRanges`, and the hive confirms the string
is present. That design was deliberate and is right - technique 97 adopted it
precisely to stop a mis-assigned node breaking the driver. The cost nobody had
written down is that **it decouples what the driver drives from what the system
believes it owns.**

Reading the whole hive rather than our own node found the real state:

```
ForcedConfig  378-37A   DeviceDesc  ECP Printer Port (LPT1)   *PNP0401
ForcedConfig  3BC-3BF   DeviceDesc  LS-120 EPAT ...           (ours)
```

Windows' own parallel-port driver holds `0378-037A`. We drive it unclaimed.
**CONFIGMG has nothing to arbitrate, so Device Manager is silent, and it will
stay silent however long anyone stares at it.** `LPTENUM` and `SPOOLER` both
initialise in the same boot and LPTENUM performs 1284 negotiation on that port -
which, on a peripheral that must be 1284-terminated or every nibble read returns
`F5`, is not a theoretical clash.

**Rules:**

- **Whenever a driver takes its address from anywhere other than its own node -
  a Settings string, a build-time pin, a probe - enumerate every OTHER node's
  resources and check who owns that address.** One printable-run scan of
  `SYSTEM.DAT` for `ForcedConfig`/`BootConfig`, decoding the little-endian word
  pairs, lists the whole machine in one pass. Decode a known-good node in the
  same pass (the floppy's `3F2-3F5`) to prove the decode.
- **Do not explain a symptom with the resource the user happened to look at.**
  The `0278` vs `03BC` difference is real, was reported honestly, and remains
  **unexplained**. Recording it as unexplained is the correct outcome; inventing
  a mechanism for it would have buried the finding above.
- **The corollary for our own INF convention:** an `AdapterSettings` base is an
  override, not a claim. If the address belongs to another driver, say so in the
  INF next to the setting, because nothing downstream will.

---

## Technique 126: characterising a storage device before writing its driver

2026-09-18 spent a hardware session mapping an ATAPI drive end to end over DOS
COMrade, and the method transfers to any storage driver this project writes
next. It answered, in one evening: every media state, every drive state, the
full mode page set, the geometry, the drive controls, and which of two
transports actually moves data. Several of the steps exist because they caught
a wrong answer on the way.

### 126a. Derive every probe from ONE capture proven on the machine

Take a capture that has run byte-identical on the hardware - here `INQ9.SCR`,
re-run and diffed against its own capture from a week earlier - and produce
each new probe by changing **only**:

1. the CDB,
2. the byte count programmed into the task file,
3. the number of bytes the data-in loop collects,
4. the dump range.

Print the diff before running. Four lines means the harness is a **control,
not a variable** - if a probe misbehaves, it is the CDB, because nothing else
moved. A dozen probes were built this way in minutes; none of them needed
debugging.

Two shapes need more than four lines, and both are worth knowing:
- a **no-data-phase** command (START STOP UNIT) needs the data-in call removed
  entirely - left in, with a byte count of zero, the loop counter wraps to
  65536 iterations;
- a **no-reset** variant needs the SRST pulse removed - see 126b.

### 126b. The harness's own reset hides the answer

A probe that pulses SRST raises UNIT ATTENTION, and **every non-exempt command
then aborts** - status `51h`, error `64h` (sense key 6). INQUIRY is exempt,
which is the only reason the original probe ever worked; READ CAPACITY and
MODE SENSE are not, and both came back empty with a plausible-looking buffer.

Worse, **an SRST queues more than one condition** and each REQUEST SENSE pops
exactly one: `29h` POWER ON/RESET first, then `28h` MEDIUM MAY HAVE CHANGED. A
single sense read does not drain the drive.

So: keep two forms of each probe, one that resets and one that does not, and
**run a REQUEST SENSE (twice) first**. State that ordering as a prerequisite
wherever the probes are documented - a query run without it aborts, and that
is the probe's fault, not the device's (technique 110).

### 126c. Characterise every DEVICE state, not just the working one

Before trusting any presence or readiness test, measure what the bus actually
reads in each state. For this drive:

| state | nibble status | discriminator |
|---|---|---|
| present, ready | `50h` | - |
| present, settling | `80h` then clears | BSY clears |
| **powered off, connected** | **`80h` forever** | BSY never clears |
| **disconnected** | **`77h`** | idle-port pattern |
| *(never observed)* | `FFh` | - |

**The driver's only absence test was `FFh`, which never occurs.** Both genuine
absence cases read something else, so the fast path was dead code and the
driver reached the right answer only by exhausting its settle budget.

Two more traps from the same pass:
- **a raw port read cannot tell a switched-off device from an idle one** -
  `0x379` read `00` in both cases; only the probe distinguished them;
- **the device signature is not a presence test** - the ATAPI `14 EB` came back
  from a drive that was switched off.

### 126d. Characterise every MEDIA state, and do not trust one bit

| state | mode header | medium type | WP |
|---|---|---|---|
| writable | `00 66 31 00 ...` | `31h` | 0 |
| write-protected | `00 66 31 80 ...` | `31h` | 1 |
| **no media** | `00 66 00 80 ...` | **`00h`** | **1** |

**An empty drive reports write-protected.** Any code reading the WP bit alone
calls an empty drive a protected one. Read the medium type first, or use
READ CAPACITY, which fails unambiguously with `MEDIUM NOT PRESENT`.

Ask the owner to toggle the media tab and eject the disk - three states, three
captures, and the pair differs by exactly one bit, which is what proves the
measurement rather than a story about it.

### 126e. Time with the GUEST's clock, and interleave the arms

A host-side stopwatch puts the link's round trip (~34 ms here) inside the
measurement. Put the timestamps in a batch **on the machine**:

```
ECHO. | TIME > C:\TT.TXT
DEBUG < C:\A.SCR > C:\A.OUT
ECHO. | TIME >> C:\TT.TXT
```

And **interleave A,B,A,B** rather than A,A,B,B: identical runs of the same
script varied 11.75-16.86 s here, a 1.43x spread from drive state alone. Run
the arms alternately or the drift reads as a difference.

### 126f. A fast result usually means nothing happened

An ECP arm came back at a constant **0.38 s** against SPP's 15 s - an apparent
43x win. It was a mangled batch file: shell `printf` turned `\E` into an ESC
character, the input redirect failed, and COMMAND.COM aborted the line
**before creating the output file**. The tells:

- the output file **did not exist**, and
- the time was implausibly *constant* across runs.

Then the next arm ran for real and was still void - full of `F5`, the poisoned
-port signature. **Check the artefact, not the elapsed time.** Specifically:
does the output exist, is it the expected size, and does it contain data that
could only have come from the device?

### 126g. Poison the destination, so "no data" is evidence

The decisive result of the session was that an ECP bulk transfer delivered
**nothing** - and that was only provable because the buffers were pre-filled
with `EE`. Absence of data in a poisoned buffer is evidence; absence in an
uninitialised one is nothing at all.

The same pass found the mirror error: a **failed** READ BUFFER returned
`02 00 02 00`, which looked like a buffer capacity and was actually the
previous run's bytes in an un-poisoned region. **Read the phase/status bytes
before reading the data buffer** - a failed command's buffer is not data.

### 126h. Check the A/B scripts are comparable before timing them

Two scripts that differ "only in the transport" were timed against each other
for most of an hour. Reading the diff afterwards showed:

- the ECP arm predated the protocol fix by twenty minutes, and
- the script that *had* the fix did its bulk transfers over the **other**
  transport - it only ever proved the fix for single-register reads.

So no script had ever done bulk over the transport under test. **Diff the arms
and read what each actually calls before believing any timing between them**,
and check the file dates against the date the relevant fix was discovered.

---

## Technique 127: an anomaly is only a finding if the KNOWN-GOOD run lacks it

2026-09-19, LS-120. A bed run of the vendor's DOS driver ended with

```
[0117:0000B929] Illegal instruction 00008B55 (FF)
```

and it was written up as "the vendor driver crashes in the bed", with the
chain scan immediately before it as the suspected cause. A whole line of
investigation - what the model answers for CPP unit IDs, whether `CPP(0x40)`
and `CPP(0x50)` needed implementing - was started on that reading.

**The line appears in 66 of 69 archived runs of that bed, including the
known-good run that enumerated correctly and mounted the volume.** It is
background noise. One command disproved it:

```bash
grep -c "Illegal instruction" <the run that WORKED>.log
```

Technique 88b already says to take the control from the same run, before the
failure. This is its cheaper cousin: **when the archive holds a successful
run, grep it for your anomaly before you explain your anomaly.** An archive of
past runs is a free control population, and the check costs one command
against a file already on disk.

The same pass gives you the base rate, which is the number that matters. "This
line appears in the failing run" is not evidence. "This line appears in the
failing run and in none of the twelve successful ones" is.

### 127a: a provenance record that omits a workload switch makes two logs incomparable

The same session compared a new build's log (2 `READ(10)`s) against archived
runs (42, 70 and 493 `READ(10)`s) and read the difference as a stall in the
new build. The archived runs had almost certainly been driven by a startup
batch exercising the drive; the new one had nothing running after enumeration.

**Nothing in the provenance file said so** - it recorded the driver md5, the
source path and the exe, but not `-Startup`, `-ConfigSys` or `-NoDriver`, all
of which change what the run does. So the archive could not answer the one
question needed to interpret it.

**A provenance record must name every switch that changes the workload, not
just the artefact under test.** Technique 89's rule is that a binary must be
traceable to a commit; this is the other half - **the RUN must be traceable to
its conditions.** Fixed in `tools/ls120_bed_run.ps1`.

### 127b: a bed that cannot fail the thing you fixed cannot test the fix

The change under test was a retry: open the bridge, verify silicon answered,
and on failure widen the frame pulse and open again. The bed's EPAT model
answers on the first frame, always. So the trace read `OPNO = 1` - success on
attempt one - and **the retry never executed at all**.

That is a real result and it is worth exactly what it is: proof the new code
runs and does not regress the success path. It is not evidence the fix works.
Technique 90 in its constructive form - **before running a fix in the bed, ask
whether the bed can produce the failure the fix addresses.** If it cannot, say
so in the same breath as the result, or the green run will be cited later as a
pass.

### 127c: a model added to MAKE a test fail must not block the mechanism under test

Same session. To test a driver fix that issues START STOP UNIT, the bed's
drive model was given a stopped-motor state: answer NOT READY to every
`CHECK_READY` command until START STOP UNIT arrives.

`rdisk.c`'s own command table says:

```c
[0x1b]          = IMPLEMENTED | CHECK_READY,      /* START STOP UNIT */
```

So the new gate blocked **START STOP UNIT itself**. The drive could never be
started, both arms of the experiment would have failed identically, and the
obvious reading - "the spin-up fix does not work" - would have been exactly
backwards.

**Before arming a model that refuses commands, check whether the command that
CLEARS the state is in the set being refused.** A device's own command-flags
table answers it in one grep, and the exemption list a real device implements
(START STOP UNIT, REQUEST SENSE, INQUIRY) is the list to copy.

The general form, and it is technique 45's observer-effect one layer up: when
you add a failure to the environment in order to test a fix, **the failure
must be reachable AND escapable by the exact mechanism under test**. If your
injected failure also disables the escape, the experiment cannot distinguish
a working fix from a broken one - and it fails in the direction that looks
like a confirmed negative, which is the expensive direction.

### ⛔ Technique 75 RETRACTION, 2026-09-19: the Windows miniport DOES take the switches

Technique 75 states, as fact: *"The miniport exposes none of them, no
`AdapterSettings`, nothing."* **That is wrong, and it closed off the shortest
route to a working driver for three weeks.**

`SD120PPD.MPD` parses `AdapterSettings` TWICE, from `HwFindAdapter` (rva
`0x3854`), through one parser at rva `0x32c0`:

| call | 3rd arg | what it parses |
|---|---|---|
| `0x38ca` | **0** | **slash switches** - `cmp ecx, 0x2f` is `'/'` |
| `0x38d6` onward | 1 | `NAME=value`: `BLK DMA ECP MSN NATN NDPC port size` |

The switch letters come from a jump table (index byte table at rva `0x3779`,
handlers at rva `0x3749`). Valid first letters:

```
/a /d /e /f /i /n /p /r /s /w /z        (slot 11 -> 0x35ec is the reject path)
```

And the handlers confirm the second letter:

```
/n at 0x3484:  cmp byte ptr [esi], 0x69   ; 'i'  ->  /ni  IS ACCEPTED
/d at 0x337a:  cmp al, 0x69 / 0x65 / 0x61 ; i, e, a  ->  /di /de /da
```

**So the Windows miniport takes `/ni` - "Skip chipset initialization" - the
same switch that makes the DOS driver safe on this XT.** The `NAME=value`
parameters are undocumented too; the vendor README mentions only `PORT=` and
`IRQ=`.

**How the wrong conclusion was reached, and the rule it earns:** the original
search grepped the binary for switch-like STRINGS and found none. There are
none to find - the switches are decoded by a jump table on single characters,
so no `/ni` literal exists anywhere in the image. Technique 75 already says a
confident negative from a string grep is worse than no search; this is that
failure mode applied to the search that *founded* technique 75.

**Rule: to decide whether a binary accepts an option, find the PARSER, not the
option's name.** A table-driven parser leaves no strings behind. Start from
the routine that receives the argument (for a SCSI miniport,
`HwFindAdapter`'s `ArgumentString`) and read what it calls.

### ⛔ Technique 75 SECOND RETRACTION, 2026-09-19: "EPP IS CLOSED" overstates the measurement

The addendum concludes *"EPP IS CLOSED as a direction"*. What was actually
measured is narrower, and conflating the two closed off the only remaining
fast transport on this machine:

> dropping `/de /db /sf` while keeping `/ni` killed the keyboard

That is **EPP auto-detection** being destructive. It is not EPP **mode** being
unusable, and the vendor binary says the opposite - mode 6 (EPP) is the branch
that **avoids** the 8259-aliasing ports entirely:

```
0x8d78  cmp byte ptr [0x20bd9], 1   ; EPP path
0x8d81  add dx,3 / in / and 0f8 / or 6 / out    ; base+3 only
0x8d96  jmp 0x8de3                  ; never reaches out 0x23 / out 0x22
0x8d98  cmp byte ptr [0x20bd2], 3   ; mode 3 - THIS is the destructive one
```

**`/fe` forces EPP init without probing, and it is LIVE**: set at `0x341d`,
read at `0x26d4`, one instruction after `/ni`, into the same bring-up flags
word. So the combination never tried is *suppress the probe AND force the
mode* - `/de /db /fe` together.

**The general rule: separate a CAPABILITY from its DETECTION before declaring
the capability unavailable.** A destructive probe is a reason to skip the
probe, not to abandon the mode. Ask whether the thing you measured was the
feature or the feature's discovery path.

Worth it because the transports are not close: nibble/SPP costs ~4 port
accesses per byte, EPP costs 1, and on this machine bus transactions are the
entire cost model (technique 109, ~3.9 us fixed sync per access).

### ⛔ ECP is closed ON THE WINDOWS PATH - three configurations, 2026-09-19

> ⚠ **RETRACTED IN PART, 2026-09-20.** The heading used to read "ECP really is
> closed" and the conclusion below used to say two independent implementations
> fail at ECP bulk on this hardware. **That is wrong.** The vendor **DOS**
> driver runs `ECP Read` / `ECP Write` on this machine and the drive works -
> owner-observed at the console, and the owner had to say so several times
> before this file was corrected. See `drivers/imation_ls120/MEASURED_FACTS.md`
> §2y. What the table below measures is the vendor **Windows miniport** with
> `ECP=1`, and that remains closed. Scope every ECP claim to the artefact it
> was measured on.
>
> **The process failure worth keeping:** technique 124 says that when the owner
> repeats a correction, the written record is what is wrong. This file was the
> record doing the misleading, and it was quoted back at the owner instead of
> checked. Repetition is a signal to open the document, not to re-argue.

Recorded so nobody reopens it on theory:

| config | init | first data access |
|---|---|---|
| `ECP=1` | hang | — |
| `ECP=1 IRQ=7` | OK | egg timer |
| `ECP=1 IRQ=7 DMA=3` + SCSIPORT page-latch guard | OK, 891 ticks | egg timer |

Every prerequisite was met on the third run - channel 3 free, the Intek
TK9901 jumpered DRQ3/DACK3, and the 1 MB guard in place so the answer would be
trustworthy. So **ECP bulk fails in our miniport and in the vendor's Windows
miniport** - two implementations, one host path, and both under SCSIPORT.

**It succeeds in the vendor's DOS driver on the same machine and the same
cable.** So the bridge does ECP bulk, the bus does ECP bulk, and the defect is
in the Windows-side implementations. The DOS driver is therefore a *working
reference* for the path we have been unable to build (technique 81: an
implementation that has executed outranks the docs and the disassembly).

---

## Technique 128: attribute the fixed per-access cost before selling a width win

⛔ **Corrected 2026-12-20 (technique 161): the absolute times in 128 and 128a-d are DOUBLE** - the probes read the PIT
in the BIOS's mode 3. Real: I/O byte 2.750, word 1.916, dword 1.491 us/B. Ratios and conclusions stand.

The cost model in `docs/xt_bus_optimisation_roadmap.md` is **~3.90 us fixed +
~1.87 us per byte inside an access**. Everything ranked on "access count, not
byte count" rests on that 3.90 us, and **what it is paid per has never been
established**:

| if the 3.90 us is paid per... | a dword to an 8-bit port costs | width is worth |
|---|---|---|
| **386 I/O transaction** (one `outsd` iteration) | 3.90 + 4x1.87 = 11.38 us | **~51% of the bus term** |
| **ISA bus cycle** | 4 x 5.77 = 23.08 us | **nothing** |

### RESOLVED by technique 109e's own data - the first row is right

An 8-bit slot carries 8 data lines, so a word access to a port there **must** be
two ISA bus cycles; the slot cannot carry sixteen bits. 109e measured
`rep insb` against `rep insw` **on the same port, `031Ch`**, and the word loop
was 35% faster per byte. Two bus cycles, one sync. **So the 3.90 us is paid per
386 I/O transaction, not per ISA bus cycle, and width amortisation is real.**

### MEASURED 2026-09-20 on the real 5160 - and the extrapolation was 10% optimistic

`tools/gen_iowidth_probe.py`, 512 bytes to one port as byte, word and dword,
PIT either side. Two runs at `0x378` and one at `0x278`, spread 0.4%:

| width | us per access | **us per byte** | vs byte-wide |
|---|---|---|---|
| byte | 5.695 | **5.695** | — |
| word | 7.638 | **3.819** | -32.9% |
| dword | 12.729 | **3.183** | **-44.1%** |

Writes fit `sync 3.752 + 1.943 per byte`, against 109e's 3.90 + 1.87 for reads.
The linear fit predicts 2.881 us/byte for a dword; the measurement is 3.183.
**The marginal byte inside a dword costs 2.244 us against 1.943 inside a word**,
so the third and fourth bytes are dearer. Quote **44%, not 51%**.

⭐ **The control is the load-bearing part.** `0x278` decodes to nothing on this
machine and matched the Intek21 to **0.1% at all three widths**. So the cost is
the Inboard synchronising 16 MHz to 4.77 MHz, not any card's wait states -
which means this table applies to **every** ISA device on this machine, and
there is nothing to win by swapping a card.

⚠ Bounds, both of which shrink the prize in a real driver: the probe writes a
register no peripheral answers, so a handshaked bus (EPP nWAIT) extends each
*bus cycle* and will not amortise; and ~9% of the saving is `rep` loop overhead
(512 iterations become 128), not bus.

⚠ **Do not quote a width prize as a percentage without saying which row it
assumes.** This one was quoted as "up to 2x", then ~4%, then ~27%, from the same
measurements, before anyone checked that 109e had already answered it.

### 126i: delete the destination before EVERY copy, not once before the pair

`TBW.BAT` and the first `TBD.BAT` deleted the target file **once, before copy
1**. So copy 1 created a file on freshly-freed space and copy 2 **overwrote an
existing 4 MB file**. Those are different operations - different directory and
FAT work, and on an LS-120 possibly different block handling - so the pair was
never a repeat.

Measured 2026-09-20, DOS+ECP, 4 MB to the LS-120: copy 1 **35.10 s**, copy 2
**42.02 s**. In the Windows runs the order was reversed (51.90 then 43.45), and
that was read as a warm/cold cache effect. **It is not; it is two different
operations, and the direction of the difference is not even stable.**

⚠ This does not invalidate an A/B that compared arm to arm - last night's
stock-against-patched still holds, because both arms had the same flaw. What it
invalidates is **reading copy 1 against copy 2 within a run**, which is exactly
what was used to argue "the downgrade latch never tripped".

Fix: `if exist <target> del <target>` before *each* timed copy. And when the
within-run spread (7-8.5 s here) is the same size as the effect being measured,
say so rather than quoting a mean.

### 128d: an ISA I/O access costs 2.87 us more to START than an ISA memory access

Measured 2026-09-20 with `tools/gen_memwidth_probe.py`, same instrument as 128,
512 bytes copied out of an option ROM. Three runs, two windows, 0.2% spread.

| path | fixed sync | per bus cycle | byte us/B | dword us/B |
|---|---|---|---|---|
| **ISA I/O** (`0x378`, `0x278`) | **3.752** | 1.943 | 5.695 | 3.183 |
| **ISA memory** (`0xD8000`, XT-CF ROM) | **0.883** | 1.978 | **2.861** | **2.190** |
| ISA memory (`0xD0000`, slower card) | 0.864 | 2.901 | 3.765 | 3.113 |

**The per-cycle cost is the same. The fixed synchronisation is 4.25x worse for
I/O.** An XT's mandatory I/O wait state is one clock, 210 ns, of the 2.87 us
gap; the rest is the accelerator serialising I/O the way a 386 must, while a
memory read pipelines.

Consequences, in order of how much they change decisions:

- **Byte-wide memory beats dword I/O** - 2.861 against 3.183 us/byte. A memory
  aperture read one byte at a time is faster than the best port transfer
  possible on this machine.
- **Dword memory is 2.6x better than byte-wide I/O.**
- **The sync belongs to the Inboard, the per-cycle to the card.** Two memory
  windows agreed on sync to 2% and differed by 0.923 us per cycle - about four
  wait states. So a card's zero-wait-state jumper moves the per-cycle term
  only: ~24% on a memory path, worth having, but a smaller lever than choosing
  memory over I/O at all. There is nothing equivalent to win on the port side -
  the undecoded-port control matched a real card to 0.1%.
- Memory is **linear in width**; I/O was 10.5% sub-linear.

⚠ **Reads only.** A ROM cannot be written, so writes to a card's memory
aperture are untested and must not be assumed symmetric.
⚠ The read/write confound was checked, not waved away: 109e measured `rep insb`
*reading* a port at 5.87 us/byte against 5.695 for `outsb`, so I/O costs the
same in both directions and the gap to memory is real.
⚠ The probe self-checks for shadowing - Inboard-local RAM would be an order of
magnitude faster than 2.861 us/byte, so these reads did cross the bus.

⛔ **This rescues nothing that is port-only.** The Lo-tech XT-CF (`0x300-0x31F`)
and the Intek21 (`0x378`) have no data aperture, so width remains their only
lever.

⛔ **CORRECTION 2026-09-21: the T130B avenue is CLOSED, not "unchecked".** This
section used to call the Trantor's `bios_addr` window *"the one place this could
be worth 2x, and it is unchecked"*. It was checked the same day, three
independent ways, and there is no memory window:

1. a `55 AA` scan of `C000`-`E000` found only a floppy BIOS at `0xD0000` and XUB
   at `0xD8000` - **no Trantor ROM at all**;
   (that floppy BIOS chip sits in the **3C509B's boot-ROM socket** - keep the NIC's
   `D0000` boot-ROM window enabled, or the floppy BIOS disappears; owner, 2026-09-28)
2. `T130.INF`'s LogConfig declares `DMAConfig=0` and **no `MemConfig`** - a card
   with an aperture declares one;
3. `T130.MPD` imports only I/O-space calls.

**Do not re-propose it.** It reopens only with a documented T130B memory decode,
or a **T128**, which is the memory-mapped sibling. Record:
`docs/isa_memory_vs_io_2026_09_20.md`.

⚠ **But "no card has an aperture" is a fact about THIS MACHINE, not about ISA.**
Modern ISA cards do move disk data through a memory window -
[ISA-PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM) does exactly that
(*"PicoMEM Disks data transfer done via the emulated Memory"*, 16 KB
granularity). So the finding stands as **card selection guidance**: an aperture
is worth ~2x here, measured, and is a reason to prefer such a card if one ever
goes in this machine.

Full record: `docs/isa_memory_vs_io_2026_09_20.md`.

### 128c: XT-IDE cannot use dword; the EPP data port can

109e closed 32-bit for XT-IDE on a register-map argument, not a bus argument:
stride 2 still decodes A1, so `base+2`/`base+3` are the Error register and a
dword would read three bytes of garbage. **That reasoning does not carry to the
parallel port.** The EPP data register is a *single address*: four bytes of a
`rep outsd` all land on the same port and produce four EPP handshakes, which is
exactly what four separate `out`s would have produced. The Linux `epat` driver
does this in its mode 5 (`r4l`/`w4l`) against this bridge family, and the vendor
miniport links `ScsiPortRead/WritePortBufferUlong` for the same purpose.

So the arithmetic XT-IDE could not collect is collectable on the LS-120 path.
That is the gap: it was written down as closed, and it was only closed for the
card whose register map forbids it.

### 128a: the demoscene method transfers; the demoscene rules do not

- [Trixter, *Optimizing for the 8088*](https://trixter.oldskool.org/2013/01/10/optimizing-for-the-8088-and-8086-cpu-part-1/)
  — "it takes 4 cycles to read a byte, and because the prefetch queue is so
  tiny, smaller code is usually better", and string instructions are "ludicrously
  powerful" because they are 1 byte and self-repeating. **The rule transfers, the
  content does not:** the Inboard's 386 runs cached from card-local RAM, so code
  size is free here. What survives is the shape of the argument — rank by bus
  transactions, not by clock tables. It contains nothing on ISA I/O timing.
- [reenigne, *ISA bus sniffer*](https://www.reenigne.org/blog/isa-bus-sniffer/)
  and [*update*](https://www.reenigne.org/blog/isa-bus-sniffer-update/) — the
  useful idea is the **instrument**: he built a card to watch every bus cycle
  because the timing could not be reasoned out from datasheets. **Neither post
  gives ISA I/O cycle lengths, T-states or IOCHRDY behaviour** — do not send the
  next reader there for numbers. Our equivalent instrument is the emulator, free.
- [reenigne, *The CGA wait states*](https://www.reenigne.org/blog/the-cga-wait-states/)
  — "you can get an extra NOP per word for free because it fits into the wait
  states". The transferable form is **dead time inside a transaction is usable
  time**. On this machine the 386 is hard-stalled during an ISA cycle, so that
  particular gap is not ours; the one that is ours is the drive's nWAIT and write
  latency, during which the bus is idle. That is roadmap lever 5, overlap.

### 128b: ardent-tool's parallel pages are MCA, and mostly do not apply

[Parallel_DMA](https://ardent-tool.com/comms/Parallel_DMA.html) documents DMA on
**PS/2 Type 2/3 ports only** — Interface Control `037B`, Interface Status `037C`,
`16h` into `037D` before DMA, arbitration level 6, enabled through POS. A 5160
has no MCA and no POS, and the Intek21 is ISA, so none of it is reachable.
One number is worth keeping: IBM's own DMA parallel port ran **~5 us between
bytes**, which is the same order as our measured 5.77 us. The "2 MB/s" printed on
an ECP card's box is the spec's burst rate against a fast host bus, not something
a 4.77 MHz XT bus can source.
[Using_Bidir](https://www.ardent-tool.com/comms/Using_Bidir.html) confirms
control-register bit 5 as the direction bit and the write-pattern-and-read-back
detection, both of which we already drive.
[New_Developments](https://www.ardent-tool.com/comms/New_Developments_Parallel_Ports.html)
is Boling on PS/2 Type 1/3 and the Intel 386SL fast-mode port and, despite the
title, **contains no EPP or ECP material at all**.

---

## Technique 129: apply "unverified is not a result" to POSITIVE results too

`CLAUDE.md` says *"a negative result from an unverified run is not a result."*
On 2026-09-20 a **positive** one steered a whole session and was wrong.

The claim: *"DOS+ECP moves the same 4 MB in 35 s against Windows' 43-52 s,
therefore the Windows stack costs 10-18 s and is the bigger lever."* Both
numbers were real timings. Only one arm had ever been byte-checked.

| arm | timed | verified |
|---|---|---|
| Windows + EPP | 43.45-51.90 s | ✅ `FC: no differences encountered` |
| DOS + ECP | 34.55-35.70 s | ⛔ **no `FC` line in the log at all** |

The repeat verified it, and the DOS write is **corrupt**: first 16,384 bytes
correct, then ~62% of bytes wrong, differences spread across all four byte
positions of a dword. An unverified transfer that drops most of its payload is
of course faster than one that delivers it.

### The rules that follow

- **A timing without a verification is not a throughput figure.** It is a
  duration. Write it down as one, and never put it in a table beside a
  verified number.
- **Check the log, not the memory of the run.** The evidence was sitting in
  `T2.TXT` on the card the whole time - two `TIME` stamps and no `FC` line.
  One `grep -c Comparing` would have caught it a day earlier.
- **When two arms disagree in the direction that favours your hypothesis, go
  and check the cheap thing first.** "DOS is faster" was believed because it
  was convenient, and the belief survived a session.
- Technique 79 already says the read-back must come from outside the code
  under test. It does not help if you only apply it to one arm.

### And a corollary about direction

`ls120-ecp-bulk-works-dos-driver-2026-09-20` records the drive "serving" a
36 MB file over ECP, verified. **Serving is reading.** The ECP *write*
direction had never been exercised. **A transport verified in one direction is
not verified in the other**, and on this bridge the write is where it breaks.

---

## Technique 130: build the A/B baseline from the LIVE artefact's ledger flags

Before timing a build against what is installed, find what the installed thing
was built with. `drivers/*/build_ledger.tsv` records `code`, `md5`, `commit`,
tree state and **flags** for every build.

2026-09-20, twice in one session:

| | code | flags |
|---|---|---|
| live on the card | `20535159` | `-DXT_NO_WRITETEST -DXT_POLL_BACKOFF -DXT_FAST_XFER` |
| live in the **bed** | `f8e1e3a2` | the same **plus `-DXT_FORCE_BASE=0300h`** |
| what I first built | `0d7aeecc` | `-DXT_STRIDE=2 -DXT_POLL_BACKOFF` |

**`XT_FAST_XFER` gates the entire `rep insw`/`outsw` path - the shipped 35%/33%
win.** Both of the first builds omitted it. An A/B between them would have
measured a driver nobody runs, and the result would have looked clean.

Note also that **the bed and the hardware were on different builds**, so a bed
number and a card number were never comparable either.

### The procedure

1. Hash what is installed: `python tools/pe_codehash.py <file>` - the **code**
   hash, not md5. The PE carries a timestamp, so md5 moves between identical
   builds and code does not.
2. Find that code hash in the ledger. Take its flags **and** its commit.
3. Build with exactly those flags and check the code hash **reproduces**. If it
   does not, the source has drifted and the difference is not your change.
4. Only then add the one flag under test.

Step 3 is the part that pays. Today's HEAD reproduced `20535159` and
`f8e1e3a2` exactly, which proved in one command that the source had not moved
under either baseline - and that the new `ifndef`-guarded option left the
default path byte-identical.

⚠ A build that prints `tree DIRTY` cannot be rebuilt from a commit. The build
script says so; believe it before deploying anywhere a conclusion is drawn.

---

## Technique 131: the bed pre-flight - four things, before the run, every time

2026-09-20 burned roughly two hours on setup errors, not on the bug. Every one
would have been caught by a check that takes seconds. Do these four **before**
launching, and name the answer you expect.

### 0. Launch 86Box ONLY through `tools/bed_launch.ps1`

Every hand-rolled launch has eventually put a modal dialog on the owner's
desktop. The script refuses instead:

| trap | what the owner sees | the script's check |
|---|---|---|
| a Qt build without `C:\msys64\mingw64\bin` on `PATH` | a Qt5 *System Error* box (`Qt5Core.dll` not found) | every imported DLL resolved before launch; MSYS bin prepended |
| `86Box.exe --help` | a message box of command-line options - on Windows it does not print to the console | never run it; the flags are `-P` and `-L`, read from `src/86box.c` |
| a mouse in the config | 86Box grabs the pointer on a click | refused unless `-AllowMouse`. ⚠ **The owner wants the mouse installed** (2026-09-25): keep `msserial`, pass `-AllowMouse`, never switch it to `none` |
| an image outside the bed, or missing | ROM BASIC, a header-only log | every `*_fn` resolves inside the bed |
| stopping VMs by name | the owner's own 86Box closed | stops only the PID it started |
| a console-subsystem exe | a cmd window beside the emulator; closing it kills 86Box | refuses unless the PE subsystem is GUI; relink with `-DCMAKE_EXE_LINKER_FLAGS=-mwindows` |
| a bed copied with its `uuid` line | *"This machine might have been moved or copied"* | refuses a `uuid` that another bed's config also holds |
| the window at 100% | about 2.5 x 3.5 inches on the owner's screen - too small to read | writes `[General] scale` every launch, default `3` (200%, owner's request); `-Scale` overrides |
| a build configured with `MSYSTEM=UCRT64` (the agent's shell default) | nothing: 86Box exits `0xC0000005` before any window, header-only log; gdb shows msvcrt `fprintf` on a UCRT `stderr` | refuses an exe importing both `msvcrt.dll` and `api-ms-win-crt-*`. Configure and build with `MSYSTEM=MINGW64`, from a clean build dir |

It prints the exe's build time, the tree's HEAD and the `QT` / log flags from
`CMakeCache.txt` (items 1 and 2 below), and warns when the log is header-only.
**A header-only log proves nothing** - `vm_3c509b/lpttest*/` held three of them
on 2026-09-24, and an absent line in one was nearly read as a pass. Pair every
"line absent" run with a run where the line MUST appear (technique 127).

### 1. Is the binary the one you just changed?

After **any** tree change - a patch, a `git stash`, a `git stash pop`, a CMake
option - **rebuild, then read the timestamp**. `ls120_bed_run.ps1` prints
`86Box.exe built <time>` for exactly this reason; read it, do not skim it.

A run was launched against a binary built *before* the patch was restored,
which would have reported "no drive" from an emulator with no such device
compiled in - a confident false negative that looks identical to a real one.

### 2. Does the build CONFIGURATION match the reference, not just the flags?

Technique 130 says match the ledger's compiler flags. That is not enough for
an emulator: **diff the whole `CMakeCache.txt`** against the build that works.

```bash
grep -E "^(QT|LIBRASHADER|DISCORD|CMAKE_BUILD_TYPE|DEV_BRANCH)[A-Z_]*:" build/CMakeCache.txt
```

Two differences were found one failed run at a time: `CMAKE_BUILD_TYPE`
(`Release` vs `RelWithDebInfo`) and **`QT` (ON vs OFF)**. The Qt build linked
`Qt5Core/Gui/Network/Widgets` with no Qt runtime beside it, so the GUI never
initialised - live process, no log file, nothing written to the image. That
symptom was misdiagnosed here as a stale ROM set, twice, on no evidence.

⚠ A runtime-loaded library shows **nothing** in `objdump -p`. `LIBRASHADER`
was suspected on that basis and was innocent; the import table cannot rule a
dependency out.

### 3. Is the driver under test the one a stranger would run?

Every bed run used *our* miniport, because `-Driver` deploys to a hardcoded
`LS120MP.MPD`. The driver anyone reproducing the work would reach for is the
vendor's, which sat unused in the image at `C:\LS120FIX\`. Use `-VendorDriver`.

**A model demonstrated only with the code that was written against it has not
been demonstrated.**

### 4. Name the acceptance observation BEFORE the run

Write down the artefact that will convince a stranger, and check the run can
produce it. `Init Success` is **non-vetoing** and proves only that the driver
loaded; a bridge answering a reset proves the model responds to a register
poke. **Neither is a mounted volume.** The acceptance artefact here is
`C:\LSPROBE.TXT` saying `drive J`, written by the guest.

### And two traps in reading a run

- **A silent screen is not progress.** Several long waits were spent on a
  machine sitting at `Abort, Retry, Fail?`, not working. Before waiting again,
  **read the screen** and look for a prompt. `dos_status` answering while
  `run_command` times out means DOS is busy *or* blocked - it does not say
  which.
- **Never scan drive letters on a machine with removable media.**
  `IF EXIST D:\...` against a not-ready CD raises `Abort, Retry, Fail?` and a
  batch with nobody at the keyboard stops there forever. On this chain the
  LS-120 is **J:** and D:-I: are the Zip and the changer's LUNs - target the
  letter directly (`tools/fixtures/LSENUMJ.BAT`).

### 5. Will the GUEST boot at all with what you just staged?

A driver left in the image can hang the boot of a run that has nothing to do
with it. `ls120win_clean.img` carries a pre-09-18 `LS120MP.MPD` whose
`LsInitialize` blocks on the reset settle; since the bed began modelling a
real settle (`reset_ms = 2500`) the two loop forever:

```
EPAT: SRST released, settling for 2500000 us
EPAT: DISCONNECT ... CPP init ... SRST released ...
```

Windows never finishes booting, and **the log looks busy**, so it reads as
"still booting" rather than "stuck". Two runs died this way on 2026-09-20.
Either deploy a post-09-18 miniport or remove it, and start a non-LS-120
config from `tools/fixtures/86box.cfg.nonlpt`.

### Recurrences on 2026-09-20 - items 4 and the media trap, both broken again

Both were already written down here, and both were violated the same day.

- **A run was launched with no startup probe at all.** It could only ever
  produce `BOOTLOG.TXT`, which cannot show enumeration. Caught three minutes
  in and killed. Item 4 is not "know your artefact", it is **check the run is
  configured to produce it** - the probe actually deployed, not intended.
- **The media trap is not about scanning letters.** It is about *any* access
  to media that can fail. `FD18.BAT` did a plain `DIR A:` on a floppy whose
  driver was the one under test, hit `General failure reading drive A:` and
  blocked on `Abort, Retry, Fail?`.

  The fix is not a cleverer batch - DOS's critical-error handler runs through
  INT 24h and reads the console directly, so **redirecting stdin does not
  help**. The fix is to expect it: on an arm you predict will FAIL, the prompt
  *is* the result, so do not also expect a written artefact from it. Collect
  the artefact from the arm you expect to pass.

### The shape of all of it

Every one of these produced a *plausible* result rather than an error. That is
what makes them expensive: a build with no device, a driver that was never
loaded, a batch blocked on a prompt and an init callback that always succeeds
all look exactly like evidence.
---

## Technique 132: staging a bed - the scripting traps, all hit on 2026-09-24

Every row cost a run or a restage. None of them was the thing under test.

| trap | what happened | do this instead |
|---|---|---|
| `"dir\$var"` in bash double quotes | `\$b` became a literal `$b`: two beds staged into `g4$b`, and a junction to the real ROM folder appeared at `min$b\roms` | forward slashes in bash paths, always |
| Python in a bash heredoc | backslash escapes mangled (technique 84, again, twice) | write the script with the Write tool, run the file |
| `re.sub` replacement holding a DOS path | `\S` in `C:\SD120PPD` raised "bad escape" | pass a function: `re.sub(pat, lambda _: text, s)` |
| `$` against CRLF text | `(?m)...$` never matched: the line ends in `\r` | `(?=[ \t]*\r?$)` |
| a `.BAT` written with the Write tool | LF only; `COMMAND.COM` ran none of it and the probe never wrote its file | convert to CRLF and count bare LFs before deploying (technique 75) |
| counting a device table's rows | an entry inside `#if 0` was counted, so LS-120 was set as type 8 (SuperDisk 240, generic name) | read the **enum** the code compares against, not the table |
| removable-disk type numbers | positional and renumbered upstream (SyQuest added): an old config's 6 is now a SparQ | check the enum on the build under test; state the type by name in the bed's notes |
| copying a bed with its `uuid` | "This machine might have been moved or copied" on the owner's desktop | drop the line (`bed_launch.ps1` now refuses a shared uuid) |
| `win95_at_master.img` | a pre-first-run image: Windows 95 Setup's time-zone dialog | `win95_at.img` is the post-setup AT image |
| editing a file after a rebase under `core.autocrlf` | the working copy was CRLF, an edit left a stray CR inside a line | count CRs against `git show HEAD:file` before committing a source edit |
| `RUNDLL32 USER.EXE,ExitWindows` from a probe batch | the shutdown waits on the probe's own DOS box: "not responding / End Task" | with the owner present, let them shut down; unattended, expect the prompt |
| guessing a tool's arguments | `fatcp.py img FILE -` is a **write** call; it stopped only because `-` was not a file | read the usage line of any tool that can write before calling it |
| stopping a VM the owner is driving | the first L1 was closed under them | say which PID and why, before stopping it |
| `sed -i` on a CRLF working copy | Git Bash's `sed` wrote the whole file back as LF | edit with a read-modify-write script that keeps `\r\n`, then count CRs |
| a relative `-Log` to `bed_launch.ps1` | 86Box resolves it against its own working directory; no log was written and a run was lost | pass the log path absolute |

### And the one that is not scripting

**Automated runs passed while the owner, watching, found four defects in minutes**: "(Unknown
Bus)" in the Media menu, the LS-120 named "86B_RD00" in Device Manager, Settings offering only
SCSI models for an LPT CD-ROM, and a CD-ROM on LPT2 whose bridge looked for its drive on LPT1.
A probe answers the question it was written for. The owner looks at the machine. That is repo-hygiene
gate G10, and it is why it exists.

---

## Technique 133: a device model proven with OUR driver is unproven for the VENDOR's

2026-09-25, #44. The EPAT model had mounted the LS-120 for two weeks - with **our** miniport and
**our** DEBUG probes. The vendor DOS driver (`SD120PPD.SYS`), the one a stranger would load, had
never been run in the bed until 2026-09-24. It then failed at three separate points, each a bridge
feature our code simply never used:

| layer | what the vendor does | what the model did | seen as |
|---|---|---|---|
| chain scan `CPP(0x10\|unit)` | ends the frame at control 4 and reads the first id nibble **before** any strobe | presented the id on the next 4->5 edge: one nibble late | "Error Initializing Adapter" |
| register writes, slow mode | puts every data byte on the port **twice** before strobing | acted on each data write, so the repeat became the value | `W reg 0E = 6E` (value = `0x60\|reg`) |
| interrupt self-test (`/IRQ:7`) | 20 x (reg 08 bit 6 + `0x80` on data), counts interrupts | never pulsed nACK | "No devices connected" |

**Rule, the same as repo-hygiene G4 one level down: before calling a device model done, run the
vendor's driver on it, in the vendor's default configuration.** Each fix above took one run once it
was looked for; the gap sat unseen because the only drivers ever run were written against the model.

### 133a: when the model's log is an interpretation, trace the wire

The model logged `W reg 0E = 6E` - a well-formed, plausible line. It was the model's own misparse.
Three rounds of reasoning from those lines went wrong. What ended it was a capped raw trace of every
data write, control write and status read (`EPW D/C/S xx`), decoded against the vendor's routine
table (`[0xbdb]` indexes write routines at `0x4F15`, `[0xbd9]` read routines at `0x4E9D`).

- Add it at `CONNECT`, cap it (6000 lines here), keep it out of any upstream commit.
- `pclog` folds identical lines, so a doubled write shows as `*** 1 repeats ***` - which is itself
  the evidence of the double-write mode.
- The trace missed **data-port reads**. Cover every access the driver can make, or say which ones
  the trace cannot see before concluding from its absence.

### 133b: compute each branch's polarity before modelling a handler

The first IRQ model returned nACK **low**, because `test al,0x40 / jne count` was read as
"count when clear". It counts when **set**: the handler runs after nACK's rising edge, so it sees
nACK released and PE still up. One run was spent on the inverted version. Technique 90d applies to
every conditional you model, not only loops: write down, for each branch, which input value takes it.

### 133c: "we had this working" - answer with a table of WHAT ran WHERE

Asked mid-session whether the vendor DOS driver had worked in the bed before, the answer came from
three rows: our DEBUG probes (bed, DOS), our miniport (bed, Windows), the vendor DOS driver (real
5160 only). "The LS-120 works in the bed" was true and said nothing about the vendor driver. State a
past success with its driver and machine, or it will be read as covering both.

### 133d: "read the whole disassembly" means enumerate every primitive's call sites

Asked to read the whole driver before more runs, I followed the load path to the first unmodelled
feature, fixed it, and ran again - five times, each run finding the next feature (`IDENTIFY
PACKET`, the SRST edge, the reset wiping bridge registers). The owner had asked for the other thing.

What answers "is anything else missing" is an enumeration, not a walk: every call to the driver's
register-write, register-read and CPP primitives, with the immediate register and value before each
(for `SD120PPD.SYS`: `0x346A`/`0x343E` ATA, `0x2472`/`0x244B` bridge, `0x26D9` CPP). One script, one
pass, and it listed every ATA command (`A1`, `F0`), every CPP code (`0x48`), and every bridge and
internal-window register the model must answer - including `0x0F` read-backs the walk never reached.
Check the model against that list, then run.

### 133e: model a reply from EVERY path that asks for it, and every VALUE a write can carry

Two #44 defects, 2026-09-25, both from reading one path and generalising:

- The unit query (`CPP 08|u`) was modelled from the handler `0x1DF3`, which asks while forwarding
  is armed, so the model answered only while armed. The path that actually runs is the scan
  `0x621B`, which sends `CPP 40` (disarm) before **every** query. Find the reply's callers through
  the dispatch tables too (here the `1284h` API at `0x1D13`), not only direct `call`s.
- The unlock matcher was guarded against payload bytes, but a register VALUE can be `22h` too (the
  OUT direction code at `0x1AB9`). Reads write `26h`, so it passed until the first write. When a
  byte stream carries both framing and data, list every value the driver writes, not every address.

And the interrupt was lost because 86Box's `lpt_irq()` drops a raise while control bit 4 is clear
and never re-checks; the driver sets bit 4 after `CPP 48`. A model whose device completes
instantly must not interrupt before the host can take it - on hardware the drive is slower.

## Technique 134: a GUI freeze with a clean PIC - sample the V86 stack, and suspect a BIOS delay

2026-09-26, #7 (Setup stalls after "Programs on the Start menu", mouse dead). Found in three
emulator runs with a heartbeat (`86box_3c509b` branch `diag-issue7`, `INBOARD_HEARTBEAT=1`)
that logs CS:EIP, V86/IF, the 8259's IMR/ISR/IRR, per-IRQ raised/delivered counts and, when in
V86, SS:SP and 12 stack words. Write-up: `docs/issue7_setup_stall_2026_09_26.md`.

- **A dead mouse with `isr=00` and IRQ 4 still delivered is not an interrupt bug.** The
  interrupt path was fine; the System VM was stuck in a V86 BIOS call, so nothing drew the cursor.
- **The V86 stack names the caller in one sample.** Static reasoning had it as the POST beep; the
  stack's return address (`F000:09B2`, U19) said floppy motor-start wait, and `EFA0` on the stack
  was the diskette parameter table.
- **The XT BIOS times delays by counting DRAM refresh on DMA channel 0** (`F000:ECA0`) when
  INT 15h AH=86h fails - which it always does on a 5160. Under Windows VDMAD traps port 00h and the
  count never moves. Any V86 BIOS path that waits this way hangs its VM.
- **Fix at the request, not the trap:** `tools/wait86/WAIT86.COM` answers AH=86h from the BIOS tick
  count, so the BIOS never reaches the loop. Un-trapping port 00h in VDMAD was rejected: the loop
  also relies on the DMA flip-flop, which VDMAD virtualises and the floppy's channel 2 shares.
- **Stock-vs-patch control first.** Run 7a used the stock VPICD precisely to clear the #42 patch;
  it froze identically.
- **A sampler that sees an unchanged screen is not a stall detector** on its own - it flagged a
  password dialog. Pair it with the heartbeat, and ask the person watching.

## Technique 135: an A/B that may hang the machine logs each step to disk before the next

2026-09-27, #40 SNP test on the 5160. `C:\SNPTEST.BAT` appended a line to `C:\SNP.TXT` before
each step (baseline, register write, benchmark, floppy check) and redirected each result into it.
The machine hung and was power-cycled; the log still said exactly where: the `ECHO` after the
`8A` write landed, the benchmark's result did not. So the write completed and the first cached
loop after it hung - no screen, no COMrade, no second run needed.

- **Log the step name before running the step**, not after, so the last line names the culprit.
  `>>` from COMMAND.COM opens and closes the file per line, so each line is on disk at once.
- **Put the restore at the end of the batch** (`92` here) and still expect to need the reboot.
- **A reference copy made before the change** is what an integrity check compares against;
  comparing a floppy file to itself under the suspect setting proves nothing.
- ⛔ **Never list or touch a floppy drive over COMrade.** A `dir_list B:\` left DOS at *Abort,
  Retry, Fail* and every later COMrade request timed out as "DOS stayed busy". The owner had to
  answer it at the machine.

## Technique 136: System Monitor's "locked" includes the disk cache - subtract it before blaming drivers

2026-09-28, RAM track (`docs/driver_audit_2026_09_28.md`). `VMM\cpgLocked` tracks
`VMM\cpgDiskcache` at r = 0.97 across a 151-sample PERFLOG run; the first step is +106,496 bytes in
both. So the "~2 MB locked" baseline was ~0.55 MB of VCACHE plus ~1.4 MB of everything else.

- **Subtract `cpgDiskcache` from `cpgLocked`** before comparing runs or attributing memory.
- **Driver share from the files, no boot:** `tools/le_locked.py` splits each VxD's LE objects into
  locked (preload, not discardable), pageable and init-only. `VMM32.VXD` on the CF is W4: convert a
  **copy** with `patcher9x -force-w3 --vxd-convert VMM32.VXD`, then run the tool on it. `.MPD`
  miniports are PE - count the file size as the upper bound.
- On 09-28 drivers explained ~0.8 of the ~1.4 MB. The rest is not in any driver file: first-MB
  real-mode residents, the 64 KB DMA buffer, 16-bit Windows, VMM heaps. `MEM /C` is the next read.
- Header flags are not a measurement - a VxD can lock more at run time. A before/after RAMBASE
  per trim is what confirms a saving.

## Technique 137: Safe Mode here means CONFIG.SYS plus `WIN /D:M`, never F5

F5 Safe Mode skips `CONFIG.SYS`, so `INBRDPC.SYS` never loads, Windows has no extended memory, and
Safe Mode is unusable on this machine. Route (2026-09-28, `tools/bootmenu/`, untested at time of
writing): a DOS 7 `[menu]` entry SAFE processes `CONFIG.SYS` normally, and `AUTOEXEC.BAT` ends with
`IF "%CONFIG%"=="SAFE" WIN /D:M` straight after `IVT68FIX.COM` (technique 38 wants it the last
command before Windows, not literally the last line). Uses: Device Manager clean-ups, and a
minimal-Windows RAM figure against LEAN.

## Technique 138: DOS 7 boot-menu batch traps

- **`GOTO %CONFIG%` ends the batch when `CONFIG` is unset** ("Label not found") - F8 menus,
  or a `CONFIG.SYS` without `[menu]`. Here that silently skips `IVT68FIX`. Test the named cases with
  `IF "%CONFIG%"==...` and fall through to the default.
- **Keep batch lines short** - `CD` into the directory rather than repeating long paths; the drafts
  stay under 90 characters.
- **Disable a miniport or IOSUBSYS VxD by renaming it to `.OFF`** before Windows starts - proven by
  the owner during the LS-120 and XTIDE work. Rename-only; never rewrite `SYSTEM.INI` at boot.
- **Heredocs through this shell eat backslashes** in inline Python: a doubled backslash in the
  source arrived single, and a string ending in one became a syntax error. It happened again while
  writing this bullet. Write generator scripts with the Write tool and build paths with `chr(92)`.

## Technique 139: line endings - read the bytes before you match, every time

Techniques 75, 132 and 138 all say it; it still broke three stagings on 2026-10-04. The rule is
not knowledge, it is a step:

1. **Read the bytes around the anchor first:** `repr(open(p,'rb').read()[i-3:i+40])`. Do not
   trust `grep | cat -A` through Git Bash for this - it showed a CRLF `SYSTEM.INI` as LF.
2. **Build the anchor and the insert from what you read:** `nl = b"\r\n" if b"\r\n" in t else b"\n"`,
   and use `nl` in both. The card's `SYSTEM.INI` and `AUTOEXEC.BAT` are CRLF; bed images vary.
3. **Assert the anchor count before any write, and make backups AFTER the assert,** so a failed
   match changes nothing. On 2026-10-04 the backup rotation ran before the match failed.
4. **Never `sed` a DOS file from Git Bash:** it drops the CRs. A `RUNPT.BAT` lost both and
   `COMMAND.COM` ran it as one line, echoing `OFF` - which looked like a hang.
5. **Backslashes:** write the script with the Write tool and build paths with `b"\x5c"` or
   `chr(92)` (technique 138). Never Python inside a bash heredoc.
6. **Verify by size, not by eye:** a CRLF file grows by exactly the inserted bytes plus 2 per line.

## Technique 140: bed runs - watch the right thing, capture the screen properly (2026-10-04)

- **PERFLOG labels collide.** Bed images carry old rows (151 rows labelled `C` sat in one); a watcher
  counting rows for a reused label fires at once. Count the label's rows *before* the boot and watch for
  the increase, or pick a label that is not there. The same goes for any result file a probe overwrites
  (`NETPROBE.TXT`): check the 86Box log shows this boot did the work.
- **Screenshots of a covered or off-screen 86Box window:** desktop capture grabs whatever is on top. Use
  `PrintWindow` with flag 2 on the 86Box window handle. Arm the capture *before* launch, waiting for the
  new process: POST and boot ROM messages are gone within seconds.
- **Check a bed has the device before asking it a question.** The `vm_magnaram*` / `vm_romcache` line has
  no 3C509B (and breaks the mirror-the-hardware rule); `vm_3c509b_irq2` has NIC 320/IRQ 9.
- **The 86Box Mach8 model does not run ATI's accelerated mode:** Windows in the bed falls back to VGA,
  so any display-driver question is measured on the 5160 (`tools/txtbench/`).

## Technique 141: an empty position on a bridge costs a full timeout every boot (#46)

A vendor miniport that probes master *and* slave behind a single-device bridge waits out its whole BSY
timeout on the empty slave, every boot, drive powered or not - the giveaway is a start-up time that does
not change with the drive's state (`SD120PPD.MPD`: 891-897 ticks in every configuration). Loop counts
sized for a fast bus also stretch here: a 500,000-pass BSY wait with a status read through the parallel
bridge ran ~43 s. Patch the probe loop bound before shortening timeouts. An *unplugged* drive is a
different problem: the driver still claims the adapter and later I/O hangs - boot without the driver.

## Technique 142: inject the fault the emulator cannot produce

86Box raises no parity or I/O channel check on an XT. `INBOARD_NMITEST=<n>` (diagnostic branch) sets port
`62h` bit 6 and raises one NMI `<n>` instructions after the first CS `28h` code: the positive control a
real-hardware NMI counter lacks. Result recorded in #10: one NMI is not fatal to Windows 95.

## Technique 143: under the dynarec, code comes from the mapping's EXEC pointer, not its read handler

2026-10-05, `INBRDPC.SYS`'s full memory check hung under the dynarec only. A mapping with a custom
read handler and an exec pointer serves two different things: the interpreter reads code through the
handler, the dynarec compiles from `exec`. If the handler steers (ROM vs shadow) and `exec` does not,
the cores run different code whenever the two buffers differ. **Any mapping whose read handler
switches its source must switch `exec` with `mem_mapping_set_exec()` at the same moment.**

How it was found, and the traps on the way:
- **`GDBSTUB=ON` forces `DYNAREC=OFF`** (`CMakeLists.txt`), and the stub holds the CPU at reset until
  a client connects. It cannot observe a dynarec-only fault.
- The interpreter-only hooks in `exec386()` go silent under the dynarec (technique 16). A **device
  timer** (`timer_add` + `timer_on_auto(&t, 1000000.0)`) fires from the dynarec loop too: a 1 s CS:EIP
  sample with 16 code bytes gave the first real evidence (EIP past `0xFFFF` in real mode, running zeros).
- A one-shot hook in `loadcs()` keyed on the bad CS caught the transfer; a dump of the IVT showed vectors
  4-9 rewritten.
- To watch writes the dynarec makes, stop `addwritelookup()` caching a host pointer for the page under
  watch, then log in `mem_write_ram*()`. Arm it late: the BIOS RAM test fills any small cap.
- Two fixes were guessed first and both failed. Build the instrument after the second miss (technique 80).

## Technique 144: tally what the guest drivers use - as a test source, not a scope limit

⛔ **Corrected (owner, 2026-10-07 and 2026-10-09): do not scope fidelity by driver usage.** This project's
own driver, DirectDraw and 3D work will use parts of the card no existing driver touches - both halves of
the Graphics Ultra, its RAM on each side, tricks nobody tried. The whole card is the scope; the tally below
says which operations to test first and gives real driver traffic to replay (M8CONF). The "for nothing a
driver needs" reasoning at the end of this section is retracted: TS1/TS2 were made fully clean on 10-08.

Before matching a diagnostic's every operation, tally what the production drivers send. `MACH8_COUNT=1`
(diagnostic tree, `ee29d00c8`) records each distinct control-register value and engine start and dumps
them on close. A ten-minute owner session per OS gave the Mach8 set: 21 operation shapes across ATI's
Win 3.11 and Win95 drivers (`docs/captures/2026-10-0[67]_*_usage/`). TEST.COM's TS1 op 134 onward uses
92EEh/EAEEh, which no ATI driver writes: chasing it would have cost 5160 probes for nothing a driver needs.
Search the vendor binaries for the port before probing it - and check the file is not a compressed SFX
first (`WIN31ACC.EXE` hits were LHA bytes).

## Technique 145: a workaround in the image can hide a defect in every bed

All ~70 beds had a blank Mach8 EEPROM. The ROM then refuses accelerated modes above 640x480, and ATI's
Win95 driver reports "a problem with your display adapter" while Device Manager says the device works.
Nobody saw it for months because the Win95 bed images carried the August `display.drv=vga.drv`
workaround, and DOS probes and the Win 3.x driver set modes themselves. Symptom in the log: ATIM8's ROM
call (`03A7:708E`) writes `advfunc=02` without programming the clock first. Fix: copy
`roms/video/mach8/eeprom_flexview2x_56hz_800x600.nvr` to `nvr/mach8.nvr` (written by ATI INSTALL to the
card's C-INFO settings); `tools/bed_launch.ps1` now warns on a blank one. Lesson: when a workaround goes
into an image, list what it hides, and re-test without it once the real path is fixed.

Bed-building traps from the same night (`vm_5160_now`): never pass `-Seconds` for an owner session (it
force-kills the VM); 86Box rewrites `86box.cfg` and `nvr/` on exit, so edit only while closed; no B:
drive without Sergey's floppy ROM ("Error 40h", then ROM BASIC); XT-CF BIOS at `d8000` as on the card.
Retracted the same night: the 3C509B model maps no boot ROM, so it cannot hide the XT-CF BIOS at D0000h.

## Technique 146: before comparing card and bed, prove they start from the same stored state

2026-10-07, Mach8 TS1. Hours went into why TEST.COM's pitch differed between card and bed. The
answer was upstream of the test: the bed's EEPROM had been written by ATI INSTALL to the card's
settings, and the card's own EEPROM differs in 32 of 64 words. A config register the ROM fills from
it at POST (56EEh ScratchPad1: card 0820h, bed 0004h) showed it in one COMrade read.

- **Read one ROM-derived register on both sides first.** Cold-boot the card to DOS, read it; take
  the bed's from a write log (`MACH8_WLOG=1`), not a COMrade bridge into the VM.
- **Dump stored state with the ROM's own read routine.** Disassemble the routine (here 3A4Eh: ATI
  extended register B3h at 1CEh, bit-banged), mirror it in a `.COM` (`tools/m8eedump/`), and use
  only the read opcode. Self-check: the dump must reproduce the register you already read.
- **"Matches the settings" is not "matches the device".** A configuration tool writes its own
  bytes for the same choices; tables it never touches stay blank.
- **Read every program that sets the register before blaming the model.** TEST.COM writes
  GE_PITCH itself, gated on ScratchPad1; the handoff said it never did, from a log taken on a bed
  where the gate was closed.

## Technique 147: derive from the vendor's own sources before probing the card

2026-10-08, Mach8. Answers that a day of card probes had circled came from files already on disk
(owner's rule: if the ROM, EEPROM, documents or drivers can answer it, look there first):

- **The test's own data names its failure.** TEST.COM's TS2 compare walker (5074h) reads
  (port, expected, mask) triples. The bed's error `14204 0602 0004` printed the expected values of the
  failing group: CUR_Y 0602h and pattern index (D6EEh) 0004h, after a LINEDRAW from (0,-512) to (0,-511).
  The failing check and its draw came out of the binary without running anything.
- **The programmer's guide defines bits the model treats as one value.** `references/ati_mach32/guide.txt`
  (ATI REG688000-15): 6AEEh bit 10 PASSTHROUGH_OVERRIDE was the 5160's black screen; 36EEh FIFO_OPT
  HOST_8_ENA; the 8-bit-slot layout of 7AEEh. Audit: `docs/mach8_guide_audit.md`.
- **The vendor driver shows how the maker used a register.** ATI's MACHW3.DRV sets and clears 6AEEh
  bit 8 (LINE_OPT_ENA) around its own drawing, which the guide says governs ERR_TERM compatibility.
- **The rule that comes with it:** a static source gives a lead and the meaning of a bit; the card decides.
  36EEh and the ADVFUNC_CNTL reset rule were both documented and both changed nothing when measured
  (M8BYTE5, M8PLACE). This does not contradict the core principle: that one warns against inferring what
  code does from its disassembly. Here the source is the vendor's stated data and documentation.
- Check the scan before trusting a negative: a table walker that misreads the terminator returns
  "nothing found" (TEST.COM's tables end on a port word whose LOW byte is 0), and OCR'd manuals
  misalign bit columns - read the field text, not the column positions.
- **Broken the same day it was written (10-08 afternoon), and the owner caught it:** a card probe
  (M8BSRC) was written straight from a handoff lead and sent to the 5160. Two guide pages and a scan
  of TEST.COM then closed the lead (one GE_PITCH on the Mach8; TEST.COM never sets the split) and the
  probe was deleted unrun. The same afternoon, static reads alone (Richter & Smith p. 299, guide RD_MASK
  note 3) explained ten TS2 sub-tests exactly. Before writing ANY probe, name the static sources you
  checked; if you cannot, you have not done step one.
- **Fit the documented rules to the test's expected values, and do not invent a rule to close a gap.**
  A guessed "RD_MASK bit-reversed" fitted one sub-test and failed nine; the guide's rotation fitted all
  ten (`tools/m8seq/m8ts2_nugget_fit.py`). A partial fit means a rule is missing, not that one is wrong
  by a small amount.
- **When the sources give the shape but not the content, and the test's data cannot separate the
  candidates, that is when the one probe is earned.** TS2 sub-test 15: the guide fixed the shape (one
  byte per nibble, one row per word); two rules fitted TEST.COM exactly because its pixels shared a high
  nibble. M8BLRD fed pixels chosen so every candidate predicted differently and settled it in one run.
  Include a case that replays the test verbatim, so a wrong setup is caught; and read back what you
  drew - it exposed a second, unrelated bug (DP_CONFIG feeding 8514/A commands) the read alone hid.

## Technique 148: a log-derived replay must expand pclog's folded repeats

2026-10-09, Mach8 (86Box#6695). `pclog` folds identical consecutive lines into `*** N repeats ***`,
which repeats the line before it. A write log (`MACH8_WLOG`) of mono host data is mostly runs of
identical PIX_TRANS words, and two scripts read only the `M8W` lines. M8RECT then played card and bed a
filled box with 6-10 data words per row where the driver sends 89 (2 per source byte, 8514.DRV 1:2D8F),
and the "difference" between them (1,437 of 4,096 bytes) was the two machines handling short data the
driver never sends. With the repeats expanded the card and the bed were byte-identical.

- Expand `*** N repeats ***` after an `M8W` line; ignore it after any other line.
- Before trusting a replay, count what the driver's own loop sends and check the table holds it.
- A difference that appears only in replayed data, never in a live run, is suspect until the replay
  is checked. Here the tell was a row of 340 pixels carried by 6 words.
- `m8pre_from_log.py` had the same parser; M8PRE.DAT came out unchanged, but that was luck.

## Technique 149: a Windows 95 storage test proves nothing until BOOTLOG says the driver loaded

2026-10-11, XTIDEMP. A WRTEST run passed 129/129 files in `vm_xtide_mpd` - with `Init Failure
xtidemp.mpd` in BOOTLOG. Windows had fallen back to the real-mode mapper (RMM, INT 13h), which writes
correctly, so the "pass" was the BIOS. The shipped driver failed there too, so the 10-10 pass in the same
bed may have been RMM as well. On the card the same driver loaded and a bug showed at once.

- Before reading any write-path result: `grep -a -i "<driver>" BOOTLOG.TXT` must say `Init Success`.
- A fallback that works hides everything: the system boots, copies, shuts down. Only BOOTLOG tells.
- Same rule as technique 74, for the IOS case: prove the file under test is the one doing the work.

## Technique 150: SCSIPORT's timer runs at the VMM tick - hand off only waits longer than a tick

2026-10-11, from `SCSIPORT.PDR` 0xe57/0xeaa. `ScsiPortNotification(RequestTimerCall)` divides the
microseconds by 1000 and calls `Set_Async_Time_Out`; HwTimer runs inside the timer interrupt at the next
VMM tick (13.7 ms default, 55 ms with MinTimeSlice=54). A pending timer is not replaced (bit 11h).
Re-arming from HwTimer works, as Microsoft's PC2X sample does. The first XTIDEMP yield handed every write
still busy at 0.7 ms to the timer; short commits then cost a whole tick each and the desktop stalled.
Poll the short ones out (paced, from L1), yield only past ~one tick.

## Technique 151: emulate the device's slow path, and bisect leaks into other cards

- **A bed with a fast model cannot exercise a slow path.** 86Box's IDE finished writes at once, so the
  yield code never ran. `IDE_COMMIT_US` (fork DIAGNOSTIC) holds BSY after a write's last sector and logs
  the status reads during it: ~10 with the yield, ~1,550 without. Make the bed as slow as the card first.
- **A fix measured on one card can leak to its siblings.** The A6 regression (`tools/a6_regress.sh`)
  showed Mach32 M8CONF tests moving; `git bisect run` with an `A6_PROBES=M8CONF` runner named the two
  commits (`8f520484d`, `46d9ad164`) in 7 steps each. Gate the behaviour to the card that was measured.
- **On the Mach8, writing CLOCK_SEL (4AEE) forces ATI CRT mode with bit 0 = VGA output** (guide 8-6);
  ADVFUNC (4AE8) returns 8514-compatible mode on the BIOS's shadow sets. M8FLIP v1 wrote CLOCK_SEL 0
  and the 8514 side never reached the monitor.

## Technique 152: find which of many identical error returns fired - give each a unique code

2026-11-05, Direct3D `CreateDevice`. `DDERR_INVALIDOBJECT` occurs 110 times in `D3DIM.DLL`, mostly parameter checks,
so a search names nothing, and the bed's GDB stub needs another build. On a bed copy only, rewrite each
`mov reg,imm32` / `mov [mem],imm32` / `push imm32` of the constant to a unique value, leaving any `cmp` alone. The failing
call then returns the site. One reboot, one run: `8876A02C`, site 44.

- Decode each hit with a disassembler before patching, and refuse to write if nothing matched (technique 28).
- Then bisect the branches into that exit by NOPing one at a time. A DLL no process holds can be replaced through the
  agent with no reboot, so each step costs seconds.
- **Read what runs BEFORE the check.** The fault was not in the failing test: it passed fair inputs, because an
  `and` 0x1500 bytes earlier had cleared the bit it tests. I read that line once and skimmed past it. Prove a cause by
  removing only it, as here, not by removing the check that reports it.
- A read of live objects from a test program is cheap too: `interface -> local (+4) -> global (+4)` showed DirectDraw had
  kept both HAL tables, which killed the null-pointer theory.
- Do not LoadLibrary a display driver's DLL from a test: it hung the process and the agent's screenshot helper.
- Keep the stock files outside the session scratchpad before starting. A file a process holds cannot be restored until it stops.

## Technique 153: when a program refuses the driver, replay its start-up call for call

2026-11-13, Monster Truck Madness, "Unable to switch to full screen mode". The game hides every failure behind one
message and a silent fallback. Disassemble from the message's string ID back to the calls (`push 0C354h`), then write
a probe that makes the same calls in order with the same flags and logs each HRESULT (`tools/m8d3dtest/M8MTMI.C`). One
run named the one failing call (`CreateSurface TEXTURE|VIDEOMEMORY` -> `DDERR_NOTEXTUREHW`); each fix after that was
one build and one probe run, without the game.

- **DDRAW rejects the whole HAL, silently, if `ddCaps.ddsCaps` claims a surface type whose `vmiData` alignment is 0
  or odd** (DDRAW.DLL 4.07.00.0716 at `BAAB7E12`): `OFFSCREENPLAIN` needs `dwOffscreenAlign`, `OVERLAY`
  `dwOverlayAlign`, `TEXTURE` `dwTextureAlign`, `ZBUFFER` `dwZBufferAlign`. M8ENUM shows it as hw caps `02000000`
  (`DDCAPS_NOHARDWARE`). This is why `OFFSCREENPLAIN` failed "with or without a heap" in 11-01's notes.
- A video-memory texture's `CreateSurface` checks only that bit in the HAL caps; without it DDRAW answers
  `DDERR_NOTEXTUREHW` and never calls the driver.
- With system-to-video Blts claimed, DDRAW does not fall back for a Blt the HAL leaves NOTHANDLED: a texture `Load`
  returns `DDERR_UNSUPPORTED`. Handle the copy or claim less.
- The trace showing **no** call is a result only once the trace has been seen writing (technique 74): MTM_SW proved it.

## Technique 154: when the bed fails and the card works, diff the bed's HARDWARE against the card first

2026-11-24, SBDS. dxdiag's DirectSound test was silent in the bed for a day and was debugged as a driver fault.
The cause was the bed: no bed had an FPU, the card has a 387. DirectX 7 picks its timer-driven mixer only when
VMCPD reports coprocessor type >= 3 (DSOUND.DLL `beb36ee8`); without one it mixes only when a program calls in.

- **List what the card carries and check each against the bed config** before reading any binary: CPU, FPU,
  memory, every card and its resources. `fpu_type` was simply absent, and 86Box's default is none.
- **Software can gate on hardware you never thought it looked at.** A sound API checking the FPU is not obvious;
  no amount of driver tracing would have found it from the driver side.
- How it was found, reusable: route a VxD's DeviceIoControl table through one counting thunk to see which
  services a ring-3 DLL actually calls (`captures/2026-11-24_sbds_dxdiag/SBDS_diag.ASM`, `Ioc_Thunk`); find the
  DLL's branch that skips the missing one; NOP it on a bed copy (technique 152) and bisect the conditions.
- A `Hook_Device_Service` hook that reports zero needs a positive control: count every call it sees, or a
  broken hook reads as "the service is never called".
- Kept in place by `tools/bed_launch.ps1`, which refuses a BL3 Inboard bed without `fpu_type = 387`.

## Technique 155: a 16 bpp Mach8 picture is dithered twice - read RAM before diagnosing it

2026-12-01, X41 painted background. The first bed capture showed the pattern stippled; it was read as a GDI
dither and the magic colour was changed twice, which broke a working paint. Two dithers stack here:

- **The card's own.** The Mach8 shows 256 colours; `fb16.c` keeps a 5-6-5 frame in RAM and dithers it to the
  palette (4x4 Bayer, later the fine R2 pass). A stipple in any capture of a 16 bpp desktop is normal.
- **The DIB Engine's.** A brush colour it cannot hold exactly in 5-6-5 is filled as a 4x4 dither *in RAM*.
  RGB(33,65,33) left 1 pixel in 16 at 2204h; RGB(32,64,32) and RGB(64,0,64) left none. Channels of 0 or 255
  are always exact.

How to tell them apart: per 4x4 block of the capture, are 15 of 16 pixels still the unpainted colour's
dither (RAM is wrong) or is every pixel a palette mix of the intended colour (the card's dither, fine)?
Better: FB16CHK or the RAM frame itself. Any magic value or colour key compared in a 16 bpp RAM frame must
be exact in 5-6-5 (worklist X44).

## Technique 156: a Win16 fault with a stray high word in ESI/EDI is a 16-bit callee that did not save it

2026-12-03, Explorer faulting in `USER.EXE 0006:7234`: `67 8A 46 33` = `mov al,[esi+33h]`, ESI=EDI=`00012554`,
EBX=`00010000`, ECX=`00020078`. USER keeps 32-bit values in ESI/EDI/EBX/EBP across calls into a 16-bit driver;
our `.386` inline helpers (Watcom tracks only SI/DI) loaded 32-bit frame offsets and left `0001` in the high word.

- **Read the fault's bytes and registers first:** a 32-bit address in 16-bit code plus a small high word
  (`0001`, `0002`) is this, not bad data. `shl ecx,16` leftovers in ECX corroborate.
- **Audit by disassembly, not grep:** `wdis` every 16-bit object and list ESI/EDI/EBX/EBP uses - the compiler
  emitted none, all came from our inline helpers.
- **Enforced:** `drivers/mach8_display/src/check_reg32.ps1`, run by `build.ps1`, fails on any write outside a
  push/pop (or pushad) region. Proved both ways: 60 lines on the old build, none on the fix.

## Technique 157: a reboot or a capture counts only after its own counter moved

2026-12-05, DaynaPORT on the card: an agent "reboot" hung in shutdown (fault 0E), and the old driver went on
answering pings, which read as a test of the new one. A pktmon capture filtered on 192.168.68.7, not .71, held zero
packets and went into the handoff as evidence.

- **Reboot:** a result counts only once the agent's `BootCounter` is higher than before the reboot.
- **Capture:** before a capture is used or handed on, show that it holds packets (pktmon's packet count,
  `etl2txt` non-zero counters) and that its filter address is the device's, not a typo.
- Pair with Technique 74 (prove the patched file loaded): together, the binary is new *and* it is what ran.

## Technique 158: an XT bed that restarts after the memory count has no floppy drive

Symptom: the IBM PC/XT BIOS counts memory, beeps once and restarts, with no error on screen.
Removing every card changes nothing.

- **Cause:** `fdd_01_type = none`. The PC/XT POST needs a diskette drive. Every working bed has one.
  An absent key is fine (86Box defaults drive 1 to `525_2dd`); only an explicit `none` breaks it.
- **Checked by `tools/bed_launch.ps1`**, which refuses the config. It also refuses a T130B `irq` that
  is not one of the card's options (`00` wires it to the timer).
- **Method that found it:** sample `regs` over the automation port every 10 ms (16 bytes a sample).
  The restart came straight after the BIOS error-beep routine. Bisecting cards found nothing,
  because the fault was in the base machine. **A new bed starts as a copy of a bed that boots**,
  changing one thing at a time; it is never written from scratch.

## Technique 159: split a data fault by driver, then by offset

Symptom: bytes arrive wrong on one path (a 512-byte burst into the 5160 had 13 wrong bytes in Windows).

- **Driver:** send the same input through a second, independent 5160 driver (`DOCKDOS.COM` against `DOCKCOM.VXD`).
  The same fault in both clears the 5160 side; look upstream (here the BlueSCSI's USB receive).
- **Offset:** compare each wrong byte with the stream. Equal to the byte 64 back = one USB packet back = a stale
  buffer, not noise.
- **Events:** count them in the driver's own log (bells, polls). Fast replies were the fallback poll, so latency
  alone showed the doorbell working when it was not.
- **Build:** read the firmware's own "FW Version" line after every flash.
- **Watch the log of a build that acts on its own before leaving it on the card:** `dock7` looped; the log read after the flash showed it.
- Evidence: `docs/captures/2026-12-13_dockcom_card/`.

## Technique 160: a recovery path is unproven until it has run

Code that acts only on a fault (set-up retry 0062, dock reset 0065) ships as unproven.

- **Close the item only when a log shows it acting.** A boot where the fault did not occur proves nothing.
- **A retry limit lives outside the state the retry resets.** `dock7` looped because its own unplug cleared the try count.
- Evidence: `docs/retro_2026_12_19_dock_tray.md` (F3).

## Technique 161: know the PIT's mode before converting its counts

The IBM BIOS leaves PIT channel 0 in mode 3, which counts down by 2 per 1.193 MHz clock; Watt-32 (the DOS agent)
and M8DOS hosted builds set mode 2, which counts by 1. A probe that converts counts at 0.838 us in mode 3 reports
twice the real time, and every ratio still looks right.

- **Set mode 2 at the start of a probe** (`out 43h,34h; out 40h,0; out 40h,0`), or record the mode it ran in.
  `PITMODE.SCR` sums counts over one BIOS tick: 131,072 = mode 3, 65,536 = mode 2.
- **Check absolute figures against bus clocks** (0.21 us each at 4.77 MHz). 1.94 us per 8-bit cycle is ~9
  clocks, impossible without wait states; the real 1.07 us is 5.
- **Correction:** technique 128 and 128d, `docs/iowidth_measured_2026_09_20.md`, `isa_memory_vs_io_2026_09_20.md`,
  M8BUS, M8FIFO, refresh and ZWS probes were run in mode 3: absolute times halve, ratios stand.
- Evidence: `docs/captures/2026-12-20_iochrdy/`.

## Technique 162: SCSIPORT drops a timer request while one is pending

`ScsiPortNotification(RequestTimerCall)` returns at once if a timer is already set (`SCSIPORT.PDR` 0x100664): a sooner
request is lost, and the driver waits out the old one. A time of 0 cancels (0x100693).

- **Cancel, then request**, whenever the new time may be sooner. The sign of the fault is a stall as long as the old timeout.
- Evidence: `docs/captures/2026-12-24_split_reads_bed/`.

## Technique 163: test the trigger, not only the action

The split-read driver was tested in the bed with splitting always on; on the 5160 the condition that starts it was rarely
met, so nothing improved.

- **Test the shipped condition too**, and count how often it fires.
- **Do not trigger on activity from the thing being starved**: a network held off the bus cannot announce itself.
- Evidence: `docs/captures/2026-12-24_split_reads_5160/` (cause inferred from command times, not traced).

## Technique 164: repeat a recovery past every fixed count, and by hand

The BlueSCSI recovered from four USB restarts and hung at the fifth: each start claimed a spin lock and never freed it.
Commanded resets passed; pulling the plug found this and two more faults.

- **Repeat a restart or re-plug at least ten times in one power-up**, and list what each pass claims (locks, timers, buffers, handles).
- **Prove each command acted** from the device's own log before counting it: an old tool can ignore a new option and report nothing.
- **Do it the untidy way too**: pull the plug, cut the power, with sound playing.
- Evidence: `docs/captures/2026-12-27_dock_tests/`.

## Technique 165: free a stuck DOS session by answering it, never by closing it

A DOS session at `Abort, Retry, Fail?` in a hidden window uses all the CPU, blocks shutdown and spoils every measurement.
`DOSEND end all` (`dist/dosend/`) types F, then EXIT, into its own keyboard buffer.

- **Never kill `WINOA386.MOD` or call `Close_VM`**: the session is marked closing, never runs again, cannot take the F,
  and new sessions stop opening. That state needed a power cycle on the 5160.
- **Sign:** `M8IDLE` at 100% throughout, `WINOA386.MOD` and `REDIR32.EXE` in the process list after a `shell` call timed out.
- **Prevent it:** no `DIR`, `VOL` or `IF EXIST` on a removable letter that may be empty; open DOS commands in a visible window.
  `COMMAND.COM /F /C <command>` answers Fail by itself: an empty drive ended in 8 s in the bed instead of waiting for ever.
- **It does not free every session.** On the 5160 (12-29) a `COMMAND.COM /C DIR` started through the agent's `exec` came back with a protocol
  error and its hidden session kept running; F, EXIT and Ctrl+C all failed. Only a restart at the machine clears it.
  Cause: `v9xctl` crashed on a one-byte piece of output and dropped the connection mid-program (fixed 12-29, `docs/captures/2026-12-29_stuck_dos_session/`).
  **List files with `v9xctl list` or `stat`, never with `DIR`**: they open no DOS session.
- Evidence: `docs/captures/2026-12-28_dosend_bed/`.

## Technique 166: `Init Failure` with no card access - check the imports, then the address

A miniport that shows `Init Failure` in `BOOTLOG.TXT` either never ran or gave up. Tell them apart first: a build that writes a mark to a
register the emulator logs, as the first act of `DriverEntry`.

- **No mark: the loader refused it.** `SCSIPORT.LIB` links names that Windows 95's `SCSIPORT.PDR` does not export, such as
  `ScsiPortReadRegisterBufferUlong`. Compare the imports with the PDR's **export table** (37 names, listed in `drivers/tmc_mpd/build.ps1`).
  Searching the file for the name proves nothing: the unexported ones are in it as text.
- **A mark, then nothing: look at what `HwFindAdapter` was given.** A memory range arrives as 0 unless it is marked as RAM, which one from
  an install file or Device Manager is not. The driver has to look for its card, as Microsoft's `FD8XX.MPD` does.
- Evidence: `docs/captures/2026-12-28_tmcx/`, `drivers/tmc_mpd/README.md`.

## Technique 167: do not search the drivers' memory from a program

Windows 95 lets a program read above `C0000000h`, but going through it page by page with `IsBadReadPtr` ended in a blue screen `0E` in the
bed. To read something a driver holds, ask the driver: a vendor command (`XTSTATS`, CDB `C0h`) or a `DeviceIoControl`.
**Run any new probe in the bed first**; this one never reached the 5160.

## Technique 168: `FreeSelector` frees by the limit, not one selector

Windows 95's `KRNL386` reads the selector's limit and frees `(limit >> 16) + 1` selectors in a row. A 16-bit driver that raises the limit of a
single selector with `SetSelectorLimit` and later frees it takes its neighbours' selectors too. The program that crashes is the next one to
allocate, not the one at fault.

- **In code:** `SetSelectorLimit( sel, 0 )` before `FreeSelector( sel )`, for every selector whose limit was ever raised.
- **To find it:** hold a block of selectors, run the suspect, look for missing ones: `tools/selchk/`. It needs no crash, so the bed can show it.
- **Make the test fail on the old driver first.** Three versions of `SELCHK` passed the faulty driver: Windows had refused the change of
  colour depth, or nothing had been drawn through the raised selector. Windows 95 changes depth live only through DirectDraw.
- Evidence: `docs/captures/2026-12-31_mach8_selectors/`.

## Technique 169: name a rare blue screen's code from its address, then call it directly

`0D at 033F:000004F8` was on photos for a month as "not tied to anything". One run of `tools/selwho` named it in a minute.

1. **Name it.** `SELWHO 33F` in the bed prints the selector's base and limit and saves the segment. Search the system files for its bytes: one
   file matches. System DLLs load early, so the selector is the same from one start to the next. Check that the address is the start of an instruction.
2. **Read that instruction's pointer back to its caller.** Here it was the driver's own screen record, empty after `Disable`.
3. **Do not wait for it to happen again.** It came 2 times in 29 restarts, so a clean run of ten proves nothing. Put the code in the same state and call it:
   `tools/drvnull` loads a second copy of the driver, never enabled, and makes the same calls. The old driver fails every time.
4. **Fix every entry of the same kind.** `SetPalette` had been fixed alone two months earlier.

A change that only removes the trigger looks like a fix: closing the DOS session first gave 32 good restarts of 32 with the fault still in the driver.
Evidence: `docs/captures/2027-01-02_mach8_after_disable/`.
