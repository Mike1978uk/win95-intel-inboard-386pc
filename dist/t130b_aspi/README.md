# DOS SCSI driver for the Trantor T130B (`T130ASPI.SYS`)

**Status:** Shipped. Tested on an IBM 5160 with an Intel Inboard 386/PC, and on an 8088 PC/XT in
86Box, 2026-12-11; this version (6) on both on 2027-01-02. md5 of each file below.

Lets DOS programs use the Trantor T130B SCSI card through the standard ASPI interface. Written in
8086 assembly: it runs on an 8088, moves data 32 bits at a time on a 386 or later, and stays resident in under 4 KB. It replaces Trantor's own DOS
driver (`MA13B.SYS`) mainly to reach every LUN behind one SCSI ID, so a BlueSCSI with a disk on
LUN 0 and a network adapter on LUN 1 works. `MA13B.SYS` serves disks well; it hangs on a reply
shorter than asked, which a network adapter sends.

**All about this card, Windows 95 included:** [T130B drivers](../t130b/README.md).

**Download:** [with the Windows 95 driver, in one zip](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/scsi-drivers-2026-12-28), `T130B.ZIP`.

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
| `T130ASPI.SYS` | 4,182 | `3b29da64baedf6ef5e5968bcd0750d8f` |
| `ASPITST.COM` | 9,482 | `9ca1d8b25c5738fecc7d861971fc5772` |

`ASPITST.COM [lun]` is the test program. It lists every device the driver sees, checks that a reply
shorter than asked leaves the buffer clean, and checks that 8 single-block reads match one 8-block
read of the first disk. It ends with `PASS` and exit code 0.

## Changed on 2027-01-02

**Version 6.** With the card's own BIOS running a disk, a program that uses this driver from the timer, as a network driver does, could hang the PC. While a BIOS disk
call is under way the driver now answers "error, try again" ([test](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md)). It does this only if it finds a Trantor BIOS, so without one nothing changes.
A drive that ignores the attention signal now finds its LUN in the command. The driver shows its version when it starts.

**Version 5.** If a drive asks for more data than a write supplies, the driver resets the bus and reports the error. Older versions sent zeros, which ended on the next sector ([test](../../docs/captures/2027-01-02_short_write/README.md)).

## Changed on 2026-12-31

**Version 4.** Version 3 and older could, rarely, lose a byte in a disk read and hand the data over as good. The driver now notices, reads again up to eight times, and
reports an error if that fails. On a 386 or later it moves 32 bits at a time if the card takes it, which it checks with the first disk read: 581 KB/s read and 559
written on the 5160, from 445 and 434. An 8088 works as before ([tests](../../docs/captures/2026-12-31_lost_byte/README.md)).

**Version 3.** Works in standard 86Box, where disk reads or writes failed before. A drive that keeps hold of the SCSI bus after it is reset no longer upsets the commands that
follow ([tests](../../docs/captures/2026-12-31_t130b_drivers/README.md)).

## Changed on 2026-12-28

Devices that open with a long SCSI message, often about transfer speed, now work; the version of 12-11 found none of them
([tests in 86Box](../../docs/captures/2026-12-28_t130b_long_message/README.md)). On the 5160 nothing else changed:
[every device answers as before](../../docs/captures/2026-12-28_dos_visit/README.md).

## How it was tested

| Machine | Test | Result |
|---|---|---|
| IBM 5160, Inboard 386/PC, BlueSCSI v2 on the T130B | `ASPITST` on LUN 0 and LUN 1 | PASS |
| same, version 6 (01-02) | `ASPITST`, `N53CTEST 5` (reading); [`TICKTEST`](../../tools/ticktest/TICKTEST.C): SCSI reads from the timer during reads from the CF card | PASS, all 7 devices; 584 KB/s read; 364 timer reads, none wrong, none refused |
| same, version 4 (12-31) | 400 rounds of 32 KB written, read back and put back; `N53CTEST 5 /WRITE`; `ASPITST` | all right, 18 short reads caught and done again; PASS, all 7 devices; 581 KB/s read, 559 KB/s written |
| same, version 3 (12-31) | `N53CTEST 5 /WRITE`: odd starts and lengths, a device reset, 256 KB written and put back; `ASPITST`; DHCP and ping | PASS, all 7 devices; 445 KB/s read, 434 KB/s written; 10 of 10 replies, 53 ms |
| same, version 2 (12-28) | `ASPITST` on LUN 0 to 5: MO, CD-RW, 5-disc CD changer, Zip, Jaz, BlueSCSI, scanner; DHCP and ping | PASS, all 7 devices and all 5 discs answer; 4 of 4 replies |
| same | Mike Brutman's DaynaPORT packet driver (`DP.COM`, LUN 1) with mTCP: DHCP, then ping to the router | lease at the first attempt, 4 of 4 replies, about 54 ms |
| same | Windows 95 started with the packet driver still resident | desktop usable; SCSI in compatibility mode, as described above |
| 86Box, IBM XT (1986), 8088 at 4.77 MHz, 640 KB | `ASPITST` on LUN 0 and LUN 1; `MEM /C` (version 1); `N53CTEST 2 /WRITE` (version 4) | PASS; 3,008 bytes resident in version 1 |
| 86Box, Inboard 386 | `ASPITST`; `DP.COM` with mTCP DHCP and ping | PASS; lease, 4 of 4 replies |

Not tested: a real 8088 machine; DOS programs other than `ASPITST` and `DP.COM`. The other drives only
answered as devices; files were not read from them in DOS.

The `DP.COM` used on LUN 1 is a local build with a LUN option, not yet in Mike Brutman's release;
the released `DP.COM` reaches LUN 0 only. Packet driver:
[VCFed thread](https://forum.vcfed.org/index.php?threads/zuluscsi-and-bluescsi-a-dos-daynaport-packet-driver-is-available.1255245/).

## Source and history

Source and build script: [`drivers/t130b_aspi/`](../../drivers/t130b_aspi/README.md) (Open Watcom
`wasm` and `wlink`). Write-up: [SCSI, LS-120 and CD-ROM](../../features/storage-drivers.md).
