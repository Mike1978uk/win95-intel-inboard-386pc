# Fatal exception 0E at 0137:BFF9A07C after DirectDraw programs, 2026-11-15

**2026-12-31, a cause found:** our driver freed other programs' selectors when a 16-bit desktop came back from 256 colours
([record](captures/2026-12-31_mach8_selectors/README.md)). It fits the faults in `AllocSelectorArray`. It does not explain the bed row below
where 256 colours was refused.

## What happens

A blue screen, `A fatal exception 0E has occurred at 0137:BFF9A07C`, a second press giving
`0137:BFF76592`, minutes after a DirectDraw program has run. Reproduced:

| where | driver | sequence | result |
|---|---|---|---|
| card | `m8shf.drv` (`33b1104`) | wormhole (8 bpp from 16 bpp), then the next program started | BSOD, twice (boots 401, 402) |
| card | `m8nof.drv` (`32bfaac`, without the shadow free) | the same | BSOD (boot 404) |
| bed | `3aaea3a` + 8 bpp refused from a 16 bpp desktop | wormhole refused cleanly, flip2d at 16 bpp, then mosquito | **the same BSOD, same address** (`captures/2026-11-15_safe_bed/3-mosquito.png`) |
| bed | `3aaea3a` | donuts after several 8 bpp round trips | Explorer "illegal operation", agent gone, CPU in VMM |

So it is **not** the 16 -> 8 -> 16 bpp change, and **not** the 8 bpp shadow free: the bed shows it with
neither. Not yet known which program or call starts it.

## Where the addresses are

KERNEL32.DLL from the bed image (`tools/fatls.py vm_5160_mcp/card.img --get`), base `BFF70000`,
disassembled with MSYS2 objdump:

- The function containing `BFF9A07C` (starts `BFF9A013`; `BFF9A00E` is the last instruction of the function before it) builds an EXCEPTION_RECORD from its four
  arguments - code, flags (bit 0), parameter count capped at 15, parameter array - and calls
  `BFF76588`. `BFF9A07C` is the return address of that call: this is **RaiseException**.
- `BFF76592` is inside `BFF76588`, the dispatcher.

Both screens are one event: something called RaiseException, and the exception was not handled.
Win95 shows an unhandled ring-3 exception as a fatal-exception screen, not the usual dialog, when it
cannot show the dialog (e.g. the Win16 lock held - true inside DirectDraw HAL callbacks).

## Ruled out today

- **"GDI stays 16 bpp" under an 8 bpp program** (patch kept out of git): Win95 DirectDraw takes the
  primary's depth from GDI. `tools/m8probe/M8DDMODE.EXE` (each DirectDraw call's result) on the bed:
  SetDisplayMode(640,480,8) succeeds, the primary comes back 640x480 **16 bpp**, SetPalette fails
  `88760091`. Not a route on Win95.
- Dr. Watson is not installed on the bed. The bed's 86Box (`86box_auto`) automation has hold, step,
  regs and memory access but no breakpoints.

## Next, cheapest first

1. Which program and which exception code: a debugger-enabled 86Box (MCP `vm_start(debugger=True)`)
   on a copy of the bed, hardware breakpoint (`hbreak`) at `BFF9A013`, read code and caller from the stack. One run.
2. If the caller is M8DD32.DLL or the Watcom runtime in it: the HAL runs in every DirectDraw
   process from the shared arena; read its exception and runtime set-up first.
3. Until then: **no DirectDraw programs on the card.** The bed reproduces it.

## 2026-12-02 (boot 549): DIBENG GPF after DirectDraw, card only

Photos `C:\Users\lycet\OneDrive\Desktop\XT_project\photos\crash1-3.jpeg`. The boot-549 "hang" was a GP fault
dialog, not a hang: the agent stops answering while it is up (Win16 lock).

- `M8BENCH caused a general protection fault in module DIBENG.DLL at 0007:000001EA`, ESI=0000FFFF.
  Bytes `67 2E 8B 04 75 5A 00 00 00` = `mov ax,cs:[esi*2+5Ah]` (matches `references/atim8_disasm/bin/DIBENG.DLL`).
- The routine is DIBENG's Output (`retf 1Ch`). It loads the physical pen's style word (`lds si,[bp+12h]`,
  `mov cx,[si]`) and guards with `cmp cl,5; jge` - signed, CL only - so style `FFFF` indexes word -1.
- Our driver never builds a pen: `RealizeObject` (`thunks.asm`) forwards pens to `DIB_RealizeObjectExt`, and the
  16 bpp Output (`m8_fb16_output`) passes the pen through. **A realised pen in GDI's heap was overwritten.**
- M8BENCH had written its header and caps line but not "started 1/36": it faulted in `setup()` (ellipses into
  memory bitmaps), after one pg640d with `[diag] rowcheck=1` earlier in the boot.
- Not reproduced (boot 550): bed pg640d then M8BENCH clean; card pg640d then M8BENCH clean; card pg640d with
  rowcheck=1 then M8BENCH clean (that was the boot's second pg640d, boot 548's hang position). Intermittent.
- Read and ruled out: PDEVICE size (always has room for 256 colours, `enable.c:382`); shadow pointers in the
  shared block (cleared by `m8dd_build16`); rowcheck read-back (bounded to the held rectangle).
- Open lead: `m8dd_flip8_back` and the deferred-row state are cleared in DestroySurface only while the mode is
  still 8 bpp (`m8dd32.c` ~4855); M8DDB restores the mode before releasing, so they may outlive the chain.
  Not a writer found yet.
- Side finding: `M8FINE.B41` and `M8FINE.LOG` were parked in the card's StartUp folder, so every boot opened two
  "Open With" dialogs. Moved to `C:\M8FINE\` (`M8FINELG.EXE` is the logging build). X39 predates them (11-20).
