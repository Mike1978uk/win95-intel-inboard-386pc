# XTIDEMP.MPD - a Windows 95 SCSI miniport for the Lo-tech XT-CF / XT-IDE

**Status:** Shipped; runs the real 5160's `C:` drive. To install it, use
[`dist/xtide_mpd/`](../../dist/xtide_mpd/README.md) (published build md5 `5fb86f81b6327f15e65712422b1b5e22`,
2026-12-31); this folder is the source. Issue [#21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21).
What it does and measured speeds: [XT-IDE driver](../../features/xtide-driver.md).

It replaces the earlier port driver ([`docs/archive/xtide_pdr_retired/`](../../docs/archive/xtide_pdr_retired/README.md)),
which reached the disk and then hung Windows at shutdown. Why a miniport: [costing](../../docs/scsi_miniport_costing.md).

- `src/XTIDEMP.ASM`: SCSI request to ATA command.
- `src/XTIDETR.ASM`: the transport (register map, 8-bit PIO or latch, IDENTIFY, reads and writes).

## Build

```powershell
pwsh -File drivers/xtide_mpd/build.ps1
```

MASM 6.11c and the DDK's LINK 2.60, against `BLOCK/LIB/SCSIPORT.LIB`. `-Stride 1|2|3` pins the register map,
`-WriteTest` enables the write self-test (off by default: on a single-disk machine it writes to the boot volume).
Every build prints its commit and appends to `build_ledger.tsv`.

## Not tested

Any XT-IDE card. The "Compatibility" layout (stride 1) passed in 86Box only
([#24](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24)); the "Hi-Speed" layout is in the source since
2027-01-02 and passed in 86Box only; the published build stops Windows starting on it ([results](../../docs/captures/2027-01-02_xtide_hispeed/README.md),
[register maps](../../docs/xtide_register_maps.md)). Testers wanted: [drafts](../../docs/xtide_submission_drafts.md).

First hardware pass, evidence and early open questions: [`docs/xtide_mpd_history.md`](../../docs/xtide_mpd_history.md).
