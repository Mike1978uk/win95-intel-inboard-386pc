# Seagate ST01/ST02 SCSI cards on Windows 95

Windows 95 came with no driver for these cards, and we found none. This one is Microsoft's own `FD8XX.MPD`, for the
closely related Future Domain TMC-950, with its register addresses moved to where the Seagate card has them.

**State (2026-12-28):** works in 86Box, with a model of the card we wrote: 1 MB written and read back six ways, no wrong
bytes. **Not tried on a real card.** [Results](../../docs/captures/2026-12-28_st01_bed/README.md).

## Disk size

- **Windows 95:** a 2 GB disk, the most the first Windows 95 allows in one partition, passes with the test file placed beyond 1.5 GB.
- **DOS, and starting the PC from the card:** the card's own BIOS decides. Seagate says boards with BIOS 3.3 handle drives of more than 1,024
  cylinders and older ones do not, with no upgrade
  ([installation guide, addendum](https://www.minuszerodegrees.net/manuals/Seagate/Seagate%20ST01_ST02%20Installation%20Guide.txt)). We tried 31 MB.

## Make the driver

`FD8XX.MPD` belongs to Microsoft, so take it from your own Windows 95 (8,352 bytes, md5 `b396195f89903318d3d832654d00eee2`):

    python make_st01.py FD8XX.MPD ST01.MPD

It should say `Patched: 18 control/status, 21 data`.

## Install

1. Put `ST01.MPD` and `ST01.INF` on a floppy or in a folder on the hard disk.
2. Add New Hardware, No, SCSI controllers, Have Disk.
3. **Set the address.** Windows proposes one without looking at the card. Before restarting, open the card in Device
   Manager, Resources, and choose the range for your jumper setting:

| Jumpered address | 16 KB BIOS (late ST01, ST02) | 8 KB BIOS (early ST01) |
|---|---|---|
| C800 | CA000-CBFFF | C8000-C9FFF |
| CA00 | - | CA000-CBFFF |
| CC00 | CE000-CFFFF | - |
| CE00 | - | CE000-CFFFF |
| DC00 | DE000-DFFFF | - |
| DE00 | - | DE000-DFFFF |

4. Restart. If the card has a warning sign, look in `C:\BOOTLOG.TXT` for `Init Failure st01.mpd`: the address is the first
   thing to check.

The driver polls the card, so no interrupt is needed.

## Why the changes

- Control and status: 1A00h, not 1C00h. Data: 1C00h, not 1E00h. Two places read status one byte further on, to get a steady value.
- `AdapterSettings=poll` in `ST01.INF`: with no interrupt and no setting, the driver asks for interrupt 5, usually the sound
  card's, and Windows refuses to start it.
