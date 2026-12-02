Done items moved out of worklist.md; search, do not load.

Source: `git show 6f92739:docs/worklist.md` (44 `[x]` entries, including the "Done 10-10" section). Full text of each is there.

- [x] **Backlog triage (12-02)** - 92 -> 48: 23 merged and the full-text sections moved to `docs/worklist_detail.md`; X45, X48 done; B6 and X23 F4 dropped. -> docs/backlog_triage_2026_12_02.md
- [x] **B6 Custom card ROM** - dropped 12-02 (owner): staying on the stock ROM keeps every gain open to anyone with a stock card.
- [x] **X27 bed polygon fill drew nothing (12-02)** - direct linedraw read POLY_MODE as a fill toggle; model fixed, tileprobe = card. -> docs/captures/2026-12-02_x27_bed/
- [x] **PR gate (owner, 10-10)** - PR covers the Mach8 accelerator only; VGA half is own-use work.
- [x] **XTWLAT on the card (10-10)** - ~3 ms to DRQ, ~110 ms commit, 1.1 ms per 16 KB boundary. `docs/captures/2026-10-10_xtlat/`
- [x] **RSOAK2 warm (10-10)** - XMS + conventional clean at 64; `REFR64` re-applied.
- [x] **RSOAK2 clean boot, no COMrade (10-11)** - `docs/5160_tuned_config.md`
- [x] **Read and format one floppy at divisor 64 (10-11)**
- [x] **M8STAT run 10-10** - LINE_SYNC live; ZWS.SCR staged on the card.
- [x] **ZWS on the card (10-10)** - AB wait-state bits change nothing (negative). `docs/captures/2026-10-10_zws/`
- [x] **A0 One emulator build (10-10)** - `3e6c49449`..`fb6142612`.
- [x] **A2 Close chapter 8's unmeasured rows (10-11)** - M8A2/M8PF/M8REGS/M8STAT; leftovers listed in the source entry.
- [x] **A5 Windows 95 capture into M8CONF (10-12)** - `docs/captures/2026-10-12_a5_win95/`; feeding M8CONF was still to do.
- [x] **A6 Regression on other cards** - `27e57fcfe`, `89942be5e`; `docs/captures/2026-10-10_a6/` (`head_mach32_r3`, `head_8514a_r3`).
- [x] **A7 Merged 10-11: 86Box PR #8289** - merge `3a0efe82b`, `942e2de86`. Follow-up (INMOS IMSG176 DAC model) kept open in worklist.md.
- [x] **A7b Merged 10-12: 86Box PR #8294** - default EEPROM at 60 Hz.
- [x] **A11 Merged 10-15: 86Box PR #8339** - merge `0ea018811`; `docs/mach8_ultra_drv_cursor_2026_10_15.md`
- [x] **A12 Merged 10-16: 86Box PR #8351** - merge `c43f3e2d0`, fork `3b23c04b2`; `docs/mach8_cmd4_axes_2026_10_16.md`
- [x] **A13 Merged 10-18: 86Box PR #8394** - merge `0f7cf1381`, fork `6ca622ca1`; `docs/mach8_data_available_2026_10_18.md`
- [x] **A9 M8VGA second bed pass (10-12)** - `docs/captures/2026-10-12_m8vga/`
- [x] **L1 Port census of ATI's software (10-16)** - `tools/ati_port_census.py`
- [x] **L2 VVESA.COM disassembly (10-16)** - `docs/mach8_levers.md`
- [x] **L4c Output switch cost (10-16)** - >1 s blank (M8FLIP4); `docs/mach8_levers.md`
- [x] **L5 Lever decisions folded (10-16)** - `docs/mach8_driver_design.md`
- [x] **D0 Our FRAMEBUF build loads in Windows 95 (10-16)** - `drivers/mach8_display/bed/OWFB.REG`
- [x] **S1 Measure what audio costs the bus (11-23)** - `captures/2026-11-23_t4_sound/`
- [x] **S2 Fewer IRQs (11-25)** - SBDS design, `248c971`.
- [x] **S7 Start-up sound stutter (owner, 12-01)** - `6cf2376`, FIXES.md.
- [x] **X1 sub: Doom 95 on the card (11-21)** - `b17c4da`, `next_session_2026_11_28.md`.
- [x] **X1 sub: Delta flip (11-21)** - `e3544f3`, `next_session_2026_11_22.md`.
- [x] **X6 3D stage 1: software Direct3D at 16 bpp** - `e05650a`, `3a72c7d`, `ffe9df0`.
- [x] **X22 Model: apply `CRT_OFFSET` at the next frame** - 86Box#8995 `d4f9a0432`, `8709bb957`; companion #8994.
- [x] **X33 5160 benches ~8 % slower: BKGD_MIX = LEAVE (11-20)** - `f22304a`; `docs/next_session_2026_11_20.md`, `docs/captures/2026-11-20_x33_cold_card/`.
- [x] **X37 Desktop background on the card at 16 bpp (11-21)** - `b58bedd`, `next_session_2026_11_21.md`.
- [x] **X41 Tiled wallpaper, done as a painted background (12-01)** - `1bf7109`; `docs/x41_painted_background_2026_12_01.md`.
- [x] **X44 Colour keys exact in 5-6-5 (12-01)** - audited, no defect.
- [x] **X47 Desktop redraw after DirectDraw - DROPPED (owner, 12-02)** - `6f92739`.
- [x] **T1 TIMERRES at MinTimeSlice default vs 54 (10-10/11)** - `docs/5160_tuned_config.md`
- [x] **T1b MinTimeSlice=30 gives PIT 32768** - VTD rounding rule holds.
- [x] **R1 Windows does not touch PIT channel 1** - divisor 64 survives.
- [x] **R4 `REFR64` in the card's AUTOEXEC.BAT (10-10)** - backup `AUTOEXEC.B10`.
- [x] **X3 (E) Measured-wait driver** - `a67fefc4`; `docs/xtcf_measured_wait.md`.
- [x] **ATI.VXD port-trapping lead (10-12)** - `docs/ati_vxd_traps.md`
- [x] **Done 10-10: Colour compare fixed; command FIFO 16 deep; refresh gain + cold soak**
- [x] **Done 10-10: Tick source (MinTimeSlice); XT-CF read waits; XTWLAT proven safe in the bed**
- [x] **swapcomp hang (11-22) - RETIRED by owner** - `docs/next_session_2026_11_22.md`; SWAPCOMP stays out.
- [x] **swapcomp CPU items (Fable Part 2, 6-7) - dropped with SWAPCOMP** - items 4-5 `27291f2`, `07e1d81`; dist `3d7d3a5`.

## Closed 12-02 (worklist review)

- [x] **Reboot clean (F8, command prompt), load COMrade once** - closed 12-02 (owner): stale (10-10 sitting)
- [x] **C2 Two renderers, alternate frames** - dropped 12-02 (owner): not viable 10-16
- [x] **C3 Split screen by raster switch** - dropped 12-02 (owner): not viable 10-16
- [x] **D7 Own "VFLATD" RAM shadow for the Mach8** - dropped 12-02 (owner): superseded by counted read-back
- [x] **D8 First Mach8 build** - closed 12-02 (owner): card 1.045x ATIM8 `ddf69f9`
- [x] **S3 Card as decoder (Creative ADPCM)** - dropped 12-02 (owner): ADPCM does not fit (S6)
- [x] **X8 DOS timing: VGA writes vs PIX_TRANS on the 5160** - closed 12-02 (owner): VGA ~1.07 vs PIX_TRANS 3.82 us/B, docs/captures/2026-11-06_probes/README.md
- [x] **X42 Magnified textures as runs (owner, 12-01)** - closed 12-02 (owner): measured, no lever; rest under X46
- [x] **X1 Mode X on the VGA half** - closed 12-02 (owner): proven 11-21, docs/directdraw_modex_vga_half_2026_11_21.md; two sub-items in the backlog
- [x] **X35(a) Aperiodic background** - dropped 12-02 (owner): covered by X41 painted background `1bf7109`
- [x] **X47 Background redraw after DirectDraw** - dropped 12-02 (owner), `6f92739`
- [x] **Card probes ready from A2 (10-10 sitting)** - closed 12-02: stale, A2 closed 10-11.
- [x] **X48 One-shadow per program (12-02)** - `[NAME.EXE] oneshadow` in `C:\M8D3D.INI`; card pg640d 0.79 -> 1.24 fps, page-ins 480 -> 170. Card read-back (`[diag] rowcheck=1`, boot 549): 2,160 rows copied, 2,160 read back, 0 differed.
- [x] **X45 Doubled-row copy (12-02)** - merged `eb77548`: card pg640d 0.92 -> 1.15-1.21 fps, pixels same; card read-back under one-shadow 2,160 rows, 0 differed. Whether Doom 95's 640x400 is doubled rows: under X49.
- [x] **X49 Doom 95 (12-02)** - 640x400x8 listed (`8f5132f`); 320x200 on the VGA half: bed full screen, card with sound, speed as before (owner). Letterbox look moved to the X45 card trip. -> docs/directdraw_modex_vga_half_2026_11_21.md
- [x] **X1 sub: GDI on the VGA primary (12-02)** - 320x200 screen is a DIB Engine frame buffer at A0000 (`86108ec`); probe 5000/5000 on bed and card (was 0), Mode X hashes unchanged, card bench pixels same in 36 (`card_x1g1`). -> docs/directdraw_modex_vga_half_2026_11_21.md
