# Fewer bus crossings: how wide each disk driver moves its data

On the 5160 a transfer costs, per byte: 2.750 us in bytes, 1.916 in words, 1.491 in dwords ([measured](captures/2026-12-20_iochrdy/README.md)). The Inboard's own wait is paid once
per instruction, whatever its width. Needs a 386: the drivers for 8088 machines stay as they are unless they check the processor.

| Driver | Moves now | Could it be wider |
|---|---|---|
| `T130X.MPD`, `T130ASPI.SYS` (T130B, ports) | words, at `base+4` and `+5` | **done 12-31**, both ways, versions 9 and 4: DOS 445 to 581 KB/s read, 434 to 559 written; Windows reads 250-390 to 281-448 ([test](captures/2026-12-31_lost_byte/README.md)) |
| `N53CX.MPD` (Rancho, Longshine, Corel) | **bytes** (`ScsiPortReadRegisterBufferUchar`) | yes on paper: all 128 addresses of the window are the buffer. Windows 95 exports no wider call for memory, so do it as `TMCX.MPD` does |
| `N53CASPI.SYS` (same cards, DOS) | words | dwords on a 386 |
| `TMCX.MPD` (Future Domain, Seagate) | dwords | done |
| `WD33X.MPD` (WD33C93) | bytes from the chip's one data port, words where the card has them | not looked at per card |
| `XTIDEMP.MPD` (XT-CF, stride 2) | words | no: `base+2` is the error register |
| `XTIDEMP.MPD` (stride 1) | bytes | no: `base+1` is the error register |

Order: `T130X.MPD` reads, then writes; `T130ASPI.SYS` with a processor check; then the Rancho group. 86Box's T130B needs `+6` and `+7` first, for the beds.
