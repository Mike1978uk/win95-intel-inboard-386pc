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

Run later the same day:

| Program | Where | Result |
|---|---|---|
| `TBGET` | 5160 | list, copy both ways, `-flash`, `-reboot`: good |
| `TBGETD` | 5160, DOS | list, copy both ways: good, published as version 2 |
| `SCSICACH` | 5160 and 86Box | all devices listed; published as version 2 |
| `LUNSCAN`, `DAYNAPRB`, `C400PRB`, `WRTEST` | 86Box | good |
| `XTSTATS` | 86Box | see below; its counters need a special build of the disk driver, not tried |
| `BSMON.DLL` | 5160 | the printer was off: one message after 16 s, as intended. Printer on, at a new address: WordPad page printed, taken after 14 s. Published |

## A reply that never comes, 86Box

`XTSTATS` sends the XT-IDE driver a command it does not know. Published `XTIDEMP.MPD` (md5 `de0af89a`), bed `vm_5160_dbg`:

- Often no reply at all: 5 of 5 straight after `WRTEST` on the T130B's disk, also after one `INQUIRY` there. The old `XTSTATS` shows status 00 after its 5 seconds.
- At other times a refusal (status 04) in about 3 s. The same command to the T130B adapter was refused properly the one time it was sent straight after `WRTEST`.
- An `INQUIRY` to the XT-IDE disk at the same point is answered.
- The driver finishes the command with `SRB_STATUS_INVALID_REQUEST` and no SCSI error. A disk would answer with an error and a reason, so that is the first thing to try. Not proven.

This is a repeatable lost reply, but on another driver than the one in the crash.

**Fixed in source, 86Box only.** The driver now refuses as a disk does: CHECK CONDITION, "illegal request", with the reason (20h unknown
command, 24h bad field) in the sense data. Same bed, same steps, `WRTEST` on the T130B's disk and then the unknown command:

| `XTIDEMP.MPD` | Start | Answered |
|---|---|---|
| published, md5 `de0af89a` | 436 | 0 of 4 |
| test build, md5 `5fb86f81`, same flags | 437 | 4 of 4, status 04 |

(3 of 3 as well at start 435.) With the test build `SGTEST` 1 MB `pairs` passes with no wrong bytes, and Windows restarts from the Start menu.
Why the old refusal gets lost is not known.

**On the 5160, published.** Starts 841 and 842 from its own disk, with a restart on the new driver between them. The unknown command is refused 5 of 5
(status 04), `SGTEST` 1 MB `pairs` has no wrong bytes, and all eight devices are listed as before. The old driver was not asked the same on the 5160.

## Not explained

Why one reply took more than 5 seconds. The new `TBGET` prints the time if it happens again.

`TBGET -reboot` hung the 5160 on 12-21. That command cuts off its own reply, so this may be the same fault; not checked.
