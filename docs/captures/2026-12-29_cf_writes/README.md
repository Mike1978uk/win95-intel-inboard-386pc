# Do writes to the 5160's CF card ever stall? 2026-12-29

**No.** The longest of 768 writes took 0.23 s.

5160, boot 818, published CF driver, 800x600 desktop. `CFCHECK` (`tools/xtsect/`) times each write past the disk cache.
**The machine was not idle:** a stuck DOS session was using the rest of the processor, so these are upper limits, not the driver's speed.
One run.

| | writes | mean | longest | spread |
|---|---|---|---|---|
| New 8 MB file, 32 KB at a time | 256 | 74 ms (430 KB/s) | 229 ms | 251 took 50-100 ms, 4 took 100-200, 1 longer |
| 4 KB pieces scattered over it | 512 | 34 ms | 161 ms | 370 under 20 ms, 75 took 50-100, 67 took 100-200 |

## What it means

- **Nothing to gain on large writes:** they run at a steady pace, with no pauses while the card tidies itself.
- 28 % of the scattered writes took 50 to 200 ms. That could be the card erasing before it writes, or the other session taking its turn; not separated.
- **Telling the card which space is free (`ERASE SECTORS`) is not worth building:** it could only help that 28 %, and Windows 95 does not
  report freed space to a disk driver. Whether this card takes the command is still unknown.

## Not possible this way

Reading the card's feature list out of the disk driver's memory from a program: blue screen `0E` in the bed, never run on the 5160.
