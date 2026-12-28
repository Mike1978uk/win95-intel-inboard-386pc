# T130B drivers and long SCSI messages, tested in 86Box, 2026-12-28

Some SCSI devices open with a long message (often about transfer speed) before they send data. Both published T130B drivers refused its first byte and then
took the rest for messages of their own; a zero in it reads as "command complete". Found by reading, while writing the TMC-850 drivers. No device on the 5160
is known to do it.

86Box was changed so that every device sends such a message before every answer ([change](../2026-12-28_tmcx_slow_drives/slow_and_long_message.diff)).

| Driver | Long messages | Normal device |
|---|---|---|
| DOS, published `T130ASPI.SYS` (`b166b203`) | [no device found](dos_published_long_messages.txt) | PASS |
| DOS, new (3,396 bytes, `ef773b4b`) | [PASS](dos_new_long_messages.txt) | [PASS](dos_new_normal.txt) |
| Windows 95, published `T130X.MPD` (`7dfab616`) | [no disk, no CD](windows_published_long_messages.txt) | - |
| Windows 95, new (13,312 bytes, `81ac0137`) | [PASS](windows_new_long_messages.txt), CD file identical, 501 messages answered | [PASS](windows_new_normal.txt), CD file identical |

The new drivers read the whole message and refuse it before they take its last byte. Build options are those of the published driver
(`-Waits -Hold 3 -SpcSg -Cut 16 -CutAlways`): the published source built with them differs from the published file only in the build time and the checksum.

**DOS driver:** on the 5160 since 12-28, [every device as before](../2026-12-28_dos_visit/README.md), published in `dist/t130b_aspi/`.
**Windows driver:** not on the 5160 yet, not published. Next: the 5160, with the driver rollback armed and the device list before and after.
