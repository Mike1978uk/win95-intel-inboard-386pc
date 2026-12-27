# LS120MP.MPD - parallel-port LS-120 miniport (issue #22)

> ### ⛔ RETIRED 2026-09-21 - do not install this
>
> **It reads. It cannot write.** Kept here as a record of the transport work, not as a
> driver. If you want a working parallel-port LS-120 on Windows 95, use the vendor
> driver: **[`dist/ls120_vendor/`](../../ls120_vendor/)**, which does reads *and* writes
> at 75-99 KiB/s and is what this project's own machine runs.
>
> The write failure is this driver's bug and is described below. It was never fixed
> because the vendor driver was brought up two days later and there was nothing left
> for ours to be better at. The card no longer binds this file.
>
> The reverse-engineering behind it was **not** wasted - it is what made the 86Box
> Shuttle EPAT device possible ([86Box#8010](https://github.com/86Box/86Box/pull/8010)).
> See `drivers/imation_ls120/TRANSPORT_SPEC.md`.

Windows 95 SCSI miniport for an Imation LS-120 SuperDisk behind a Shuttle EPAT
parallel-port bridge, on an IBM 5160 with an Intel Inboard 386/PC.

| File | |
|---|---|
| `LS120MP.MPD` | the miniport, 8,192 bytes, md5 `d8154f1d`, code hash `5084a71c` |
| `LS120STB.MPD` | a test stub; not a driver |
| `LS120MP.INF` | installs it as a SCSI adapter, base `0x378` via `AdapterSettings` |

Built from `drivers/imation_ls120_mpd` at commit `28e85f4`, clean tree, with
`build.ps1 -Phase 2 -Mode spp`. The ledger row is in `build_ledger.tsv`.

**The md5 moves with the PE timestamp; the code hash does not.** Rebuilding from
`28e85f4` gives code `5084a71c` again and a different md5 every link. So this file is
kept here as bytes - a rebuild cannot reproduce the artefact that was tested, only its
code. Compare `5084a71c` to check you have the right driver.

## What works, measured on the real 5160

**The drive enumerates, mounts and reads**, 2026-09-18. Confirmed on the
machine, not inferred: the device appears in Explorer and files read back correctly.

## What does not work

**Writes fail, and it is this driver's bug, not the drive's.** The miniport never
sets `ScsiStatus`, never fills `SenseInfoBuffer`, and never raises
`SRB_STATUS_AUTOSENSE_VALID`, so the class driver cannot tell `6/28h`
medium-changed from `7/27h` write-protected and gives up. Fixing that is the next
job on this driver.

Note also that an **empty** drive reports write-protected - medium type `00h` with
WP set - so WP alone must never be read as "the disk is protected". Full device
characterisation: `docs/ls120_media_state_responses.md`.

## Transport

This is the **SPP / nibble** build. An ECP build exists and is faster in principle,
but it does not enumerate on hardware; the open defect and the sources for it are in
`docs/resources_and_sources.md` under IEEE 1284. Ship SPP.

## Install

Add New Hardware, decline autodetect, Have Disk, point at this directory. Then set
`PORT=0x378` on the adapter's Settings tab if the node is assigned elsewhere - the
driver takes its base from `AdapterSettings`, not from the node's resources.
