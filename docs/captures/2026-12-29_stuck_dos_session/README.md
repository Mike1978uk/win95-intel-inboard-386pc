# Why a DOS session was left stuck on the 5160, 2026-12-29

**Cause of the crash, proven:** `v9xctl.ps1`, our PC-side tool, crashed when a piece of a program's output was 0 or 1 bytes long. PowerShell turns
a one-byte list into a bare number, which has no `Length`. The script stopped with that message and dropped the connection while `COMMAND.COM /C DIR`
was still running on the 5160.

**What that did, likely but not proven:** the agent ends the program it started when the connection drops, and ending a DOS session from
outside leaves it half-dead (seen 2026-12-28). It used all the processor, and `DOSEND` could not end it.

| Piece of output | Before | After |
|---|---|---|
| 0 bytes, 1 byte | crash | right |
| 2 bytes, 300 bytes | right | right |

Test: `frametest.ps1 <path to V9xProtocol.ps1>`, on the PC only.

**Changed** (`v9xctl_fixes.patch`, version 0.12.0 of the tool, which is not in this repository):

1. Pieces of 0 and 1 bytes are read correctly.
2. `exec` and `shell` refuse `DIR`, `TYPE`, `VOL` and `IF EXIST`. `list`, `stat` and `get` do the same without a DOS session.

**Not covered:** any other DOS program is still cut off if the network drops while it runs. To do: cut a connection on purpose in a bed, see whether the
session sticks, and have the agent leave DOS programs to finish. Then offer both to the V9x Remote Agent project.

**2027-01-02:** cause and cure found: [the hidden session](../2027-01-02_spare_dos_session/README.md).

**2027-01-01:** a session stuck with no cut connection, so that is not the only cause: [run](../2027-01-01_sound_disk_network/README.md).
