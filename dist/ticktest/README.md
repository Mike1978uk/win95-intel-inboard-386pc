# TICKTEST: a SCSI card's BIOS and its DOS driver at the same time (`TICKTEST.EXE`)

**Made by:** Ours. **Status:** Tool. Run on an IBM 5160 and in 86Box.

Some DOS programs, network drivers above all, call the SCSI driver from the timer. If the card's BIOS is in the middle of a disk read then, two programs drive one card.
This test does exactly that for 20 seconds and compares every block. It writes nothing.

[`TICKTEST.EXE`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ticktest/TICKTEST.EXE), 12,402 bytes, md5 `b392f475c1e31b8b192e30b6a74065e8`. Any PC from an 8088 up, with an ASPI driver loaded in `CONFIG.SYS`.

```
TICKTEST id [drive]
```

`id`: the SCSI disk to read through the driver. `drive`: the BIOS disk, 80 (the first, and the default) or 81.

- `wrong` and `failed` should be 0. `refused` is the driver saying "busy, try again", which is right while the card's BIOS works.
- If the PC hangs, the driver and the BIOS got in each other's way: switch off and on.

Source: [`tools/ticktest/`](../../tools/ticktest/TICKTEST.C). What it found in our own drivers: [results](../../docs/captures/2027-01-02_dos_drivers_shared_card/README.md).
