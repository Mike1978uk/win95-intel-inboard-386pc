# Draft for BlueSCSI: a byte lost in async reads (2026-12-31)

For the owner to read, change and send. Not posted. Against BlueSCSI-v2 `main`; check that the code is still the same there first.

```
Title: Async reads can lose a byte when ACK is disturbed (RP2350, Pico 2 W)

On my IBM 5160 with a Trantor T130B card, a read from the BlueSCSI now and then comes back one byte short. The bytes after it arrive one place early.

It depends on the data. Every time, the missing byte was a 01 straight after an FA, so eight of the nine data and parity lines change at once. With a pattern full of those pairs it happens about once in 20 to 100 reads of 32 KB. With ordinary data I almost never see it.

I think the cause is in scsi_accel_async_write. The next byte goes onto the bus while the PC still holds ACK, and then one sample of ACK counts as its release. If ACK is disturbed while the data lines switch, REQ goes out too early and the PC misses a byte. I have not seen this on a scope. What I can show is that sampling ACK twice, 8 cycles apart, stops it:

  Reads that had to be sent again, out of 400 rounds of 32 KB: 18 before, 0 after.
  Speed on the same machine: 581 KB/s read before and after.

The change is one more "wait 1 gpio ACK" in the PIO program, and the matching line where the program is rewritten at start-up.

Tested on one machine only: BlueSCSI v2 with a Pico 2 W, Trantor T130B, IBM 5160 with an Intel Inboard 386. That is a slow host with a long ACK, so I have not checked a fast one, where the extra 8 cycles a byte would cost the most. I have not tried an RP2040 board. My build is based on main and also carries my own patches; I have not tested the change alone on main.

Written with AI help (Claude) and tested on my own hardware. Thank you for BlueSCSI, it runs this whole machine's network and disk.
```

Change: `bluescsi/firmware/0102-Check-twice-that-ACK-was-released.patch`. Record: `docs/captures/2026-12-31_lost_byte/README.md`.
