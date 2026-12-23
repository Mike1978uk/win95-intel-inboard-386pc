# SIV V5.88 on the 5160, 2026-12-10

[SIV](http://rh-software.com/) release V5.88 (`SIV32L.exe`) on the IBM 5160: Windows 95A build 950, Inboard 386/PC with a 486BL3,
ATI Graphics Ultra (Mach8). It started without a crash.

| Command | Log |
|---|---|
| `SIV32L -DBGINI -DBGCPU -DBGSDM > SIV_DBGOUT.log` | [CPU and start-up](SIV_DBGOUT_cpu_5.88.txt) |
| `SIV32L -DBGGPU -EXIT=10 > SIV_DBGOUT.log` | [Graphics](SIV_DBGOUT_gpu_5.88.txt) |

Not run: Menu->File->Save Local.
