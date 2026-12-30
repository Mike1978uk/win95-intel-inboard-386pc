# DOS ASPI manager for the Trantor T130B (`T130ASPI.SYS`)

**Status:** Shipped. To install it, use [`dist/t130b_aspi/`](../../dist/t130b_aspi/README.md); this folder is the source.

A DOS ASPI manager for the Trantor T130B (NCR 53C400), written in 8086 assembly so it runs on
an 8088 PC/XT. It replaces Trantor's `MA13B.SYS` for one reason above all: LUN support, so several
devices behind one SCSI ID work (the BlueSCSI's disk on LUN 0, its DaynaPORT on LUN 1). `MA13B.SYS`
works for disks (it ran Windows 3.11 here without trouble); its one fault seen here is a reply shorter
than asked, which the DaynaPORT sends, and which hangs it.

```
DEVICE=C:\T130ASPI.SYS          ; card at 340h
DEVICE=C:\T130ASPI.SYS /P:350   ; another base port
```

The same source builds `N53CASPI.SYS` (`MEMIO=1`), for cards with this chip in a window of memory: Rancho RT1000B, Longshine LCS-6821N, Corel LS2000.
To use that one, read [`dist/n53c400/`](../../dist/n53c400/README.md).

Resident size: about 3 KB. It finds no card: prints so and stays inactive (renames its device so
another ASPI manager can be found).

## What it does

- Standard DOS ASPI through `SCSIMGR$`: host adapter inquiry, get device type, execute SCSI
  command (with auto-sense and posting), abort, reset device.
- Every LUN is addressed in the CDB and in IDENTIFY, so several devices behind one SCSI ID work
  (BlueSCSI: disk on LUN 0, DaynaPORT on LUN 1).
- Block transfers only when the length is whole blocks; byte transfers otherwise. A reply shorter
  than asked ends cleanly instead of hanging (the `MA13B.SYS` fault).
- No SCSI bus reset at load: a reset would drop state the targets hold, such as an enabled
  DaynaPORT.
- Polled, no IRQ: it works with clients that call it from the timer interrupt with interrupts off,
  as `DP.COM` does.

## Windows

**Do not start Windows 95 with this driver loaded.** Windows sees a DOS ASPI manager it does not
know and puts its SCSI disks in MS-DOS compatibility mode, so its own T130B driver, and every
device behind the card, does not load. Load `T130ASPI.SYS` only in a DOS boot entry of the
CONFIG.SYS menu, and leave that entry by restarting into the Windows entry, not by running
Windows. (Adding the driver to `IOS.INI`'s safe list would hide the warning; it is not done here,
because the aim is no real-mode drivers under Windows.)

### Guard

If Windows is started anyway, its T130B driver owns the chip. A DOS program left resident (a
packet driver polling from the timer) would drive the same chip underneath it, and the machine
hangs. So the driver watches the broadcast DOS sends as Windows starts and exits (INT 2Fh,
functions 1605h and 1606h). From start to exit, every ASPI request is refused with status 04h
(error), and the chip is not touched. DOS programs work again once Windows exits.

## Tested

| Where | What | Result |
|---|---|---|
| 86Box, Inboard 386 bed | `ASPITST`: scan 7 IDs, short reads, 8 single reads vs one 8-block read | PASS |
| 86Box, same | `DP.COM` + mTCP DHCP and ping | lease, 4/4 replies |
| IBM 5160 + Inboard 386, BlueSCSI | `ASPITST` on LUN 0 and LUN 1 | PASS |
| same | `DP.COM -l 1` + DHCP + ping to the router | lease in one attempt, 4/4, about 54 ms |
| same | Windows started with `DP.COM` resident and the guard in place | desktop usable, mouse moves (the one boot without the guard froze); SCSI in compatibility mode, as above |
| 86Box, IBM XT (1986), 8088 at 4.77 MHz, 640 KB | `ASPITST` on LUN 0 and LUN 1; `MEM /C` | PASS; 3,008 bytes resident |

Not yet tested: a real 8088 machine, DOS programs other than `DP.COM` and `ASPITST`.

Download: [`dist/t130b_aspi/`](../../dist/t130b_aspi/README.md).

## Build

`build.ps1` (Open Watcom `wasm` + `wlink`). Output in `build\`.

`ASPITST.COM [lun]` is the test program: it lists every device the manager sees, checks short
reads leave the buffer clean, and checks block reads on the first disk. Exit code 0 on PASS.
