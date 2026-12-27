# Trantor T130B SCSI card driver for Windows 95 (`T130.MPD`)

Lets Windows 95 drive the Trantor/Adaptec T130B SCSI card itself, in 32-bit mode, with install files
edited for an IBM 5160.

**Made by:** Adaptec's file, unchanged; install files edited by us.
**Status:** Confirmed on the real 5160, 2026-09-06 ([#19](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/19) closed). The 5160 now runs our own
driver, `T130X.MPD` ([`dist/daynaport/`](../../dist/daynaport/README.md)), which the BlueSCSI network adapter needs;
this one is the fallback.

## Install

1. On an Intel Inboard 386/PC only: first list `inbrdpc.sys` under `[SafeList]` in `C:\WINDOWS\IOS.INI`.
2. Put `T130.MPD` and **one** install file in a folder: `T130-XT-IRQ3.INF` with the card jumpered to IRQ 3,
   or `T130-XT.INF` (polled, no IRQ) if no IRQ is free.
3. Control Panel, Add New Hardware, decline the automatic search.
4. Choose SCSI controllers, then Have Disk, and point it at that folder.
5. Restart.

Notes:

- Only one INF may sit beside `T130.MPD`; the card has it staged as `T130XT.INF` so Have Disk sees one.
- On the 5160, `T130-XT-IRQ3.INF` took a 1 MB copy to the Zip from 18.9 s (polled, `T130-XT.INF`) to 14.3 s.
- On the real card the real-mode SCSI/ASPI chain (`MA13B`, `TSLCDR`, `MODISK2`, `NASPIBUF`) was REM'd out of
  `CONFIG.SYS`.

## Remove

1. Remove the SCSI controller in Device Manager and restart. (Not tested.)

## Where the files come from

Adaptec's files, unaltered, under Adaptec's copyright, not this project's licence. Downloaded 2026-08-28 from
<https://archive.org/details/T130_EXE> (`https://archive.org/download/T130_EXE/T130.EXE`).

| file | size | md5 |
|---|---|---|
| `T130.EXE` | 23,176 | `257a1721174ead6e5efe706c4b8acac4` |
| `T130.MPD` | 10,176 | `9cc532791b9e911bfba89afbc920c4c7` |
| `T130.INF` | 1,132 | `c238b46d5b4fca6c0d87006485dbd6ec` |

The driver uses programmed I/O only, no DMA, so the XT's DMA limit cannot affect it.

Not tested: writing to CD or CD-RW media. What inspecting the files showed, the emulator control run and the first
pass on the real machine: [`docs/trantor_t130b_history.md`](../../docs/trantor_t130b_history.md).

