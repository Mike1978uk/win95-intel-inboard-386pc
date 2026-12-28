# Jemm on the Inboard bed, plain DOS (2026-12-28)

Result: JEMM386 and JEMMEX v5.87 load in the emulated 5160 + Inboard 386/PC, after
`INBRDPC.SYS`, and `JLOAD QPIEMU.DLL` loads. Port trapping itself, sound, Windows with
Jemm loaded and the real machine were not tested.

## Versions

- Jemm v5.87 binaries, `JemmB_v587.zip`, sha256
  `2584e43d02b5ebfaecd1ecd734a8b79ebef37b7df54e211190aa29e6b469f073`,
  https://github.com/Baron-von-Riedesel/Jemm/releases/tag/v5.87 (copy in `references/jemm/`).
- Licence: JEMM386/JEMMEX partly Artistic License (`Artistic.txt`); QPIEMU public domain.
- [VSBHDA README](https://github.com/Baron-von-Riedesel/VSBHDA) and
  [SBEMU README](https://github.com/crazii/SBEMU) name Jemm with no version number;
  SBEMU asks for `QPIEMU.DLL` for real-mode games.
- 86Box: `86box_auto/build_gdb/src/86Box.exe` (built 2026-12-27 16:44, tree HEAD
  `859e888d5`, which is a few minutes newer than the exe).
- Bed `vm_jemm`: copy of `vm_5160_now/default`, plus SLiRP forward 9872 to 9869.
  Guest Windows 95 4.00.950, `HIMEM.SYS` 3.95.

## Boot

The image has no DOS-only menu entry, so each case used Windows startup menu
"6. Command prompt only", then a CONFIG.SYS entry. `[JEMM]` is the one added entry
(5 on the menu). `[common]`: `INBRDPC.SYS NODIAGS NOPAUSE`, then `HIMEM.SYS`, then the
entry's line. `AUTOEXEC.BAT` unchanged.

## Cases

One boot each gave the results. Extra boots only captured the load banner. No hang,
no crash.

| Case | CONFIG.SYS | Seen |
|---|---|---|
| a, no Jemm (LEAN) | HIMEM only | `MEM`: conventional 640K, 589K free; upper 0K; `Extended (XMS) 0K ? 0K`. `MEMSTAT`: `Int 15h, ah=88h, extended memory: 0 kB`, E801h and E820h failed. `XMSSTAT`: XMS 3.0, driver 3.95, 4284 kB free, `no UMB handler installed` |
| b, default | `JEMM386.EXE` | Loads. `EMS is On ... Page Frame at e000.` `VCPI is On`, `DMA buffer at 00120000, size 64 kB.` `A20 emulation is On.` UMB `c808-d7ff`, `da00-dfff`. Conventional free 619K, upper 58K free, EMS 4048K free |
| c | `JEMM386.EXE NOEMS X=C000-DFFF` | Loads. `EMS is Off.` `VCPI is On` UMB `e008-efff`. Conventional free 619K, upper 34K free |
| d, on b and c | `MEM /C`, `JEMM386`, `CPUSTAT`, `JLOAD QPIEMU.DLL` | `CPUSTAT`: `PE=1); V86-mode`. `JLoad: 'c:\jemm\qpiemu.dll' loaded successfully.` `JEMM386` still reports installed after the load (b) |
| e | `JEMMEX.EXE`, HIMEM moved out of `[common]` into the other entries | Loads. EMS On, frame `e000`, UMB `c82c-d7ff`, `da00-dfff`. Conventional free 620K, upper 70K free. XMS 3.0, driver 3.82, 4048 kB free. QPIEMU loads |

Banners: b and c showed `Jemm386 v5.87 [11/08/26]`,
`System memory found at f000-ffff, region might be in use`, `Jemm386 loaded`.
For e only the first line, `JemmEx v5.87 [11/08/26]`, was captured.

No JDEBUG in the binary package, so it was not tried.

## Before a card run

- ROMs in this bed: video at C000, XT-CF at D800. The real machine also has the floppy
  ROM at D0000, inside the range default Jemm used as UMB here. Jemm may detect it; not
  tested. `X=C000-DFFF` excludes all three.
- `vm_jemm/CONFIG.SYS` in the image is left at case b (`[JEMM]` = `JEMM386.EXE`).

## Next step

In the bed: a DOS program that traps a port through QPIEMU (SBEMU or VSBHDA's real-mode
path), then Windows 95 started with Jemm loaded. The card only after that.
