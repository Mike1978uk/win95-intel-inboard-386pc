# Zero wait state on the 5160: is everything set?

Question (owner, 12-03): is everything that can be zero wait state set that way? Short answer: on an
8-bit XT bus nothing can be, so the jumper is moot for every card except possibly as an internal timing option.
Research only; nothing was measured for this note.

## 1. Is there a 0WS signal on the 8-bit bus?

No. On the AT/ISA 16-bit bus, a slave pulls -0WS (B8) low to say "no extra wait states needed". On the
PC/XT pinout B8 is "-CARD SLCTD", used only by slot 8 (J8) on the 5160.
Sources:
- https://people.cs.nycu.edu.tw/~lwhsu/course/os/helppc/bus.html - B8 = -CARD SLCTD, "activated by cards in
  the XT's slot 8"; I/O CH RDY "pulled inactive by memory or I/O devices to lengthen ... cycles ... not held
  inactive more than 17 cycles". It does NOT mention 0WS, and has nothing on AT B8.
- https://isa.umh.es/micros/doc/hwb/co_ISA_Tech.html (Hardware Book ISA page) - not reachable from here
  (connection refused); only a search snippet seen. Mirror: https://ftp.scene.org/mirrors/the_scene_archives/The_Scene_Archives_Vol_03/The_Hardware_Book/co_ISA_Tech.html (not fetched).
- Vogons (search snippet only, not opened): https://www.vogons.org/viewtopic.php?p=1071213 - no /0WS on a PC/XT; a
  0WS jumper is usually wired to B8.
- IBM 5160 Technical Reference: NOT read. Not found online in this pass; the bus pin table above is the
  substitute. Treat the "J8 only" claim as from the helppc page, unverified against IBM.

What a 0WS jumper drives: the card's own logic. If it is wired to the ISA B8 pin, the card asserts -0WS on
an AT; on the 5160 B8 is routed to slot J8's select logic, so asserting it on any other slot does nothing
(and in J8 it would be a wrong-direction signal). If it instead gates the card's internal timing (some cards
do) it can matter. Which one the T130B does is not known from any source found.

On the XT the cycle is fixed by the 8088 bus controller / Inboard: one mandatory I/O wait state, and the
only way a card lengthens it is I/O CH RDY.

## 2. The Inboard 386/PC

- The Inboard reproduces the XT bus cycle itself. Measured in the repo: I/O costs 3.752 us fixed sync plus
  1.943 us per bus cycle; memory 0.883 us plus 1.978 us (`docs/isa_memory_vs_io_2026_09_20.md`). "An XT's
  mandatory I/O wait state accounts for one clock, 210 ns; the remaining ~2.66 us is the accelerator."
- A card with a 0WS option moves only the per-cycle term (about 0.92 us/byte, ~24 % on a memory-mapped
  path), not the sync (same file, "Which answers the wait-state question"). Intek21 vs an empty 0x278:
  within 0.1 %, so that card adds no I/O wait states (`docs/iowidth_measured_2026_09_20.md`).
- The one knob: port 0x670, written by INBRDPC.SYS. Bits 4-1 = wait states / 2, inverted (1Eh = 0 wait
  states); bit 0 = RAM/shadow enable. It sets the wait states on the board's own memory (and the
  INT 13h hook raises them around disk calls), per `docs/fable_pack_f1_inbrdpc.md` and
  `hardware/inboard386_reverse_engineering/MINBRDPC.ASM` (MISPEED /cw /hw /fw). The port is write-only.
  `docs/bus_optimisation_plan.md` (E3): "already 0 wait states, cache on".
- Evidence that 0x670 does not touch XT-bus cycles: none found either way; the model
  (`86box_full/src/device/inboard386.c`) applies it to memory waits, and the repo does not claim it
  changes I/O. Not tested on the card.
- Intel's own Inboard 386/PC manual: NOT found online (searches returned the Wikipedia page
  https://en.wikipedia.org/wiki/Intel_Inboard_386, which says the PC version is limited to an 8-bit I/O bus
  and that drivers can add memory wait states; no cycle detail).
- CTCHIP (CPUSET.BAT) is the 486BL3 chipset, not a bus-wait knob. `docs/5160_tuned_config.md`: "the 28800's
  zero-wait-state bits (no change, 10-10)" - tried and dropped.

## 3. Cards fitted (jumper list: `hardware/5160_deep_dive_config.txt`)

- Mach8 (slot 1): JU1 = 8-bit mode, JU3 open; no wait-state jumper listed. Wait states are a software
  register: MAX_WAITSTATES (6AEE, POST sets `009A`: 0Ah writes, ROM 9), FIFO_OPT (36EE) bit 0 = wait states
  when FIFO half full; A14 ports add waits instead of overrunning. It holds I/O CH RDY: 3.00 us/B on
  PIX_TRANS vs 2.17 undecoded (~28 % the card's own wait), Mach8 port write 7.64 us (`docs/mach8_card_coverage.md`
  lines 105-106, 143-149; `docs/mach8_frame_rate_plan.md` P11). Writes at full FIFO are dropped (INVALID_IO).
  The VGA half's AB bits (video 0WS write, BIOS 0WS read, bit 5 for 28800-6) are all OFF (`AB = 80`);
  turning them on did nothing (10-10).
- Trantor T130B (slot 4): JP2 "0WS" is jumped = enabled (deep-dive file). Sources disagree on position/switch:
  MS KB Q107209 https://techshelps.github.io/MSDN/KB/Source/winnt/q107209.htm says "The Zero Wait-State can be
  enabled on AT-class or faster computers" and not to enable until tested; it does NOT say which switch
  or jumper (its SW6 is Boot ROM). th99 listing https://th99.classic-computing.de/c/S-T/20318.htm (snippet
  only) has JP2 open = enabled, the opposite reading - worth checking against the card, since the deep dive
  says "2 pins jumped" and a jumper's closed state is what the repo recorded. Whether it works in an XT: the
  vendor says AT-class or faster, which points to an AT-bus signal (B8) and no effect on the 5160.
- XT-CF (slot 8): JP1 ROM enable, JP2 D800h, JP3 slot-8 enable jumped. No 0WS option. `JP3 slot 8 enable`
  is the B8 -CARD SLCTD feature - the only legitimate B8 use on the 5160. XT-CF is PIO-only, no waits added.
- 3C509B (slot 3): software configured, no jumpers; its ISA 16-bit logic is not usable in an 8-bit XT slot
  at all if it needs 0WS/IOCS16 (it is run 8-bit-wide), and it holds I/O CH RDY only per its FIFO. Not
  examined further.
- Sound Blaster Pro 2 CT1600 (slot 2): jumpers listed are DMA/IRQ/address only; no 0WS. DSP read/write
  status polling is the pacing, not wait states.
- Sergey floppy/serial (slot 6): SW1/SW2 are IRQ/address/ROM only; no wait-state option listed.
- Intek21 parallel (slot 7): JP1/JP2 ECP/EPP, no 0WS; measured to add no I/O waits (above).
- Not found anywhere in the repo for any of them: a jumper schematic showing where 0WS goes.

## 4. Table

| Card | Wait-state option | Current setting | Effect possible in a 5160? | Cheapest check |
|---|---|---|---|---|
| Inboard 386/PC | port 0x670 wait states (memory), via INBRDPC.SYS /MISPEED | 0 wait states, cache on (bus_optimisation_plan E3); INT13 hook raises it around disk calls | yes for its own memory; no evidence for bus I/O | `CPUCHK.COM` / read INBRDPC.SYS line in CONFIG.SYS; time a 0x670-write A/B with the iowidth harness |
| T130B | JP2 "0WS" | jumped (deep-dive file); meaning unverified | probably no: 0WS is an AT-bus signal, vendor says AT-class or faster | pull the jumper; time 512 B writes to 0x340 with SCSI idle (probe is live NCR5380 registers) or read the card's trace to B8 |
| XT-CF | none (JP3 = B8 slot-8 enable) | jumped | no | none needed |
| 3C509B | software (no jumpers) | unknown | no | none |
| SB Pro CT1600 | none | n/a | no | none |
| Mach8 | JU1 8-bit; MAX_WAITSTATES, FIFO_OPT regs; VGA AB bits | MAX_WAITSTATES `009A`; AB `80` (0WS bits off, tried 10-10, no change); FIFO_OPT unknown | yes: it pulls I/O CH RDY (3.00 vs 2.17 us/B, 7.64 us/port write); registers do change it | worklist B3 / P11 sweep; M8CONF then TEST.COM |
| Sergey floppy/serial | none | n/a | no | none |
| Intek21 parallel | none | n/a | no, measured within 0.1 % of an empty port | none |

## What this answers

Nothing else needs "setting to zero wait state". The remaining per-card knobs are Inboard 0x670 (already 0)
and the Mach8 write-wait registers (listed, not swept). The T130B jumper is the only one that might differ
and is likely inert in an XT.

What no source supplied: the IBM 5160 Technical Reference text, the Intel Inboard manual, the T130B
manual, and any T130B schematic.
