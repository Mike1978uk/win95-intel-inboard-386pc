# XT-IDE error recovery: what we and others do (#57)

Research only, 2027-01-02. Nothing was run or tested. MP = `drivers/xtide_mpd/src/XTIDEMP.ASM`,
TR = `drivers/xtide_mpd/src/XTIDETR.ASM`. Build flags assumed: the latest in
`drivers/xtide_mpd/build_ledger.tsv` (`POLL_BACKOFF`, `YIELD_COMMIT`, `NO_WRITETEST`, ...). The shipped
MPD's md5 was not found in that ledger.

## 1. Our driver today

Status waits are about 1 s (32 fast polls, then 35000 paced; TR:130-132, 499-637). No retry, no reset,
no read of the Error register, no `ScsiPortLogError`.

| Case | Behaviour | SRB status / sense |
|---|---|---|
| BSY never clears, before a command | `WaitNotBusy` times out (TR:499; used at 1027, 1105) | `ERROR`, no sense (MP:1034) |
| BSY never clears, after last written sector | Polled for 320 paced polls (TR:1303), then handed to `XtTimer`, 100 wakes of one tick each (MP:1130-1156). Sync path TR:1318, 1332 | Timer: `TIMEOUT`, no sense. Sync: `ERROR`, no sense |
| DRQ never comes | `WaitDrq` times out (TR:547-613); read TR:1245, write TR:1326 | `ERROR`, no sense |
| ERR after a read | Seen only while waiting for each sector's DRQ (TR:564, 580, 599). No status read after the last sector. DF not checked | `ERROR`, no sense; none if ERR appears after the last sector |
| ERR or DF after a write | Checked when BSY clears (TR:1320-1341; timer path TR:650-665) | `ERROR`, no sense |
| Short / aborted transfer | Loses DRQ mid-way: remaining chunks dropped (TR:1712). `DataTransferLength` not reduced. No drain | `ERROR`, no sense |
| CDB longer than buffer or past end of disk | Refused before I/O (MP:884-898) | `ERROR` + autosense, ILLEGAL REQUEST, ASC 24h (MP:1040-1062) |
| Flush (shutdown / SYNCHRONIZE CACHE) fails | Result ignored (MP:1023-1032) | `SUCCESS` |
| IDENTIFY failure | Probe only (TR:882-968); tries PIO8, then latch on stride 1. No SRB | `SP_RETURN_NOT_FOUND` (MP:481-486) |
| `SRB_FUNCTION_RESET_BUS` / `RESET_DEVICE` | Drive not touched (MP:704-707) | `SUCCESS` |
| `HwResetBus` | Completes a pending write commit, drive not touched (MP:643-670) | Pending SRB `BUS_RESET`; returns TRUE |
| `SRB_FUNCTION_ABORT_COMMAND` | Not handled (MP:711) | `BAD_FUNCTION` |
| Unit attention / media change | None. TEST UNIT READY always succeeds (MP:764). REQUEST SENSE is not in the command list | Unlisted CDBs: ILLEGAL REQUEST, ASC 20h |
| Stuck drive over many requests | No state kept; each request waits again | As above, per request |

## 2. Windows 95 DDK

No ATAPI or ATA miniport sample is in the local DDK. The only SCSI miniport is
`BLOCK/SAMPLES/MINIPORT/PC2X/PC2X.C` (NCR5380 SCSI), so the comparison is limited.

- BSY / REQ timeouts: spin with a limit, log `SP_REQUEST_TIMEOUT` (`:243-283`); bus-free timeout gives
  `SRB_STATUS_TIMEOUT` (`:1144`).
- Device error: CHECK CONDITION gives `SRB_STATUS_ERROR`, busy gives `SRB_STATUS_BUSY` (`:662-690`).
  `AutoRequestSense` is FALSE (`:1763`), so the class driver asks for sense.
- Wrong bus phase: `SRB_STATUS_PHASE_SEQUENCE_FAILURE` and a log entry (around `:885`).
- Reset bus: pulses reset, completes all requests with `SRB_STATUS_BUS_RESET` (`:1224-1265`).
- Abort: `SRB_STATUS_ABORT_FAILED` (`:1186-1199`).

## 3. Others

### XTIDE Universal BIOS

Read from a GitHub copy exported from Google Code, possibly older than current SVN:
<https://github.com/FozzTexx/xtideuniversalbios> (`Src/Device/IDE/IdeCommand.asm`, `IdeError.asm`,
`IdeIO.asm`, `Src/Handlers/Int13h/AH0h_HReset.asm`, `AH9h_HInit.asm`, `Inc/`). The project's own site
refused the fetch (bot check).

- Timeouts: DRQ 255 BIOS ticks (about 14 s); BSY/DRDY 2.6 s, or 10 s with power management.
- Errors: Status and Error registers are turned into INT 13h codes, including media changed. No retry
  seen in the read, write or transfer sources (text search only).
- Reset (INT 13h AH=0): SRST and nIEN in Device Control, 6 us, clear SRST, 2.1 ms, wait for BSY clear.
- Then re-initialises each drive: 8-bit / XT-CF mode, CHS parameters, write cache, recalibrate, and
  block mode (set multiple).

### Linux libata

- SRST through Device Control; nothing done if there is no control register
  (<https://raw.githubusercontent.com/torvalds/linux/master/drivers/ata/libata-sff.c>).
- Reset requested on timeout, protocol (HSM) error or bad status. Reset timeouts start at 10 s.
  IDENTIFY timeouts 5, 10, 30 s. After reset: revalidate and set mode again
  (<https://raw.githubusercontent.com/torvalds/linux/master/drivers/ata/libata-eh.c>).
- `ATA_EH_MAX_TRIES` 5, `ATA_EH_DEV_TRIES` 3
  (<https://raw.githubusercontent.com/torvalds/linux/master/include/linux/libata.h>).
- Disk commands: 30 s timeout, 5 retries (<https://raw.githubusercontent.com/torvalds/linux/master/drivers/scsi/sd.h>).
- Multiple count is read from IDENTIFY
  (<https://raw.githubusercontent.com/torvalds/linux/master/drivers/ata/libata-core.c>). No place issuing
  SET MULTIPLE was found; that file was not all reviewed.

### Linux legacy ide (removed since; v5.10)

<https://raw.githubusercontent.com/torvalds/linux/v5.10/drivers/ide/ide-eh.c>,
<https://raw.githubusercontent.com/torvalds/linux/v5.10/include/linux/ide.h>

- Up to 8 errors per request; recalibrate every 2nd retry, reset every 4th. BBK/UNC not retried.
- BSY or DRQ left set forces a reset; a read with DRQ is drained first.
- SRST via Device Control (10 us). Afterwards restores geometry and set multiple.
- Waits: DRQ 1 s, ready 5 s, command 10 s, worst case 30 s.

Not read: Linux media change / unit attention handling for ATA disks.

## 4. Differences

| Case | Ours | Others |
|---|---|---|
| Wait limits | About 1 s; commit about 100 ticks | XUB 2.6-14 s; Linux 1-30 s |
| Retry | None | XUB none seen; ide 8; libata/sd 5 |
| Soft reset | Never | XUB on AH=0; both Linux stacks on error or timeout |
| Restore after reset | No reset | XUB re-initialises drives; ide restores set multiple; libata revalidates |
| Error register / sense | Not read; no sense for drive errors | XUB and Linux read it |
| Final status after a read | Not read | libata checks ERR/DF in its state machine |
| DRQ left set | Not drained | ide drains or resets; libata resets on HSM error |
| Reset bus | Drive untouched, `SUCCESS` | PC2X resets and completes all with `BUS_RESET` |
| Abort | `BAD_FUNCTION` | PC2X `ABORT_FAILED` |
| Error log | None | PC2X `ScsiPortLogError` |
| Media change | None | XUB maps the ATA bits to INT 13h codes |

## XT-CF boards and Device Control

`docs/xtide_register_maps.md` lists no control-block registers. The following is from source.

| Map | Device Control / Alt Status | Source |
|---|---|---|
| Lo-tech XT-CF (ours) | `base+1Ch` (31Ch) | TR:68-69 and stride 2; XUB `IdeIO.asm` gives the same for XT-CF |
| XT-IDE rev 1 / Compatibility | `base+0Eh` (30Eh) | XUB `IdeIO.asm`, control block at base+8, register 6 |
| XT-IDE Hi-Speed | `base+07h` (307h) | Same, then A3/A0 swapped. Confirmed in 86Box, 01-02: IDENTIFY written there resets the disk |

- Our driver reads Alternate Status at `base+1Ch` on the real card. It defines `XTR_DEVCTRL` but never
  writes it, so a Device Control write is untested on our hardware.
- `base+0Eh` is Status/Command on XT-CF but Device Control on a stride-1 map, so a write made for the
  wrong map can assert SRST (note at TR:160-170).
- Hi-Speed is in the driver source since 01-02 ([results](captures/2027-01-02_xtide_hispeed/README.md)).
