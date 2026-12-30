# Drivers for the memory-window 53C400 cards, version 1: tests in 86Box (2026-12-30)

Rancho RT1000B, Longshine LCS-6821N, Corel LS2000. `N53CX.MPD` md5 `5340622a4ba1e6f654511da0af14c14e`, `N53CASPI.SYS` md5
`86a114d52d02ff62dc3eb35f2d96703f`, `N53CTEST.EXE` md5 `ceb67f931934277b19ed515de86dd67d`. Emulator only: our 86Box build of 2026-12-30, which has our 53C400
corrections; the stock one stops with the Rancho at "Starting MS-DOS".

The drivers changed twice during the day, so they also work in stock 86Box ([below](#stock-86box)). Results marked *first build* are from before that (`bf499a7c`, `f5774de8`).

"T130" below is 86Box's Trantor T130: the same card model with no BIOS. The real T130 is probably reached through ports, so it is not offered as supported.

## DOS ([output](dos.txt))

`N53CTEST 0 /WRITE`, then `ASPITST`. KB/s: read / read with room to spare / write.

| Card | 386 | 8088 | 386, stock 86Box |
|---|---|---|---|
| Rancho | 3621 / 3621 / 3530 | 254 / 254 / 246 | its BIOS stops |
| Longshine | 3621 / 3621 / 3530 | 254 / 254 / 246 | 3545 / 3545 / 3540 |
| Corel | 3621 / 3621 / 3530 | 254 / 254 / 246 with the patched ROM | 3545 / 3545 / 3540 |

The [first build](dos_first_build.txt) also passed with the T130 model, which has no BIOS, on the 386 and the 8088.

All pass. The odd starts and lengths were run apart on the 8088, on the first build.

- Lengths that are not whole blocks go a byte at a time. 86Box takes 1.7 ms for each such byte, so 8 KB takes 13.6 s, on the T130B too;
  `N53CTEST` uses 1 KB there.
- **A fault in the published `T130ASPI.SYS`:** a drive that does not know the device reset message keeps the bus, and nothing answers afterwards. Seen with
  86Box's drives. `N53CASPI.SYS` resets the bus then. `T130ASPI.SYS` is not changed yet.

### Stock 86Box

Two differences between stock 86Box and a real T130B made the first build fail there. Both are corrected in our waiting request ([draft](../../draft_86box_two_prs_2026_12_29.md)),
and the drivers now work with either:

- It says the 53C80 is free throughout a block transfer. The real chip says so only when the transfer has stopped, which is how the driver sees a drive stop early. Now the
  driver also looks whether the drive is still in its data phase.
- Its card reset also resets the SCSI bus. The driver reset the card after every 16 KB written; now only when the rest goes a byte at a time.

The published `T130ASPI.SYS` has neither change: on a T130B in stock 86Box its disk reads fail. On the real card it is right.

### The Corel's BIOS on an XT

It counts 267 ticks of the BIOS clock at 40:6C. During the ROM scan of the IBM XT's 1986 BIOS that count does not move, on an 8088, a V20 and a 486-class processor.
[`CORELXT`](../../../drivers/corel_xt/CORELXT.C) adds code that unmasks the timer interrupt and lets interrupts in before the first wait. With the patched ROM an 8088 XT
passed `N53CTEST` and `ASPITST` (254 / 254 / 246), and started DOS from a disk on the card. Only 1.65 was looked at. Taking out the first wait alone was not enough.

### The makers' drivers ([output](makers_drivers.txt))

Rancho `RTASPI10.SYS` 1.00 with BIOS 8.20R: passes on the 386, 3770 KB/s read; does not load on the 8088. Longshine `ASPI51D.SYS` 2.1: loads on the 386 but had not
finished `N53CTEST` in 90 s; on the 8088 it stops after its banner, and it contains 286 instructions. Rancho's packages 3.01 and 3.08, Longshine's two and Corel's CD-ROM
disk hold no Windows 95 driver for these cards; Rancho's has one for OS/2 2.0 and one for NetWare.

## What each BIOS makes of a disk ([output](bios_disk_limits.txt), [program](GEOM.C))

| | 492 MB | 984 MB | 2 GB |
|---|---|---|---|
| Rancho 8.10R | | | 2,014 MB, right blocks read at every quarter |
| Rancho 8.20R | | | 2,014 MB, reads not tried |
| Longshine 1.04 | read | says 495 MB, reads fail | DOS not reached in 60 s |
| Corel 1.65 | read | read | says 0 sectors |

With an XT-CF in the same PC the Rancho's disk became the first, with the card at DC00 and at C800; the Longshine's too, at DC00.

An 8088 XT started DOS from a 32 MB disk on the Rancho, with 8.10R and 8.20R. Neither runs 286 code on an 8088: following the code from the ROM's entry finds none
in 8.10R, and 8.20R's 386 instructions sit behind a processor check. The Longshine said "Missing operating system" on the XT and the 386, but the test disk was laid
out for another card's geometry, so that proves nothing about the card.

## Windows 95

XT with Inboard 386/PC, 486-class processor, T130 (no BIOS), installed with Have Disk as "Rancho RT1000B".

First build:

- `SGTEST`, 1 MB, three runs: [PASS, none wrong](win95_no_bios_card.txt). Settled: 1,641 KB/s written, 2,052-2,115 read in 64 KB pieces, 3,326 in 24 KB pieces.
- Three 60 KB files from a CD-ROM: identical to the disc image.
- BlueSCSI network adapter (86Box's DaynaPORT+, ID 5): 256 KB to Windows in 6.7 s, back in 5.7 s, identical.
- With the card's own BIOS on and no SCSI disk: Longshine 1.04 and Rancho 8.10R both start Windows, two CD files read right and the network adapter
  answers. The Corel's BIOS stops before DOS on this XT.

Final build:

- `SGTEST` twice: PASS, none wrong; settled 1,638 KB/s written, 2,072-2,089 read in 64 KB pieces. Two CD files right, network adapter answers.
- In stock 86Box this Windows bed closed before the desktop, so Windows is not tested there.
