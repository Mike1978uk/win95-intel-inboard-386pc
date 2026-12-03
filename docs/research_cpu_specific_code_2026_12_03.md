# CPU-specific code: FastDoom, Windows 9x, Blue Lightning

2026-12-03. Research only; nothing run on the card. "Sourced" = read in the
cited page. "Inferred" = our reasoning, not in any source.

## 1. FastDoom CPU selection

What the option does (sourced, FastDoom source read via `gh api`):

- `selectedCPU` is an enum (`doomdef.h`): 386SX, 386DX, 486, Pentium P5/P54C,
  P54CS, MMX, II, K5, K6, Cyrix 386DLC, Cyrix 486, 5x86, 6x86, 6x86MX,
  UMC Green 486, WinChip, Rise mP6. Set by command line (`-i486`, `-cy486`,
  `-386dx`, `-umc486` ... in `d_main.c`, listed in `README.txt`), by the
  FDSETUP CPU entry, or by auto-detect.
- Auto-detect is `I_GetCPUModel()` in `i_ibm.c`: DPMI call AX=0400h, CPU
  class byte times 100 plus 86. 386 -> INTEL_386DX, 486 -> INTEL_486,
  586 -> Pentium, anything else -> INTEL_486 (`r_main.c`, marked "TODO Add
  more granular detection"). No CPUID, no vendor probe.
- The only dispatch is in `R_SetupVGAFuncs` and its siblings in `r_main.c`
  (plus `i_vesa.c`, `i_vga13h.c`, `m_bench.c`). Per mode it picks:
  - Column drawer (walls, sprites, psprites, sky): `R_DrawColumnFastLEA`
    (`planarKN.asm`) for UMC, Cyrix 5x86/6x86/6x86MX, K5, K6, mP6.
    Plain `R_DrawColumn` for everything else, including Intel 486,
    386SX/DX, Cyrix 386DLC and **Cyrix 486**.
  - Span drawer (floors): `R_DrawSpan386SX` (`planarSX.asm`) for 386SX,
    386DX, Cyrix 386DLC and **Cyrix 486**. `R_DrawSpan` for the rest
    including Intel 486. The 386SX span keeps the texture fraction in CR2
    to free a register (`mov cr2,ebx`).
  - Other variants (CHANGELOG 1.2.0): slow-SHLD span routines, small-code
    routines for L1-limited CPUs, MMX routines, FPU backbuffer copy.
- Not in the source: no FPU use in the span/column inner loops (FPU is used
  for backbuffer-to-VRAM copies, 1.2.0), no cache-size or write-policy
  switch, no Cyrix register programming. The option only chooses which
  routine runs.

Which one for the BL3:

- Sourced: the Cyrix 486 choice = plain column + 386SX span. The Intel 486
  choice = plain column + normal span. So the owner's "Cyrix" pick (if it
  was `cy486`) changes only the floor/ceiling span routine.
- Sourced: OS2 Museum says the Blue Lightning is "essentially a 386 core,
  updated to handle 486 instructions" and uses 386 timings. FastDoom's own
  486 changes target the 486 pipeline (CHANGELOG 0.8.14: "avoid AGI
  stalls ... (486)"), and CHANGELOG 0.8 says the 486-built executables were
  slower than the 386 ones.
- Inferred: because the BL3 has 386 timings, the 386DX/386SX-style
  routines may suit it as well as or better than `-i486`, so `-cy486` or
  `-386dx` is not obviously wrong. Not measured. `-i486` is the
  auto-detect default and the safe reference.
- Inferred: `-cy5x86`/`-cy6x86`/`-umc486`/`-k6` (FastLEA column) target
  chips that are fast on LEA and sensitive to code size. No source says
  anything about the BL3 for these. Test, do not assume.
- Cheapest decision: FastDoom has `-benchmark` (README.txt). Run the same
  demo with `-i486`, `-386dx`, `-cy486`, `-umc486`; compare. On this
  machine the VGA write path (8-bit bus) may swamp the difference
  (inferred).

Sources:
- https://github.com/viti95/FastDoom (README.txt, FASTDOOM/doomdef.h,
  r_main.c, d_main.c, i_ibm.c, planarSX.asm, planarKN.asm, CHANGELOG.MD):
  the option list, enum and dispatch above.
- https://fabiensanglard.net/fastdoom/ : 386SX CR2 and ESP optimisations,
  386 vs 486 flags, UMC Green speedup. Did NOT say what each CPU option
  does, and nothing on Blue Lightning.
- The GitHub README.md and wiki did NOT describe CPU options (only the
  stale-looking README.txt and source do). No wiki page was found.

## 2. General CPU-specific tuning, 386/486 era

- Sourced (FastDoom changelog): AGI stalls matter on a real 486 pipeline;
  the 386 and 486 code generators differ; SHLD/ROL/ROR are slow on some
  later chips; small code wins where L1 is small.
- Sourced (OS2 Museum): BL3 uses 386 timings (DIV 38 clocks vs 40 on a
  486), has 4-byte cache lines against the 486's 16, and a 16 KB
  write-back L1. It writes about 63 MB/s against about 31 MB/s for a
  write-through DX4 and reads slower than a DX4 (about 95 MB/s).
- Inferred, for the BL3: AGI avoidance costs nothing but likely gains
  nothing; 4-byte lines mean sequential access gets less prefetch benefit
  than on a 486; stores are cheap while the cache holds the line, loads
  cost more; our own finding that stores to the ISA/VGA bus are slow is
  unrelated to the L1 and stays the dominant cost.
- Cyrix-specific registers (CCR0-CCR4 etc.) apply to Cyrix chips only. The
  BL3 is configured through its own MSRs (section 4).

## 3. Windows 9x per-CPU pieces

Mostly errata and detection, not speed. Sourced:

- Cyrix 5x86/6x86 shown as "486" in Windows 95; OSR2 shows "CyrixInstead".
  Microsoft says it does not affect CPU power.
  https://jeffpar.github.io/kbarchive/kb/156/Q156437 (also
  https://ftp.zx.net.nz/pub/archive/ftp.microsoft.com/MISC/KB/en-us/156/437.HTM).
- Cyrix 6x86 cache: write-back disabled for early steppings; Tom's Hardware
  reports NT 4.0 shipped with 6x86 write-back off.
  https://www.tomshardware.com/reviews/bananas,9.html . This is a Cyrix
  erratum, not a tuning lever.
- AMDK6UPD.EXE (Win95 OSR2) fixes a timing-loop divide overflow on K6-2
  350 MHz and up; it is not a performance change.
  https://www.ardent-tool.com/CPU/amdk6upd.html and the loop analysis at
  https://www.os2museum.com/wp/those-win9x-crashes-on-fast-machines/ (the
  loops are in NDIS.VXD, ESDI_506.PDR, SCSIPORT.PDR; Win98 SE fixed both).
- K6 write allocate is a CPU register set by a tool (K6INIT and similar),
  not by Windows: https://infania.net/misc/cpuutils/K6INIT . Linux gained
  ~5-7 percent on builds from it
  (https://lkml.iu.edu/hypermail/linux/kernel/9901.2/0224.html).
  Windows has no built-in handler.
- Windows 95 runs a CPU identification at load; 386 vs 486 is separated by
  the AC flag bit (Dr. Dobb's, via
  https://geoffchappell.com/studies/windows/km/cpu/precpuid.htm).
  Geoff Chappell's page did not describe any 486-specific speed path.

Not found: any Win9x VxD that tunes performance per CPU, MTRR setup,
F00F handler, or an "UpdateCPU" routine. The searches returned nothing, so
treat these as unconfirmed, not as absent.

Applicable to BL3 (inferred): nothing in Win95 changes behaviour for it.
The timing-loop bug is irrelevant at 83 MHz. The only lever is the CTCHIP34
register set already applied.

## 4. Blue Lightning specifics

- Sourced: cacheable main memory is selected by an MSR in 64 KB regions
  below 1 MB plus an upper limit above 1 MB with only 8 bits for 64 KB
  blocks, so cache covers the first 16 MB.
  https://www.os2museum.com/wp/ibm-blue-lightning-worlds-fastest-386/
  (article and comments; comment by Michal Necasek on 64 KB bits; comment
  names CTCHIP34 and its BL3 config file). It did NOT give register bit
  maps and says CTCHIP34's documentation lacks cache-region detail.
- Sourced (forum): 1000h byte 1 and byte 3 writes via `CTCHIP34 IBM486`;
  1001h byte 1 marks shadowed regions cacheable, byte 3 a 1 MB read-only
  high region; 1004h bit 3 forces L1 power saving on/off. This came from
  search-result summaries of VOGONS posts
  (https://www.vogons.org/viewtopic.php?p=469004, p=469014, p=459856).
  I could NOT open p=469004 (connection refused), so I did not verify the
  bit meanings. Treat as pointers only.
- Not found: 1002h meaning (this machine's 1002h:3=03), the NPX-caching
  bit, a write-through option, or any tuning guide. The IBM datasheets
  (https://datasheets.chipdb.org/IBM/x86/486/40030.PDF and 40010.PDF)
  could not be read here: Type 3 font, LZW-compressed PDF; the text
  extraction failed. Someone with a PDF reader should open them for the
  register chapter. Other levers may be described there.
- Identification: no CPUID; most software sees a 486SX; no on-die FPU, a
  387 is used (OS2 Museum). Hence FastDoom auto-detect relies on DPMI, not
  CPUID.
- Naming: OS2 Museum writes "DLC3". The 486BL3 is, as far as I know, the
  same IBM family (inferred from naming, not confirmed in the source).
- Per project rules: leave 1000h/1001h/1002h and SNP alone.

## 5. Ranked ideas for this machine

Cheapest first. S = sourced, I = inferred.

1. FastDoom A/B: `-i486` vs `-386dx` vs `-cy486` vs `-umc486` with
   `-benchmark`, same demo, same video mode. Cost: a few boots. Why: BL3
   is a 386 core (S: OS2 Museum) and the paths differ in span (S: source);
   benefit is unknown (I). Measure: FastDoom benchmark fps/tics; idle the
   card first per project rule. Expect a small effect if VGA writes
   dominate (I).
2. Read the IBM datasheets (40030.PDF, 40010.PDF) for the register
   chapter, offline. Cost: reading only. Why: may list levers beyond cache
   on/off and cacheable range (S that they exist; contents unknown).
3. For our own drivers: do not spend effort on 486 scheduling (AGI,
   pairing). The core uses 386 timings (S), so I expect no gain. Spend it on
   cutting bus transactions, as already planned (I). Measure: existing
   per-op microbenchmarks.
4. Small code over unrolled loops in driver inner paths: FastDoom ships
   small-code routines for L1-limited CPUs (S); our L1 is flushed by I/O
   per project notes, so cold-code cost is real (I). Measure: bench the
   existing routine against a compact variant.
5. Windows 95: nothing to patch per CPU (S: no Win95 per-CPU speed path
   found). Keep the CTCHIP34 setup in AUTOEXEC. Not worth more time.
6. K6/Cyrix-style write-allocate or write-back tools: not applicable; the BL3
   is already write-back (S, OS2 Museum) and configured via CTCHIP34.
