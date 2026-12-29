# What worked, and what didn't

A flat inventory, so a newcomer can see the state of this project without reading the
history. **[FIXES.md](../FIXES.md)** has the downloadable files and md5s; the
**[writeup](windows95_on_inboard386pc_writeup.md)** has the full narrative.

Nothing is listed as working unless it has been run.

---

## What worked

### Upstream, merged into 86Box

| PR | What it fixed |
|---|---|
| [#7626](https://github.com/86Box/86Box/pull/7626) | The Inboard 386/PC hardware model itself — ported from SuperFury's [UniPCemu](https://superfury.itch.io/unipcemu) `hardware/inboard.c` |
| [#7749](https://github.com/86Box/86Box/pull/7749) | POST 101 (machine defaulted to an incompatible 1982 ROM); 386DX ran no POST fix-ups at all; double-throttled memory timing |
| [#7765](https://github.com/86Box/86Box/pull/7765) | `bad extended memory` — the high `0x5F0000` alias must read shadow RAM, not ROM. Now reports **0k** |
| [#7760](https://github.com/86Box/86Box/pull/7760) | `rammap()` NULL deref on a page-table walk through unbacked physical memory — a guest could crash 86Box outright |
| [#7761](https://github.com/86Box/86Box/pull/7761) | The reserved block is 128 KB at a fixed `0x5E0000`–`0x5FFFFF`, not 64 KB derived from RAM size |
| [#7766](https://github.com/86Box/86Box/pull/7766) | POST 1801 on every boot — the Inboard machine must not default to a 5161 expansion unit |
| [#7771](https://github.com/86Box/86Box/pull/7771) | The XT 4-bit DMA page latch. 86Box truncated the page register, but gated it on `dma_at` (= `is286`); an Inboard is an XT board with a 386 on it, so it was handed an 8-bit page register it does not have. Gate on `dma_force_xt \|\| !dma_at` instead. **@andrew-hoffman flagged the gap on issue #3** |

### Upstream, reported and fixed by 86Box

- **[86Box/86Box#7805](https://github.com/86Box/86Box/issues/7805)** — the Machine settings dialog
  rounded RAM down to an invalid size (`5120 → 4096`, `3072 → 2048`) because it snapped with a
  bitmask from zero rather than from the machine's minimum. Reported by @andrew-hoffman, diagnosed
  at source level here, **fixed by OBattler in `9ee5197` and closed 2026-08-28**. We raised no PR.

### Guest-side, confirmed on real hardware

- **`VKD.VXD` rebuilt from the 1995 DDK source.** `VKD_Int_09` tests port `0x64`, which an
  XT has no 8042 to answer, so every keystroke was discarded. First known working Windows
  95 keyboard input on real Inboard hardware.
- **`KEYBOARD.DRV`** — the same port-`0x64` assumption one layer up.
- **`VPICD.VXD`** — neuters the phantom slave 8259 at `0xA0`/`0xA1` (36 sites). An XT has one PIC.
- **`VDMAD.VXD`** — neuters the phantom second DMA controller. Fixes the SB Pro BSOD at
  `VDMAD(01)+00001660`.
- **`MSSBLST.VXD`** — `maxPhys 0xFFF → 0xFF`. Clean Sound Blaster Pro audio.
- **`INBRDPC.SYS` self-test skip** and **`NODIAGS`** — both load-bearing, not conveniences.
- **`ivt68fix`** — real-mode INT 68h vector fix.
- **ATI Mach8 accelerated video** at 1024x768x256, using **Windows 95's own** `ATIM8.DRV` +
  `ATI.VXD`. The driver was never missing; the device node had no resources.
- **`CTCHIP34` from `AUTOEXEC.BAT`** replaces `revto486.sys` entirely — stable, faster, and
  recovers both the 2x multiplier and 640 KB of cacheable memory. Closed issue #9.
- **Networking** — stock Windows 95 3C509B driver, hand-configured IP, browsed frogfind.com.
- **SCSI** — CD, MO and Zip 100 drives via `CONFIG.SYS` / `AUTOEXEC.BAT`.

**Video, sound and networking all run at the same time on the real 5160.**

### Tuning, measured on the real 5160

Small, but each is free and they add up. Details in `docs/next_session_2026_09_28.md`.

- **XT-CF measured-wait driver (`a67fefc4`, 2026-10-11)** — polls only near the card's measured latency; a
  write commit still busy after ~10 ms goes to the SCSIPORT timer and frees the CPU for the ~110 ms erase.
  Handing every commit to the timer stalled the desktop: a short commit then costs a whole 13.7 ms tick.
  `docs/xtcf_measured_wait.md`.
- **`XTOUT` clear (`1000h:1 = 8C`)** — the CPU no longer waits for READY after every OUT.
  FastDoom `-timedemo demo1` 1.1% faster (46514 → 46002 realtics, spread 1-2); a floppy DMA
  read is byte-identical. In `CPUSET.BAT`. [#40](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/40)
- **VCACHE capped at 512-1024 KB** — the same copy workload 8% faster (7.17 → 6.59 s) on
  5 MB. [#45](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/45) row 1
- **Auto insert notification off on the CD writer** — 1.2% of idle CPU back (TIMERRES 4673 →
  4731 k passes/s); with it off the powered SCSI chain costs nothing measurable at idle. #45 row 2

### Deployed but NOT confirmed — do not treat as working

- **The XT-IDE IOS port driver (`PORT.PDR`)** — reached the disk and served it, then wedged
  Windows at shutdown in a VMM spin our own driver was not in. Four sessions. Replaced by a
  SCSI miniport (`XTIDEMP.MPD`, #21 closed on hardware), which deletes the layer instead of
  debugging it. Retired to [`archive/xtide_pdr_retired/`](archive/xtide_pdr_retired/); it paid
  for Techniques 78-91 on the way out.
- **`HSFLOP.PDR` and the floppy drives** — `maxPhys` patched to the XT's DMA reach, the same fix
  as the sound driver. The card carries `HSFLOP_XTDMA.PDR` (md5 `8e695d00`) and `BOOTLOG.TXT`
  shows `Init Success hsflop.pdr`; A: (1.44 MB) and B: (1.2 MB) are in use under Windows on the
  5160. 2026-09-09: 121 KB written twice to different sectors, three binary compares clean. Changing
  disks is not tested, and [#18](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/18)'s garbage reads,
  seen on another machine, do not reproduce here.

### Methods that generalise

- **`ForcedConfig` vs `BootConfig` in `SYSTEM.DAT`** tells a real-but-unconfigured device
  node apart from one Windows invented. Fixed the Mach8; explained the phantom PS/2 mouse.
- **Measure, don't argue.** Several confident conclusions here were overturned by somebody
  putting a probe on the wire. The negative list below is mostly that.

---

## What didn't work

Kept deliberately short. Each line is a dead end somebody else does not need to re-walk.

### Wrong from the start

- **"The 1982 IBM XT BIOS is incompatible with the Inboard."** Retracted: in 86Box the 1982 XT
  and 5150 ROMs both boot Windows 95 to the desktop. `INBRDPC.SYS` tests its own shadow copy of
  the BIOS, not a ROM signature; the failures came from an emulator shadow-window bug fixed in
  August. Not yet tried on a real early machine.
  [#10](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/10)
- **Two fixed-address patches to defeat an `F000:E05B` signature check.** Both failed, because
  there is no such check (above).
- **The BIOS-shadow alias derived from `mem_size`** (`0xF0000 + mem_size*1024`). It is fixed
  at `0x5F0000`. The two agree only at `mem_size = 5120`, which is why the bug hid so long.
- **Board sizes other than 1024 / 3072 / 5120.** Those three are the only valid ones; 2688
  is not, despite appearing in a shared config.

### Driver dead ends

- **A BRender (`.BDD`) driver.** Possible, but BRender draws in main memory and copies each frame over the
  8-bit bus: 8 fps at most, by arithmetic from our bus figures. The only way back in: a Windows game that ships
  BRender as a DLL, replaced by one that draws through DirectXT. [Notes](brender_bdd_interface_2026_12_29.md).
- **`ULTRA.DRV`** and **`MACHW3.DRV`** (the Windows 3.1x Mach8 drivers). Tried first, failed.
  Microsoft's own `[ATI8]` section in `MSDISP.INF` was in the box the whole time.
- **Chasing a "missing" Mach8 driver at all.** ATI never wrote one for Windows 95, which is
  what made "none exists" so easy to believe.
- **Treating the PS/2 mouse node as a device to fix.** It was fiction — a `BootConfig` with
  a `DetFunc` and no hardware behind it. There was nothing to configure.
- **Writing our own LS-120 miniport (`LS120MP.MPD`) — retired 2026-09-21.** It got further than
  most dead ends: it enumerated, mounted and **read** on the real 5160 (2026-09-18, build `d8154f1d`,
  SPP/nibble). It never wrote. The miniport never sets `ScsiStatus`, never fills `SenseInfoBuffer`
  and never raises `SRB_STATUS_AUTOSENSE_VALID`, so the class driver cannot tell `6/28h`
  medium-changed from `7/27h` write-protected and gives up. Two days later the **vendor** driver was
  brought up with `/fe`, which does reads *and* writes at 75-99 KiB/s with 36.7 MB verified
  byte-identical — so there was nothing left for ours to be better at, and the card no longer binds
  it. **The transport work was not wasted**: `TRANSPORT_SPEC.md` and the disassemblies are what made
  the 86Box EPAT device possible, and that is now upstream as
  [86Box#8010](https://github.com/86Box/86Box/pull/8010). The driver is kept as a record and is
  marked do-not-install; `drivers/imation_ls120_mpd/` and `dist/retired/ls120_mpd/` both say so.
  ([#22](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/22))

- **MagnaRAM 97 (RAM compression).** In the bed it slowed boot and the workload about 2x, locked
  0.5 MB more and held the CPU at 100%. It works the wrong layer: on 5 MB the bus, not RAM, is what
  to compress. `docs/magnaram_and_swap_compression_2026_10_01.md`

- **Pacing `HSFLOP.PDR`'s polling.** There is nothing to pace: the seek completes on IRQ 6 and
  only short RQM waits remain. `docs/hsflop_poll_audit_2026_09_27.md`

### Measurement and tooling failures — the expensive ones

- **`scripts/vxd_dma_audit.py` reported a false negative**, clearing a genuinely broken
  driver: "`maxPhys` is a register — not statically decidable" → "0 allocations exceed the
  reach." Fixed in `935fe99`.
- **A verification run against a stale binary.** "#7638 fully fixed" was wrong because the
  exe predated the fix. **`stat` the exe against `git log` before trusting any run.**
- **A `gh issue reopen` that reported success and didn't stick.** Re-read state after any
  `gh` write.
- **"The clone runs too fast."** Disproved: the pacing variables are identical. The local
  build simply executes ~3.45× fewer guest instructions/sec because of ~148 debug I/O sites
  in `exec386()`. Trace hooks change timing — use a quiet build for any timing test.
- **A DMA probe that ran too short and too noisy to be valid** — twice. Check the build is
  quiet first: `grep -oE '^\[[a-z0-9_]+\]' stderr.txt | sort | uniq -c`.

### Configuration traps

- **Sergey's floppy ROM at `0xC8000` in the emulator** — hangs POST. Intentionally not loaded.
- **The 5161 expansion unit attached by default** — POST 1801 on every boot. It had been
  "ruled out" in July by a test that never actually ran.
- **`bios =` with no valid entry** black-screens rather than warning.
- **The 3C509B in emulation** was once an init-only stub. It is now a working model, merged
  upstream as [86Box#8076](https://github.com/86Box/86Box/pull/8076).
- **Replacing a VxD after Setup has combined it into `VMM32.VXD`.** Silently ignored. Use a
  [pre-monolith image](../vxd-patches/README.md).
- **Patch scripts that report nothing.** They can no-op silently — confirm `Patched: N`, N > 0.
- **SNP on the CPU module (`1000h:0 = 8A`)** hangs the 5160 at the first cached loop after the
  write. `92` (SNP off) is the only working setting; neither SNP nor flush snooping touches the
  per-I/O cache flush.

---

## Still to upstream

**Nothing.** The 4-bit DMA page latch was the last item and merged 2026-08-25 as
[86Box/86Box#7771](https://github.com/86Box/86Box/pull/7771).

The guest-side patches are Windows files, not emulator code, and stay hosted here, in
[FIXES.md](../FIXES.md).

## Worked: reading `IOS.LOG` before theorising (2026-08-28)

Windows' own I/O Supervisor log named three blockers nobody had suspected, the decisive one being
`Punting miniports because of unknown ASPI driver SD120PPD` — IOS refusing to load miniport
drivers **as a class**. `SD120PPD.SYS` is a parallel-port LS-120 driver, unrelated to the disk or
the SCSI chain.

Commenting it out (plus `ASPIHDRM.SYS`) and adding `inbrdpc.sys` to `IOS.INI`'s `[SafeList]` took
units running on real-mode drivers from **six to one**. The survivor is the XT-IDE boot disk, which
`rmm.pdr` still maps and which no 32-bit driver will ever claim.

This did not fix the disk. It made issues #18 and #19 testable at all — before it, any 32-bit
storage driver would have failed for a reason unrelated to itself. Measurement in
[#17](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/17).

**Not separated:** two variables changed in one boot. The punt line is unambiguously the ASPI
removal; the whitelist's own effect is untested. **Caveat:** `MODISK2.SYS` claimed no units that
boot, so its "Unsafe/Monolithic" flags may only have been dormant for lack of MO media.

## The XT-IDE shutdown fast-fail clamp was never implemented — removed 2026-09-10

`XT_SPIN_SHUT`, `XTIDE_ShutDown` and `XTIDE_SpinLimit` were declared, and a paragraph of comment
described `XTIDE_ShutdownArm` arming the clamp from `AEP_SYSTEM_SHUTDOWN`. **No such routine ever
existed, and both wait loops used the `XT_SPIN` immediate rather than `SpinLimit`.** Nothing read
or wrote any of it.

Technique 88's correction already recorded the clamp as "inert for this bug". It was inert for
every bug. Removed rather than resurrected — the wedge it was written for turned out to be the
device-node conflict (technique 97), not a drive that stopped answering.

**The tell, for next time:** a declaration whose comment says another routine writes it, where that
routine's name appears *only* in comments. One `grep` on the name settles it.

