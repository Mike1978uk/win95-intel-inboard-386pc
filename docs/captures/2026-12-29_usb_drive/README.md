# USB cards as drives on the 5160 (2026-12-29)

Firmware `files7`, `USBDRV.VXD` md5 `8D46076C`, `DNTRAY.EXE` md5 `7175E75C`. Two readers on the dock, `14CD:1212` and
`058F:6362`, three cards, wired network on. Read-only. The tray loads the driver and gives the letters.

![The 256 GB card in Explorer](explorer_256gb.png)
![The tray's eject entries](tray_eject_all.png)

| Check on the 5160 | Result |
|---|---|
| 256 GB card, exFAT, 256 KB clusters | 241,160 MB, N: by itself; 178 names in the main folder listed in 0.43 s, 5 requests (`UCTEST`) |
| Three cards in two readers at once | N:, O:, P: by themselves |
| Card pulled without ejecting | its letter goes |
| Eject all cards in the reader | O: and P: go, N: still reads |
| DOS window: `DIR`, `DIR *.TSR`, `DIR /S /B`, `COPY` | pass; copy identical |
| `space.mod`, 347,582 bytes, `UCTEST` twice and copied from the drive | the three identical |
| Missing file, missing folder | errors 2 and 3 |
| Speed, `UCTEST` | 11 KB/s with `files3`, 155 KB/s with `files4` |

Checked in the emulator only, with the pretend BlueSCSI (`build.ps1 -Fake`): writes and deletes refused, `DIR *.`.
Not tested: a card pulled while a file is open, plain DOS, the "no letter free" line.

**Explorer is slow on the big card.** The list itself is quick, so the time is probably what Explorer asks afterwards, about
each of the 134 folders and 16 programs. Not measured yet.

**Size:** Explorer shows about 2 GB at most; the tray shows 235.4 GB. Files over 4 GB are listed and do not open.

**Speed:** `T130X.MPD` moves replies to opcodes it does not know a byte at a time (85 us each). The replies now travel as
blocked DaynaPORT reads (08h, CDB[5] bit 5, sub-command in CDB[1]), which it takes in block mode. No change to `T130X`.

**Card "MS-DOS_6":** the second 1 KB of most 2 KB clusters holds data from elsewhere in the file (`COMMAND.COM` against the
known 6.22 file), and its `DOS` folder ends in nonsense entries. The other card, read the same way, is clean, so
the damage is probably on the card. To confirm on a PC.

## Seen on the way

- **Windows froze about 13:28** (mouse and keyboard dead, both networks gone) as `TBGET 1 5` was run over the network. The BlueSCSI
  did not restart, even across the power switch (the dock feeds it), and logged no error. Cause not known; it may have
  frozen before the command (see [01-01](../2027-01-01_idle_freeze/README.md)). From `files3`
  the firmware logs bus resets and any command not ended after 3 s.
- **One write to the BlueSCSI's own SD card timed out** while the firmware image was sent (`writeSectors(..., 16) failed: 5`);
  the image was refused and the second try passed. Writes are not retried in the firmware. None in earlier captures.
- **The reader needs two or three tries after a BlueSCSI restart** (about 25 s): "no answer", then gone and back.
- **`DIR N:\` hung its DOS session**, and `UDTEST` after it, and both stopped Windows from shutting down. DOS names the root
  alone there, with no name behind it, and the driver took a length from the missing name. The same hang came up in the
  emulator; fixed in `6c403d8a`, passes on the 5160.
- **The dock's wired network stayed off with the multi-card reader in.** The log shows two dock ports with devices that never
  started while the reader was slow to start. The firmware now waits for a starting device, then restarts one port at a
  time (`files7`). The network came back at the next start, before that repair was needed, so the repair itself is not proven.
- **Folder icons in the picture alternate grey and yellow.** Cause not known.
