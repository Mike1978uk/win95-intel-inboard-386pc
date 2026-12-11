# Contributing

Issues and pull requests are welcome. Each open issue carries its current state in a status block at
the top; the comments below it are the history.

**You do not need an Inboard to help.** Most of this was found in emulation, on the 86Box build in
[`86box_full/`](86box_full/) and now [upstream](https://github.com/86Box/86Box/pull/7626).

## What is most useful

Results on a machine that is not this one, working or not. A fix that works here and nowhere else is
not finished, and several conclusions in this repository were overturned by someone measuring.

- **An XT-IDE card on Windows 95.** The 32-bit disk driver was tested on one Lo-tech XT-CF. Any other
  XT-IDE card: [open an issue](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/new) with the result, working or not
  ([driver](features/xtide-driver.md); what to include: [`dist/README.md`](dist/README.md)).
- **A floppy media-change reproduction** for [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18).
  @andrew-hoffman hit a fatal exception and a corrupted disk after changing floppies a few times in
  86Box. Reads and writes with the patched floppy driver were measured clean here, but that test never
  changed media. Needs no hardware: 86Box, the Monster Floppy controller, the patched driver
  ([FIXES.md](FIXES.md)) and a media change. If it does not reproduce, that is worth knowing too.
- **The Mach8 driver or the DaynaPORT network driver on another PC** with the same card
  ([`dist/`](dist/README.md)).

## Two checks before trusting a stock driver on an XT

### Port writes that land on the interrupt controller

An IBM 5160 decodes I/O addresses incompletely, so its devices answer far outside their documented
ports. Measured on the real machine: ports `0x21`, `0x23`, `0x25`, `0x31` and `0x3F` all return the
interrupt mask. AT-era drivers probe for chipsets at `0x22`/`0x23`, the probe "succeeds" against
nothing, and the follow-up writes reprogram the interrupt controller. The Windows 95 LS-120 driver
does exactly this and silently turns off the keyboard
([#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22),
[details](docs/xt_io_aliasing_gotcha.md)).

```
python dist/post-install-fixes/scripts/xt_port_audit.py YOURDRIVER.MPD
```

Symptom: one interrupt-driven device dies and the others do not. 86Box does not model the alias, so
this cannot be reproduced in emulation.

### DMA buffers out of reach

On any XT-class machine, a device that produces corrupt data rather than none (distorted sound,
garbled tape or scanner transfers) may have its DMA buffer above 1 MB, where the XT's DMA cannot
reach. It is Microsoft's own drivers assuming a later PC
([explained](features/system-fixes.md#dma-the-1-mb-reach)). The audit is read-only and takes seconds:

```
python dist/post-install-fixes/scripts/vxd_dma_audit.py YOURDRIVER.VXD
```

Open an issue with the output and it can be checked and patched. The whole method, including which
drivers must not be patched, is in [`.claude/skills/win9x-dma-driver-audit/`](.claude/skills/win9x-dma-driver-audit/SKILL.md).

## House style

Short commit messages (subject 50 characters, imperative), one change per commit, and pull requests
that say what was tested and on what. The full rules are in [`CLAUDE.md`](CLAUDE.md) and
[`.claude/skills/repo-hygiene/SKILL.md`](.claude/skills/repo-hygiene/SKILL.md).
