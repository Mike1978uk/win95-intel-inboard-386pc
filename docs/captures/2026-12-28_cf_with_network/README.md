# The network while the CF card is busy, 2026-12-28

5160, boot 802, published CF driver (md5 `de0af89a`), trial SCSI driver, settled first (M8IDLE). A 4 MB file on C: copied to `NUL`
again and again while 512 KB goes each way over the network, to and from C:. Every file came back identical.
Raw: [round1.txt](round1.txt), [round2.txt](round2.txt); script [`cf_with_net.ps1`](../../../tools/bluescsi/cf_with_net.ps1).

| | To the 5160 | From the 5160 |
|---|---|---|
| Network alone (same day) | 92 KB/s | 117-118 KB/s |
| CF busy, mean of 12 | **23 KB/s** (11-29) | **26 KB/s** (18-31) |

CF alone: 306-314 KB/s. Each session's first transfer in is the slowest (12 and 11 KB/s); why was not looked at. The network files are on the same card, so part of
the drop is the card serving both.

The driver moves up to 64 KB inside one request and nothing else runs until it ends: the weakness the SCSI driver had.

## A 16 KB limit: ruled out

Same source, two constants changed (`-PhysBreaks 5 -MaxKB 16`, md5 `ba4b5df5`). In the bed Windows stops at the mouse pointer, 2 of 2 starts
([picture](bed_16kb_stuck.png)); the published driver reached the desktop in 140 s in between. Microsoft warns of this: a limit below 64 KB can deadlock
Windows ([extracts, section 5](../../ios_guide_port_driver_extracts.md)). Never put on the 5160.

## What is left

Cutting a long request up inside the driver, as the new SCSI driver does. Here each pause waits for a timer tick (13.7 ms at the default rate), three
to a 64 KB request that takes about 200 ms: estimated 10-20% off the disk when it is alone. Not built.
