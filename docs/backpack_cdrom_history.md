# BackPack parallel-port CD-ROM: how it was worked out

Moved from [drivers/microsolutions_backpack/](../drivers/microsolutions_backpack/README.md). Dated notes in the order found; later sections correct earlier ones.

Reverse-engineering notes for a second parallel-port bridge, requested twice on
the back of the EPAT work: @andrew-hoffman on
[issue #23](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/23)
and @JoshRodd on [86Box/86Box#8010](https://github.com/86Box/86Box/pull/8010).
Tracked in [#37](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/37).

**We own the drive**, so every constant here can end up with a hardware
reading behind it, as the EPAT's did.

## The binary

`BPCDDRV.SYS`, 53,090 bytes, v4.02.CB, *Copyright (c) 1995-2002 Micro
Solutions, Inc. / Written by Ron Proesel*. A raw DOS device driver — no MZ
header, device header at offset 0.

| field | value |
|---|---|
| attributes | `C800` — character device, open/close |
| strategy | `00BC` |
| interrupt | `00C7` |

`BPCDDRV_SYS.asm` is a **full sweep**: 23,591 instructions, 48 `db`, 99.8%
decoded. Produced by `tools/dosdrv_disasm.py`, which emits `db` and resyncs
rather than stopping at the first undecodable byte — the trap recorded at the
head of `../imation_ls120/SD120PPD_SYS.asm`, where an earlier dump silently
covered 21% of the file.

## I/O census

1,291 decoded I/O instructions.

| form | count |
|---|---|
| `out dx, al` | 598 |
| `in al, dx` | 394 |
| `in al, 0x61` | 53 |
| `out 0x22, al` | 42 |
| `in al, 0x23` | 23 |

⚠ **`0x22`/`0x23` alias onto the 8259 on an XT bus.** That is the same
mechanism that made the LS-120 vendor driver kill the keyboard on the 5160.
Irrelevant to emulation, but a BackPack on that machine would need equivalent
probe suppression.

## The port protocol, first decoded sequence at `0x09EE`

The driver carries a per-adapter structure in `SI`:

| offset | use |
|---|---|
| `[si]` | base I/O port (word) |
| `[si+2]` | a byte written to DATA **inverted** |
| `[si+7]`, `[si+8]` | saved DATA / CONTROL state |
| `[si+0x14]` | delay loop count |

```
mov dx,[si]      ; base+0 DATA
inc dx           ; base+1 STATUS
in  al,dx
test al,1
out dx,al        ; conditional
inc dx           ; base+2 CONTROL
in  al,dx
test al,1        ; nStrobe
and al,0xFE
out dx,al  x5    ; five writes - a settling sequence, not a typo
sub dx,2         ; back to DATA
in  al,dx        ; bidirectional read
mov al,[si+2]
not al           ; ⭐ BackPack inverts data on the wire
out dx,al
add dl,2         ; CONTROL
call 0x1810      ; status helper
and al,0x10      ; IRQ enable
or  al,4         ; nInit
out dx,al
```

Two things worth carrying into any model:

- ⭐ **Data is inverted on the wire** (`not al` before `out`), which matches
  Linux `paride/bpck.c`'s treatment.
- The delay at `0x0A23` is an **`xchg` with memory** loop — a bus-locked
  instruction used deliberately as a calibrated period delay.

## Not yet done

- Cross-read against Linux `paride/bpck.c` — **not held locally**, public GPL.
- `lpt_sniffer` in 86Box to watch the detect sequence from the driver itself.
- Register traces off the real drive.
- `src/device/lpt_bpck.c`, and wiring `CDROM_BUS_LPT` (declared in upstream
  `cdrom.h`, referenced by nothing).

⭐ **None of this needs the 5160.** BackPack is not XT-specific, so the model
can be built and evaluated on a stock emulated machine with an ordinary
parallel port.

## Measured against the model, 2026-09-20

`src/device/lpt_bpck.c` (kept here under `86box/`) implements the wire
protocol, transliterated from 86Box's `lpt_ditto.c` — the Ditto is a different
product, but Iomega shipped it on this same Micro Solutions bridge, so layer 1
is common and already proven. Layer 2 is a logging stub: reads return what was
written, and every access is traced.

Run in a clean 486 bed (`tools/fixtures/86box.cfg.bpck`) with the vendor
`BPCDDRV.SYS` v4.02.CB loaded by `DEVICE.COM`. 6,790 traced lines.

**The protocol is right.** The driver knocks three times on SELECT with the
unit address on the data lines, connects, and reads the ident response as the
complement pair (`R1 -> 40`, then `78`). It then runs a register conversation:

| order | access | our stub returned |
|---|---|---|
| 1 | read `04` | `00` |
| 2 | write `04` | — |
| 3 | write `05` | — |
| 4 | read `0B` | `00` |
| 5 | write `07` | — |
| 6 | write `04` | — |

then disconnects and retries. It rejects the pod because the stub answers zero;
what those two reads must return is the open question.

### The register map, from the binary

Two layer-1 primitives, both taking the register number in `AL`:

- `0xC05` — address a register
- `0xD5F` — read the addressed register

⭐ **The ATA task file is at `0x40`.** At `0x1573` the driver forms the register
number as `mov al,0x40` / `or al,[bp+8]`, then calls the block transfer at
`0x126A` with a count and a far buffer pointer. So task-file offset *n* is
register `0x40 | n`, which is where `lpt_ditto.c` puts the Ditto's 765 — the
bridge reserves the same window for whatever controller is fitted.

- `0x0B` bit 7 is a flag: the helper at `0x16D7` addresses `0x0B`, reads it and
  returns `AL & 0x80`.
- Registers the driver addresses at all: `0x0A`, `0x0B`, `0x0C`, `0x0D`, `0x0E`,
  `0x13`, `0x2C`, `0x38`, `0x40`, `0x80`.

### Next

Give `0x04` and `0x0B` the values the driver accepts, then hang the ATAPI
engine already written in `lpt_epat.c` off the `0x40` task file, bound to a
CD-ROM rather than the LS-120. `CDROM_BUS_LPT` is declared in `cdrom.h` and
referenced by nothing, so the bus enum is already there.

⚠ **This driver is not XT-safe.** It writes `0x22` and reads `0x23`, which alias
onto the 8259 on an XT bus — the mechanism that killed the keyboard with the
LS-120 vendor driver. Irrelevant on an AT-class machine, which is where all of
this was measured.

## The knock must not be gated on being connected

The first model connected once and then spun: 6,790 traced lines, one connect,
no chain scan. The knock test had been put behind `if (!dev->connected)`, so a
connected pod could never be re-addressed. Evaluating it unconditionally — the
host may knock at any time, and only a SELECT edge returns early — changed the
trace completely: 55,756 lines, a full chain scan of units 01..09+, two
connects, and the driver going on to real work.

## The pod identifies itself from a 93C46 EEPROM

Register `0x06` is the serial EEPROM, bit-banged. From the trace:

| bit | line |
|---|---|
| `0x08` | CS |
| `0x02` | DI |
| `0x01` | CLK |

The opening sequence `08, 0C, 0E, 0F, 0E, 0E, 0F, 0E, 0C, 0D, 0C...` clocks in
`1`, `1`, `0`, then six zeros — a 93C46 START, READ opcode, address 0. The
driver then reads register `0x00` **1024 times**: 64 words of 16 bits, the
whole device. `lpt_ditto.c` does not model this at all — it treats `0x06` only
as an interrupt arm, because the Ditto driver never reads the EEPROM.

⭐ **This is the last unknown before the ATA layer.** The driver rejects the pod
because the EEPROM reads as zeros. What it needs is:

1. which bit of register `0x00` carries DO;
2. the word layout it parses, and the value that says "CD-ROM";
3. then the task file at `0x40` can be given an ATAPI drive.

## The EEPROM protocol, verified

Modelled in `lpt_bpck.c` and confirmed by trace: the driver reads **all 64
words, addresses `00` to `3F` in order**. So the decode is right.

| line | bit of register `0x06` |
|---|---|
| enable | `0x08` |
| CS | `0x04` |
| DI | `0x02` |
| CLK | `0x01` |
| DO | **bit 7 of register `0x00`** |

Routines in the driver: `0x7736` CS on, `0x773E` CS off, `0x7752` clock one bit
out, `0x7776` read DO, `0x7746` wait for ready, `0x77E9` write, `0x782D` read a
word (`1`,`1`,`0`, six address bits, then 16 bits in MSB first).

### The pod ID table, at `0x78E8`

A 16-bit ID selects the pod type and its capability flags:

| ID | effect |
|---|---|
| `0x0603`, `0x0604` | flag `0x20` |
| `0x0401` | flags `0x10` and `0x02` |
| `0x0402` | flag `0x08` |
| `0x0801` | `[si+0x0C] = 6`, flag `0x02` |
| `AH == 0x07` | `[si+0x13] = 5` |
| `AH == 0x0D` | flag `0x04` |
| `AH == 0x00` | probes the port for bidirectionality |
| `0x1101` | flag `0x01`, and `[si+6] |= 0x41` |

### What is still not known

⛔ **Filling all 64 words with `0x1101` changed nothing** — the trace is
identical and the task file at `0x40` is still never touched. So the ID is not
read from a raw word: something validates the image first, a header or a
checksum, and that check fails on a uniform pattern.

⭐ **The cheapest way past this is the hardware.** The owner has the drive, so
a dump of a real pod's 64 words settles the layout, the checksum and the ID in
one go — no further disassembly. Until then the model reads as an erased part.

## BPCKEE.COM — dumping a real pod

`tools/gen_bpckee.py` builds a standalone DOS program that reads all 64 EEPROM
words and writes them to `BPCKEE.BIN` as little-endian words. **No BackPack
driver is loaded and none is needed**, which is what makes it XT-safe: it does
`IN`/`OUT` on `0x378`-`0x37A` and three INT 21h calls, and nothing else. No PIC
masking, no `0x22`/`0x23`, plain 8086 encodings only.

⭐ **Verified in the bed before it went near hardware.** The model was loaded
with `0xA000 | word` — a pattern neither zeros nor `FF`s, so a wrong dump could
not pass — and the program returned all 64 words correctly.

Run it at a DOS prompt with the pod powered on and nothing else on the chain,
then read `BPCKEE.BIN` back. Those 128 bytes are what the model needs.

## ⛔ Measured on the 5160, 2026-09-20: the knock does not work on hardware

COMrade, pod plugged in and powered, no driver loaded, port `0x378`:

| step | `0x379` |
|---|---|
| idle | `0x78` |
| after `0x37A` = `04` | `0x78` |
| after `0x37A` = `0C` | `0x78` |
| after `04`, `0C` (knock complete) | `0x78` |

**The status line never moves.** The host decides a pod is present by the status
changing across the knock, so on this evidence the pod is not taking the link.
`BPCKEE.COM` returned 128 zero bytes for the same reason: DO is bit 7 and bit 7
of `0x78` is 0, so every bit clocked out read zero.

⛔ **What this invalidates.** The knock in `lpt_bpck.c` was transliterated from
`lpt_ditto.c`, which models a *different product* on the same bridge. It was
then "confirmed" by the vendor driver connecting to our model — but that only
proves the model is self-consistent, not that it matches a BackPack CD pod. The
bed cannot falsify a layer-1 assumption, because both sides of it are ours.

Note also that real idle status is `0x78`, where the model uses `0xD8`.

⭐ **Next: take the sequence from the hardware, not from a model.** Either
capture the vendor driver's own port writes on a machine where it runs, or
transliterate its `0xC05`/`0xD5F` primitives — which are jump-table dispatched
by protocol mode, so they need a careful pass. Until then the connect sequence
is unverified against the real pod, and everything above it is built on sand.

## ⛔ The pod does not answer on the 5160 at all

With `BPCDDRV.SYS NOFAST UNIDIR` loaded from the DOS prompt on the 5160, pod
plugged in and powered, `CDDRIVES.EXE` reports:

```
BPDRIVES Version 4.00
No BACKPACK drives are available.
```

So the **vendor's own driver does not detect the pod on this machine**. Three
observations now agree: the driver finds nothing, `BPCKEE.COM` returned 128
zero bytes, and the status register never moved across a hand-driven knock.

⛔ **This supersedes the conclusion above that "the knock is wrong".** The knock
may well be wrong — it is still unverified against real hardware — but it is not
what is being measured here, because nothing answers the vendor sequence either.
The fault is below the protocol.

What it is not: the parallel port itself, which carries the EPAT/LS-120 bridge
on this same machine at `0x378`.

Worth checking next, cheapest first: pod power supply actually delivering;
the cable; whether this pod needs a bidirectional or EPP-capable port that the
5160's card does not provide; and whether the drive behind the bridge spins up
at all. **Until the pod answers something, no emulator work can be validated
against it** - and the bed cannot substitute, because both sides of the
handshake there are ours.

✅ The keyboard survived `NOFAST UNIDIR`, so the `0x22`/`0x23` hazard did not
bite on this path.

## ⭐ The pod is fine; the 5160 is not the machine; the knock is wrong

The owner's steer settled it: the 5160's parallel card is in **ECP/EPP mode**,
because that is the LS-120's shipping transport there (`/fe`). A BackPack pod
wanting plain SPP sees nothing it understands, which is why *nothing* answered
on that machine - vendor driver included.

On a **Toshiba Libretto** the vendor driver loads and mounts the drive at `E:`.
LPT1 there is `0x378`, the same address.

With the drive proven working on that machine, `BPCKEE.COM` still returned
**128 zero bytes**. That is the positive control the 5160 could never provide:

⭐ **Our connect sequence is wrong.** Not the pod, not the cable, not the port.
The knock was transliterated from `lpt_ditto.c`, a model of a different product,
and it does not open a link to a real BackPack CD pod.

⚠ One confound remains: the vendor driver was resident and owns the pod, so it
may hold the link in a state that ignores a knock. The clean run is a reboot
with **no driver loaded**, then `BPCKEE.COM` alone. Do that before concluding.

### Standing lesson

A model cannot validate its own handshake. Our driver connected to our bridge
because both halves were written from the same guess; three real machines were
needed to show it. Get the sequence from the vendor driver's own port writes -
the primitives are `0xC05` and `0xD5F`, jump-table dispatched by protocol mode.

## The working reference, on the Libretto

With the vendor driver loaded, `CDDRIVES.EXE` reports:

```
BPDRIVES Version 4.00
The following BACKPACK drive is available:
  Drive E: CD-ROM (10X)
```

and the drive reads real media - 32.5 MB across ten directories off a pressed
disc. So the pod is a **10X BackPack CD-ROM**, and the whole stack works on a
machine whose parallel port is in plain SPP.

That is the positive control every earlier run lacked, and it is what makes the
zero dump conclusive rather than ambiguous.

⛔ **The drive's own firmware is not reachable this way.** MSCDEX and the block
driver expose media, not the device: there is no command to read the pod ROM,
and the identity we need is the 93C46, which still requires a working knock.

### Probed by hand on the Libretto, with the drive working

`0x379` idle reads `0x7F`. Driving our knock by hand through COMrade -
`0x378` = unit, then `0x37A` = `04`, `0C`, `04`, `0C` - leaves it at `0x7F` at
every step. On a machine where the vendor driver mounts the drive, **our
connect sequence moves nothing**. The knock is wrong; nothing else is.

⭐ **Next lead, cheaper than solving the knock:** the resident driver read all
64 EEPROM words at init, so its copy is in the Libretto's memory and COMrade
can read memory. Find the TSR's adapter structure and the contents fall out
without needing the protocol at all. The shadow bytes are at `[si+0x10]`
(reg 5), `[si+0x11]` (reg 6), `[si+0x12]` (reg 7), `[si+0x13]` (reg 0x1A),
with flags at `[si+6]`, `[si+0xB]` and `[si+0xF]` - enough to recognise the
structure in a memory dump.

### ⛔ Correction: port mode is NOT the established difference

The section above reasons that the 5160 failed because its card is in ECP/EPP
while a BackPack wants plain SPP. **That is withdrawn.** The owner reports the
Libretto is most likely in ECP mode too, and the drive works there.

So what actually separates the two machines is **not established**. Candidates,
none measured: the parallel card itself, bus speed and timing on an 8 MHz XT
bus, drive strength, or the pod needing something the 5160's card cannot do.

What IS established, and does not depend on the above:

- the pod is a working 10X BackPack CD-ROM that reads pressed media;
- the vendor driver mounts it on the Libretto and finds nothing on the 5160;
- our knock moves the status line on neither machine, including the one where
  the drive works. **That is the fault we own.**

## The live driver, read out of the working machine

COMrade on the Libretto, drive mounted at `E:`. `MEM /D` puts the `IO` block at
segment `020D`; the devices inside it run in listed order, and the `BPCDDRV$`
device header - next pointer, attributes `C800`, strategy `00BC`, interrupt
`00C7`, then the name and a `BPcd` signature - sits at linear **`0x6E00`**.

An 88-byte `.COM` copied all 33,168 resident bytes to a file, which came back
over COMrade as `capture/BPCDDRV_resident_libretto.bin`.

⭐ **Diffing the resident image against the on-disk `BPCDDRV.SYS` isolates
exactly what the driver learned from the pod** - 89 changed runs, everything
else identical. Two of them are ASCII written at runtime and present nowhere in
the file on disk:

| offset | value | |
|---|---|---|
| `0x7FD1` | `17627007` | serial |
| `0x7FDA` | `2696` | model or part number |

and at `0x7F9E` the adapter structure carries `78 03` - the base port - with
`0x7FA0` onward holding the mode and shadow bytes the disassembly names.

⭐ **This is the EEPROM surfacing through the driver rather than the protocol.**
It does not yet give the 64 raw words, but it gives what the driver *derived*
from them on a pod that works, which is the thing the model has to satisfy.

### Why this route matters

The knock is still wrong and the pod still answers nothing we send. But the
driver that does work is sitting in memory on a machine we can read, so its
conclusions are recoverable without solving the protocol first. Next: locate
where those strings are parsed, and the ID word from the table at `0x78E8`
should be in the same structure.

## The connect sequence, from the driver at 0x09EE

⛔ **This was in this file from the first day** - the section above records
`mov al,[si+2]` / `not al` / `out dx,al` and stars it: *"BackPack inverts data
on the wire"*. The model's knock was transliterated from `lpt_ditto.c` anyway,
and three machines were spent rediscovering what the page already said. Read
the component's own notes before building against it.

The full sequence:

1. read STATUS; if bit 0 set, write it back;
2. read CTRL; if bit 0 set, clear it and **write five times** - a settling run;
3. save DATA, then write **`NOT [si+2]`** to the data lines;
4. CTRL = `(old & 0x10) | 0x04` - INIT alone, preserving the IRQ bit; delay;
5. write **`[si+2]`** plain to DATA; delay;
6. `xor al,8` three times, each followed by a delay - the three SELECT edges;
7. `or al,2` - AUTOFD, opening the address probe, which then shifts
   `[si+2] & 7` out in three steps.

Every step is separated by the `[si+0x14]` delay loop, which is an `xchg` with
memory - a bus-locked instruction used deliberately as a calibrated period.

⭐ **`[si+2]` is `0x03` on this pod**, read from the live adapter structure at
`0x7F9E` in the resident image - not the `0x00` a unit-0 assumption gives.

### Still zero, and the likely reason

With the corrected sequence the pod still returns 128 zero bytes, and a
hand-driven knock still leaves `0x379` at `0x7F`. **The vendor driver was
resident throughout, with the drive mounted at `E:`** - a pod that has already
taken the link will not answer a new knock. The outstanding test is therefore:
boot with the driver **not loaded** (Win98 F8, step-by-step, decline the
`BPCDDRV` line) and run `BPCKEE.COM` against an idle pod.

## Where it actually stands

Tested on the Libretto in safe-mode command prompt - **no driver loaded**, pod
powered, port confirmed SPP (ECR at `0x77A` reads `0x15`, mode bits `000`) and
the control register's direction bit clear, so writes do reach the pins.

`BPCKEE.COM` returns 128 zero bytes with the connect sequence transliterated
from `0x09EE` and the address byte `0x03` taken from the live driver. A
hand-driven knock leaves `0x379` at `0x7F` throughout.

⛔ **The remaining fault is one layer down.** The connect is now the driver's
own, but the register framing in the dumper - address a register, write it,
read it back as nibbles - is still the `lpt_ditto.c` guess. The driver does
none of that directly: it calls `0xC05` (address), `0xC90` (write) and `0xD5F`
(read), each of which dispatches through a jump table on the protocol mode in
`[si+3]`.

⭐ **`[si+3]` is `0` on this pod**, from the live structure - so only the mode-0
arm of those three routines has to be transliterated, not all of them. That is
the next job, and it is bounded.

### The ident test, for when the framing is right

From `0x0A83`: with AUTOFD set, status bits 3-5 must equal `[si+2] & 7`; with
AUTOFD cleared, their complement must. That is the presence check, and our
model already implements exactly this pair - the design was right, the framing
around it was not.

## ⭐ The pod answers: it is at chain address 7

Brute-forcing the three address bits settled what reading the live structure
got wrong. `BPCKSCAN.COM` runs the connect for units 0-7 and records the status
either side of the AUTOFD edge:

```
unit 7: AUTOFD set 7F (bits 3-5 = 7)   AUTOFD clear C7 (bits 3-5 = 0)
units 0-6: 7F / 7F - no response
```

⭐ **That is the driver's own presence test passing**: bits 3-5 equal the
address with AUTOFD set, and its complement with AUTOFD cleared. `C7` is the
first time this pod has moved the status line for us.

⛔ `[si+2]` = `0x03` from the live image is **not** the chain address, or the
structure base was misread. Do not trust that reading; the scan is authority.

### The read framing is right, and proves it

With the link up, every register reads `0x77` - exactly `xlatb` of an idle
`0x7F` under the driver's own table (`((s>>3)&7)|((s>>4)&8)`, verified against
all 256 entries). So the decode path is correct and is faithfully reporting an
idle bus, not producing garbage.

### What remains

The link comes up at the ident probe and is gone by the first register access,
so **the connect has a tail we stop short of**: `0x0AB1` to `0x0B66` in the
driver, after the complement check - it clears AUTOFD, re-tests, then branches
on `[si+3]` and `AH`. Transliterate that and the registers should talk.

Tools, all driven over COMrade against the live Libretto:
`tools/gen_bpckee.py` (EEPROM dumper, `--unit`/`--port`), plus
`tools/backpack/BPCKSCAN.COM` (address scan) and `BPCKDIAG.COM` (status and
register probe) - the diagnostics that turned "128 zero bytes" into a located
fault.

## ✅ The EEPROM is read

The connect tail was the whole of it. Driver `0x0AB1`-`0x0B64`: after the
complement check, clear AUTOFD (`ch &= 0xFD`), then write **`ch ^ 8`** and keep
that as the carried control byte. Without those two writes the pod passes the
presence test and goes straight back to idle - which is exactly what we saw.

With them, `BPCKEE.COM --unit 7` returns the pod's 93C46:

```
00: 07F8 0000 0082 4F54 4853 4249 2041 4443
08: 522D 4D4F 5820 2D4D 3531 3230 2F42 3632
10: 3639 0000 ...
2E: 3204
37: 3731 3236 3037 3730 0C08 07CD 0C08 07CD
```

ASCII: **`TOSHIBA CD-ROM XM-1502B/2696`** and the serial **`17627007`**.

⭐ **Independently confirmed.** `2696` and `17627007` are the two strings found
earlier in the *resident driver's own memory* on the same machine, arrived at
by a completely different route. The read is genuine, not an artefact.

Saved as `capture/pod_eeprom_93c46.bin`.

### The full working recipe

| step | detail |
|---|---|
| chain address | **7** (found by scanning, not from the driver's structure) |
| connect | settling writes; `NOT addr` to DATA; CTRL = `(old & 0x10) \| 4`; `addr` to DATA; three `xor 8` SELECT edges; `or 2` for the ident probe |
| presence | status bits 3-5 = addr with AUTOFD set, complement with it cleared |
| take the link | clear AUTOFD, then write `ch ^ 8`; carry that byte forward |
| address a reg | reg to DATA; CTRL = `(carried \| 1) ^ 2` |
| write a reg | value to DATA; CTRL `\|= 1`; `^= 4`; then `&= 0xFE` five times |
| read a reg | CTRL `&= 0xFE` five times; `^= 4`; read status; restore; read again |
| nibble decode | `((status >> 3) & 7) \| ((status >> 4) & 8)`, verified over all 256 |
| every step | separated by a settling delay |

That is the layer the model needs, measured rather than inferred.

## ✅ The model is accepted by the vendor driver

With the real EEPROM image and chain address 7 in `lpt_bpck.c`, the vendor
driver in the bed:

- knocks, connects, and passes the presence test;
- **reads all 64 EEPROM words and accepts them** - `07F8 0000 0082 4F54 ...`,
  the same image the hardware gave;
- then addresses **registers `0x46` and `0x47`** - the ATA task file at `0x40`,
  drive/head and status/command - and polls `0x47` nearly ten thousand times.

That is the driver looking for the drive behind the bridge. The bridge layer is
done; what it polls for does not exist yet.

| trace | count | meaning |
|---|---|---|
| `RR 13` | 178,304 | a bridge status register, spun on |
| `RR 47` | 9,914 | ATA status - waiting for a drive |
| `WR 06` | 4,932 | the EEPROM clocking |
| `RR 00` | 1,024 | 64 words of DO |
| `WR 47`, `WR 46` | 2, 2 | ATA command and drive/head |

⭐ **Remaining work is the ATAPI layer, and it is a port rather than a
discovery**: `lpt_epat.c` already carries a working ATAPI packet engine against
`ide_tf_t`, written for the LS-120. Point it at the task file at `0x40` and at
a CD-ROM instead of an rdisk. `CDROM_BUS_LPT` is in `cdrom.h` and unused.

## The command layer works; the data layer does not

The device is now **"Micro Solutions BackPack Bantam CD-ROM"**, modelled on a
real unit: **model 180100, E/N 00749, made in the USA, serial 17627007**, a 10X
pod with a Toshiba XM-1502B mechanism. Its identity EEPROM is reproduced
verbatim in the source, read off that drive over the parallel port.

What now happens in the bed, with the vendor driver and MSCDEX:

1. knock, connect, presence test - the pod answers at address 7;
2. all 64 EEPROM words read and accepted;
3. `EC` (IDENTIFY DEVICE) and `A1` aborted **with the ATAPI signature** - which
   is how the host tells a packet device from an ATA disk;
4. real `PACKET` commands: byte counts 12, 14, 28, 36 (INQUIRY) and **2048**;
5. the driver registers a unit, so MSCDEX hands out a letter and tries to read
   the volume descriptor.

⛔ **It is not working yet, and the driver says so**: `CDDRIVES` still reports
*"no BACKPACK drives are available"*, and the read ends in `CDR103: CDROM not
High Sierra or ISO-9660`. Those are the same fault, not two. A drive letter
from MSCDEX only means the driver registered a unit with DOS; the driver's own
enumeration failed.

The cause is that **no returned data can be trusted**: only 512 register reads
happened in the whole run and register `0x80` was never touched, so neither the
36-byte INQUIRY nor the 2048-byte sector fully transferred.

⭐ **The remaining piece is the bridge block transfer.** Bulk data does not move
as 2048 single register reads; the driver addresses `0x40 | offset` and then
calls its block routine at `0x126A` with a count and a far buffer (see
`0x1573`). `0x80` is almost certainly the data window for it. Model that and
the disc should mount.

### CD-ROM on a parallel bridge, in 86Box

`CDROM_BUS_LPT` existed in `cdrom.h` and was implemented by nothing. It now is:
`scsi_cdrom.c` gains an LPT arm beside the SCSI one and a
`cdrom_get_lpt_device()`, `cdrom.c` resets those drives, and `config.c` reads
`cdrom_XX_lpt_port`. Configure with `cdrom_01_parameters = 1, lpt`.

### Exactly where the data path stops

Traced after the 2048-byte PACKET:

```
RR 47 -> 48          DRDY|DRQ - the drive wants the CDB
WR 04 <- 44          arms the bridge for the transfer   <- bit 0x40
WR 40 <- A8 00 00 .. the CDB: 0xA8 is READ(12)
(nothing further - not one register access)
```

⭐ **The CDB is accepted; the payload never comes back through the register
file.** After writing `0x44` to bridge register `0x04` the driver stops using
registers entirely, so bulk data moves by some other framing - most likely a
byte-mode stream straight off the data port, which is what bit `0x40` of
register `0x04` selects. Our model does not serve that, so the host reads its
own latch back and MSCDEX sees a corrupt sector.

**Next, and it is a decode not a guess:** what bit `0x40` of register `0x04`
switches the bridge to, and the framing the driver uses immediately after the
CDB write. The block routine at `0x126A` dispatches on mode through the inline
table at `0x1270` (mode 0 -> `0x12FC`); `0x12FC` is the block *write* path -
address once, then stream bytes with an INIT toggle each. The read counterpart
is its sibling in that table.

### The command layer is fully working; the drive returns no data

The engine logs every CDB it assembles, and they are real, correct commands
from the vendor driver and MSCDEX:

```
5A 00 2A ... MODE SENSE(10), page 2A (capabilities)
03 ...       REQUEST SENSE
12 ...       INQUIRY, 36 bytes
2B ...       SEEK(10) to LBA 16
00 ...       TEST UNIT READY
43 ...       READ TOC
A8 00 00 00 00 10 00 00 00 01 00 00   READ(12), LBA 16, one sector
```

That last one is the ISO volume descriptor, formed perfectly. The bridge, the
EEPROM, the ATAPI signature, the packet phase and the CDB path all work.

⛔ **But the drive answers `command done, status 40` with no data phase** -
`RR 42 -> 03` (command complete) and `RR 47 -> 40` (DRDY, no DRQ). Nothing
comes back. Combined with the `TEST UNIT READY` / `REQUEST SENSE` pair, that is
a drive reporting no media.

⭐ **The decisive next test is a control, not more tracing:** put the same ISO
on an ordinary **ATAPI** CD-ROM in the same bed (`cdrom_01_parameters = 1,
atapi` and an IDE channel) and boot DOS with any CD driver. If it reads, the
image and `scsi_cdrom` are fine and the fault is in the LPT arm added to
`scsi_cdrom_drive_reset` - most likely media state that the SCSI and ATAPI
paths set up elsewhere and the LPT path never does. If it also fails to read,
the problem is the image or the drive type, and nothing to do with the bridge.

Run that first: it splits the remaining fault in half in one boot.

## ✅ IT READS

`scsi_cdrom_current_mode()` returns 2 for SCSI, 1 for ATAPI and **0 for
anything else**, and 0 means "no transfer". `CDROM_BUS_LPT` fell straight
through it, so the drive completed every command - INQUIRY included - with an
empty data phase. That single unhandled case produced both symptoms: the driver
reporting no drives, and `CDR103` on the disc.

Teaching it that a parallel bridge is PIO fixed both at once:

```
    else if (dev->drv->bus_type == CDROM_BUS_LPT)
        return 1;   /* a bridge moves bytes; there is no DMA to offer */
```

⭐ **The owner found this**, by pointing out that a drive can enumerate without
media and that "no media" therefore could not explain "no drive". That stopped
a wrong line of investigation and pointed straight at the shared cause: nothing
was returning data, INQUIRY included.

Before: 0 data reads, every command `status 40` with no data phase.
After: **10,850 data reads and five `READ(12)`s** - the drive is reading
sectors off the disc.

### What the model is

A **Micro Solutions BackPack Bantam Portable CD-ROM**, model 180100, E/N 00749,
serial 17627007 - a real 10X pod with a Toshiba XM-1502B mechanism - with its
identity EEPROM reproduced verbatim, read off the drive itself over the
parallel port. Every layer was measured on hardware:

| layer | how it was established |
|---|---|
| chain address 7 | scanned all eight, watched the status line |
| connect | transliterated from the driver at `0x09EE` |
| presence test | status bits 3-5 = address, complement with AUTOFD cleared |
| taking the link | the tail at `0x0AB1`, `ch ^ 8` |
| register framing | driver `0xC05` / `0xC90` / `0xDFC`, mode-0 arms |
| nibble decode | the driver's own 256-byte table, checked entry by entry |
| EEPROM | 93C46 on register `0x06`, DO on register `0x00` bit 7 |
| task file | `0x40 \| offset`, from `0x1573` |
| ATAPI | 86Box's own CD-ROM, on a new `CDROM_BUS_LPT` |

## Verified: the disc lists

`DIR D:\` returns the contents of the Windows 98 SE ISO through the modelled
BackPack. Bridge, EEPROM, ATAPI and the CD-ROM bus all working together.

### The EPAT can now carry a CD-ROM too

`lpt_epat.c` only ever looked up an rdisk, so the Shuttle bridge could not
carry a CD even once `CDROM_BUS_LPT` existed. It now tries a removable disk
first and falls back to a CD-ROM on the same port - the EPAT is a generic
parallel-to-ATAPI adapter and was sold carrying both.

⚠ **Untested.** There is no EPAT CD-ROM driver to hand, so this path has been
compiled and reasoned about but never exercised. The BackPack path is the
tested one. Say so in any submission.

## The vendor switches, and what they cost us

Undocumented in the vendor README; they exist only as strings in the binary:

`NONSTOP` · `NODETECT` · `LASTLPT` · `UNIDIR` · `NOFAST` · `BUSCLK` · `RESERVE`

⛔ **Every test in the bed above was run with `NOFAST UNIDIR`** - which forces
the slowest, unidirectional path. So the earlier claim that "the driver
negotiated SPP nibble" is wrong: it was *told* to, by a switch line **I**
suggested for XT safety on the 5160. The owner spotted it from the Toshiba
reporting ECP at boot.

⭐ **On the real machine no switches were ever used.** The vendor installer
wrote, and the Libretto has been running:

```
CONFIG.SYS    device=pcdrompcddrv.sys /d:bpcddrv$
AUTOEXEC.BAT  IF EXIST BPCDDRV$ \BPCDROM\MSCDEX /D:BPCDDRV$
```

Read off the machine over COMrade rather than assumed. The driver has been at
full defaults on hardware throughout, and works. Note `/d:` is taken by the
**driver** as well as by MSCDEX - it names the device.

Re-run in the bed with **no switches at all**, the driver does try harder:

```
WR 04 <- 14 / 84 / 94        the PS/2 mode bits
BPCK: protocol now PS/2 8-bit   (twice)
BPCK: protocol now SPP 4-bit    (twice, falling back)
```

and the disc still lists. So byte mode **is** exercised and the model answers
in it, but the driver does not settle there. Whether that is our model or the
emulated port not offering a bidirectional data path is **undetermined** - the
real machine is what would say, since its port reports ECP.

**For any submission**: EPP is untested; PS/2 byte mode is attempted and
answered but not settled on, cause unknown; the tested-and-working transport
is SPP nibble.

## ✅ Verified against the vendor's own installer configuration

The bed now runs exactly what the installer wrote on the real machine -
`bpcddrv.sys /d:bpcddrv$`, then MSCDEX, no switches - and lists the disc.
Trace: PS/2 byte mode attempted twice and answered, falls back to nibble,
10,850 data reads, five `READ(12)`s.

**That is the claim to make in a submission**: the vendor DOS driver, in its
own installer's configuration, enumerates the drive and MSCDEX reads an ISO.
Nothing about it depends on a switch chosen by us.

## Reproducing this yourself

Everything needed is in this directory and in `tools/fixtures/`.

**The vendor package** is in [`vendor/`](../drivers/microsolutions_backpack/vendor/) exactly as shipped — `BPCDDRV.SYS`
v4.02.CB, `MSCDEX.EXE`, `DEVICE.COM` (loads a driver from the DOS prompt, no CONFIG.SYS
edit), `CDDRIVES.EXE`, `SETUP.EXE` and the vendor README. Proprietary, Micro Solutions'
own, kept here because the work cannot be checked without it.

⚠ **Not XT-safe.** It masks both PICs and probes `0x22`/`0x23`, which alias onto the 8259
on an XT bus. On a 5160 that kills the keyboard. Everything here was measured on AT-class
machines for that reason.

**In 86Box**, with a build carrying `lpt_bpck.c`:

```ini
[Ports (COM & LPT)]
lpt1_device = bpck

[Floppy and CD-ROM drives]
cdrom_01_parameters = 1, lpt
cdrom_01_lpt_port = 0
cdrom_01_speed = 10
cdrom_01_image_path = <your .iso>

[Micro Solutions BackPack Bantam CD-ROM]
unit = 7
port = 0
```

The whole file is `tools/fixtures/86box.cfg.bpck` — a generic 486, no Inboard, nothing
project-specific. `unit = 7` is the chain address of the drive modelled here; a different
pod may answer elsewhere, and `BPCKSCAN.COM` in `../../tools/backpack/` finds it.

**In the guest**, the vendor installer's own lines — no switches:

```
CONFIG.SYS    device=\bpcdrom\bpcddrv.sys /d:bpcddrv$
AUTOEXEC.BAT  IF EXIST BPCDDRV$ \BPCDROM\MSCDEX /D:BPCDDRV$
```

**Against real hardware**, `tools/gen_bpckee.py` builds `BPCKEE.COM`, which dumps a drive's
64-word identity EEPROM to a file. It needs no BackPack driver loaded and touches only the
parallel port, so it is safe to run anywhere — including an XT. `--port` and `--unit` if
yours differs.
