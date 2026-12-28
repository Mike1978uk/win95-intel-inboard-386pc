# SCSI driver that lets the network in during long disk reads (5160, 2026-12-28)

`T130X.MPD` md5 `7dfab616`, against the published 2026-12-24 build (`37be00c4`). Same settings except one: a request over 16 KB to the
BlueSCSI's own ID is sent as 16 KB pieces, so a network packet waits behind 40 ms of disk work, not 142 ms. Other drives are not split:
splitting them all hung the Jaz on 12-27.

**Network while the BlueSCSI's disk is copying** (512 KB each way, KB/s):

| | To the 5160 | From the 5160 |
|---|---|---|
| Published driver, two rounds | 14, 17 | 15, 29 |
| New driver, six rounds | 17, 26, 7, 21, 20, 23 (mean 19) | 22, 28, 33, 32, 32, 26 (mean 29) |

- From the 5160 is clearly better. To it is probably better: one round of six was slow (7), cause unknown, and the published driver had two rounds only.
- Longest wait behind one disk command: 46 ms, was 178 ms.
- Network alone is unchanged: 92 to, 117 from.
- Disk alone, 4 MB copy: 237-252 KB/s, was 271-277: about 10 % slower. This is the cost.

**Every drive, 2 MB written and read back six ways (`SGTEST`): no wrong byte, no hang.** BlueSCSI, MO (D:), Zip (E:); Jaz three times alone, twice
with the network busy, once more alone, and once after 34 minutes unused, by when its motor should have stopped (not seen: nobody was at the drive).

Not tested: CD-RW and scanner (on hold), hours of use. One MO start took 3.6 s, the disk starting.
Files: [published](published_driver.txt), [new](new_driver.txt), [repeat](new_driver_repeat.txt), [every drive](every_drive.txt),
[Jaz with network](jaz_with_network.txt), [Jaz after a rest](jaz_after_rest.txt).
