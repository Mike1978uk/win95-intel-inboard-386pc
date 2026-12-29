# A card in the USB reader as drive N: on the 5160 (2026-12-29)

Firmware `files4` (local `2dfb8e87`), `USBDRV.VXD` loaded by hand, reader `058F:6362` on the dock, three cards in.
Read-only. The letter is given by `UDTEST attach N 1`; nothing is automatic yet.

![Explorer](explorer_n.png)

| Check | Result |
|---|---|
| Slots, folder, one name, missing file, missing folder (`UCTEST`) | right; errors 2 and 3 |
| `space.mod`, 347,582 bytes, read by `UCTEST` twice and copied from `N:` | the three identical; note data valid throughout |
| Speed, `UCTEST` | 11 KB/s with `files3`, 155 KB/s with `files4` |
| Attach, open, read, copy, Explorer | pass, on the 5160 |
| DOS programs, DOS `DIR`, pulling a card in use, cards over 2 GB, exFAT, long names in Explorer | not tested on the 5160 |

**Speed:** `T130X.MPD` moves replies to opcodes it does not know a byte at a time (85 us each). The replies now travel as
blocked DaynaPORT reads (08h, CDB[5] bit 5, sub-command in CDB[1]), which it takes in block mode. No change to `T130X`.

**Card "MS-DOS_6":** the second 1 KB of most 2 KB clusters holds data from elsewhere in the file (`COMMAND.COM` against the
known 6.22 file), and its `DOS` folder ends in nonsense entries. The other card, read the same way, is clean, so
the damage is probably on the card. To confirm on a PC.

## Seen on the way

- **Windows froze about 13:28** (mouse and keyboard dead, both networks gone) as `TBGET 1 5` was run over the network. The BlueSCSI
  did not restart, even across the power switch (the dock feeds it), and logged no error. Cause not known. From `files3`
  the firmware logs bus resets and any command not ended after 3 s.
- **One write to the BlueSCSI's own SD card timed out** while the firmware image was sent (`writeSectors(..., 16) failed: 5`);
  the image was refused and the second try passed. Writes are not retried in the firmware. None in earlier captures.
- **The reader needs two or three tries after a BlueSCSI restart** (about 25 s): "no answer", then gone and back.
- **A hidden DOS session does not end**, `DOSEND end all` included, and stops Windows from restarting. One of our own
  `DIR` commands, which one is not known.
