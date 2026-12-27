# Our LS-120 miniport (`LS120MP.MPD`): development notes

Moved from [drivers/imation_ls120_mpd/](../drivers/imation_ls120_mpd/README.md). Dated notes from the build; its status lines and plans are as written then. The driver is retired.

> ### ⛔ SUPERSEDED — 2026-09-19
>
> **Do not install this. The LS-120 works, and it is not with this driver.**
>
> The shipping answer is Imation's own `sd120ppd.mpd` with the probe
> suppressors set in its INF:
>
> ```
> AdapterSettings = PORT=0x378 /ni /de /db /sf /dp /dpc /fp
> ```
>
> Enumerates every boot, keyboard alive, write-protect reported correctly,
> **3.4 MB verified byte-identical** by `FC /B`. See
> `docs/next_session_2026_09_19.md`.
>
> **Two claims below are RETRACTED**, and between them they closed off the
> working route for three weeks:
>
> 1. *"its whole `AdapterSettings` surface turned out to contain no equivalent
>    of the DOS driver's `/ni`"* — **false.** It accepts `/ni`, and a jump
>    table of others. No switch STRING exists in the binary to grep for,
>    because the switches are decoded one character at a time (parser rva
>    `0x32c0`). **Find the parser, not the option's name.**
> 2. *"Both ends of persuade-the-vendor-binary-to-behave are now exhausted"* —
>    neither end had been reached.
>
> **This driver is kept as a research vehicle, not a deliverable.** It is still
> the right place to understand the transport, and its own two real bugs were
> found and fixed on 2026-09-19: `LS_DrainSense` and `LS_SpinUp` were both
> written, both documented as being called, and **both had no call site**.

**Status: PHASE 0 — skeleton. It does not drive the drive, and installing it will not give you a drive letter.** That is deliberate. Tracked as [issue #22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22).

## Why write one at all

Imation's own `SD120PPD.MPD` works, and kills keyboard input on this machine. The one thing proven about that is narrow: rename it out of `IOSUBSYS`, change nothing else, and the keyboard returns instantly. **The mechanism is not known** — six binary patches produced six nulls, including one that NOPed all 98 chipset writes *and* all eight `out 0x21` sites, and on 2026-09-07 its whole `AdapterSettings` surface turned out to contain no equivalent of the DOS driver's `/ni` either. Both ends of "persuade the vendor binary to behave" are now exhausted.

What changed is that we can write miniports: `XTIDEMP.MPD` is shipped and hardware-confirmed on this exact machine (issue #21), so there is a proven template, a working toolchain and a known-good INF.

## Phase 0 exists to test one premise, cheaply

The plan rests on an assumption — *a driver that never probes and never asks for an interrupt is safe by construction* (technique 75). That is a hypothesis, not a fact, and it would be expensive to discover it was wrong after writing a transport.

So this build registers with SCSIPORT, reads the LPT status register once, reports no devices, and sits there.

**Verified property, and it is checkable rather than asserted:**

```
xt_port_audit.py         : 0 destructive-write candidates
raw opcode census        : exactly 1 port instruction in the entire binary
                           0x000104de  in al, dx
```

There is **no `OUT` instruction anywhere in this driver**. It is structurally incapable of writing to any I/O port, so whatever a phase-0 boot does to the keyboard, it cannot be an I/O write from our code.

### The test

Prerequisites: `inbrdpc.sys` in `[SafeList]` (issue #17), and **Imation's `SD120PPD.MPD` node removed in Device Manager** — leaving it loaded would confound the whole thing.

1. Confirm the keyboard works. **Baseline first**, on the boot before.
2. Install: Add New Hardware → decline autodetect → SCSI controllers → Have Disk → `LS120MP.INF`.
3. **Reboot. One install, one boot, no other changes** (technique 76).
4. Test the keyboard.
5. Read `BOOTLOG.TXT` for `Init Success ls120mp.mpd` — that it installed and that it *ran* are different claims (technique 74). Delete the old `BOOTLOG.TXT` first.

| outcome | what it means | next |
|---|---|---|
| keyboard fine, `Init Success` | premise holds | build the transport, phase 1 |
| keyboard dies | the fault is **structural** to a parallel-port miniport here, not Imation's code | stop; the plan is wrong and the finding is worth more than the driver |
| no `Init Success` | it never ran — the run is void, not a negative | fix the install, retest |

Reverting is a file rename or a node removal, and the drive is on the DOS driver throughout, so a bad outcome costs a reboot.

## What is still ahead, honestly

Phase 0 is perhaps a twentieth of the work. The rest, in order:

**Phase 1 — the EPAT bridge.** The hard part. Shuttle's EPAT is a proprietary parallel-to-ATAPI bridge; getting at the ATAPI registers means implementing its register-access protocol and its mode negotiation (nibble / byte / EPP, the DOS build's `NIBBLE Fast`…`EPP BIOS(N)` string table). Derivable by disassembling `SD120PPD.SYS`, which we hold.

**Phase 2 — ATAPI packet commands.** `INQUIRY`, `TEST UNIT READY`, `READ CAPACITY`, `REQUEST SENSE`. The LS-120 is an ATAPI device behind the bridge, so this is packet commands over phase 1's transport.

**Phase 3 — `READ(10)`/`WRITE(10)`, and media change.** Removable media is where the floppy driver still corrupts disks after a few swaps ([#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18)). Expect that class of problem here too, and do not assume it is easier.

This is a multi-session build, not a weekend. It also cannot be developed in emulation: 86Box models neither the `0x20-0x3F` PIC aliasing that makes this machine special nor parallel-port LS-120 hardware at all (`RDISK_BUS_LPT` is a dead enum). **Hardware only**, which means it moves at the speed of the owner being at the machine.

⚠ **Licence, to settle before phase 1 and not after.** The obvious protocol reference is Linux's `drivers/block/paride/epat.c` — **GPL-2.0**, against this repo's MIT. Hardware register facts are not copyrightable; a port of that code would be a derivative work. The clean route is disassembling the vendor binary we own for interoperability, which is what this project does routinely, and not reading `epat.c` while writing ours.

## Phase 1 reconnaissance, 2026-09-07 — and the decision it surfaced

Established from `SD120PPD.SYS` (56,198 bytes, held in scratch; not yet tracked):

- It is a **plain DOS character driver named `SCSIMGR$`** — i.e. it presents as an ASPI manager,
  not as a block device. Header: attr `0xC000`, strategy `0x2074`, interrupt `0x2082`.
- Its transfer-mode table names **ten modes**: `NIBBLE Fast`, `NIBBLE Normal`, `NIBBLE Slow`,
  `NIBBLE Slow(-)`, `EPP Fast`, `EPP Normal`, `EPP BIOS(F)`, `EPP BIOS(N)`, `ECP Read`, `ECP Write`.
  So the bridge negotiates across nibble, EPP and ECP with several timing variants each.
- A raw opcode scan finds ~2,277 DX-addressed port instructions. **That is an upper bound, not a
  count** — the densest region (`0x3917`-`0x4c44`) overlaps the mode-name strings, so it is mixing
  code and data.

**Attempting to locate the mode dispatch table by pointer failed, and the failure is informative.**
Scanning for 16-bit words equal to a mode-string offset gives scattered hits with no contiguous
table. In 56 KB any particular 2-byte value is expected roughly once by chance, so those hits are
consistent with noise. Recording it as a dead end rather than reading a table into it — techniques
29 and 91a, both of which this project has already paid for.

### Why this is harder than the XT-IDE driver, and by a lot

`XTIDEMP.MPD` was tractable because **ATA is a documented standard**: the only unknown was the
register map, and that was recoverable by measurement in one COMrade session. Here the *protocol
itself* is proprietary and undocumented — a bit-banged state machine over three LPT registers with
timing dependencies and ten negotiated modes, to be recovered from 56 KB of unsymbolised 16-bit
real-mode code with interleaved data. That is the least forgiving class of target there is, and
this repo's own history says static analysis of binaries here produces confident wrong answers more
often than right ones.

### The fastest correct route is a LICENSING decision, not a technical one

Linux's `drivers/block/paride/epat.c` is a complete, working, maintained implementation of **this
exact bridge**, with `pf.c` covering ATAPI floppies — i.e. the LS-120 — on top of it. It is
**GPL-2.0**.

That gives two routes, and the choice is the owner's:

| | route | cost | licence outcome |
|---|---|---|---|
| **A** | Licence **this driver** GPL-2.0 and port from `paride` | days | `drivers/imation_ls120_mpd/` GPL-2.0; rest of repo stays MIT |
| **B** | Reverse-engineer `SD120PPD.SYS`, touch no GPL source | multi-session, high risk | everything stays MIT |

Route A is legitimate and normal — a repository can carry files under different licences, and this
one already has a third-party scope note in `LICENSE`. It turns "recover an undocumented protocol"
into "port a known-good implementation onto the SCSIPORT model", which is ordinary work.

Route B keeps the repo uniformly MIT and is what this project would do by reflex, but it is the
expensive one and it may simply not converge.

**Phase 0 is unaffected either way** — it contains no protocol at all and is licence-clean under
either route. Test it first regardless: if a polling parallel-port miniport disturbs the keyboard
on this machine, neither route matters.

## Phases 1 and 2 are pre-staged, 2026-09-07

Written while phase 0 waits for a boot. **Built and linking, and entirely untested — no part of it
has executed on any machine.** Build with `-Phase 2`; the default build is unchanged.

The driver is now three layers, and only the middle one is blocked:

| layer | what | status |
|---|---|---|
| 1 | parallel port registers (IEEE 1284) | **written** — `LS_ReadStatus`, `LS_WriteData`, … |
| 2 | EPAT bridge register access | **STUBBED** — proprietary, blocked on the licence decision |
| 3 | ATAPI packet commands over layer 2 | **written** — `LS_PacketCommand`, `LS_WaitDrq`, … |
| — | SRB → ATAPI dispatch in the miniport | **written** |

The stubs return failure rather than success on purpose: a stub that claimed to work would let the
ATAPI layer spin against nothing and present as a hardware fault.

**Why layers 1 and 3 could be written now.** ATAPI is a documented standard, and the useful fact is
that **an ATAPI command packet *is* a 12-byte SCSI CDB** — so SCSIPORT hands us a CDB in the SRB
and it goes on the wire unchanged, zero-padded if the class driver sent a 6- or 10-byte form. There
is no command translation to write at all. That is the whole reason presenting an ATAPI device as
SCSI is worth doing.

**It also narrows the licence exposure.** If route A is taken, only layer 2 — perhaps eight
functions in `LS120TR.ASM` — is derived from `paride`. Layers 1 and 3 and the miniport are
independent work and can stay MIT.

### Verified, not asserted

```
phase 0 (default)  code 7bfc5476  5120 bytes   1 port instruction   <- unchanged, still what is staged
phase 2            code a30227bc  5632 bytes   6 port instructions
xt_port_audit      0 destructive-write candidates in BOTH builds
```

Phase 0's code hash is **identical** before and after this work, so the conditional assembly is
genuinely inert and the binary on the card is unaffected. That is the check, rather than trusting
`ifdef`.

All six port instructions in the phase-2 build are DX-addressed through the LPT base taken from
`PORT=`. There is no immediate-port I/O anywhere in either build, so neither can reach an XT system
port by construction.

### A MASM note worth keeping

Exported transport routines must be `public NAME` + a plain `NAME:` label, **not** `PROC`/`ENDP`.
Under `.MODEL FLAT, STDCALL` a `PROC` gets C-style decoration and the caller's `EXTERNDEF NAME
: NEAR` then fails to resolve (`unresolved external symbol "_LS_PacketCommand"`). `XTIDETR.ASM`
uses the label form throughout for exactly this reason.

## Build

```
pwsh -File drivers/imation_ls120_mpd/build.ps1
```

MASM 6.11c + the DDK's VC++ 2.0-era `LINK.EXE` against `SCSIPORT.LIB` — XTIDEMP's toolchain unchanged. Every build prints its commit and appends to `build_ledger.tsv`; a binary that cannot be traced to a commit is not evidence (technique 89).

`-Base 0x378` pins the port and ignores the device node, for testing a base without a reinstall.

## Phase 1 decision and target, 2026-09-07

**Licence: stay MIT. Reverse-engineer, do not port from `paride`.** Owner's decision. So the
protocol has to come from our own observation of hardware and of software the owner owns and
was shipped with the drive - not from GPL source.

### The target is the DOS driver, not the Win95 miniport

`SD120PPD.MPD` (Win95) does its device I/O through **SCSIPORT library calls** - its import table
carries only `ScsiPortRead/WritePortBufferUchar/Ulong`, no raw `in`/`out` on the data path, and
it calls them through jump thunks. A byte scan finds nothing and a linear disassembly desyncs.
It is the wrong end of the telescope.

`SD120PPD.SYS` (DOS, 56,198 bytes, 1997-04-28, md5 `cbb42e8eb7847869e274e45f258cf718`) does raw
port I/O with nothing in between:

| | Win95 `.MPD` | DOS `.SYS` |
|---|---|---|
| validated `in`/`out` | 3 (none on the data path) | **2,242** |
| I/O route | SCSIPORT thunks | raw, `DX`-addressed |
| documented switches | none | `/ni /de /db /sf /dp /fp` |

The owner's call, and it is the right one: the `.SYS` is small, it is the thing whose switches
are known to work in real mode, and its transport is visible.

⚠ Header first: offset 0 is the **DOS device driver header** (`next=FFFFFFFF attr=C000
strategy=2074 interrupt=2082`), so a linear disassembly from zero desyncs immediately. Validate
raw opcode candidates by disassembling a window that *ends* on each one - 2,630 raw candidates
reduce to 2,242 real (technique 75's rule, applied properly).

### I/O cluster map

| ops | range | character |
|---|---|---|
| 880 | `0x3917`-`0x4e48` | mixed; contains the `out 22h/23h` chipset probes that kill the keyboard (technique 75) |
| **337** | **`0x25b9`-`0x2ce0`** | **pure `DX`-addressed - the EPAT transport** |
| 281 | `0xb0c2`-`0xbb2c` | mixed, touches `21h`/`2fh` |
| **97** | **`0x2da5`-`0x2f4c`** | **pure `DX`-addressed** |

### Confirmed shape of the transport

```asm
mov dx, word ptr [0x0bfa]     ; LPT base port  <- global
cmp byte ptr [0x0bd7], 0x0c   ; bridge mode     <- global
add dx, 2                     ; -> control register (base+2)
in  al, dx / and al, 0x1f / or al, 0x10 / out dx, al
; else:
mov al, 1 / out dx, al / out dx, al        ; data register (base+0)
add dx, 2 / mov al, 0x11 / out dx, al x8   ; control, 8x repeat = bus-speed padding
mov al, 0x14 / out dx, al x8
```

Standard parallel-port bit-banging: `base+0` data, `base+2` control, repeated writes as timing
padding for a slow bus. **Two globals carry the configuration** - `[0x0BFA]` the LPT base and
`[0x0BD7]` the bridge mode.

### Next, in order

1. Map the register-access primitives around `0x25b9` and `0x2da5` into a **written
   specification** - what sequence selects a register, reads it, writes it.
2. **Confirm it against the hardware, not the binary.** The drive is connected to the parallel
   port and powered with no driver loaded, and COMrade's DOS build has `io_in`/`io_out`. A live
   probe is original measurement, which is both better evidence and cleaner provenance than any
   disassembly.
3. Implement fresh from the specification. Never transcribe.

⚠ `0x378` is LPT1 and is **not** aliased by the XT system-board decoder (that covers `000-0FF`),
so probing it does not risk the PIC. But write nothing to `0x22`-`0x25` or `0x94` - that is the
exact bug that cost the keyboard (technique 75).

### Live baseline, 2026-09-07 - drive attached and powered, NO driver loaded

Read over COMrade (DOS build) at a real-mode prompt. BDA `0040:0008` gives **LPT1 = `0x378`**
(authoritative - not assumed), and the equipment word `0x526F` confirms one printer port and two
floppy drives.

| port | register | value | reading |
|---|---|---|---|
| `0x378` | data latch | `0xAA` | POST's own detection pattern, still latched |
| `0x379` | status | **`0x00`** | every line low: BUSY asserted, ERROR asserted, not SELECTed |
| `0x37A` | control | `0x0C` | `INIT#` and `SELECT IN` high - standard idle |

**`0x379 = 0x00` is the informative one.** An undriven ISA port floats high on this bus, so
all-lows means something is actively holding the lines - consistent with an EPAT bridge that is
powered but never initialised. It is also the "before" state any write experiment is measured
against.

Note the driver compares its bridge-mode global against `0x0C` (`cmp byte ptr [0x0bd7], 0x0c`)
and the control register idles at `0x0C`. Suggestive, **not** established - `0x0C` is a common
value and the global may be a port type rather than a register image. Do not build on it.

**Next, and it needs a decision:** the first write. The driver's own opening move is
`in al,dx / and al,0x1f / or al,0x10 / out dx,al` on the control register - i.e. set bit 4 while
preserving the low bits. Bit 4 is **IRQ enable**, and LPT1 here is IRQ 7 with no handler
installed, so that specific write risks spurious interrupts. A safer first experiment is the
data-register path at `0x25c1`, which touches no interrupt line. Recoverable either way by a
power cycle, but say which before running it.

### The parallel port is an Intek TK9901, and it is ECP/EPP capable - measured

Owner's hardware note, confirmed on the machine: **TK9901 multi-I/O card, `0x378`, IRQ 7,
DMA 3**, configured for ECP/EPP.

| port | reads | meaning |
|---|---|---|
| `0x77A` (base+0x402, ECP ECR) | **`0x15`** | mode `000` = **SPP compatibility**; `dmaEn`=0; FIFO empty |
| `0x77E` (control read) | `0xFF` | floating - nothing there |

The control read is what makes the first line evidence: an absent register floats high on this
bus, so a structured `0x15` at `0x77A` means **the ECP hardware is really present and
answering**. The port powers up in SPP and software selects EPP/ECP by writing the ECR mode bits.

### Two consequences for the driver, and they pull in opposite directions

**1. EPP is reachable, and it is worth having.** The DOS driver's `0x25c1` path bit-bangs SPP
with eight-fold repeated writes as timing padding - correct, and slow. EPP does a register
access in one bus cycle instead of a hand-rolled handshake. If the EPAT bridge negotiates EPP,
that is roughly an order of magnitude on transfer rate.

**2. Do NOT enable ECP DMA. This machine cannot do it safely.** ECP's fast path is DMA, and
`dmaEn` is currently 0 - leave it there. The Inboard in a 5160 keeps the XT's **4-bit DMA page
latch**: 20-bit reach, 1 MB. A buffer above that does not fault, it transfers against a
truncated address - silent wrong data. That is technique 62, and this project has already paid
for it once on the Sound Blaster Pro, where `MSSBLST.VXD` allocated at `0x4E0000` and the latch
turned it into `0x0E0000`, playing adapter ROM as audio.

So the target is **EPP register access with PIO transfers** - fast handshake, no DMA. Same
posture `XTIDEMP.MPD` already takes for the XT-CF, and for the same reason.

⚠ Unverified: that the EPAT bridge on this drive negotiates EPP at all. Some Shuttle bridges are
SPP/nibble only. The DOS driver's `/de` and `/db` switches (documented in its own strings) look
like mode selectors and are the cheapest place to find out.

### Live vendor-driver run, 2026-09-07 - the control that made the probe readable

Ran the **TSR** build at a DOS prompt over COMrade (`SD120PPD.EXE`, the switch set from
`CONFIG.SD1`) - no `CONFIG.SYS` edit, no reboot. `STLTSR.BAT` shows the supported pair is
`SD120PPD.EXE` then `ASPIHDRM.EXE`.

```
SD120PPD.EXE /port:378 /IRQ:7 /de /db /ni /sf /dpc /dp /fp

ASPI Manager For Dos Ver 5.32b   Copyright Shuttle Technology.
    Read  Mode : ECP Read
    Write Mode : ECP Write
    HA #0: SHUTTLE EPATRM, PortBase:378, IRQ:7
        Device #0: MATSHITALS-120 COSM   04
Driver Loaded Successfully.
```

**Bridge identity: SHUTTLE EPATRM. Drive: Matsushita LS-120, firmware COSM 04.**

### Port state, idle vs connected

| | idle, no driver | driver loaded, drive enumerated |
|---|---|---|
| `0x378` data | `0xAA` (POST pattern) | - |
| `0x379` status | `0x00` | **`0x00`** |
| `0x37A` control | `0x0C` | **`0x14`** |
| `0x77A` ECR | `0x15` - mode `000` SPP | **`0x35` - mode `001` PS/2 bidirectional** |
| `0x21` PIC IMR | `0xAC` | **`0xAC`** |

Five things this establishes, all measured:

1. **`status = 0x00` is NORMAL here, not a symptom.** It reads `0x00` while the drive is
   successfully enumerated. An earlier probe read `0x00` and it was over-interpreted as "something
   is holding the lines low"; the working control retires that. **A value with no known-good
   comparison is not evidence** - technique 88b, in a new place.
2. **`control = 0x14` is exactly where the disassembled sequence ends** (`0x25d4`:
   `mov al,4 / or al,10h`). The static reading of the transport was right; the earlier hand-run
   of it failed only because it was the tail of a branch, without the connect logic that precedes
   it. That logic is what still needs finding - look at the `0x2da5` cluster and the callers of
   `0x25a0`.
3. **The driver reprograms the ECR** - `000` -> `001`, so our driver must too.
   ⚠ **Do not read that as "it is not really using ECP".** The ECR was sampled **at idle,
   with no transfer in flight**, which cannot distinguish Shuttle naming its bidirectional
   protocol "ECP" from the driver selecting ECP FIFO (mode `011`) **for the duration of a
   transfer** and idling back to `001` - which is how a well-behaved driver would do it. An
   earlier draft of this file concluded the label was wrong; the measurement did not earn that.
   **To settle it:** sample the ECR *during* a bulk transfer, or simply time one - throughput is
   the thing that actually matters and it separates the two immediately.
4. **`dmaEn` stays 0.** The vendor driver moves data by PIO. So targeting PIO is not giving up
   throughput - it is what the shipping driver does, and it sidesteps the 4-bit page latch
   (technique 62) for free.
5. ⭐ **`/ni` works, and the chipset init is unnecessary.** The drive enumerated with the chipset
   probes skipped, and the PIC mask came back **`0xAC` - byte-identical to baseline**, so IRQ 1
   was never touched and the keyboard survived. The destructive writes that cost a whole session
   on #22 are not merely avoidable, they are **not needed for the device to work.** That is the
   premise our miniport rests on, now proven instead of assumed.

⚠ The TSR is resident until the next reboot and hooks `INT 13h`. Reboot before re-running any
floppy `INT 13h` probe, or it will be measuring a different chain.

### SETTLED statically: the vendor driver uses BYTE mode, not ECP or EPP

Found without media, by locating writes to the ECR (base+`0x402`) in `SD120PPD.SYS`:

```asm
2c58  mov dx,[0BFA] / add dx,402h      ; -> ECR
      in al,dx / jmp $+2 / and al,34h / out dx,al

2f3a  cmp byte ptr [0BD7], 0Ch         ; port-type gate
2f46  mov dx,[0BFA] / add dx,402h
      mov al,34h / out dx,al           ; ECR <- 0x34
```

`0x34` is mode **`001` = PS/2 bidirectional byte mode**, `dmaEn` clear. That matches the `0x35`
measured live (bit 0 is read-only FIFO-empty). **No site selects ECP FIFO (`011`) or EPP (`100`).**

So the banner's "ECP Read / ECP Write" is Shuttle's naming for its own protocol, not the hardware
mode. The retraction two sections up was the right call, and this is the evidence that closes it -
from the binary, not from a register sampled at idle.

**`[0x0BD7]` is a port-type code and `0x0C` means ECP-capable** - it gates the ECR programming.
An earlier note guessed it might echo the control register's idle `0x0C`; that was wrong.

### The opportunity this creates

Byte mode handshakes **every byte** through the control and status lines. EPP performs a register
read or write in **one bus cycle**, with the handshake done in hardware. The Shuttle EPAT family
supports EPP, and this card is EPP-capable (measured: the ECR answers, `0x77E` floats).

**So our driver can plausibly beat the vendor's, not merely match it** - the owner bought the
TK9901 for exactly this and the shipping driver does not use it. That makes EPP a deliberate
design target for phase 1 rather than a nice-to-have.

⚠ Two honest limits. Only two ECR sites were found, via one addressing idiom (`add dx, 402h`);
a site computing the address differently would have been missed. And **EPP support by this
particular EPAT-RM bridge is inferred from the family, not measured** - the drive must be asked.
Prove both before building on them.

### Methodology note - a zero that was an artifact

The byte scan that found these sites first reported **0 hits** for the same pattern, because it
was wrapped in `re.escape()`: the pattern was a raw bytes literal, so `` was four literal
characters, and escaping it searched for that text instead of the byte. Passing the pattern
straight to `re.finditer` let the regex engine decode it and both sites appeared.

Technique 91a, in a new place: **when a zero result is itself the interesting answer, prove the
query could ever have matched.** Here it would have hidden the finding entirely.

## ⚠ Data corruption measured on the LS-120 path, 2026-09-07 - NOT yet attributed

Found while trying to measure throughput. The throughput number was never obtained; this is more
important. Media present, vendor DOS stack loaded (`SD120PPD.EXE /ni` + `ASPIHDRM.EXE`), drive
enumerated at `D:`, 125,597,696 bytes free (confirms LS-120 media).

Same 488,222-byte source copied twice, CRC-32 taken on the machine itself:

| what | CRC-32 | note |
|---|---|---|
| source `C:\WINDOWS\INF\DRVIDX.BIN` | `d9cbbad4` | **re-read identical** - the CF path is stable |
| `D:\SPEED.TMP` (write 1) | `87b5fc06` | wrong; **stable across two reads** |
| `D:\SPEED2.TMP` (write 2, same source) | `2b60d217` | wrong, and **a different wrong value** |

Every copy reported `1 file(s) copied`. Correct length, no error, wrong bytes - the #18 signature.

### What the three readings actually establish

- **Not a flaky read.** `SPEED.TMP` hashed twice gave the same value, so the read path returns
  what is on the disk consistently.
- **Not the source.** `C:` re-read byte-identical, so both copies were fed the same bytes. That
  also incidentally re-confirms `XTIDEMP.MPD` (#21) as stable under a 488 KB read.
- **Not a systematic transport bug.** A byte-order or block-boundary defect corrupts the *same*
  way every time. Two different wrong values means it is **non-deterministic**.

Non-deterministic corruption points at **marginal media or marginal signalling** (the cable, the
connector, or the bridge), not at a logic error.

### Do not conclude the transport is broken

**The disk in the drive is known-bad**: the owner reports this medium is flaky and had been
recovered previously. That is the leading explanation and it was volunteered before the test, not
after the result. Unused NOS disks exist.

**The controlled experiment, and it must be run before any of this is attributed:** repeat the
identical copy-and-CRC on a fresh NOS disk.

- Clean CRCs on a good disk -> the medium was the whole story; the transport is fine and the
  throughput measurement can proceed.
- Corruption on a good disk too -> it is the link or the bridge, and that is a blocker for the
  miniport, because our driver would inherit it.

### The harness is reusable, and #18 wants it

`COPY` + `file_hash` on both ends, with the source re-hashed as a control, is a complete
corruption test needing no host transfer and no special tooling. **This is directly applicable to
#18** (the floppy corruption blocker), which is the same failure shape on a different transport.
Note the ordering that made it trustworthy: hash the source, hash the copy, re-hash the copy,
write a second copy to *different sectors*, then re-hash the source again. Each step kills one
explanation.

## ⚠ CORRECTION + the actionable find: EPP is disabled by a switch, not by the hardware

The section above concluded "no site selects ECP FIFO or EPP", from finding exactly two ECR
writes via one addressing idiom (`add dx, 402h`). **That conclusion was wrong**, and the caveat
attached to it - "a site computing the address differently would have been missed" - is exactly
what happened. Recorded rather than quietly edited.

`SD120PPD.SYS` carries a full table of transfer methods, dispatched through two globals:

```asm
244b  READ  reg:  bx = [0BD9] * 8 ; al = reg (from dl) ; dx = [0BFA] LPT base
                  call word ptr cs:[bx + 4E9Dh]      <- read-method table
2472  WRITE reg:  bx = [0BDB] * 8 ; ah = value ; al = reg ; dx = [0BFA]
                  call word ptr cs:[bx + 4F15h]      <- write-method table
```

`[0BD9]` and `[0BDB]` are the **read and write method selectors** - what the banner reports as
"Read Mode / Write Mode". The named methods in the binary:

| read | write |
|---|---|
| UNIDIR Fast, UNIDIR Slow | WRITE Fast, WRITE Fast(+), WRITE Slow, WRITE Slow(-) |
| NIBBLE Fast / Normal / Slow / Slow(-) | **ECP Write** |
| TOSHIBA Fast, PS/2 Fast, PS/2 Normal | **EPP Normal**, **EPP BIOS(N)** |
| **EPP BIOS(F)**, **EPP Fast**, **EPP Normal**, **EPP BIOS(N)**, **ECP Read** | |

### The switches, and why this machine is not using EPP

From the driver's own help strings:

```
/de  - Disable Epp check              /ded - Disable Epp Dword Xfers
/fe  - force 386sl EPP initialization /fev - force VLSI chipset EPP initialization
/sf  - Skips fast mode detection      /dp,/fp - PS/2 DMA arbitration handling
```

**The deployed switch set is `/de /db /ni /sf /dpc /dp /fp`** - it contains **`/de`, which
disables the EPP check**, and **`/sf`, which skips fast-mode detection**. The driver was told not
to try EPP and not to probe for fast modes. It still reached ECP.

So EPP is not being ruled out by the bridge or the card. **It is being ruled out by our own
command line**, and those switches were presumably added defensively during the #22 keyboard
investigation.

### Cheap experiment, no code, directly on the throughput question

Re-run the TSR with `/de` and `/sf` **removed**, keeping `/ni` (which is proven necessary and
sufficient for keyboard safety), and read the banner:

```
SD120PPD.EXE /port:378 /IRQ:7 /db /ni /dpc /dp /fp
```

- Banner reports an **EPP** mode -> EPP works on this bridge, and it is the target for our
  miniport. Measure throughput against the ECP baseline.
- Banner still reports ECP, or detection misbehaves -> `/de` was masking a real incompatibility,
  which is worth knowing before designing around EPP.

⚠ Do this on a **fresh NOS disk**, not the recovered one - the corruption result above makes any
throughput or integrity number on the current medium uninterpretable.

## Live capture, 2026-09-08 00:0x - the specification target, settled

Vendor TSR run with **`/de` and `/sf` REMOVED** (i.e. EPP check and fast-mode detection both
allowed), keeping `/ni`:

```
SD120PPD.EXE /port:378 /IRQ:7 /db /ni /dpc /dp /fp

ASPI Manager For Dos Ver 5.32b   Copyright Shuttle Technology.
    Read  Mode : ECP Read
    Write Mode : ECP Write
    HA #0: SHUTTLE EPATRM, PortBase:378, IRQ:7
        Device #0: MATSHITALS-120 COSM   04
Driver Loaded Successfully.
```

### ⚠ CORRECTION: `/de` and `/sf` were NOT suppressing EPP

An earlier section concluded the deployed command line was ruling EPP out and that removing those
switches would likely select it. **Measured: it does not.** With EPP checking and fast-mode
detection both enabled, the driver *still* chooses **ECP** for read and write.

So ECP is the driver's free choice on this hardware, not an artefact of our switches. That is the
mode to implement, and it is now settled by measurement rather than inference.

| measurement | value |
|---|---|
| resident segment (`MEM /D`) | `02D1B`, 24,224 bytes |
| ECR `0x77A`, driver loaded | `0x35` - mode `001`, **`dmaEn` = 0** |
| PIC IMR `0x21`, driver loaded | **`0xAC`** - identical to the pre-load baseline |

### Keyboard safety: confirmed, three times

| when | IMR |
|---|---|
| before loading anything | `0xAC` |
| after loading with `/ni` (first test) | `0xAC` |
| after loading with `/ni`, `/de` and `/sf` removed | `0xAC` |

Bit 1 is the keyboard mask and it is **clear in every case**. The #22 damage came from the
chipset-probe writes to `0x22`/`0x23`/`0x24`/`0x25`/`0x94`, which alias onto the PIC on an XT
(technique 75). `/ni` skips them and the drive still enumerates and works - so those writes are
**unnecessary, not merely avoidable**. Our driver will not contain that code at all, which is a
stronger guarantee than skipping it at runtime.

## How small can our driver be?

Substantially smaller, and for a concrete reason: **the vendor driver is large because it detects;
we can hardcode.**

Imation's `.MPD` is 79,872 bytes and the DOS `.SYS` 56,198. Between them they carry:

| what they carry | do we need it? |
|---|---|
| 10+ transfer modes - nibble x4, unidir x2, PS/2 x2, Toshiba, EPP x4, ECP | **no** - one read + one write method, both ECP |
| host chipset detection and initialisation | **no** - `/ni` proven unnecessary, and it is what broke the keyboard |
| PS/2 DMA arbitration handling (`/dp`, `/fp`) | **no** - and DMA must stay off anyway (technique 62) |
| EPP BIOS variants, 386sl / VLSI chipset forcing | **no** |
| mode auto-detection machinery and the dispatch tables | **no** - the mode is known |
| configuration / diagnostic layer | **no** |

What we actually need: the phase-0 skeleton (already **5,120 bytes**), the ECP read/write register
primitives, the EPAT connect sequence, and the ATAPI packet layer.

**Realistic target: 8-12 KB**, against 79,872 - roughly an order of magnitude. Every known
constant is fixed on this machine: port `0x378`, IRQ 7, bridge EPAT-RM, mode ECP, no chipset init.

## Offline work possible with the 5160 powered down

Everything needed is local and md5-matched to the card:

1. In the read-method table at `0x4E9D` and the write table at `0x4F15`, find the entries whose
   name pointers are **`ECP Read` (`0x3cba`)** and **`ECP Write` (`0x491e`)**. Only 10 entries of
   each were dumped; there are more.
2. Disassemble those two handlers - that is the transport, and only those two matter now.
3. Find the **connect sequence** that precedes `0x25c1` (the `0x2da5` cluster, callers of `0x25a0`).
4. Write the protocol specification, then implement fresh.

Still needing hardware, later: the connect sequence verified against the bridge, and the
**corruption re-test on a fresh NOS disk** - unresolved and uninterpretable on the recovered disk.
