# Floppy media-change reproduction bed (issue #18): variables

Notes for the 86Box bed that reproduces @andrew-hoffman's media-change report on
[#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18): 86Box, the Monster Floppy
controller, the patched floppy driver, then a disk change. The bed is not built yet.

## MULTITRACK

From [#18, 2026-09-21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18#issuecomment-5764593808).

`MULTITRACK` in `CONFIG.SYS` — *"reading or writing a complete track with a single BIOS call"* — is **not present in this machine's `CONFIG.SYS`, so it is at the default ON**. Nothing to change, but it is not neutral here:

> it changes how reads are issued across track boundaries

This issue's recorded trigger is a media change flushing a stale cache page to the wrong disk, and **multi-track requests are exactly the shape of access that spans what a cache page covers**. So it is a variable worth either holding constant or deliberately toggling in the bed, rather than left at whatever the bed's `CONFIG.SYS` happens to have.

⚠ This is a hypothesis about an interaction, not evidence that `MULTITRACK` causes anything. It costs one line in `CONFIG.SYS` to test as an A/B once the bed exists.

The IBM documentation also warns it *"has been observed with hard disk drives of some manufacturers"* to cause problems — worth knowing the option has a history of doing something surprising.
