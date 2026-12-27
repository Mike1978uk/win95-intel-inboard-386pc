# Locked RAM: four unneeded loads on and off, bed, 2026-12-03

Bed `vm_5160_dbg` (`86box_auto` exe built 12-02 22:20, tree HEAD `cb343b80b`), CONFIG.SYS menu choice 1
(LS-120 and Nero loaded). Counter: `VMM\cpgLocked` in bytes, read with `C:\M8MEM.EXE <label>` through the
bed's V9x agent (`mcp__v9x`), twice per boot: right after the desktop is ready (t0), then after
`SLEEP 60` (t1). Raw blocks: `M8MEM_runs.txt`.

## Result

| run | boot | loads | t0 locked | t1 locked |
|---|---|---|---|---|
| A1 | 372 | as is | 1,622,016 | 1,675,264 |
| A2 | 373 | as is | 1,609,728 | 1,744,896 |
| B1 | 374 | four off | 1,626,112 | 1,646,592 |
| B2 | 375 | four off | 1,667,072 | 1,658,880 |

Mean A 1,662,976, mean B 1,649,664: 13 KB lower, inside the 135 KB spread of the readings (A2 alone swings
135 KB between t0 and t1, matching the ~130 KB swing in `docs/worklist.md`). **No locked-RAM saving
measurable with removing these four.** The file sizes (54 + 12 + 11 + 11 KB = 88 KB) are not what Windows
locks for them. Four boots cannot resolve a difference under about 100 KB.

## What loads where (bed BOOTLOG A1, same four as the card)

| load | file | loaded by | BOOTLOG |
|---|---|---|---|
| MTRR | `C:\WINDOWS\SYSTEM\MTRR.VXD` | static VxD via registry (not SYSTEM.INI) | `Loading Vxd = mtrr.vxd` success; `DEVICEINITFAILED = MTRR` |
| DRVSPACX | `...\SYSTEM\IOSUBSYS\DRVSPACX.VXD` | IOS directory scan | dynamic load success |
| TORISAN3 | `...\IOSUBSYS\TORISAN3.VXD` | IOS directory scan | dynamic load success |
| ATAPCHNG | `...\IOSUBSYS\ATAPCHNG.VXD` | IOS directory scan | dynamic load success |
| UMAXIS11 | `C:\WINDOWS\UMAXIS11.386` | `SYSTEM.INI [386Enh] DEVICE=` | kept in all runs |

The bed loads all four, as the card does. The registry key for MTRR was not read (binary hive); the
`Loading Vxd = mtrr.vxd` line with no path is the registry static form.

## Run B and what broke

B: each file renamed to `.VXX` (copy plus delete with `tools/fatcp.py`), guest powered down cleanly first.
`BOOTLOG_B2.TXT` shows no mtrr, drvspacx, torisan3 or atapchng line; a diff against A2 shows only those
lines gone. Failures in B2 are the same as A: `ndis2sup.vxd`, `ebios`, `vshare`, `EBIOS`.

- **Removing MTRR.VXD stops the boot at a text screen**: "Cannot find a device file ... mtrr.vxd, Press a key to
  continue". It appears in every B boot; a key press was sent through the automation socket
  (`tools\bed_key.ps1`, so B boots were launched with `-Automation 9890`). On the card this would wait for a key
  unless MTRR is also removed from the registry. Not tried: deleting the registry value.
- B1 followed a forced kill of 86Box (my mistake, waiting for a boot-time prompt), so Windows offered its
  startup menu and the first try booted Safe mode. B1 used the Normal choice; that boot wrote no BOOTLOG
  (the file read back was the 330-byte Safe-mode one), so B1 is confirmed only by the locked reading, and
  B2 is the logged B boot.
- A boots also had no agent reachable for 10-25 minutes of host time (emulation ran at about a quarter of
  a core); every boot needed repeated `v9x_wait_desktop` calls.

## Changed and restored

All on `vm_5160_dbg/card.img` (guest C:), originals in `backup/`:

| file | change | restored |
|---|---|---|
| `C:\WINDOWS\SYSTEM\IOSUBSYS\ATAPCHNG.VXD` | renamed `.VXX` for B | yes, md5 `8e1c34ca...` same as backup |
| `...\IOSUBSYS\DRVSPACX.VXD` | same | yes, `8b43d889...` |
| `...\IOSUBSYS\TORISAN3.VXD` | same | yes, `b60003f5...` |
| `C:\WINDOWS\SYSTEM\MTRR.VXD` | same | yes, `fa5ad2fd...` |
| `C:\M8MEM.TXT` | each M8MEM run appends a block | yes, 17,558 bytes, md5 `7c5c4c38...` |

Directory order of the four files in their folders changed (delete and recreate), contents did not.
Not restored, because Windows rewrites them on every boot: `C:\BOOTLOG.TXT`, `BOOTLOG.PRV`, the registry hive
backups. The bed was shut down cleanly after the last run and 86Box closed; the earlier two kills left the
guest needing no repair (it booted).

## Not measured

- The agent itself (V9xAGNT, `RunServices`) is loaded in every run, so locked RAM includes it; that is common to A and B.
- The card (5160). Bed memory matched the card in the 12-02 M8MEM comparison, but a card run was not made.
- The registry MTRR entry was not removed, so B1 and B2 still tried to load a missing MTRR.
- More than two boots per case; a 13 KB difference would need many more to tell from the swing.
