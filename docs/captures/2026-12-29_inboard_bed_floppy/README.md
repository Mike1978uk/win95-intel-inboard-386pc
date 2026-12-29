# Floppy errors on an emulated Inboard test machine, 2026-12-29

"Not ready writing drive A" on `vm_g_dos`. Test: copy a 40 KB file A: to A: twice, no SCSI card, compare on the host (`fdd.py`, `fdd2.py`).

| 86Box | Machine | Result |
|---|---|---|
| `86box_auto` `859e888d5` (our older build) | Inboard, 486BL3 83.5 MHz, 360K drive | Not ready writing drive A |
| `86box_next` `2bfad2283` (current) | same | Not ready writing drive A |
| `86box_basegate` `7ab894126` (no change of ours on top) | same | 0 files copied |
| `86box_next` | same, 720K drive | Not ready writing drive A |
| `86box_next` | Inboard, 386DX 16 MHz, 360K drive | both copies match |
| `86box_next` | plain XT, 8088 | both copies match (67 s, slow but correct) |

The builds are not the cause: the older one fails too. The processor (speed or type; both changed together) is what matters.
Why (owner, 12-29): the 1986 BIOS cannot drive the floppy at this processor speed, which is why the real 5160 uses Sergey's floppy BIOS.
The bed has no Sergey BIOS, so this is a test set-up fault, not an 86Box one. For floppy work use a slower processor or another machine.

So a floppy data mismatch on this bed is not evidence about a SCSI card.

## A second fault found on the way

T130B with its own BIOS on `ibmxt86` with an 8088: copying a file to the SCSI disk hangs at the first write. The same on the
unmodified build and on our T130B branch ([picture](t130b_bios_on_8088_base_and_branch.png), `t130diag.py`). Not looked into.

To try, on a bed without Sergey's BIOS (owner's idea, 12-29; not run yet). Source: Intel's own notes with the Inboard
software (`APPENDD.DOC`, `DOX1.TXT`):
- `ISPEEDPC 1` at the DOS prompt before a floppy job, `ISPEEDPC 4` after it.
- `FDWAIT` or `NOCACHE` on the `INBRDPC.SYS` line; Intel gives both for "Can't Format Floppy".
