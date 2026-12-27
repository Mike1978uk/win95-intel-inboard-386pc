# Our own LS-120 miniport (`LS120MP.MPD`) - retired

**Status:** Retired 2026-09-21. Do not install. It read but could not write; the vendor's driver does both:
[`dist/ls120_vendor/`](../../dist/ls120_vendor/README.md). Issue
[#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22).

The tested binary and what it did: [`dist/retired/ls120_mpd/`](../../dist/retired/ls120_mpd/README.md).
The work on the Shuttle EPAT bridge became the 86Box parallel-port SuperDisk
([86Box#8010](https://github.com/86Box/86Box/pull/8010)); see
[`TRANSPORT_SPEC.md`](../imation_ls120/TRANSPORT_SPEC.md).

Source: `src/`. Build: `build.ps1` (MASM 6.11c and the DDK's LINK); each build is recorded in `build_ledger.tsv`.

Design, bridge measurements and two retracted claims: [`docs/ls120_miniport_history.md`](../../docs/ls120_miniport_history.md).
