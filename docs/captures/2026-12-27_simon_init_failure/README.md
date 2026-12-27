# Simon's "Init Failure", reproduced in the bed, 2026-12-27

Bed: [`docs/simon_5150_bed.md`](../../simon_5150_bed.md), with our own Windows disk on the SCSI card (address DE00, interrupt 3), started through the card's BIOS.
One line changed between runs: `inbrdpc.sys` under `[SafeList]` in `C:\WINDOWS\IOS.INI`.

| Run | `BOOTLOG.TXT` | `IOS.LOG` |
|---|---|---|
| Not listed | `Initing fd8xx.mpd`, then **`Init Failure scsiport.pdr`** | `UnKnown int 13 hooker INBRDPC` |
| Listed | `Init Success fd8xx.mpd` | that line gone |
| Listed, wrong card address (CA00) in Windows | `Init Success fd8xx.mpd` | as "Listed" |

- "Not listed": Windows ran C: (unit 02 in `IOS.LOG`) through DOS. "Listed": C: is no longer on that list, and System > Performance names only A:, D: and
  E:. `SGTEST` 1 MB on C: then passed with no wrong bytes. A, D and E stay in DOS mode in both; not looked into.
- Simon's log of 2026-12-24 has the same pair of lines as "Not listed".
- Our published Windows image (08-24, sound and network) has no `inbrdpc.sys` in its `IOS.INI`; it does list Simon's three Future Domain DOS drivers. Simon's
  Windows folder came from that image (2026-11-19). Their `IOS.INI` and `IOS.LOG` came the same evening: next section.
- So a wrong address or a drive ID clash, our earlier leads, would not give Simon's lines. "Init Success" does not prove the card was found: the
  wrong address gave it too.

## On Simon's real 5150, the same evening

They added `inbrdpc.sys` under `[SafeList]`. System > Performance now reads "File System: 32-bit, Virtual Memory: 32-bit"; the Future Domain
card has memory DE000-DFFFF, interrupt 5, no conflicts. The `IOS.LOG` sent with it still names `INBRDPC` and units 00-02 in DOS mode, which
does not fit that page: most likely left from before the edit. Its date has been asked for.
