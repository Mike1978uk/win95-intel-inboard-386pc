# LS-120 SuperDisk parallel-port driver for Windows 95 (`SD120PPD.MPD`)

Imation's own Windows 95 driver for the parallel-port LS-120 drive, set up so the XT's keyboard
survives the install.

**Made by:** Imation's file, patched by us (one byte in `SD120PPD.MPD`, one line in `120PPD95.INF`).
**Status:** Verified on one real IBM 5160 with an Intel Inboard 386/PC, one drive; see the sections below.

The vendor's own Windows 95 driver for the parallel-port LS-120, with its
probe suppressors applied **at install** instead of typed afterwards.

On an XT-class bus the driver's EPP and chipset probes poke ports that alias
onto the 8259, and the keyboard dies. You then cannot type the switches that
would have prevented it. Putting them in the INF breaks that circle.

## Install

1. Copy this folder somewhere the machine can read; the root of `C:` is fine.
2. If your parallel port is not at `0x378`, change `PORT=0x378` in `120PPD95.INF` first.
3. Control Panel, Add New Hardware. Answer **No**; do not let Windows search.
4. Choose SCSI controllers, then **Have Disk**, and point it at this folder.
5. Pick *Imation SuperDisk Drive - Parallel Port*.
6. Restart.

## Remove

1. Remove the drive's controller in Device Manager.
2. Restart. (Not tested.)

## What is changed from the vendor original

One line, in `[epatlsreg]` — the section the install actually references:

```
HKR,,AdapterSettings,,"PORT=0x378 /ni /de /db /sf /dp /dpc /fp"
```

And one byte in `SD120PPD.MPD` (md5 `4fafb2e9f0163635c5ffdea385988925`; the vendor
original is `08104ffb559ae4b47b84377daee473bc`). At start-up the driver probes two
positions behind the parallel-port bridge, master and slave. The SuperDisk is the
bridge's only device, so the empty slave probe ran to its timeout - about 43 s on every
boot on an XT. The patch probes the master only (#46). Rebuild it from the stock file
with `drivers/imation_ls120/patch_sd120ppd_masteronly.py`; the decoding is in
`docs/issue46_init_wait_2026_10_04.md`.

| driver start-up (`BOOTLOG.TXT`) | ticks | seconds |
|---|---|---|
| vendor original | 891-897 | ~49 |
| this package | 113 | ~6 |

Measured on one FULL boot with the drive powered; the drive then mounted, took a
write, and `FC` matched a copied file. **Not yet tested:** booting with the drive
unpowered or disconnected.

## Verified on a real IBM 5160 with an Intel Inboard 386/PC

| check | result |
|---|---|
| enumeration | immediate, drive letter present |
| keyboard | survives the install |
| write-protect reporting | correct |
| `WC2P9XUP.EXE` 427,273 B | `FC: no differences encountered` |
| `WC2MON.EXE` 2,975,731 B | `FC: no differences encountered` |

3.4 MB read back byte-identical. Written by the Windows miniport and read by
the DOS driver, so a symmetric error in one path cannot hide itself.

## What this does NOT claim

- **The negotiated transfer mode was never read back on the Windows path.**
  `/de` disables the Epp check and `/db` the Eppbios check; neither suppresses
  ECP detection. With the **DOS** driver the same switch set autodetects to
  `ECP Read` / `ECP Write`. What the Windows miniport settles on here is
  unmeasured — do not assume SPP, and do not assume ECP.
- Throughput with the shipped switch line is not measured; for `/fe` see below.
- Tested on one machine, one bridge (Shuttle EPAT), one drive (Matsushita
  LS-120 COSM 04) at `0x378`.

## ⭐ The faster option: force EPP with `/fe`

The switch line shipped in the INF is the **conservative** one - recorded as
enumerating every boot with the keyboard alive. There is a faster, measured
alternative: add **`/fe`**, which forces EPP init without probing for it.

```
HKR,,AdapterSettings,,"PORT=0x378 /ni /de /db /sf /dp /dpc /fp /fe"
```

**Why it is worth it.** SPP/nibble costs about **four port accesses per byte**;
EPP costs **one**. Measured on this machine under Windows:

| | |
|---|---|
| EPP throughput | **75-99 KiB/s** - 36,735,152 bytes by wall clock, +/-59 s |
| EPP write correctness | `FC /B` → `no differences encountered` over all 36,735,152 bytes |

That verification is strong: the write and the read used **different drivers
over different transports**, so a symmetric error cannot cancel itself out.

✅ **The keyboard survives it.** `/fe` forces a chipset-specific init path,
and before it was first tried the keyboard was flagged as the thing most
likely to break - the same failure this switch line exists to avoid. Owner
confirmed 2026-09-20: **the keyboard works in both modes**, with and without
`/fe`.

Reverting is deleting four characters and rebooting.

## Do not add `/r` or `/w`

Forcing a read or write mode here cancels against `/de` and drops the link to
nibble. `/ded` and `/fed` are not switches at all — the parser ignores them.

## Provenance

`120PPD95.INF` and `SD120PPD.MPD` are Shuttle Technology / Imation's, from the
`ls120_95` installer's `DATA.Z`, extracted with `tools/blast.py`. They are
redistributed here unmodified apart from the INF line and the one driver byte above,
so that a machine which loses its keyboard during a stock install can still be brought
up. Copyright remains with the original authors; the MIT licence on this
repository covers this project's own work, not these two files.
