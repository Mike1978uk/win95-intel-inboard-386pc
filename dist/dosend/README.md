# DOSEND - ends a stuck DOS session in Windows 95

**Made by:** Ours. The idea of answering or typing `exit` is the owner's, after a stuck session forced a power-off.
**Status:** Tested in 86Box (`docs/captures/2026-12-28_dosend_bed/`): two hidden sessions waiting on an empty drive
and one at a prompt all ended in 17 seconds. On the real 5160 (12-28) it ended one visible session at a prompt in 16 seconds;
a session stuck on an empty drive has not been tried there. Windows 95 retail; any PC, nothing here is for the XT only.

## Files

| File | md5 |
|---|---|
| `DOSEND.EXE` | `fda840ccba181540a4942ee9b4dcf8ac` |
| `DOSEND.VXD` | `c1a8648385dd46a10536883e4aeb4db0` |

A DOS program or batch file that hits an empty drive stops at `Abort, Retry, Fail?`. If its
window is hidden, or keys no longer reach it, nobody can answer. The session then uses all of the
processor, holds up other programs that need DOS, and stops Windows from shutting down. End Task
does not remove it, and the usual way out is the power switch, which risks the files on the disk.

DOSEND puts the answer into the session's own keyboard buffer, so no window is needed.

## Use

Keep `DOSEND.EXE` and `DOSEND.VXD` in the same folder. Nothing is installed: the driver is loaded
while the program runs and then removed.

| Command | What it does |
|---|---|
| `DOSEND` | Says how many sessions are open and offers to end them all |
| `DOSEND list` | Lists them |
| `DOSEND fail all` | Types F, the answer to `Abort, Retry, Fail?`, up to 8 times |
| `DOSEND exit all` | Types EXIT and Enter, for a session left at a prompt |
| `DOSEND end all` | F, then EXIT, going round again while that frees some |
| `DOSEND spare` | Closes the hidden session left when a console program was ended by force, and no other. **Only as the last step before shutting down**, if Windows says "You must quit this program" with no program in sight: a DOS program started afterwards can crash Windows ([why it happens](../../docs/captures/2027-01-02_spare_dos_session/README.md)) |

Use a number from `list` in place of `all` for one session. The exit code is the number of
sessions left, or 255 if the driver did not load.

Work not saved in a DOS program is lost when its session ends.

## What it will not do

- **Force a session closed.** Tried and taken out: Windows marks the session as closing but never
  runs it again, so it stays, can no longer take the F that would have freed it, and stops new
  sessions opening. Killing `WINOA386.MOD` from a task manager did the same on the 5160.
- End a program that is busy and not asking anything. Use End Task for that.
- Help when Windows itself has stopped: it is a Windows program and has to be able to start.

## Remove

Delete the two files.

## Build

Source: [`drivers/dosend/`](../../drivers/dosend/). `build.ps1`: the Windows 95 DDK (MASM 6.11c, LINK) for the driver, MSYS2 mingw32 gcc for the
program.
