# Fewer bus crossings: how wide each disk driver moves its data

On the 5160 a transfer costs, per byte: 2.750 us in bytes, 1.916 in words, 1.491 in dwords ([measured](captures/2026-12-20_iochrdy/README.md)). The Inboard's own wait is paid once
per instruction, whatever its width. Needs a 386: the drivers for 8088 machines stay as they are unless they check the processor.

| Driver | Moves now | Could it be wider |
|---|---|---|
| `T130X.MPD`, `T130ASPI.SYS` (T130B, ports) | words, at `base+4` and `+5` | **done 12-31**, both ways, versions 9 and 4: DOS 445 to 581 KB/s read, 434 to 559 written; Windows reads 250-390 to 281-448 ([test](captures/2026-12-31_lost_byte/README.md)) |
| `N53CX.MPD` (Rancho, Longshine, Corel) | bytes (`ScsiPortReadRegisterBufferUchar`) | **done 12-31**, dwords, version 2: 64 KB reads 1486-1647 to 1789-1883 KB/s in 86Box ([test](captures/2026-12-31_wide_dos_cards/README.md)). No real card yet |
| `N53CASPI.SYS` (same cards, DOS) | words | **done 12-31**, dwords on a 386, version 2: 3951 to 4072 KB/s in 86Box. No real card yet |
| `TMCX.MPD` (Future Domain, Seagate) | dwords | done |
| `TMCASPI.SYS` (same cards, DOS) | words | **done 12-31**, dwords on a 386, version 5: 1948 to 1990 KB/s in 86Box, which does not charge for the bus ([test](captures/2026-12-31_wide_dos_cards/README.md)). No real card yet |
| `WD33X.MPD`, `WD33ASPI.SYS` (WD33C93) | bytes from the chip's one data port, words where the card has them | no: on the WDATXT-FASST the next port is the status register, on the 3Plus a wider access runs past the data port (read from the code, 12-31) |
| `XTIDEMP.MPD` (XT-CF, stride 2) | words | no: `base+2` is the error register |
| `XTIDEMP.MPD` (stride 1) | bytes | no: `base+1` is the error register |

All done that can be. Left: 86Box's T130B lacks `+6` and `+7`; ours has them, to be offered.
