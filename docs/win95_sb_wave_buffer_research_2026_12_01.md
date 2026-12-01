# Win95 SB Pro wave DMA buffer: sources, 2026-12-01

Question: can the stock MSSBLST.VXD / MSSBLST.DRV wave DMA buffer be enlarged to ride out late
interrupts during start-up?

DDK root below: `C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk` (DDK).

## Caveat on the source

The DDK has no source for MSSBLST. It has the Windows Sound System sample, MSSNDSYS (`MMEDIA\SAMPLES\MSSNDSYS\{VXD,DRV}`),
which is the same family: `MMEDIA\SAMPLES\INF\WAVE.INF` lines 1519-1527 (`[SBPro.AddReg]`) name `mssblst.vxd` /
`mssblst.drv` as the SB Pro driver. Everything about MSSBLST below is inferred from MSSNDSYS. Not read from MSSBLST.

## 1. Size and configurability

- MSSNDSYS requests a fixed 24 KB: `#define DEFAULT_DMABUFFERSIZE 24` (DDK `MMEDIA\SAMPLES\MSSNDSYS\VXD\CNFGMGR.H` line 27).
  `CNFGMGR.C` line 1007 initialises `dwDMABufferSize = DEFAULT_DMABUFFERSIZE` and line 1094 passes it to
  `MSSNDSYS_Set_Config` with no registry or INI read in between. The only registry values the VxD declares are
  `Single Mode DMA`, `Accept Close Sampling Rates`, `Sound Blaster Emulation` (`CNFGMGR.H` lines 18-20).
  Result: no registry or SYSTEM.INI key for the sample's buffer size. Whether MSSBLST differs is unknown.
- `MSSNDSYS_Allocate_DMA_Buffer` (DDK `...\VXD\STARTUP.ASM` ~lines 560-680): size is in KB, capped at 64, rounded to
  4 KB pages, halved until `_PageAllocate` succeeds. Aligned to the next power of two of the page count.
- The 16-bit driver splits the buffer in two (ping/pong) and then shrinks the half-buffer: it aims for 16
  interrupts per second, `w = (bytesPerSecond / 16) & 0xfffc`, `wDMAHalfBufSize = min(w, half)`
  (DDK `...\DRV\HARDWARE.C` lines ~236-252). At 22,050 Hz 8-bit mono, w = 1,376 bytes, about 62 ms per half.
  So in the sample, a bigger DMA buffer would not lengthen the ring in use: the driver uses only
  `min(rate/16, half buffer)`. (Sample behaviour; MSSBLST unconfirmed.)
- The only documented, supported size knob is VDMAD's own buffer, which serves V86/DOS-VM DMA, not the
  wave driver: SYSTEM.INI `[386Enh]` `DMABufferSize=<KB>` (name from DDK `BASE\SAMPLES\VDMAD\VDMADMSG.ASM` line 41,
  read at `VDMAD.ASM` line ~419 with `Get_Profile_Decimal_Int`). Also `DMABufferIn1MB=` (boolean, same file line 48)
  and a max-page key `VDMAD_Max_DMA_pg_Ini`. Win3.x docs describe DMABufferSize as KB reserved for buffered DMA:
  https://techshelps.github.io/MSDN/KB/Source/win3x/q78973.htm . None of these resizes the SB wave buffer.
- MSDN KBs found cover SB16 HDMA (https://www.infania.net/misc/kbarchive/kb/136/Q136675/index.html), single-mode DMA
  (https://infania.net/misc/kbarchive/kb/106/Q106549/index.html), and Win3.1 `[Sndblst.drv]` settings
  (https://www.infania.net/misc/kbarchive/kb/124/Q124869/index.html). None names a Win95 SB wave buffer-size key.

## 2. Below 1 MB, one 64 KB page, locked

- Yes to all three, for MSSNDSYS: `_PageAllocate(... PageUseAlign+PageContig+PageFixed)` with max page
  `min(VDMAD_Get_Max_Phys_Page, 0xFFF)` (DDK `...\VXD\STARTUP.ASM` ~lines 620-641). Alignment mask makes a block
  of up to 64 KB not cross a 64 KB boundary. PageFixed = locked, and held for the life of the driver (allocated at
  `_MSSNDSYS_Set_Config`, not per play). So 24 KB costs 24 KB locked; 64 KB costs 64 KB locked.
- VDMAD sets the ceiling: `DMA_Max_Physical` is 1 MB when the machine type is XT or `DMABufferIn1MB=1`
  (DDK `BASE\SAMPLES\VDMAD\VDMAD.ASM` lines ~380-412). Whether it reports 1 MB on this 5160 is probe D2 in
  `docs/sbpro_dsound_sources_2026_11_23.md`, still open.
- Not found: any statement that MSSBLST itself does the same. Assumed by family.

## 3. sndPlaySound / SystemStart

- Microsoft docs: sndPlaySound/PlaySound load the whole waveform file into memory and are meant for small files
  (about 100 KB): https://learn.microsoft.com/en-us/previous-versions/dd743680(v=vs.85) (as summarised by search).
  Larry Osterman: https://learn.microsoft.com/en-us/archive/blogs/larryosterman/playsoundxxx-snd_memory-snd_async-is-almost-always-a-bad-idea
  covers memory lifetime and the async thread.
- A 6.1 s, 22,050 Hz, 8-bit mono file is about 135 KB, so past the doc's 100 KB guide. Not found: the block size MMSYSTEM
  queues to the wave driver (one header for the whole file, or several), or whether Win95's WINMM.DLL / MMSYSTEM.DLL differs
  from the later documentation. DDK `MMEDIA\INC\MMSYSTEM.H` only declares the API and flags. Win95 behaviour is unverified.

## What each source did not contain

- DDK MSSNDSYS: no SB Pro code; no buffer-size key; no MMSYSTEM block size.
- DDK VDMAD sample: keys for VDMAD's V86 buffer only.
- `NEW95DOC\MMEDIA.DOC` is binary Word; grep matched nothing usable. `DOCS` is a help file, not searched.
- Web: no Win95 SB Pro buffer-size key; Win3.x-era DMABufferSize pages only; no Win95 PlaySound block size.
- Project notes: `docs/sbpro_dsound_sources_2026_11_23.md` repeats the MSSNDSYS 24 KB / 64 KB cap; nothing on MSSBLST.

## Recommendation

No documented setting enlarges the MSSBLST wave buffer. The cheapest test is therefore not a buffer change but a
check of the 16-per-second interrupt rate (62 ms per half at 22 kHz): if MSSBLST behaves like the sample, buffering
is already about 124 ms and a larger buffer would change nothing.

If a knob is wanted: add `DMABufferSize=64` under `[386Enh]` in SYSTEM.INI (one boot). Expected effect on the wave
driver: probably none (it is VDMAD's DOS-VM buffer). Cost: up to 64 KB locked in the 1 MB-limited pool, if VDMAD
preallocates it at Init_Complete (`VDMAD.ASM` ~line 700). Gate on proving the change took effect (Technique 74).

A real test of the theory needs the VxD itself: disassemble MSSBLST.VXD from the card for its allocation size
and any `Get_Profile`/registry reads (strings in the binary will show key names).

## Measured on MSSBLST.DRV (2026-12-01)

Disassembled the card's MSSBLST.DRV (md5 `832370426db9827742fb13e5aa838697`) with `tools/ne_disasm.py`.
- seg06:15FA-1631: half the DMA buffer is stored at `[bx+3Eh]`; bytes/s comes from a `mul`.
- `mov cl,4` then far call to seg01:14AE (a DX:AX right shift by CL): bytes/s / 16.
- `and al,0FCh`, then capped at the half buffer; stored at `[bx+40h]` and sent after DSP command 48h.
- Result at 22,050 Hz 8-bit mono: 1,376 bytes, 62 ms. Matches the DDK sample's rate/16.
- Patch: seg06:160B `mov cl,4` to `mov cl,2` (offset 0x856B): 5,512 bytes, 250 ms, under the cap.
  `vxd-patches/sound/patch_mssblst_drv_block.py`; patched md5 `bdb2c63f1cc9ec2678be71f0ddad5fb8`.
- Confirmed on real hardware 2026-12-01: start-up sound clean (owner, by ear); loaded file md5 verified.
  Not separately tested: other desktop sounds, a DirectSound game.
