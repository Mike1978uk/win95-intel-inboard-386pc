# DPL.COM: the DOS DaynaPORT packet driver with a LUN option

`DPL.COM` is Mike Brutman's DP.COM packet driver
(https://github.com/mbbrutman/daynaport-dos-packet-driver-asm, GPL v3, base commit 869b8ff) with one
change: `-l n` selects the SCSI LUN, so it finds the DaynaPORT on LUN 1 behind the BlueSCSI's disk. The
DOSNET boot loads it as `DPL.COM 0x61 5 -l 1`.

`dp-lun-option.patch` is that change, against `src/dp.asm`. To build: clone his repository at 869b8ff,
`git apply dp-lun-option.patch`, then build as his README describes.

The dock's DOS TSR (`docs/dock_ports_dos_and_com2_plan.md`) builds on the same source's ASPI code.
