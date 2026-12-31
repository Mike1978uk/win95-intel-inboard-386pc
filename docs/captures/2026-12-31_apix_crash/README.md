# Blue screen in `APIX.VXD`: our tools let go of a command too early (2026-12-31)

**Most likely cause** (from the fault address and the code; not reproduced): `TBGET.EXE` stopped waiting for a SCSI command after 5 seconds, then reused or freed the command's memory.
Windows still owned it. When the late reply came, Windows' ASPI layer followed a pointer in that memory and faulted.

![Exception 0E in VxD APIX(03) + 6F6, called from + 4A9](bsod.jpg)

*The 5160's screen, photographed by the owner.*

## What happened on the 5160

| Time | Event |
|---|---|
| 14:00 | `TBGET` was reading 1,025,736 bytes back from the BlueSCSI's SD card. The copy on `C:` stops at 344,064 |
| after | Our agent refused connections; ping and file sharing still answered |
| about 15:31 | The owner pressed a key at the blue screen. Windows carried on, and the agent answered in the same start (834) |
| about 15:33 | Clean shut-down, after the owner ended `M8IDLE`, which I had started |

The BlueSCSI's log for that time has no error and no bus reset.

## Why, from the code

`APIX.VXD` from the 5160 (29,404 bytes), disassembled with `tools/vxddis.py`. Offsets are in object 3.

| Offset | What it does |
|---|---|
| `+830` to `+836` | Command starts: saves the caller's `PostProc` field (byte 18h of the SRB) and puts its own pointer there |
| `+6E3` | Command ends: reads that pointer back from the caller's SRB |
| `+6F6` | Reads through it. **This is the faulting address.** |
| `+75A`, `+77C` | Puts `PostProc` back, then sets `Status` |

So an SRB, and its data, must stay in place until `Status` is no longer 0. There is no safe time limit, and ending the
program counts as letting go.

## Fix

- `TBGET`, `TBGETD`: wait until the command completes. After 5 seconds they say so, and print how long the reply took.
  A copy that stops early now returns exit code 1; it returned 0.
- `BSMON.DLL` (print monitor): still reports a failure after 5 seconds, so printing cannot lock up, but the SRB and data are
  its own and stay untouched until the late reply; new commands fail until then.
- `SCSICACH`, `LUNSCAN`, `DAYNAPRB`, `XTSTATS`, `C400PRB`, `WRTEST`: wait until the command completes.

Still open: ending `TBGET` from outside while it waits (the agent's time limit, or closing its window) has the same effect.

## Checks

| Where | Test | Result |
|---|---|---|
| 5160, BlueSCSI firmware `ack2`, start 835 | New `TBGET.EXE`: list, 7,498-byte file, then 1,054,953 bytes three times | complete, the three copies identical, 97 s each, no slow reply |
| 86Box, Rancho driver version 2 | [`ASPIHOLD hold`](../../../tools/aspihold/ASPIHOLD.C): 8 reads, wait for each | 8 good, 3 runs |
| same | `ASPIHOLD drop` (block wiped with zeros, then with A5h) and `exit` (end at once) | **no crash**, 3 runs each |

The crash was not reproduced. `WNASPI32.DLL` keeps a list of the commands (through bytes 4 to 7 of the callers' own SRBs) and one thread of its
own hands them over one at a time, so the test most likely let go of commands that `APIX` did not have yet. A real test needs one command that a
device answers late, let go while it is out.

97 s is the normal speed for a file *from* the SD card: `T130X.MPD` reads it a byte at a time on purpose, as the last reply is
shorter than asked. The 11 s in the `TBGET` page is for sending.

`BSMON.DLL`, `TBGETD.EXE` and the other tools compile; they have not been run, and are not published.

## Not explained

Why one reply took more than 5 seconds. The new `TBGET` prints the time if it happens again.

`TBGET -reboot` hung the 5160 on 12-21. That command cuts off its own reply, so this may be the same fault; not checked.
