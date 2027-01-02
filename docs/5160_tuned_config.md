# The 5160's tuned configuration

What the real machine's CF carries, read from the card in the host reader on 2026-10-11, and why. The boot disk
and display versions come from the `dist/` READMEs; the card was not re-read for them. Update
this page in the commit that changes the card. The hardware itself is in
`docs/5160_checklist_2026_09_29.md`; downloads in `FIXES.md`.

| Area | Setting on the card | Evidence | Status | Undo |
|---|---|---|---|---|
| CPU | Blue Lightning 2x, L1 on, 1-16 MB cacheable, XTOUT clear: since 12-28 `C:\BLCPU\BLCPU.SYS` in `CONFIG.SYS`, `[common]` after HIMEM, for every menu entry (`tools/blcpu/README.md`). Before: `C:\CTCHIP\CPUSET.BAT` from `AUTOEXEC.BAT`; to go back, copy `C:\BLCPU\CONFIG.OLD` to `CONFIG.SYS` and `CONFIG.WIN`, `AUTOEXEC.OLD` to `AUTOEXEC.BAT`; `C:\CTCHIP\CPUCHK.COM` checks it by hand (taken out of `CPUSET.BAT` 11-20, owner) | `what_worked_and_what_didnt.md`, #40 | confirmed | `C:\CTCHIP\CPUOFF.BAT`. Never set SNP (`1000h:0` bit 3): hangs the 5160 |
| DRAM refresh | divisor 64: `C:\REFR64.COM` in `AUTOEXEC.BAT` | 3-6% faster bus; VGA dword writes 1.98 -> 1.86 us/B; RSOAK2 clean boot 0 errors; floppy format and compare OK (10-11) | confirmed | `C:\REFR18.COM` |
| Boot disk | `XTIDEMP.MPD` version 10, `317B6481`, on the card since 2027-01-02 (same code as `D8E73FF5` before it) (`dist/xtide_mpd/README.md`): Hi-Speed cards, no change here; old one in `C:\WINDOWS\TEMP\XTIDEMP.BAK`. `AUTOEXEC.BAT` puts that back after a start that never reached the desktop, when `C:\WINDOWS\TEMP\XTTRY.1` was made before it. Before it, `5FB86F81`: refused commands answered; before that, `DE0AF89A`: 64 KB requests; before that, `9C64B4D1` (was `A3F3EEAD`): waits scaled to the measured 100 ns loop, 26 us polls, 100 us first read wait (`2e17fc5`), CDB length / `PORT=` / stride-2 latch checks, FLUSH CACHE at shutdown when the drive reports it | boot 389: XTSECT unchanged, read-back identical | kept 11-14; in `dist/` 11-15 (code hash `5a4a529f` = `2e17fc5` rebuilt into `build\` with the flags above) | `XTIDEMP.B84` in `C:\V9XREMOTE\STAGE` via `WININIT.INI`, 8.3 paths only (copy to `C:` root first) |
| Timer tick | `MinTimeSlice=54` in `SYSTEM.INI [386Enh]` (55 ms tick) | idle CPU +6%, during a big copy +60% (`captures/2026-10-10_timer/`) | confirmed: a 36 MB copy 0.7% faster (CPYTIME 10-11); DOS boxes and serial unchecked | `SYSTEM.BSR` over `SYSTEM.INI` |
| SCSI card | `T130X.MPD` version 11, md5 `0663fffd` (01-02): 64 KB disk requests, files to the BlueSCSI in blocks, network gets a turn, long messages read whole | large reads 285 -> 410 KB/s (`captures/2026-12-23_t130x_large_requests/`); 1 MB to the BlueSCSI 98 -> 11 s (`captures/2026-12-24_dock_sound_4k/`) | confirmed | `C:\WINDOWS\TEMP\T130X.OLD` over it in `IOSUBSYS`, from DOS |
| Disk cache | `[vcache]` 128-256 KB; 512-1024 tried 12-23 | no faster in Explorer | confirmed | - |
| Default sound | Sound Blaster; the dock device plays on the speakers (`SoundOut=1`) | owner's choice, 12-23 | set | tray, Sound |
| SCSI DMA | `SCSIPORT.PDR` `3f85fa2b`, buffer below 1 MB | boots; no SCSI DMA test yet | loaded, unproven | `C:\SCSIPORT.ORG` from DOS |
| Floppy DMA | `HSFLOP.PDR` `8e695d00` | 09-09: 121 KB written twice, three compares clean (`FIXES.md`) | confirmed on one disk; changing disks not tested (#18) | `HSFLOP_stock.PDR` |
| Paging | **REMOVED 2026-11-22** (`;`-commented in `SYSTEM.INI`, backup `SYSTEM.BSR`): Doom 95 + sound hung 6/6 with it, played without; retired. Was: `SWAPCOMP.VXD` = `SWAPZF7` `188AFAA0` (was `SWAPZFN` `99B7BD5B`), 32 MB fixed swap on C:; pages up to 7 sectors stored compressed, 4-bit SlotTab, locked object three pages (84 bytes spare) | boot 394 checksum build: ChecksumErrors 0; raw reads 25 % -> 4.8 % (`captures/2026-11-14_swap7_card/`) | kept 11-14; fresh-boot A/B 11-15 equal time, 72 % fewer raw reads; in `dist/` 11-15 | `C:\SWAPCOMP.B85` (`SWAPZFN`) over `C:\SWAPCOMP.VXD` via `WININIT.INI` |
| Display | `M8X65.DRV`, on the card since 2027-01-02 (`dist/mach8/README.md`; MD5 `470EC52F`, `6a8d92c5`; back: `regedit /s C:\V9XREMOTE\REG\M8X64.REG`; before it `M8X64.DRV`, `M8X61.DRV` from 12-31, `m8x52.drv`, then `M8X59.DRV` from 12-20; `M8X60.DRV` is on the disk but was never loaded) + `M8DD32.DLL` (`69DB1657`); fallback `m8regs.drv` (12-03 morning's M8EDGE + the ESI/EDI fix that ended the Explorer fault); 800x600x16, painted background: `SYSTEM.INI` `[display] bgpaint=1`, desktop colour RGB 255 0 255, no wallpaper file; `M8FINE.EXE` in the StartUp group refines still areas with the fine dither; `C:\M8D3D.INI` `[feed] on=1`, `[diag] trace=1` | card bench `card_x521` 0.975x vs `card_x45i_1,2`, pixels same in 36/36 (12-03) | Explorer works on the ESI/EDI fix (owner, 12-03) | `regedit /s C:\V9XREMOTE\REG\M8SEG.REG`, `SYSTEM.INI` from `C:\WINDOWS\SYSTEM.X41`, desktop colour back |
| Memory | `SHADRAM.VXD`, 112 KB of spare shadow RAM | `FIXES.md` | confirmed | remove the `SYSTEM.INI` line |
| Keyboard | one input locale, the one where the XT keyboard's `\` works; the other removed (Control Panel > Keyboard > Language), so `INTERNAT.EXE` and its hook no longer load (owner, 11-26) | the taskbar language box is gone | done 11-26 (owner) | add the locale back on the same tab |
| Remote agent | V9x Remote Agent 0.21.0, our build `lighter-card1` (114,176 bytes), since 2027-01-02; back: `V9XAGNT.SAV`, `V9XSHOT.SAV` in `C:\V9XREMOTE` ([record](captures/2027-01-02_lighter_v9x_agent/README.md)) | smaller, a time limit for hung starts, screenshots in strips | confirmed | - |
| Boot | `WAIT86.COM`, `IVT68FIX.COM` (last before Windows), boot menu FULL/LEAN/OFFLINE/SAFE, DOSNET (DOS agent), MWEB (12-21: DOS with the DaynaPORT packet driver and no agent, for MicroWeb; picked by hand, default stays LEAN; EXIT restarts; backups `C:\CONFIG.MWB`, `C:\AUTOEXEC.MWB`) | required, not tuning | confirmed | - |

Tried on this card and dropped: the 28800's zero-wait-state bits (no change, 10-10); clock above 2x (3x fails).

Next measurements that could change this page: DOS boxes and serial at the 55 ms tick (worklist T2).

## Iomega Jaz 2 GB (SCSI)

- Seen 2026-10-21 as ASPI target 2:5, `iomega jaz 2GB`, firmware `E.17`, SCSI ID 5 (`captures/2026-10-21_scsicache/SCSICACH.TXT`). ASPI adapter 2 of 3 carried the six other SCSI devices; adapters 0 and 1 are the XT-IDE and the LS-120, so adapter 2 is the T130B by elimination (no doc says so outright).
- Mode page 8: write cache on, read cache on, host-visible, nothing to switch on (#31, `captures/2026-10-21_scsicache/README.md`).
- ID 5 is now the BlueSCSI (#50), so the Jaz is on another ID. Its current ID is not recorded in any doc.
- Not recorded: Jaz transfer rate on the T130B, driver, drive letter.
