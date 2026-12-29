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

## Not covered

- Speed, against a real card. DMA is paced at 650 KB/s, the figure in the SST manual; polled modes run at the speed of the CPU.
- Selection timeouts take no time in the model. The real chip waits about a quarter of a second for each empty ID.
- Disconnect and reselect. More than one drive, removable drives, CD-ROM, drives above 32 MB.
- Interrupts: the BIOS polls. The IRQ needs a driver to test it.
- The CEI 3Plus.
