# Imation / Shuttle LS-120 parallel-port driver, set up for an XT

**Status:** Solved. The vendor's Windows 95 driver runs on the 5160 with its probes switched off in the install
file. Install it from [`dist/ls120_vendor/`](../../dist/ls120_vendor/README.md); nothing here needs installing.
Issue [#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22), closed.

The stock install probes ports `0x22`-`0x25` for a chipset. On an IBM 5160 the interrupt controller answers at
`0x20`-`0x3F`, so the writes mask the keyboard ([aliasing](../../docs/xt_io_aliasing_gotcha.md)). The driver accepts
the DOS driver's switches (`/ni` and others) through `AdapterSettings` in the INF.

| File here | What it is |
|---|---|
| `SD120PPD.MPD.orig` | the vendor binary, md5 `08104ffb559ae4b47b84377daee473bc`; copyright Adaptec/Imation |
| `SD120PPD.MPD.patched`, `SD120PPD.sites` | an earlier patch with 98 port writes removed; superseded, not used |
| `patch_sd120ppd_masteronly.py` | the one-byte patch in the published driver: probe the first drive only ([notes](../../docs/issue46_init_wait_2026_10_04.md)) |

How the answer was found, the disassembly, the switch list and the patches that did not work:
[`docs/ls120_vendor_driver_history.md`](../../docs/ls120_vendor_driver_history.md).
