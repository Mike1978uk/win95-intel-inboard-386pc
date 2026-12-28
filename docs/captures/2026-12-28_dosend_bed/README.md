# DOSEND in the bed, 2026-12-28

Bed `vm_5160_dbg` (Windows 95 retail), empty floppy drive, `COMMAND.COM /C DIR A:` to make the stuck session.
Results in `run.txt`. A forced close (`Close_VM`) was tried in two earlier builds: the session stayed, marked closing
(status 0001081A), could no longer take F, and new sessions did not open. It was removed.
