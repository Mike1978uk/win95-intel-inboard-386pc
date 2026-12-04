# T130X tightening on the bed, cut 1 (2026-12-04, #61)

Bed `vm_5160_dbg`, T130B `disconnect = 1`, ID 6 disk `c400test.img`, fork `auto-irq9` with the local
`IO_CENSUS` diagnostic. Driver md5 `A533556B...` (8,704 B).

Cut 1: the REQ wait returns the bus status it read, so the phase needs no second read; the data bus stays
driven for a whole output phase; select enable and the IRQ gate are touched only while a command is parked;
no chip reset after a clean COMMAND COMPLETE.

Port accesses per command (`census_baseline.log` lines 1-149 vs `census_cut1.log` after line 149):

| Command | Before | After |
|---|---|---|
| TEST UNIT READY | 115 | 88 |
| INQUIRY (36 B) | 408 | 343 |
| REQUEST SENSE | 265 | 220 |
| READ CAPACITY | 147 | 112 |
| READ(10), 1 block | 724 | 685 |
| MODE SENSE(10), 256 B | 2,820 | 2,577 |

Results: C400PRB byte-identical to the stage 2 run (`C400PRB_cut1.TXT`, CRC32 `6CCEDF63`); WRTEST 1 6 0 100
PASS. Bed timing makes the REQ waits poll several times per byte; on the card a read is 5.5 us, so the per-byte
saving there is one bus read in, one write out, of about six.
