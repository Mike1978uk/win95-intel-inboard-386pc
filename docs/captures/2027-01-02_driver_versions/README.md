# A version number in the Windows drivers (2027-01-02)

Right-click the file, Properties, Version. `T130X.MPD` 11, `N53CX.MPD` 4, `TMCX.MPD` 6, `WD33X.MPD` 3, `XTIDEMP.MPD` 10 (the tenth published build).

- The Windows 95 DDK's linker stops with "Internal error during ZeroPad" on a resource, and the DDK has no `CVTRES`. So [`version_add.py`](../../../drivers/version_add.py) adds the section after linking,
  from [`version_res.ps1`](../../../drivers/version_res.ps1). It is marked discardable.
- These files align to 512 bytes, so Windows reads them flat: the section must sit at the same offset in the file as in memory. `XTIDEMP.MPD` has debug data at its end, which moves up.
- Against the builds published before: code and data the same byte for byte, only the headers differ (and the debug pointers in `XTIDEMP.MPD`).

`SGTEST`, 1 MB, no wrong byte anywhere:

| Driver | Where | Reads of 64 KB, KB/s |
|---|---|---|
| `T130X` 11, `XTIDEMP` 10 | the 5160, boot 855: same 13 drive letters, same 12 devices | BlueSCSI 426-485; `C:` 329-334 |
| `T130X` 11 | standard 86Box (`version/next`, `e76a928bc`) | 1103-1128 |
| `TMCX` 6 on the ST01 | same | 592-934 |
| `WD33X` 3 on the WDATXT-FASST | same | 423-897 |
| `N53CX` 4 on the Trantor T130 (memory window) | same | 534-641 |

Four beds ran at once, so the 86Box speeds say nothing. All four started Windows from `XTIDEMP` 10 on the "Compatibility" layout. On the Longshine with its BIOS on, the bed stopped at that BIOS before Windows; not looked into.
