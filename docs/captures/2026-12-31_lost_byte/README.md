# A byte lost while reading the BlueSCSI through the T130B, 2026-12-31

5160, T130B, BlueSCSI disk (ID 5). Found while testing 32-bit transfers, but **older than them**: 16-bit writes with 16-bit reads show it too.

[`WIDEDIAG`](WIDEDIAG.C), plain DOS: writes 32 KB of a pattern (each byte 7 more than the last), reads it back, 16 or 32 bits at a time each way, 100 rounds of each.
The old contents go back after every round and are checked.

| Written | Read | Wrong ([output](dos_1_no_check.txt)) |
|---|---|---|
| 16-bit | 16-bit | 1 of 100 |
| 32-bit | 16-bit | 1 of 100 |
| 16-bit | 32-bit | 2 of 100 |
| 32-bit | 32-bit | 9 of 100 |

- **Reading only.** A second 16-bit read was right all 13 times: the disk held the right data.
- One byte goes missing, and every time it is a `01` straight after an `FA`: eight of the nine data and parity lines change at once. The rest arrives one place early.
- The driver can tell: the last 128-byte block stays short. The published `T130ASPI.SYS` (version 3) handed the data over as good. That is a fault in our driver.
- Corrected driver: a short disk read is sent again, up to three times, then fails with an error. In 60 rounds it caught 5; one block failed three times running, 16-bit, and was
  reported as an error ([output](dos_2_driver_reads_again.txt)). So it comes in bursts, and reading again is a safety net, not the cure.
- Eight tries instead of three: 400 of 400 rounds right, 18 short reads caught ([output](dos_3_eight_tries.txt)); the usual tests pass, 581 KB/s read, 559 written
  ([output](dos_3_full_test.txt)). Published as DOS version 4.
- `SGTEST`'s usual pattern almost never holds `FA 01`, which is why it passed. It now has a `pairs` pattern with one every 256 bytes.
- Windows, published `T130X.MPD` version 8, `SGTEST G: 2 pairs`: 12 MB read, 0 wrong. That driver reports short reads to Windows but does not count them.
- Windows, version 9 (32-bit, counts them), same test: 0 wrong and **0 lost**; reads 281-448 KB/s (version 8: 250-390), written 285 (276). Why DOS loses bytes and Windows did
  not here is not known: the DOS test reads each block straight after writing it.
- Version 9 with bytes lost on purpose, in 86Box: 99 reads done again, 0 wrong ([output](bed_windows_x4_b.txt)). With four losses in a row, Windows asks again itself.
- 86Box never loses a byte.

## Cause: the BlueSCSI's handshake

`scsi_accel_async_write` puts the next byte on the bus while the PC still holds ACK, then takes one sample of ACK as its release. When nearly all the data lines switch
at once, as from `FA` to `01`, a disturbance on ACK would look like that release, and the PC would miss a byte.

Test firmware `ack1` ([change](firmware_ack1.patch)) samples ACK twice, 8 cycles apart, both ways. Same machine, same driver, same test:

| BlueSCSI firmware | Reads the driver had to send again, of 400 rounds | Read / write KB/s |
|---|---|---|
| before (`files10`) | 18 | 581 / 559 |
| `ack1` | **0** ([output](dos_4_firmware_ack1.txt)) | 581 / 558 ([output](dos_4_firmware_ack1_full_test.txt)) |

One run of each. That the lost byte is in this handshake is shown; that a disturbance on ACK is the reason fits, but nobody has seen it on a scope.

**Not for use yet.** With `ack1` running, reading a 1 MB file back from the SD card under Windows (`TBGET`) never finished: Windows kept answering ping, our agent stopped
and the 5160 needed a restart (12-31, 14:00). The same step had worked on the firmware before, but a freeze on 12-24, on older firmware,
left the same signs ([watch list](../../watch_list.md)). One case, cause unknown; it has to be explained or repeated without a fault first.
`ack2` ([change](firmware_ack2.patch)), which guards only the release of ACK, is built and copied to the SD card but its copy was not checked and it has not run.
