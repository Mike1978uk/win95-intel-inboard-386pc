# Lost-byte check in the Future Domain, Seagate and WD33C93 drivers (2027-01-02)

**Result:** the two DOS drivers could hand over wrong data when a byte was lost on the slow way of reading. Fixed in `TMCASPI.SYS` version 6
(`660eb21f`) and `WD33ASPI.SYS` version 3 (`68767617`). The Windows drivers did not need it. 86Box only.

**The check:** a disk read that ends well but brought fewer bytes than its blocks hold, or had some left over, is run again waiting for every byte, 8 runs in all.
If bytes are still missing the program gets an error, not bad data. The T130B drivers did this already; these checked their fast reads only.

**How it is tested:** a build that reads byte by byte and loses one on purpose now and then (`build.ps1 -Lose n`), and the same build with the check
switched off. The second has to go wrong, or the test proves nothing.

| Driver | Losing bytes, check on | Losing bytes, check off |
|---|---|---|
| `TMCASPI.SYS`, ST01, 8088 | PASS | **FAIL**, 6 of the reads wrong ([output](dos_losing.txt)) |
| `WD33ASPI.SYS`, WDATXT-FASST, 8088 | PASS | **FAIL**, 6 of the reads wrong |
| `TMCX.MPD`, ST01 | PASS | PASS: told the read came up short, Windows reads again ([output](windows.txt)) |
| `WD33X.MPD`, WDATXT-FASST | PASS | PASS, the same |

The Windows change was taken out again, as it gains nothing. Its source is in commit `12e22422`.

**The published builds**, KB/s read / read waiting for every byte / write, all PASS:

| | Before | Now |
|---|---|---|
| `TMCASPI`, ST01, 8088 | 245 / 31 / 64 | 245 / 32 / 63 |
| `TMCASPI`, TMC-850M, Inboard XT | 1990 / 275 / 488 | 1990 / 275 / 488 |
| `TMCASPI`, ST01 and TMC-840, Inboard XT | not run | 1990 / 275 / 488 and 1969 / 275 / 487 |
| `WD33ASPI`, WDATXT-FASST, 386: fast, byte at a time, DMA 3 | 1865 / 635 / 1965, 636 / 635 / 783, 316 / 316 / 316 | 1864 / 635 / 1965, 636 / 635 / 783, 316 / 315 / 316 |
| `WD33ASPI`, WDATXT-FASST, 8088, fast | 109 / 79 / 104 | 109 / 79 / 103 |
| `WD33ASPI`, 3Plus, 386 | 608 / 606 / 613 | 606 / 605 / 612 |
| `WD33ASPI`, Maynard, 386: CPU; DMA | 636 / 635 / 782; passes | 635 / 635 / 782; passes ([output](dos_normal.txt)) |

**Runs thrown away, and why**

- The first Windows pair lost almost nothing: the loss was not on the fast way, which is what was used.
- The WDATXT beds had no card twice over: `86Box.exe` was older than the card, and the card's BIOS file was not in the bed's ROM folder. 86Box takes a card it
  cannot start out of the settings without a word.
- The first two WDATXT builds lost nothing: that card is read by another routine, two bytes at a time.
- A 386 clone with a floppy saw no drives on any of these cards; not looked into. The Inboard XT was used, as on 12-31.

**Not tested:** a real card.
