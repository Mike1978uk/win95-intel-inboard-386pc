# Jemm and EMM386 on the Inboard bed (2026-12-28)

Result: JEMM386 and JEMMEX v5.87 load in the emulated 5160 + Inboard 386/PC, after
`INBRDPC.SYS`, and `JLOAD QPIEMU.DLL` loads. A DOS program traps ports 388h/389h through
QPIEMU and passes the AdLib presence test with values it supplies. Windows 95 did not
reach the desktop in two boots with JEMM386 in `CONFIG.SYS`.

Windows' own `EMM386.EXE` also runs, traps the same ports through `INT 2Fh AX=4A15h`, and
Windows 95 reaches the desktop with it. The CPU set-up tool (CTCHIP) fails under EMM386.
Sound and the real machine were not tested.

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

## Port trapping (bed, `JEMM386.EXE NOEMS X=C000-DFFF`)

Test program `tools/jemmtrap/jemmtrap.asm` (build line in its header), copied to
`C:\JEMM\JEMMTRAP.COM`. QPI calls and callback registers taken from Jemm's
[QPIEMU.ASM](https://github.com/Baron-von-Riedesel/Jemm/blob/master/JLM/QPIEMU/QPIEMU.ASM)
and `Test/TESTQPI.ASM` (copies in `references/jemm/src/`). Screenshot `f_trap.png`.

| Test | Seen |
|---|---|
| Run before `JLOAD QPIEMU.DLL` | `QPI not available (QPIEMU not loaded)` |
| QPI version | `0703` |
| 1000 writes, 1000 reads of 388h, trapped | reads 1000, writes 1000, value read `5Ah` (supplied by the program) |
| Same, trap removed | reads 0, writes 0, value read `00h` |
| AdLib presence test, no trap (bed's SB Pro) | s1=00 s2=C0 FOUND |
| AdLib presence test, trap returns 00h then C0h | s1=00 s2=C0 FOUND |
| AdLib presence test, trap returns 00h then 00h | s1=00 s2=00 NOT FOUND |
| 10,000 `IN` 388h, untrapped | 32753 PIT ticks, 27450 us, 2.74 us each |
| 10,000 `IN` 388h, trapped | 527148 ticks, 441802 us, 44.18 us each; handler counted 10000 |

PIT channel 0 in mode 2 while timing, mode 3 restored (technique 161). These are emulator
times, not the 5160's. The bed misprices port I/O (bed `OUT` about 1 us, card 7.64 us), so
neither figure nor their ratio carries over. No sound was made or captured.

## Windows 95 with JEMM386 loaded

`[JEMM]` = `JEMM386.EXE NOEMS X=C000-DFFF`; `AUTOEXEC.BAT` then takes its FULL branch.

| Boot | Seen |
|---|---|
| Control: same image, no Jemm (first boot of the first session) | Desktop, 800x600, clock dialog (`boot2.png`) |
| Try 1, startup menu "1. Normal" | `It's now safe to turn off your computer.` by 125 s emulated, no desktop (`g_win_125.png`) |
| Try 2, fresh image copy, "2. Logged" | The same screen by 75 s emulated (`g2_a.png`). `g2_BOOTLOG.TXT`: `LoadFailed = C:\JEMM\JEMM386.EXE`; ends at static VxD loading (`LoadFailed = EBIOS`) |

The BOOTLOG line was not explained: whether Jemm was resident in that boot is not known.
The DOS boots showed `Jemm386 loaded` and a working status report, but none of them was a
logged boot. No banner was captured in either Windows try.

A boot between the tries is not counted: the menu key did not register, the default became
Safe mode (no `CONFIG.SYS` drivers, so no `INBRDPC.SYS`) and HIMEM stopped with no extended
memory.

The try 2 bed window was closed by the owner at the shutdown screen.

## EMM386 instead of Jemm

`[EMM]` (entry 6): `DEVICE=C:\WINDOWS\EMM386.EXE NOEMS X=C000-DFFF`, after `INBRDPC.SYS`
and `HIMEM.SYS`, same `AUTOEXEC.BAT`, fresh image copy. It did not halt, so the `X=A000-FFFF`
and `RAM` variants were not run. The August halt (`error #04 ... 0128:009B`) did not occur.

Test program `tools/jemmtrap/emmtrap.asm` (build line in its header). Interface from
[Ralf Brown's list](https://mirror.cs.msu.ru/oldlinux.org/Linux.old/docs/interrupts/int-html/rb-4852.htm)
and [SoftMPU](https://github.com/bjt42/softmpu) `SRC/RESIDENT.ASM`, `PORTHAND.ASM` (copies in
`references/softmpu_src/`, GPL-2; no code copied). The interface has no uninstall call, so
the program stays resident; "trap removed" is the handler returning carry set.

`MEM /C`: EMM386 4K, conventional free 614K, upper 29K free, no EMS (`h_emm_memc.png`).

| Test | Seen (`h_emm_trap.png`) | Jemm, for comparison |
|---|---|---|
| Before install | reads 0, writes 0, value `00h` | |
| 1000 writes, 1000 reads of 388h | reads 1000, writes 1000, value `5Ah` | same |
| `ECX` in the handler | `0` on IN, `4` on OUT | |
| Handler declines | reads 0, writes 0, value `00h` | same |
| AdLib test, no trap | FOUND | FOUND |
| AdLib test, trap 00h then C0h / 00h then 00h | FOUND / NOT FOUND | same |
| 10,000 `IN`, untrapped | 2.74 us each | 2.74 |
| 10,000 `IN`, trapped | 329092 ticks, 27.58 us each | 44.18 |

Emulator times only. The EMM386 figure was taken with CTCHIP's CPU settings not applied
(below), the Jemm figure with them applied, so the two are not like for like.

| Windows 95 with the `[EMM]` entry | Seen |
|---|---|
| Try 1, "2. Logged" | Desktop, 800x600, clock dialog, by 150 s emulated (`i_emm_win_2.png`). `i_emm_BOOTLOG.TXT`: `LoadSuccess = C:\WINDOWS\EMM386.EXE` |

One try was enough. Port trapping inside Windows or a DOS box was not tested.

## CPU set-up (CTCHIP) under each

`AUTOEXEC.BAT` runs `C:\CTCHIP\CPUSET.BAT`; `CPUSHOW.BAT` reads the registers back.

| Memory manager | CPUSET at boot | CPUSHOW |
|---|---|---|
| none (`HIMEM.SYS` only) | 1000h byte 0 = `92`, `ok` (`boot1.png`) | not run |
| `JEMM386 NOEMS X=C000-DFFF` | `92`, `ok` (`j_jemm_ctchip.png`) | byte 0 = `92`, internal cache enabled (`j_jemm_cpushow.png`) |
| `EMM386 NOEMS X=C000-DFFF` | `00`, `Unknown Opcode Error aufgetreten, ctchipz abgebrochen` (`k_emm_ctchip.png`) | no error, but 1000h reads `00`, internal cache "disabled" (`k_emm_cpushow3.png`) |

Likely reason, not checked: under EMM386 DOS programs run in V86 mode and it does not
carry out CTCHIP's register writes; Jemm's Readme section 4.2 says Jemm emulates these
opcodes. The `00` read-back is probably the real contents: with the registers set before EMM386
loads, CPUSHOW reads them correctly (`../2026-12-28_blcpu_bed/`).

The bed cannot show what the missing settings cost in speed.

## Before a card run

- ROMs in this bed: video at C000, XT-CF at D800. The real machine also has the floppy
  ROM at D0000, inside the range default Jemm used as UMB here. Jemm may detect it; not
  tested. `X=C000-DFFF` excludes all three.
- `vm_jemm/card.img` is a fresh copy plus `C:\JEMM`; `[JEMM]` and `[EMM]` both use
  `NOEMS X=C000-DFFF`.
- With EMM386 the CPU set-up does not happen. On the card that needs solving first.

## Next step

EMM386 is the route that boots Windows. Two open points before the card: apply the CPU
settings with EMM386 loaded, and test whether a trap still works once Windows is up. For
Jemm, why Windows stops is still unknown.
