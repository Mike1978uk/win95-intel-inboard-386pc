# Sound Blaster Pro install package for the XT (`MSSBLST.VXD`)

Installs the Sound Blaster Pro in Windows 95 in one step, with both patched driver files.

**Made by:** Microsoft's files, patched by us.
**Status:** Installed and played in 86Box 2026-12-29 through Change Driver; not installed on a real machine.
The route confirmed on real hardware is [copying the files over](../post-install-fixes/README.md).

Suggested by [@andrew-hoffman](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/5),
who pointed out that rewriting the INF to reference extracted files is simpler and safer than
repacking the CABs themselves.

## Install

Sound Blaster Pro already installed:

1. Device Manager, the Sound Blaster Pro, Properties, Driver tab, **Change Driver** (retail Windows 95
   has no Update Driver button).
2. **Have Disk**, **type** the path to this folder, OK, OK.
3. OK, Close. **Restart by hand**: Windows does not ask, and the two `.DRV` files are only replaced then.

No Sound Blaster Pro installed:

1. Control Panel, Add New Hardware.
2. Answer **No** to the automatic search.
3. Choose *Sound, video and game controllers*, then Have Disk.
4. **Type** the path to this folder. Do not use Browse.
5. Finish the wizard. It asks to shut down so the card can be fitted; with the card already in, restart.

Browse defaults to `A:\`; on a machine with no floppy controller that read never returns (issue #3).

## Remove

1. Remove the Sound Blaster Pro in Device Manager.
2. Restart.

The three files stay in `C:\WINDOWS\SYSTEM`.

## This is an alternative, not a replacement

Installing the stock driver and copying the patched files over it **remains supported and stays the
default**: it is the one confirmed on real hardware. Both are listed in
[`FIXES.md`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/blob/master/FIXES.md).

| | copy over the top | this package |
|---|---|---|
| status | **confirmed on real hardware** | installed and played in 86Box only |
| steps | install driver, then copy two files | one install, one restart |
| failure mode if you get it wrong | forget a copy, silently keep the bug | INF refuses, visibly |
| works for VMM32-resident VxDs | no | no |

## Why

Stock `MSSBLST.VXD` asks `_PageAllocate` for a DMA buffer anywhere below 16 MB. This machine's
DMA page latch is 4 bits — 1 MB of reach — so a buffer above that is silently truncated and the
card plays whatever sits at the wrong physical address. Not a crash; wrong data. The patched build
asks for 1 MB. Root cause and measurement in `FIXES.md` and issue #5.

The stock `MSSBLST.DRV` interrupts every 62 ms; during start-up the disk holds that off longer and the
start-up sound stutters. The patched one uses 250 ms blocks.

## Contents

| file | | md5 |
|---|---|---|
| `SBPRO-XT.INF` | generated from OSR1 `WAVE.INF` | `62af4145477e5e503a3d3250c83148dc` (raw download, LF) |
| `MSSBLST.VXD` | **patched** — `maxPhys` 16 MB → 1 MB | `dcf32b4a7d8dbcc47e659847742417b6` |
| `MSSBLST.DRV` | **patched** — DSP block 62 ms → 250 ms | `bdb2c63f1cc9ec2678be71f0ddad5fb8` |
| `MSOPL.DRV` | stock, unmodified | `628634f75fee940a4ab7ca6b85abbaed` |

A Windows checkout of the repository gives the INF CRLF line endings: md5 `bcc7dd28db71ad59644f11f6823e29ab`.

## How the INF was produced

Not hand-written. The install sections were taken **verbatim** from OSR1's own `WAVE.INF` by
following the section references out of `[PNPB002_Device]` transitively —
`LogConfig`/`CopyFiles`/`AddReg`/`DelFiles`/`UpdateInis`/`UpdateIniFields` — which pulls in twelve
sections and names exactly three files. Only the wrapper changed: `[Version]` drops `LayoutFile`,
and `[SourceDisksNames]`/`[SourceDisksFiles]` point here instead of at the CABs.

That matters because the install logic is Microsoft's, byte for byte. Nothing about the device,
its resources or its registry entries has been reinterpreted.

Worth noting the resource defaults it carries are already right for this machine:

```
[PNPB002_Device.FactDef]
IOConfig=220-22F   IOConfig=388-38B   IRQConfig=5   DMAConfig=1
```

## What this approach does not cover

Anything Setup bundles into `VMM32.VXD`. `VDMAD.VXD`, `VPICD.VXD` and `VKD.VXD` are combined into a
single compressed (`W4`) blob during Setup, so a file dropped in afterwards never loads regardless
of how it got there — see Technique 60. Those still need the pre-monolith route
(`vxd-patches/deploy_premonolith.sh`).

The distinction is whether the driver is **dynamically loaded from a file at boot** (`MSSBLST.VXD`,
`HSFLOP.PDR`, `LPT.VXD`, `QIC117.VXD`, and any `IOSUBSYS` miniport) or **combined into VMM32**. Only
the first kind can be shipped this way.
