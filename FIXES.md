# Patched files — one page, direct downloads

Everything this project has fixed, in one place, so the files can be dropped into **any** Windows 95
OSR1 install on an Intel Inboard 386/PC — not just the images we publish.

Each file is a **binary patch of Microsoft's or Intel's original**, usually a couple of bytes. Check
the md5 after downloading. Right-click → Save link as.

**Tested status is stated for every file. Nothing here is claimed to work that has not been run.**

---

## ✅ Confirmed on real hardware

### `MSSBLST.VXD` — Sound Blaster Pro audio

**[⬇ MSSBLST_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.VXD)** · md5 `dcf32b4a7d8dbcc47e659847742417b6` · 17,562 bytes
· [stock original](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_stock.VXD) `cc7e63aacb1f599fcd5b3fa1eb98169c`

Fixes **distorted digitised audio**. The IBM 5160 has a 4-bit DMA page latch — 20-bit reach, 1 MB.
`MSSBLST.VXD` asks `_PageAllocate` for a buffer anywhere below 16 MB, gets one above 1 MB, and the
page register silently truncates the address, so the card DMAs out of adapter ROM and plays that.

Two bytes: `maxPhys 0xFFF → 0xFF` at both call sites.

#### Two ways to install it — pick one

**A. Copy over the top (proven).** Install the Sound Blaster Pro driver normally, then copy the file
to `C:\WINDOWS\SYSTEM\MSSBLST.VXD`. It is not in a fresh image — it arrives stock from
`WIN95_xx.CAB` when you install the card, so the copy has to happen *after*.

**This is the route confirmed on real hardware.** It stays the default, and it is the one to use if
you want the outcome this project actually measured.

**B. [Have Disk package](https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/havedisk-sbpro) (untested).**
`dist/havedisk-sbpro/` installs the card and the patched driver in one step, with no copy afterwards
and nothing to forget. Add New Hardware → **No** to autodetect → *Sound, video and game controllers*
→ Have Disk → **type** the path.

The INF is not hand-written: its sections are lifted verbatim from OSR1's own `WAVE.INF` by
following the references out of `[PNPB002_Device]` transitively, so the install logic is Microsoft's
byte for byte and only the file source changes. It is nonetheless **untested** — built and
internally consistent, never installed. Suggested by @andrew-hoffman on issue #5.

### `MSSBLST.DRV` — Sound Blaster Pro start-up stutter

**[⬇ MSSBLST_INBOARD.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_INBOARD.DRV)** · md5 `bdb2c63f1cc9ec2678be71f0ddad5fb8` · 40,848 bytes
· [stock original](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/MSSBLST_stock.DRV) `832370426db9827742fb13e5aa838697`
· [patcher](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/sound/patch_mssblst_drv_block.py)

Fixes the **Windows start-up sound stuttering**. The stock 16-bit wave driver sets the DSP auto-init
block (the sound played between two interrupts) to bytes-per-second / 16: 1,376 bytes, 62 ms at
22,050 Hz 8-bit mono. During start-up the PIO disk (XT-CF) and paging hold the interrupt off for
longer than 62 ms, so the sound gaps.

One byte: `seg06:160B` `mov cl,4` → `mov cl,2` (file offset `0x856B`). The block becomes bytes/s / 4:
5,512 bytes, 250 ms, still under the driver's half-buffer cap, so no new memory. Desktop sounds may
start up to 250 ms later. DirectSound (`SBDS.VXD`) does not use this path.

**Install.** Windows holds the driver open, so copy it from DOS, or with the CF card in a reader, to
`C:\WINDOWS\SYSTEM\MSSBLST.DRV`. Or stage it as `MSSBLST.NEW` and add to `WININIT.INI`:
`[rename]` / `C:\WINDOWS\SYSTEM\MSSBLST.DRV=C:\WINDOWS\SYSTEM\MSSBLST.NEW`, then restart. Do it after
the Sound Blaster Pro driver is installed, as with `MSSBLST.VXD`. Keep the stock file to undo. It is
independent of the `.VXD` fix; use both. The patcher refuses any file but the stock md5.

**Confirmed on real hardware 2026-12-01:** start-up sound clean (owner, by ear); md5 of the loaded
file verified on the card. **Not separately tested:** other desktop sounds, a DirectSound game.
The [Have Disk package](https://github.com/Mike1978uk/win95-intel-inboard-386pc/tree/master/dist/havedisk-sbpro) still ships the stock `MSSBLST.DRV` for now.
Research: [`docs/win95_sb_wave_buffer_research_2026_12_01.md`](docs/win95_sb_wave_buffer_research_2026_12_01.md).

### `VDMAD.VXD` — Sound Blaster Pro BSOD

**[⬇ VDMAD_INBOARD_FIXED.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VDMAD_INBOARD_FIXED.VXD)** · md5 `09af55b032aa7139d92d34b4246e7a05` · 41,844 bytes

Fixes `A fatal exception 0E … in VXD VDMAD(01) + 00001660`. Neuters the phantom second DMA
controller an XT does not have. ⚠️ **The repo also contains three copies of an earlier build
(`a4fd183b…`) that CAUSES that BSOD** — see [`vxd-patches/README.md`](vxd-patches/README.md).

**Bundled into `VMM32.VXD` by Setup — a file copy after that is silently ignored.** Use a
pre-monolith image; see *Applying to a bundled VxD* below.

### `VPICD` — phantom slave PIC, IRQ 2 as IRQ 9, buffered 8259 (standard build)

One build for every machine: it gives an XT the most usable IRQs. Three changes to VPICD:

- Neuters the phantom slave 8259 at `0xA0`/`0xA1` (36 sites). An XT has one PIC; VPICD assumes two.
- Delivers master IRQ 2 as IRQ 9. A card set to IRQ 9 drives slot pin B4, which is IRQ 2 on an XT;
  stock VPICD treats 2 as the cascade and drops it. This frees IRQ 3 for the T130B
  ([#42](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/42)).
- Programs the 8259 with ICW4 `09h`, buffered mode, as IBM's XT BIOS and Intel's IBVPICD do
  ([#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10)). Background:
  [`docs/issue10_vpicd_buffered_2026_11_18.md`](docs/issue10_vpicd_buffered_2026_11_18.md),
  [`docs/issue10_ibvpicd_2026_11_18.md`](docs/issue10_ibvpicd_2026_11_18.md).

On the real 5160 since 2026-11-18: desktop, 3C509B (IRQ 9 = IRQ 2), T130B on IRQ 3, Zip, floppy,
keyboard and mouse all work.

**Pre-monolith** (before Setup combines `VMM32.VXD`): drop in `WINDOWS\SYSTEM\VMM32\`.

**[⬇ VPICD_INBOARD_BUF.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VPICD_INBOARD_BUF.VXD)** · md5 `993f23fa96d9b28a75d753aff31ea80f` · 46,543 bytes

**Post-monolith** (installed system): replace `C:\WINDOWS\SYSTEM\VMM32.VXD`. Keep the original as
`VMM32.IRQ` / `VMM32ORG` for rollback.

**[⬇ VMM32_buffered.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/VMM32_buffered.VXD)** · md5 `ff38c7adc93cd0437f4d9afd6aec6d1a` · 736,302 bytes

This is the VMM32.VXD of the 2026-08-24 network release image (md5 `b89fd581ef3c1011d8a23d9d02a9cd02`,
release `win95-sound-fixed-v2`, `Win95-OSR1-XT-Inboard386-sound-network-working-20260824.7z`) with the
two patches below applied; nothing else differs. For any other VMM32, run the scripts in order
(`patcher9x -force-w3`, then both, then `patcher9x -force-w4`; steps in the script headers):
[patch_vmm32_vpicd_irq2.py](vxd-patches/patch_vmm32_vpicd_irq2.py) (`Patched: 13`),
[patch_vmm32_vpicd_buffered.py](vxd-patches/patch_vmm32_vpicd_buffered.py) (`Patched: 6`).
Pre-monolith: `VPICD_INBOARD.VXD` -> [patch_vpicd_irq2.py](vxd-patches/patch_vpicd_irq2.py) ->
[patch_vpicd_buffered.py](vxd-patches/patch_vpicd_buffered.py). Needs
[patcher9x](https://github.com/JHRobotics/patcher9x).

The release image itself still ships the unpatched VMM32.VXD.

**Superseded:** [VPICD_INBOARD.VXD](vxd-patches/osr1/VPICD_INBOARD.VXD) (slave neutered only, not
buffered) and `VPICD_INBOARD_IRQ2.VXD` (IRQ 2 without buffered mode). Both are the inputs to the
standard build and are kept as history.

#### IBM 5150 / 1982 ROMs

Solved by Simon on a real IBM 5150 (2026-11-21,
[#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10)): the 08-24 release image's
Windows directory, the buffered `VMM32.VXD` in `C:\WINDOWS\SYSTEM`, and **delete `C:\WIN386.SWP`**
(the image's swap file; Windows makes a new one). That cleared the "Insufficient memory" stop. Why
deleting the swap file helps is not verified.

### `VKD.VXD` — keyboard input

**[⬇ VKD_CUSTOM_INT09FIX_v2.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/custom_vkd/build/VKD_CUSTOM_INT09FIX_v2.VXD)** · 18,698 bytes

Built from the 1995 DDK source. `VKD_Int_09`'s AT-only port-`0x64` check discards every keystroke on
a machine with no 8042. First known working Windows 95 keyboard input on real Inboard hardware.
Bundled — pre-monolith route.

### `KEYBOARD.DRV` — port 64h

**[⬇ KEYBOARD_INBOARD.DRV](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/osr1/KEYBOARD_INBOARD.DRV)**

Same class of fix one layer up. Plain file copy to `C:\WINDOWS\SYSTEM\`.

### `INBRDPC.SYS` — self-test skip

**[⬇ INBRDPC_selftest_skip.SYS](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/osr1/INBRDPC_selftest_skip.SYS)** · md5 `d3c458017c296fe01a13bceb19f34106`
· [stock original](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/osr1/INBRDPC_stock.SYS) `c25b951a0a6093dcfa5138d89159cbf6`

Skips Intel's driver self-test. **This is load-bearing, not a convenience** — with the stock driver
the emulator fails a check real hardware passes. **Root-caused 2026-08-24** ([#12](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/12)): 86Box
places the card's high BIOS-shadow alias at `0xF0000 + mem_size*1024`, but the driver targets a fixed
`0x5F0000`, so the two agree only at `mem_size = 5120`.
Copy to `C:\INBRDPC.SYS`.

### `IVT68FIX.COM` — INT 68h vector

**[⬇ IVT68FIX.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/ivt68fix/IVT68FIX.COM)** · 20 bytes

Points `INT 68h` at `F000:FF53` (thanks to Michal Nečasek). **Must be the very last line of
`AUTOEXEC.BAT`** — run earlier it gets clobbered by DOS's own low-memory init.

### `WAIT86.COM` — Setup stall before the Help files

**[⬇ WAIT86.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/tools/wait86/WAIT86.COM)** · 247 bytes

Implements `INT 15h AH=86h`, which the XT BIOS lacks, so its floppy motor-start wait no longer
counts DRAM refresh on DMA channel 0 - a port Windows traps, which hangs Setup
([#7](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/7)). Load from `AUTOEXEC.BAT`,
before `IVT68FIX.COM`. Setup completes on the first pass in 86Box; on the real 5160 it runs with no
side effects, but that install is past Setup, so the fix itself is proven in emulation only.

---

### `XTIDEMP.MPD` — 32-bit disk access for the XT-CF / XT-IDE

**[⬇ XTIDEMP.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.MPD)** · 9,216 bytes · md5 `9c64b4d1eb0cf4007c7958aebe11457a`
· **[⬇ XTIDEMP.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.INF)**

> ### 2026-11-15 revision - the build the 5160 runs
>
> Supersedes md5 `a67fefc44d5368c59a9736f93eeb13af`. Same measured waits, status polled every
> 26 us, and the drive's write cache flushed at shutdown. Published byte-identical to the copy on
> the real 5160 (commit `801047fe`).

> ### 2026-10-11 revision - wait on measured times, yield long commits
>
> Supersedes md5 `db88f64d9a0500d13690032445ad4e31`. Polls only near the card's measured latency,
> so the bus stays free while the card works. Reads: ~220 us without a bus cycle, then 1-3 status
> reads instead of ~33. Writes: a commit still busy after ~10 ms (a flash erase, ~110 ms on this
> card) is handed to SCSIPORT's timer, so Windows gets the CPU back instead of ~19,000 status reads.
> Tested on the real 5160: boots, desktop normal, a 129-file copy byte-identical. Not measured:
> copy speed against the previous revision, CPU returned. Details: `docs/xtcf_measured_wait.md`.

> ### 2026-09-10 revision - word-wide transfers on stride-2 cards
>
> Supersedes md5 `561fb45b598ef5985e5a803016321f76`. Same driver, three transport changes,
> all measured on the real 5160 rather than estimated:
>
> **1. Word-wide sector transfers, on stride-2 cards only.** A card that does not decode A0
> answers the data register at both `base+0` and `base+1`, so one `rep insw` / `rep outsw`
> pulls two sequential bytes per access instead of one. Measured off this machine's own data
> port, 512 bytes each way:
>
> | | byte-wide | word-wide | |
> |---|---|---|---|
> | read | 5.87 us/byte | **3.82 us/byte** | 35% faster |
> | write | 5.70 us/byte | **3.81 us/byte** | 33% faster |
>
> The reason it works is that about **3.9 us of the 5.77 us per access is bus
> synchronisation**, paid once per access regardless of width - so a wider access amortises
> it. That is the same effect XT-IDE **Hi-Speed** mode was designed to give, achieved here
> **without Hi-Speed's hardware** - no A3/A0 swap, no high-byte latch, no Rev 2 card.
>
> **Gated on stride 2, and it must be.** On a stride-1 (Compatibility) card `base+1` is the
> **Error register**, and a word access there would corrupt every second byte. The driver
> autodetects and falls back to byte-wide, which is regression-tested.
>
> **2. `rep insb`/`rep outsb`** in place of a five-instruction-per-byte loop (~2.5%).
>
> **3. Paced status polling.** Every poll is a full bus cycle that transfers nothing; a
> register-only delay between polls runs from L1 and costs no bus cycle at all. This frees
> bus bandwidth and CPU - it is **not** a throughput gain and is not claimed as one.
>
> **Tested:** both register maps in 86Box - stride 2 and stride 1 - each claiming the boot
> disk and copying **5,891,104 bytes across 129 files byte-perfect**, verified host-side
> against the image rather than by the driver checking its own work. Then on the real 5160:
> `Init Success`, `rmm.pdr` stands down, Windows to desktop, applications run, clean shutdown
> with all 7 teardown stages paired.
>
> **Not claimed:** a perceptible end-to-end speed-up. The gain is on the data phase, and
> ordinary Windows work is dominated by *command* overhead (4.17 ms each, measured) rather
> than transfer. Expect it to matter most on large sequential I/O. A boot-time comparison was
> attempted and is too noisy to support any claim in either direction.

Not a patch — a driver. A Windows 95 SCSI miniport that presents an 8-bit XT-CF / XT-IDE card as
a SCSI disk, so Windows drives the boot disk in protected mode instead of falling back to
real-mode BIOS. Source in [`drivers/xtide_mpd/`](drivers/xtide_mpd/).

> ### ✅ Confirmed on the real 5160 — 2026-09-06
>
> Read back from the card itself, not reported from the screen:
>
> ```
> [001612B7] Initing xtidemp.mpd
> [001612CE] Init Success xtidemp.mpd
> [0016136F] INITCOMPLETESUCCESS = DiskTSD
> [00161372] INITCOMPLETESUCCESS = SCSIPORT
>            rmm.pdr  Dynamic load success ... never reaches INITCOMPLETE
> shutdown   7 stages started, 7 closed, none unpaired
> WINDOWS\IOS.LOG   does not exist
> ```
>
> `RMM.PDR` loading and then standing down is the boot-disk takeover — the Real Mode Mapper
> found nothing left to claim. `C:` is served guest → IFSMGR → VFAT → DiskTSD → SCSIPORT →
> `XTIDEMP.MPD` → XT-CF. Windows reached the desktop, `C:` was navigable, and the machine shut
> down to "It's now safe to turn off your computer" with no errors in Device Manager.
>
> `BOOTLOG.TXT` itself is a write that reached the medium through this driver and was read back
> host-side afterwards. The binary above is byte-identical to the one that ran.
>
> **The I/O base comes from you, not from a probe.** Device Manager → the controller →
> Settings → `PORT=0x300`. The card's base is set in the XTIDE Universal BIOS, so whoever
> installs this already knows it; the driver drives that port and never reads the device node's
> assigned resources. On the tested machine the node held a *forced* `0300-031F` and the driver
> was indifferent to it.
>
> **Install order matters.** Remove any older XT-IDE `PORT.PDR` node, then **reboot**, then Add
> New Hardware. Installing without that reboot had CONFIGMG skip `0300` — which is free, and
> measured free — and assign `0340` instead, then report a conflict when `0300` was set by hand.
> Nothing owns `0300` on this machine, so that conflict appears to have been a claim not yet
> released by the node just removed. Recommended sequence, not a proven mechanism.
>
> **Still unmeasured:** sustained write load (this was a boot, a look at `C:`, and a shutdown),
> and responsiveness under a heavy teardown flush — `XtStartIo` still completes every transfer
> inline.

This replaces the IOS port driver **retired to**
[`docs/archive/xtide_pdr_retired/`](docs/archive/xtide_pdr_retired/), which reached the same disk and then
wedged Windows at shutdown for four sessions. The miniport deletes that layer rather than
debugging it: SCSIPORT owns the polling contract, the DCB lifecycle and scatter/gather, and every
bug in that investigation lived in one of the three. Reasoning and the control that justified it:
[`docs/scsi_miniport_costing.md`](docs/scsi_miniport_costing.md).

**Install:** Add New Hardware → decline autodetect → SCSI controllers → Have Disk. `inbrdpc.sys`
must be in `[SafeList]` in `WINDOWS\IOS.INI` first, or IOS declines every miniport
([#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17)).

### Does this work on cards other than mine?

Partly, and less than this section claimed before 2026-09-07. There are **three** XT-IDE register
maps, not two, and this driver expresses two of them
([`docs/xtide_register_maps.md`](docs/xtide_register_maps.md)):

- ✅ **Lo-tech XT-CF**, A0 undecoded, register N at `base + 2N`. This is the card here, measured,
  and the only configuration ever confirmed — one card, one base, one machine.
- ⚠️ **Compatibility map** — XT-IDE Rev 1, or a Rev 2/3/4 switched into it with XUB device type
  `XTIDE rev1`. This is the driver's stride 1. **Confirmed in emulation 2026-09-07**
  ([#24](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24)) on a faithful
  register-map model, with a host-verified write and a clean 7/7 teardown — but **never run on a
  physical card**, which is the outstanding ask. Previously this said the path had never
  executed — in emulation or on hardware. Stock 86Box's `xtide` device does model this map, so it
  is testable in the VM without a card.
- ❌ **Hi-Speed map** — the *default* on XT-IDE Rev 2/3/4. **Not supported.** It comes from swapping
  the A3 and A0 address lines, which permutes the registers instead of scaling them, and
  `base + index * stride` cannot express a permutation. Expected to be declined by the read-only
  stride probe rather than misdriven, since that probe compares Status against Alternate Status and
  writes nothing — but that has never been observed on such a card.

If you have an XT-IDE or XT-CF card on a Windows 95 machine, this is the test the project cannot
run itself — please report the result on
[#21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21), working or not. It does
not need an Inboard; the only Inboard-specific prerequisite is the `IOS.INI` `[SafeList]` line,
which does not apply to a machine without `INBRDPC.SYS`.

See [issue #21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21).

---

### `120PPD95.INF` — parallel-port LS-120, without losing the keyboard

**[⬇ 120PPD95.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/120PPD95.INF)** · md5 `4b1f2579fa2944f24f096d53d7969a8c`
· [`SD120PPD.MPD`](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/ls120_vendor/SD120PPD.MPD) `4fafb2e9f0163635c5ffdea385988925`, the vendor binary with **one byte changed** (vendor original `08104ffb559ae4b47b84377daee473bc`)

Shuttle Technology / Imation's own Windows 95 driver for the parallel-port Imation SuperDisk
LS-120, with a single line changed in `[epatlsreg]`:

```
HKR,,AdapterSettings,,"PORT=0x378 /ni /de /db /sf /dp /dpc /fp"
```

**Why it has to be in the INF and cannot be typed afterwards.** On an XT-class bus the driver's EPP
and chipset probes poke ports that alias onto the 8259, and the keyboard dies during the install.
You then cannot type the switches that would have prevented it. Putting them in the INF breaks that
circle.

**And one byte in `SD120PPD.MPD`, for a 49 s boot stall (#46).** At start-up the driver probes two
positions behind the bridge, master and slave. The SuperDisk is the bridge's only device, so the empty
slave probe ran to its timeout on every boot. The patch probes the master only: driver start-up went
from ~892 to 113 `BOOTLOG.TXT` ticks (~49 s to ~6 s) on the 5160, and the drive still mounts, writes
and compares clean. Not yet tested with the drive unpowered. Rebuild from the vendor file with
`drivers/imation_ls120/patch_sd120ppd_masteronly.py`; decoding in `docs/issue46_init_wait_2026_10_04.md`.

Nothing else differs from the vendor original. Copyright remains with the original authors — the
MIT licence on this repository covers this project's own work, not these two files.

**Confirmed on the real 5160**: enumerates immediately, keyboard survives the install, write-protect
reported correctly, 3.4 MB read back with `FC: no differences encountered`.

**The faster line.** Adding `/fe` forces EPP instead of probing for it — one port access per byte
against nibble's four. Measured on this machine under Windows: **75-99 KiB/s**, and 36,735,152 bytes
verified byte-identical with `FC /B`, written by the Windows miniport and read by the DOS driver so
a symmetric error cannot hide itself. The keyboard survives it too (confirmed 2026-09-20). The
conservative line above is what ships; `/fe` is four characters and a reboot either way.

⛔ **Do not add `/r` or `/w`.** Forcing a read or write mode cancels against `/de` and drops the
link to nibble. `/ded` and `/fed` are not switches at all — the parser ignores them.

Install steps and full provenance: [`dist/ls120_vendor/`](dist/ls120_vendor/).

### `SWAPCOMP.VXD` — compressed swap file, 4.5% faster paging (RETIRED)

> **Retired 2026-11-22: do not install.** With it loaded, Doom 95 with sound hung the 5160 six
> times out of six; without it, it played for 9 minutes. The 4.5% gain does not outweigh that.
> Kept as a record: [`dist/retired/swapcomp/`](dist/retired/swapcomp/).

**[⬇ SWAPCOMP.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/retired/swapcomp/SWAPCOMP.VXD)** · md5 `188afaa0eb7cb065beb02e558de80501` (2026-11-15 build)

A new VxD, not a patch. LZ4-compresses pages on their way to the swap file, so fewer bytes cross
the 8-bit bus. One line in `SYSTEM.INI` `[386Enh]`: `device=C:\SWAPCOMP.VXD`. Delete it to remove.

**Confirmed on the real 5160**: off/on/off/on, whole workload 283 s against 296 s, every step
faster, 2.64:1 on real swap traffic, 0 errors, +22 KB locked. Page integrity was checked with
the checksum build in 86Box only. Details and the checksum build: [`dist/retired/swapcomp/`](dist/retired/swapcomp/).

### `ELNK3.VXD` — 3C509B network card, without every multicast frame on the LAN

**[⬇ ELNK3_NOMCAST.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/post-install-fixes/ELNK3_NOMCAST.VXD)** · md5 `73f85aeeb2a06e72b6a5aab605a8fa63` (stock `301b14c435de0a94d8b2f5aba7bf42f8`)

The 3C509B has no multicast hash filter: it accepts all multicast or none. Windows 95's TCP/IP asks
for a multicast list, so the stock driver opens the card to every mDNS, SSDP and IPv6 multicast frame
on the LAN, and each one is read across the 8-bit bus before the stack drops it. One byte stops a
multicast-list request setting that bit; an explicit all-multicast request still does. Copy it over
`C:\WINDOWS\SYSTEM\ELNK3.VXD` after the network card is installed (keep the original), and reboot.

**Confirmed on the real 5160**: loads, idle CPU 1.07% against 1.27-1.40% on stock (30 s runs, within
noise), and web browsing to three sites works. In 86Box the receive filter changes from 7 to 5 and
DHCP, ARP and ping still work. **Not tested:** Windows file sharing or mapped drives, and long sessions.
Patch script: `drivers/3c509b/patch_elnk3_nomcast.py`; notes: [`docs/elnk3_multicast_2026_10_04.md`](docs/elnk3_multicast_2026_10_04.md).

### `SHADRAM.VXD` — the Inboard's spare shadow RAM, 112 KB more for Windows

**[⬇ SHADRAM.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/shadram/SHADRAM.VXD)** · md5 `bd529d5007b732b99658ff1517dc5dc9`

A new VxD, not a patch. The card reserves 128 KB of its own RAM for ROM shadowing; half of it is
never used, and so are the filler and cassette BASIC pages of the BIOS copy. This gives those pages
to Windows and keeps the BIOS running from the card's RAM. One line in `SYSTEM.INI` `[386Enh]`:
`device=C:\SHADRAM.VXD`. Delete it to remove. Needs `INBRDPC.SYS` v1.1; without it, adds nothing.

**Confirmed on the real 5160**: 28 pages (112 KB) added, Windows 95 stable. The gain is
memory, not speed: the previous version measured no speed change. Details: [`dist/shadram/`](dist/shadram/).

---
## ⚠️ Loads on real hardware, not yet proven correct

### `REFR64.COM` — DRAM refresh at divisor 64

**[⬇ REFR64.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/refresh/REFR64.COM)** · 13 bytes · md5 `760e4a8b` · **[⬇ REFR18.COM](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/refresh/REFR18.COM)** (undo) · md5 `4e3e1ea3`

Refresh every 53.6 us instead of IBM's 15.08 us; each refresh holds the bus, so fewer free it.
3-6% faster transfers on the 5160; cold and warm soaks clean, floppy format and compare clean at
divisor 64. Run from `AUTOEXEC.BAT`. [`dist/refresh/README.md`](dist/refresh/README.md), #33.

### `SCSIPORT.PDR` — DMA buffer within the XT's 20-bit reach

**[⬇ SCSIPORT.PDR](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/post-install-fixes/scsiport_xt_dma/SCSIPORT.PDR)** · md5 `3f85fa2b`

Four bytes: the two `_PageAllocate` ISA-DMA ceilings lowered to 1 MB. The 5160 boots on it and
the XT-CF tests run on it; no test has yet pushed SCSI DMA through its buffer.
[`README`](dist/post-install-fixes/scsiport_xt_dma/README.md).

### `HSFLOP.PDR` — floppy DMA reach

**[⬇ HSFLOP_XTDMA.PDR](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/floppy/HSFLOP_XTDMA.PDR)** · 18,998 bytes
· [stock original](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/floppy/HSFLOP_stock.PDR)

Same bug as the sound driver, one byte: `maxPhys 0x1000 → 0xFF`
(`68 00 10 00 00` → `68 FF 00 00 00`, so no instruction boundary moves).

Floppy DMA is **channel 2**. Where sound merely distorted, a floppy read that returns the wrong
bytes fails its CRC and the driver retries forever — motor on, light on.

> ### ✅ It loads now — measured on the real 5160, 2026-09-06
>
> ```
> [000C260D] Initing hsflop.pdr
> [000C2614] Init Success hsflop.pdr
> [000C2740] INITCOMPLETESUCCESS = HSFLOP
> ```
>
> md5 `8e695d00c20c6e43084d91d8ed111c52` on the card — the patched build, not stock. So for the
> first time a result here means something.
>
> **Supersedes the 2026-08-25 status**, which said this file was deployed but INERT: `BOOTLOG.TXT`
> then contained zero `hsflop` entries, because the whole storage stack was running through the
> real-mode mapper. That was true when written and is no longer. Clearing the IOS punt (#17) and
> installing the controller is what changed it.
>
> ### ⚠️ Correct on a fixed disk; the media-change path is still open
>
> Read/write was measured on the real 5160 on 2026-09-09: 121 KB written twice to different sectors,
> three binary compares clean, both drives normal. **The earlier "keep floppies read-only" caution is
> withdrawn.**
>
> That harness never changed media, and a media change is the open fault. @andrew-hoffman has run
> this driver in 86Box — the floppy works and is faster than real mode, with A: and B: leaving
> compatibility mode — but after changing disks a few times he hit `Fatal Exception 0E` and a
> corrupted image, which analysed as **a stale cache page flushed to the wrong disk**: a
> media-change detection failure, not the DMA-reach bug this patch fixes.
>
> Tracked as [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18), reopened 2026-09-10.

`HSFLOP.PDR` lives in `IOSUBSYS` and is loaded dynamically by IOS — it is **not** bundled into
`VMM32.VXD`, so a plain file copy to `C:\WINDOWS\SYSTEM\IOSUBSYS\` is enough.

See [issue #18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18) (#3 is closed —
it was split).

---

## ⚠️ Built and audited, NOT tested

Neither device is present on the development machine, so these are correctness rather than proven
fixes. Same `maxPhys` change as the sound driver.

| File | md5 | Device |
|---|---|---|
| **[⬇ LPT_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/dma/LPT_INBOARD.VXD)** | — | parallel port ECP DMA |
| **[⬇ QIC117_INBOARD.VXD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/vxd-patches/dma/QIC117_INBOARD.VXD)** | — | QIC-117 floppy tape |

---

## Not fixed

- **`bad extended memory: 128k`** from a stock `INBRDPC.SYS` without `NODIAGS`. The RAM is fine; the
  preliminary check is not — `bad` reads exactly 128k at every RAM size. Workaround:
  `DEVICE=C:\INBRDPC.SYS NODIAGS`. Fixed upstream in 86Box#7765 (2026-08-25, [#11](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/11)); only older builds show it.
- **`ROM BIOS shadow RAM failed`** with a stock driver. Does not stop the machine being used, and does
  not cost you memory. **Fixed upstream in 86Box#7760, #7761 and #7765 (2026-08-25)**; older builds only. There, the emulator's shadow alias is at the wrong
  address for every RAM size except 5120 ([#12](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/12)). Correcting the address alone is not
  enough: it exposes a NULL dereference that crashes 86Box ([#13](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/13)). **Do not switch to
  `mem_size = 5120` to dodge this** — that is the one path that crashes.

---

## Not a patched file, but needed

- **`CTCHIP34` + `CPUSET.BAT` — the Blue Lightning's 2x clock and cache.** Replaces `revto486.sys`,
  which halts during the Windows 95 `CONFIG.SYS` load. Confirmed on the 5160.
  [`dist/post-install-fixes/ctchip34/`](dist/post-install-fixes/ctchip34/README.md).

- **`IOS.INI` `[SafeList]` — the manual edit every 32-bit storage driver here depends on.**
  Windows 95's I/O Supervisor refuses to hand a disk to a 32-bit driver when something it does not
  recognise has hooked `INT 13h`. On this machine that is `INBRDPC.SYS`, which is **required, not
  optional**. Add `inbrdpc.sys` on its own line under `[SafeList]` in `C:\WINDOWS\IOS.INI` and
  reboot. **No installer does this and no patch here applies it for you.** Pass condition is that
  `WINDOWS\IOS.LOG` does not exist — it is written only when IOS has a complaint. Full write-up,
  including what that `INT 13h` hook actually does (it adjusts the Inboard's wait states around the
  call and is not in the data path) and the class-wide ASPI variant:
  [`docs/ios_safelist_howto.md`](docs/ios_safelist_howto.md). Found by @andrew-hoffman
  ([#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17)).
- **SCSI chain — working as of 2026-09-06** ([#19](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/19)).
  Nothing to patch: use Adaptec's own **`T130.MPD`**, the 32-bit protected-mode Trantor miniport
  Microsoft never put in the Windows 95 box. It was published separately and is held here at
  [`drivers/trantor_t130b/`](drivers/trantor_t130b/) unmodified, md5
  `9cc532791b9e911bfba89afbc920c4c7`, with its archive.org provenance. Install via **Have Disk**
  with [`T130-XT.INF`](drivers/trantor_t130b/T130-XT.INF), which differs from Adaptec's stock INF in
  three ways this machine needs: **no `IRQConfig`** (the card is jumpered without an interrupt),
  `Polling=1`, and `DMAConfig` dropped — DMA channel 0 is DRAM refresh on a 5160, and while the
  driver is PIO-only and never programs the 8237, Adaptec themselves comment that line out in the
  sibling `T128.INF`. `DontLoadIfConflict` comes from the same sibling. Raised by
  @andrew-hoffman.
  **With a free IRQ, use [`T130-XT-IRQ3.INF`](drivers/trantor_t130b/T130-XT-IRQ3.INF)** and jumper
  the card to 3: a 1 MB copy to the Zip drops from 18.9 s to 14.3 s on the 5160. IRQ 3 is free only
  once the network card has moved (see the VPICD standard build above).
- **ATI Mach 8 — working as of 2026-08-24** ([#4](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/4)). Nothing to patch: use Windows 95's
  **own** driver, *ATI Graphics Ultra (mach8)* (`ATIM8.DRV` + `ATI.VXD`, `MSDISP.INF` section `[ATI8]`),
  then **set the adapter's configuration manually** in Device Manager (Resources → untick *Use
  automatic settings*). The driver alone does nothing; the manual configuration is the step that
  matters. Do **not** install the Windows 3.1x driver (`MACHW3.DRV`) — it was tried first and failed.
  `display.drv=vga.drv` is **no longer needed**.
- **Keyboard `\`** — set Windows to the **US** layout. On an 83-key XT keyboard the UK backslash sits on
  a scancode the hardware cannot send ([#2](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/2)).
- **Mouse** — driven by `msmouse.vxd` from `SYSTEM.INI`, not by a Device Manager node. An errored or
  absent mouse entry is expected ([#6](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/6)).

---

## Applying them

### Plain file copy (takes immediately)

`MSSBLST.VXD`, `LPT.VXD`, `QIC117.VXD`, `KEYBOARD.DRV`, `INBRDPC.SYS`, `IVT68FIX.COM`.

```
./tools/deploy_sound_fix.sh /d          # sound, with md5 guard + backup + --revert
```

### Applying to a bundled VxD

`VDMAD`, `VKD` and `VPICD` are combined into `VMM32.VXD` by Setup. **After that combine, a
replacement is silently ignored** — `BOOTLOG.TXT` keeps loading the bundled copy, and `VMM32.VXD` is
`W4` compressed so it cannot be patched in place.

Drop them into `WINDOWS\SYSTEM\VMM32\` on a **pre-monolith** install (Setup has not yet combined),
then let Setup run:

```
./vxd-patches/deploy_premonolith.sh /d     # applies the whole set, backs up to \PREPATCH
```

`BOOTLOG.TXT` tells you which path a driver took:

```
Loading Vxd = VDMAD                     <- bundled; a file copy will NOT take
Dynamic load device  mssblst.vxd        <- from disk; a file copy WILL take
```

### Prebuilt images

[Releases](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases) — the latest carries
everything above except the sound fix, which cannot live in an image (see its entry).

---

## Checking your own drivers

The DMA bug is **Microsoft's, not ours**, and hits anything XT-class. If a device produces corrupt
data rather than no data, audit it — read-only, seconds:

```
python dist/post-install-fixes/scripts/vxd_dma_audit.py YOURDRIVER.VXD
```

Method and judgment rules (including which drivers must **not** be patched):
[`.claude/skills/win9x-dma-driver-audit/`](.claude/skills/win9x-dma-driver-audit/).
