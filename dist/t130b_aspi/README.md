# DOS SCSI driver for the Trantor T130B (`T130ASPI.SYS`)

**Status:** Shipped. Tested on an IBM 5160 with an Intel Inboard 386/PC, and on an 8088 PC/XT in
86Box, 2026-12-11. md5 of each file below.

Lets DOS programs use the Trantor T130B SCSI card through the standard ASPI interface. Written in
8086 assembly: it runs on an 8088 and stays resident in about 3 KB. It replaces Trantor's own DOS
driver (`MA13B.SYS`) mainly to reach every LUN behind one SCSI ID, so a BlueSCSI with a disk on
LUN 0 and a network adapter on LUN 1 works. `MA13B.SYS` serves disks well; it hangs on a reply
shorter than asked, which a network adapter sends.

## Requirements

- A Trantor T130B (NCR 53C400) at port 340h, or another base given with `/P:`. No interrupt or DMA
  channel is used.
- DOS on an 8088 or later. Tested on MS-DOS 6.22 and on Windows 95's DOS.
- **Not for a boot that starts Windows 95** (see below).

## Install

1. Copy `T130ASPI.SYS` to `C:\`.
2. Add it to `CONFIG.SYS`, in a DOS-only entry of the start-up menu if the machine also runs
   Windows 95:
   ```
   DEVICE=C:\T130ASPI.SYS          ; card at 340h
   DEVICE=C:\T130ASPI.SYS /P:350   ; card at 350h
   ```
3. Restart. It prints `T130ASPI: DOS ASPI for the Trantor T130B at 340h`, or that no card was found;
   with no card it stays inactive, so another ASPI driver can be found.

The project's own menu is an example: the `DOSNET` entry in
[`tools/bootmenu/CONFIG.SYS`](../../tools/bootmenu/CONFIG.SYS) loads it, and `AUTOEXEC.BAT` leaves
that entry by restarting into Windows, never by starting Windows.

### Windows 95

Do not start Windows 95 with this driver loaded. Windows sees a DOS SCSI driver it does not know and
puts its SCSI disks into MS-DOS compatibility mode, so its own T130B driver and every device behind
the card do not load.

If Windows is started anyway, the driver stands aside: from the moment Windows starts until it
exits, it refuses every request (ASPI status 04h) and does not touch the card. A DOS program left
resident, such as a packet driver polling the card from the timer, would otherwise drive the chip
under Windows' own driver and hang the machine. DOS programs work again after Windows exits.

## Remove

Delete the `DEVICE=` line from `CONFIG.SYS` and restart.

## Files

| File | Size | md5 |
|---|---|---|
| `T130ASPI.SYS` | 3,350 | `b166b2035082beae4c63e99fd217e42d` |
| `ASPITST.COM` | 9,482 | `9ca1d8b25c5738fecc7d861971fc5772` |

`ASPITST.COM [lun]` is the test program. It lists every device the driver sees, checks that a reply
shorter than asked leaves the buffer clean, and checks that 8 single-block reads match one 8-block
read of the first disk. It ends with `PASS` and exit code 0.

## How it was tested

| Machine | Test | Result |
|---|---|---|
| IBM 5160, Inboard 386/PC, BlueSCSI v2 on the T130B | `ASPITST` on LUN 0 and LUN 1 | PASS |
| same | Mike Brutman's DaynaPORT packet driver (`DP.COM`, LUN 1) with mTCP: DHCP, then ping to the router | lease at the first attempt, 4 of 4 replies, about 54 ms |
| same | Windows 95 started with the packet driver still resident | desktop usable; SCSI in compatibility mode, as described above |
| 86Box, IBM XT (1986), 8088 at 4.77 MHz, 640 KB | `ASPITST` on LUN 0 and LUN 1; `MEM /C` | PASS; 3,008 bytes resident |
| 86Box, Inboard 386 | `ASPITST`; `DP.COM` with mTCP DHCP and ping | PASS; lease, 4 of 4 replies |

Not tested: a real 8088 machine; DOS programs other than `ASPITST` and `DP.COM`; SCSI devices other
than the BlueSCSI's disk and network adapter and 86Box's SCSI disk.

The `DP.COM` used on LUN 1 is a local build with a LUN option, not yet in Mike Brutman's release;
the released `DP.COM` reaches LUN 0 only. Packet driver:
[VCFed thread](https://forum.vcfed.org/index.php?threads/zuluscsi-and-bluescsi-a-dos-daynaport-packet-driver-is-available.1255245/).

## Source and history

Source and build script: [`drivers/t130b_aspi/`](../../drivers/t130b_aspi/README.md) (Open Watcom
`wasm` and `wlink`). Write-up: [SCSI, LS-120 and CD-ROM](../../features/storage-drivers.md).
