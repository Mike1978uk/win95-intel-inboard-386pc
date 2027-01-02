# Lost-byte check in the Future Domain, Seagate and WD33C93 drivers (2027-01-02)

A disk read that ends well but brought fewer bytes than its blocks hold, or had some left over, is run again waiting for every byte:
up to 3 more times in Windows, 8 runs in DOS. If bytes are still missing the program gets an error, not bad data. The T130B drivers did this already.
Before this, these four drivers checked their fast reads only.

**How it is tested:** a build that loses a byte on purpose now and then (`build.ps1 -Lose n`), and the same build with the check switched off.
The second has to go wrong, or the test proves nothing. 86Box only.

| Driver | Check on | Check off | Normal build |
|---|---|---|---|
| `TMCX.MPD` (Windows) | to run again | to run again | passes, 1.3 MB/s in 64 KB reads ([output](tmcx_normal.txt)) |
| `TMCASPI.SYS` (DOS) | to run | to run | to run |
| `WD33X.MPD` (Windows) | to run | to run | to run |
| `WD33ASPI.SYS` (DOS) | to run | to run | to run |

**First try, discarded:** the test builds still used fast reads, where no byte was being lost, so the run with the check off passed too. The test builds now read
byte by byte. The WDATXT beds had no SCSI card at all: `86Box.exe` was older than that card, and it removes what it does not know from the settings.
