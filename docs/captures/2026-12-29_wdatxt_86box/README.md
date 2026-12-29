# WDATXT-FASST in 86Box: first runs, 2026-12-29

The card's own BIOS (3.33) against our 86Box model of the card. Emulator only; no real card.
Machine: `asus386` (386DX-33, AMI BIOS of 05/05/91), VGA, one 31.5 MB SCSI disk at ID 0. Tree `86box_wdatxt`, branch `wdatxt-fasst`
on `version/next` `845726024`, `Release`, chip log on ([config](86box_dma3.cfg)).

## Result

| Transfer mode (jumper W1) | FDISK /MBR, FORMAT /S, 3 MB of copies | Bytes compared on the host | DOS starts from the card's disk, no floppy |
|---|---|---|---|
| DMA 3 (default) | done | all the same | yes ([shot](started_from_disk_dma3.png)) |
| DMA 1 | done | all the same | yes ([shot](started_from_disk_dma1.png)) |
| Polled I/O | done | all the same | yes ([shot](started_from_disk_polled.png)) |
| Demand-driven I/O | done | all the same | yes ([shot](started_from_disk_demand.png)) |

The partition entry was written from the host, not by `FDISK`. Files compared: a 600,001-byte random file copied A: to C:, C: to C:,
and three of them joined into 1,800,003 bytes; plus `IO.SYS`, `MSDOS.SYS`, `COMMAND.COM`. Scripts: `mkwd.py`, `auto_c.py`, `chk.py`.

## What the chip log shows ([log](chip_log_dma3.txt))

- A normal command ends with interrupts 16h, then 85h. The BIOS waits for the second one, as the data sheet describes.
- At every start the BIOS sends INQUIRY to unit 1 of the drive. The drive refuses, the chip gives 4Bh, and the BIOS fetches the
  status and message with commands 94h and 96h. The data sheet lists 14h and 16h for the target role only, so a real card has to
  accept them from the initiator or its BIOS would hang here with any drive that does this. Inferred, not seen on a real card.

## The original 1993 DOS drivers (Columbia Data Products, SST IV)

`SSTHMGR.SYS`, `SSTINT13.SYS`, `WDCATXT.HAC /IRQ=5 /PORT=340`, `SSTASPI.SYS`, DMA 3, interrupts on. Our `ASPITST` passes: it lists the
disk, gets a clean short read, and 8 single reads equal one 8-block read. A 1.8 MB copy made with the drivers loaded matches
([screen](driver_1993_pass.png), [log](chip_log_1993_driver.txt)).

The first try stopped at a short INQUIRY. After an early end (4Bh) the driver loads the Command Phase register and issues
Select-And-Transfer again to continue; the model started a new selection instead. The data sheet's resume table describes
this. Added for this card only; all four modes in the table above were then run again on that build and pass.

## Other machines (build of 22:41, DMA 3)

The disk made on the 386 also starts DOS on a plain XT (`ibmxt86`, 8088 at 4.77 MHz, 640 KB, CGA) and on the emulated Inboard
(`ibmxt_inboard386`, 486BL3). A 600,001-byte copy on each matches.

## Not covered

- Speed, against a real card. DMA is paced at 650 KB/s, the figure in the SST manual; polled modes run at the speed of the CPU.
- Selection timeouts take no time in the model. The real chip waits about a quarter of a second for each empty ID.
- Disconnect and reselect inside a command. More than one drive, removable drives, CD-ROM, drives above 32 MB.
- The CEI 3Plus.
