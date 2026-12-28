# Mach32 fitting day

Swapping the ATI Graphics Ultra (Mach8) for the ATI Graphics Ultra+ (Mach32, 102-19310-42) in the 5160. Collated from the repo at the desk; nothing here has run on this card. Background: [mach32_groundwork_2026_12_26.md](mach32_groundwork_2026_12_26.md).

**Do not start Windows on the Mach32 with our Mach8 driver selected.** It writes 0Ah to 7AEEh, which on a Mach32 selects 4 bits a pixel (`docs/draft_simon_2026_12_24.md`).

## 1. Before the day (Mach8 still fitted)

Back up to `C:\M8BACK\`, then copy off the machine. A full CF image in the host reader is the safest copy.

| What | Where (source) |
|---|---|
| Our driver (card's name `M8X60.DRV`), `M8DD32.DLL`, fallback `m8regs.drv` | `C:\WINDOWS\SYSTEM` (`docs/5160_tuned_config.md`) |
| `M8FINE.VXD`, `M8FINE.EXE`, `M8D3D.INI` | `SYSTEM`, the StartUp group, `C:\` (`dist/mach8/README.md`) |
| ATI's `ati.vxd`, `atim8.drv`: the Mach32 install replaces `ati.vxd` | `C:\WINDOWS\SYSTEM` (`DXATI.INF [ATI32.Copy]`) |
| `SYSTEM.INI` (`[display] bgpaint=1`), `WIN.INI` | `C:\WINDOWS` (`docs/5160_tuned_config.md`) |
| `SYSTEM.DAT`, `USER.DAT` | `C:\WINDOWS` |

Registry keys our driver uses (`dist/mach8/M8DISP.REG`), covered by the two `.DAT` files: `HKLM\System\CurrentControlSet\Services\Class\Display\0000` (`DEFAULT` "drv", `MODES\16`, `INFO`), and the magenta desktop colour in the current user's settings (`BGPAINT.REG`).

Have ready:
- `tools/m32day1/M32DAY1.EXE` in `C:\TEMP` (not the CF root). Rebuilt 12-27 and **not run since**: run it in the `vm_mach32` bed first.
- `references/mach32_ultra_plus/win95_dx_from_ati_cd524/` on the CF, e.g. `C:\M32\DX`, plus `atim8.drv` and `supervga.drv` copied into it from `C:\WINDOWS\SYSTEM` (the INF copies both; the folder lacks them).
- The same way, `win95_rtm_from_local_cabs/` (fallback) and `dos_utils_2.60/unz/m32utl/` (`INSTALL.EXE`).

Baselines on the Mach8, in this order:

| Run | Program | Output |
|---|---|---|
| DOS | `M32DAY1 M8DAY1.TXT` from `C:\TEMP` (VGA window only on a Mach8) | `C:\TEMP\M8DAY1.TXT` |
| DOS | `DEBUG`, `d c000:0 l4`, `q` | note the bytes (`docs/5160_checklist_2026_09_29.md`) |
| Windows, settle first | `C:\M8IDLE.EXE 10 10 600` (`tools/m8probe`) | |
| GDI, 36 tests | `C:\M8BENCH.EXE <label>` (`tools/m8bench`) | `C:\M8BENCH.TXT` |
| DirectDraw | `M8DDB <label>`, `M8DDB fs16 <label>`, `M8DDB modex <label>` (`tools/m8ddbench`) | `C:\M8DDB.TXT` |

Run M8BENCH and M8DDB at 800x600, both 8 and 16 bit, on our driver and once on ATI's `atim8.drv` (`dist/mach8/ATIM8.REG`, then `M8DISP.REG` to return). Label by card, driver and depth. Fetch every file.

## 2. Jumpers, settings, clashes

- **No width jumper.** The card senses an 8-bit slot (`mach32_groundwork_2026_12_26.md`; ATI's `INSTALL.HLP`).
- **JU11 has a cap: take it off.** On the EISA version it routes the video interrupt to IRQ 2, 3, 5 or 10 (`!ATI4400.CFG`). Positions on this ISA board are **unknown**. Photograph it first.
- Bus mouse: leave disabled (factory default; owner undecided).

| Card | I/O | IRQ / DMA | Memory |
|---|---|---|---|
| Mach32 | 3B0-3DF, 1CE-1CF, x2E8-x2EF and xxEE families | none with JU11 off | A0000-AFFFF, B8000-BFFFF, ROM C0000 (`msdisp.inf [VGA.LogConfig]`) |
| Mach32 mouse, if ever enabled | 23C or 238 | 2, 3, 4 or 5 | - |
| XT-CF | 300-31F | none recorded | XUB at D8000 |
| 3C509B | 320 | 9 (=2) | boot-ROM socket D0000 holds the floppy BIOS |
| T130B | 340 | 3 | unknown |
| Sound Blaster Pro | 220 | 5 / DMA 1 | - |
| Parallel card (LS-120) | 378 | 7 / DMA 3 | - |
| Floppy + COM1 card | 3F8 (COM1) | COM1 4 | SmartWatch ROM, address unknown |

Sources: `reference_5160_hardware_config.md` (memory note), `5160_checklist_2026_09_29.md`, `references/mach32_ultra_plus/SOURCES.md`.

- No I/O or memory clash is recorded. 2E8 is also the usual COM4 address; only COM1 is fitted.
- The mouse has no free IRQ unless COM1 goes unused (IRQ 4) (`mach32_groundwork_2026_12_26.md`).
- ROM size: both dumps in `card_bios/` start `55 AA 40` (32 KB, to C7FFF). Each is two 32 KB chips; whether anything answers above C7FFF is **unknown**.

## 3. First power-on (DOS only)

1. Before the swap, do section 4 step 1. Power off. Swap cards.
2. Watch: a picture at POST, the video ROM sign-on, no new beeps, floppy and network still present.
3. At startup press F8, "Command prompt only" (`dist/mach8/README.md`). **Not F5: it skips `INBRDPC.SYS`.**
4. Run:

```
CD \TEMP
M32DAY1 M32DAY1.TXT
DEBUG
d c000:0 l4
q
MEM /C /P
```

Expect: "Mach32", `ISA_16_ENA 0` (running 8-bit), 2048 KB (`tools/m32day1/M32DAY1.C`). Save `M32DAY1.TXT` and a photo of the screen. A hung test or "engine not idle" is a result: photograph it.

5. Run ATI's `INSTALL.EXE`: set the monitor, **Bus I/O 8 bits**, **memory aperture disabled**, mouse disabled. It writes the card's EEPROM, so note the values found before changing them. ATI's hint for VGA memory on a 2 MB card is 512K (`INSTALL.HLP`). Run `M32DAY1 M32DAY2.TXT` again after it.

## 4. Windows

1. **While the Mach8 is still in:** remove `M8FINE.EXE` from StartUp, delete `bgpaint=1`, set the desktop colour away from magenta, then Display Properties, Settings, Change Display Type, choose **Standard Display Adapter (VGA)**. Shut down there.
2. After section 3, start Windows. It should come up at 640x480, 16 colours. Decline any offered ATI driver. Check Performance (no compatibility mode), network, sound.
3. Change Display Type, Have Disk, `C:\M32\DX`, `DXATI.INF`, entry **"ATI Graphics Ultra Pro (mach32)"** (`*PNP090A`, section `[ATI32]`; the Ultra+ is not named). It copies `atim32.drv`, `atim32.dll`, `ati.vxd`, `atim8.drv`, `supervga.drv`. Start at 256 colours 640x480, then 800x600, then High Color.
4. Fallback: `win95_rtm_from_local_cabs`, `msdisp.inf`, section `[ATI32]` (no `atim32.dll`). The OSR2 set (`win95_osr2_from_local_cabs`) has no INF of its own.
5. Run `M8IDLE`, `M8BENCH` and `M8DDB` as in section 1.

Known problems:
- The RTM `atim32.drv`, installed through Have Disk, runs in the bed at 640x480 and 800x600, 8 and 16 bit. Swapping only the driver file falls back to `vga.drv` (`docs/captures/2026-12-28_mach32_bed/README.md`).
- The RTM install asks for `atim8.drv` (in `C:\WINDOWS\SYSTEM`) and `supervga.drv` (Windows 95 cabs).
- The DirectX (1997) driver has not been tried at all. Simon's PC runs an `atim32.drv` (version not recorded, `docs/draft_simon_2026_12_24.md`).
- The painted background and our DirectDraw/Direct3D are part of the Mach8 driver; both are gone on the Mach32.

## 5. Back to the Mach8 (no network needed)

1. Power off, refit the Mach8.
2. F8, "Command prompt only", then:

```
CD \WINDOWS
ATTRIB -R -H -S SYSTEM.DAT
ATTRIB -R -H -S USER.DAT
COPY /Y C:\M8BACK\SYSTEM.DAT
COPY /Y C:\M8BACK\USER.DAT
COPY /Y C:\M8BACK\SYSTEM.INI
COPY /Y C:\M8BACK\WIN.INI
COPY /Y C:\M8BACK\ATI.VXD SYSTEM
COPY /Y C:\M8BACK\ATIM8.DRV SYSTEM
COPY /Y C:\M8BACK\M8X60.DRV SYSTEM
COPY /Y C:\M8BACK\M8DD32.DLL SYSTEM
```

3. Restart. Check: 800x600 High Color, painted desktop, `M8FINE` running.

The `.DAT` copies undo every other change made since the backup. If `C:\M8BACK` is unusable, write the CF image back in the host reader. Last resort: `REGEDIT C:\ATIM8.REG` for ATI's Mach8 driver (`dist/mach8/README.md`).

## 6. Wallpaper text

There is no wallpaper file: the Mach8 driver paints it (`features/wallpaper.md`), so **it disappears with the Mach8**. On the Mach32 the choice is a normal BMP (about 2.3 MB of RAM), a small tile with no text (`make_tile.py`), or later a Mach32 driver that paints.

The subtitle reads `Windows 95 on an IBM 5160  -  Inboard 386/PC  -  ATI Mach8`. For the Mach32, `ATI Mach8` becomes `ATI Mach32`, in:

| File | Line | Used for |
|---|---|---|
| `tools/wallpaper/make_wallpaper.py` | 23, `SUB` | the BMP (`DXTWALL.BMP`): the one that matters on fitting day |
| `tools/wallpaper/pentagrid.py` | 36, `LOGO_SUB` | the painted text, compiled into `drivers/mach8_display/src/bglogo.h` |

No edit is needed to make a BMP; give the text on the command line (`tools/wallpaper/README.md`):

```
python tools/wallpaper/make_wallpaper.py <outdir> "DirectXT" "Windows 95 on an IBM 5160  -  Inboard 386/PC  -  ATI Mach32"
```

Leave `bglogo.h` as it is while the Mach8 driver is the only one that paints.

## 7. Open questions

| Question | Cheapest way to settle |
|---|---|
| JU11 positions, and is off safe | look at the silkscreen with the card in hand; `TEST.EXE` mentions an IRQ jumper |
| Does `atim32.drv` run at all on an 8-bit bus here | bed: pick the Mach32 in Display Properties, then run `INSTALL.EXE` |
| Does the fixed `M32DAY1` run | one bed run |
| Does F8 "Command prompt only" load `INBRDPC.SYS` with the boot menu | try it once on the Mach8, `MEM /C /P` |
| Which Windows 95 `ati.vxd` and `atim8.drv` the card holds | `DIR` sizes before the backup |
| Which of the three driver sets to keep | DirectX first; `M8DDB` on whichever loads |
| Anything above C7FFF | `DEBUG`, `d c800:0` with the card in |
| EEPROM monitor settings left by the seller | read them in `INSTALL.EXE` before changing |
| Background | settled (owner, 12-28): painted as on the Mach8, text "ATI Mach32", least RAM: by the any-card program on the work list (not written yet); until then a plain colour or small tile |
| Bus mouse | owner's call; not on fitting day |
