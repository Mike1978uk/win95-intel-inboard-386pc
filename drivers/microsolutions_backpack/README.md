# Micro Solutions BackPack - parallel-port CD-ROM

**Status:** Emulator only. The vendor's DOS driver finds the modelled drive in 86Box and lists a disc; merged
upstream ([86Box#8012](https://github.com/86Box/86Box/pull/8012), 2026-09-21). Nothing here is installed on the 5160,
where the vendor driver does not detect the real drive. Issue
[#37](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/37), closed.

Asked for by @andrew-hoffman on [issue #23](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/23) and
@JoshRodd on [86Box/86Box#8010](https://github.com/86Box/86Box/pull/8010).

The model is a BackPack Bantam CD-ROM, model 180100, a 10X pod with a Toshiba XM-1502B, its identity memory read
from the real drive. The vendor driver is **not XT-safe**: it writes port `0x22` and reads `0x23`, which reach the
interrupt controller on an XT.

Not tested: EPP; byte mode is answered but the driver falls back to nibble; a CD-ROM on the Shuttle EPAT bridge.

How it was worked out, including the dead ends: [`docs/backpack_cdrom_history.md`](../../docs/backpack_cdrom_history.md).

## ✅ The EEPROM is read

With the connect sequence complete, `BPCKEE.COM --unit 7` returns the drive's 93C46: `TOSHIBA CD-ROM
XM-1502B/2696`, serial `17627007`. Saved as `capture/pod_eeprom_93c46.bin`.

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

## Reproducing this yourself

Everything needed is in this directory and in `tools/fixtures/`.

**The vendor package** is in [`vendor/`](vendor/) exactly as shipped — `BPCDDRV.SYS`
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
