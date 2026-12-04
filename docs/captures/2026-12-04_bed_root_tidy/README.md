# Bed root tidy, vm_5160_dbg, 2026-12-04

C:\ root was full (FAT16 root, upload failed with Win32 error 82).

- Entries before: 449 (DIR /A /B; long names use several slots).
- Entries after: 235, plus C:\ROOTOLD.
- Moved: 214 entries (files and folders) into C:\ROOTOLD. Nothing deleted, no name clashes.
- Test: README.md put to C:\TIDYTEST.TXT succeeded, then moved into C:\ROOTOLD.
- Real 5160 not touched. Bed not rebooted.

Undo (on the bed): `MOVE C:\ROOTOLD\* C:\` for files, `MOVE C:\ROOTOLD\<folder> C:\` for each folder.
The folder list is the MOVE section below; the run log was C:\TEMP\tidy.log.

Rule: keep if boot-critical, named in C:\CONFIG.SYS or C:\AUTOEXEC.BAT, or referenced as `C:\NAME`
in tools/, drivers/, docs/ or cloud/ (docs/captures excluded). Docs-only references were kept too,
which is why many M8*.COM/BIN stay. Unsure, kept: V9XDELAY.BAT, V9XINST, COMRADE.EXE.

## KEEP (219)

| Name | Reason |
|---|---|
| COMMAND.COM | boot/config |
| COMMAND.DOS | boot/config |
| DOS | boot/config |
| WINA20.386 | boot/config |
| CONFIG.DOS | boot/config |
| AUTOEXEC.DOS | boot/config |
| WIN95 | repo ref: docs x2 |
| patched_files | repo ref: docs x4 |
| INBRDPC.SYS | boot/config |
| NETLOG.TXT | boot/config |
| RAMBASE.BAT | repo ref: docs x2 |
| WINDOWS | boot/config |
| Program Files | boot/config |
| WIN386.SWP | boot/config |
| Temp | boot/config |
| VCTEST.TXT | repo ref: docs x2 |
| T130AB | repo ref: tools x4, docs x5 |
| PREPATCH | repo ref: tools x1 |
| IVT68FIX.COM | boot/config |
| COMR95.EXE | repo ref: docs x2 |
| COMRADE.EXE | boot/config |
| SNP.TXT | repo ref: docs x2 |
| SBPRO | repo ref: tools x2, docs x4 |
| SD120PPD | boot/config |
| TSCSI | repo ref: drivers x4, docs x65 |
| CLOCK | boot/config |
| FJMO | repo ref: docs x22 |
| GAMES | repo ref: docs x1 |
| PSP | repo ref: tools x2 |
| REVTO486.SYS | repo ref: docs x3 |
| CTCHIP | boot/config |
| UTILS | repo ref: docs x2 |
| Software_to_try | repo ref: docs x2 |
| T130 | repo ref: docs x2 |
| LS120FIX | repo ref: tools x1 |
| PORTPDR | repo ref: docs x7 |
| XTPROBE.BAS | repo ref: docs x3 |
| SNPTEST.BAT | repo ref: docs x1 |
| XTIDE | repo ref: docs x1 |
| M8GLYPH.BIN | repo ref: tools x1 |
| XTIDEMP | repo ref: tools x1, drivers x1, docs x3 |
| T130XT | repo ref: drivers x1, docs x2 |
| LS120MP | repo ref: docs x10 |
| FDTYPE | repo ref: tools x28 |
| TIMERRES.TXT | repo ref: tools x2, docs x1 |
| WINCLOSE.EXE | repo ref: tools x7, docs x1 |
| PERFLOG.EXE | repo ref: tools x5, docs x2 |
| SLEEP.EXE | repo ref: tools x7 |
| MEMMIKE.TXT | repo ref: docs x2 |
| NMICHK.TXT | repo ref: tools x3, docs x1 |
| PAGEMGR | boot/config |
| Creative_WebCam | repo ref: docs x2 |
| SWAPCMPC.VXD | repo ref: docs x2 |
| Goodtime | repo ref: tools x4 |
| PAGETIME.EXE | repo ref: tools x4 |
| PAGETIME.TXT | repo ref: tools x3, docs x1 |
| CMR95 | repo ref: docs x3 |
| PHYSPROB.COM | repo ref: docs x2 |
| CHK.BAT | repo ref: docs x1 |
| CHKDONE.TXT | repo ref: docs x1 |
| RP2.BAT | repo ref: docs x2 |
| PERFLOG.CSV | repo ref: tools x6, docs x5 |
| SHADRAM.V2 | repo ref: docs x3 |
| SHADRAM.V3 | repo ref: docs x3 |
| SHADRAM.DG3 | repo ref: docs x1 |
| NMIWATCH.VXD | repo ref: drivers x1 |
| TXTBENCH.TXT | repo ref: tools x2 |
| XTWLAT.BIN | repo ref: docs x2 |
| SHADRAM.VXD | repo ref: drivers x1, docs x14 |
| CONFIG.SYS | boot/config |
| TEST.COM | repo ref: docs x1 |
| T | repo ref: docs x1 |
| M8SEQ | repo ref: tools x2, docs x96 |
| M8EEDUMP.COM | repo ref: docs x2 |
| M8EE.BIN | repo ref: docs x2 |
| M8REGS.COM | repo ref: docs x2 |
| M8REGS.BIN | repo ref: docs x2 |
| M8SHAD.COM | repo ref: docs x2 |
| M8SHAD.BIN | repo ref: docs x2 |
| M8MONO.COM | repo ref: docs x2 |
| M8MONO.BIN | repo ref: docs x2 |
| M8SHMK.COM | repo ref: docs x2 |
| M8SHMK.BIN | repo ref: docs x2 |
| M8SHCL.COM | repo ref: docs x2 |
| M8SHCL.BIN | repo ref: docs x2 |
| M8SHC2.COM | repo ref: docs x2 |
| M8SHC2.BIN | repo ref: docs x2 |
| M8SHRL.COM | repo ref: docs x2 |
| M8SHRL.BIN | repo ref: docs x2 |
| M8SHR2.COM | repo ref: docs x2 |
| M8SHR2.BIN | repo ref: docs x2 |
| M8RECT.COM | repo ref: docs x2 |
| M8RECT.DAT | repo ref: docs x2 |
| M8RECT.BIN | repo ref: docs x2 |
| M8LEND.COM | repo ref: docs x2 |
| M8CONF.DAT | repo ref: docs x2 |
| M8CONF.BIN | repo ref: docs x3 |
| M8CONF.COM | repo ref: docs x2 |
| M8LEND.BIN | repo ref: docs x2 |
| M8LOPT.COM | repo ref: docs x2 |
| M8LOPT.BIN | repo ref: docs x2 |
| M8WRAP.COM | repo ref: docs x2 |
| M8WRAP.BIN | repo ref: docs x2 |
| M8BANK.COM | repo ref: docs x2 |
| M8BANK.BIN | repo ref: docs x2 |
| M8BUS.SCR | repo ref: docs x2 |
| M8BUS.OUT | repo ref: docs x2 |
| RFSH.SCR | repo ref: docs x2 |
| RFSH.OUT | repo ref: docs x2 |
| M8CMP8.COM | repo ref: docs x2 |
| M8CMP8.BIN | repo ref: docs x2 |
| RSOAKQ.COM | repo ref: docs x1 |
| RSOAKQ.BIN | repo ref: docs x1 |
| RSOAK2Q.COM | repo ref: docs x1 |
| RSOAK2.BIN | repo ref: docs x2 |
| RSOAK2.COM | repo ref: docs x2 |
| M8FIFO.COM | repo ref: docs x2 |
| M8FIFO.BIN | repo ref: docs x2 |
| XTLAT.COM | repo ref: docs x2 |
| XTLAT.BIN | repo ref: docs x2 |
| REFR64.COM | boot/config |
| REFR18.COM | boot/config |
| XTWLAT.COM | repo ref: docs x2 |
| AUTOEXEC.BAT | boot/config |
| M8MIX.COM | repo ref: docs x2 |
| M8MIX.BIN | repo ref: docs x2 |
| M8TILE.COM | repo ref: docs x2 |
| M8TILE.BIN | repo ref: docs x2 |
| M8CMPA.COM | repo ref: docs x2 |
| M8CMPA.BIN | repo ref: docs x2 |
| M8PF.COM | repo ref: docs x2 |
| M8PF.BIN | repo ref: docs x2 |
| M8CMPC.COM | repo ref: docs x2 |
| M8CMPC.BIN | repo ref: docs x2 |
| M8STAT.COM | repo ref: docs x2 |
| M8STAT.BIN | repo ref: docs x2 |
| ZWS.SCR | repo ref: docs x2 |
| ZWS.OUT | repo ref: docs x2 |
| SHUTLOG.TXT | repo ref: tools x8, drivers x6, docs x3 |
| WRDST | repo ref: tools x4, drivers x5, docs x134 |
| WRXCOPY.LOG | repo ref: tools x1, drivers x1, docs x2 |
| BPCDDRV.SYS | repo ref: tools x1 |
| CDDRIVES.EXE | repo ref: tools x1 |
| T130VND | repo ref: docs x3 |
| T130AB.BAT | repo ref: tools x2, docs x2 |
| T130ONE.BAT | repo ref: docs x1 |
| WAIT86.COM | boot/config |
| XTAB.BAT | repo ref: docs x1 |
| M8UTL | repo ref: docs x3 |
| M8VGA | repo ref: docs x8 |
| ATIM8.REG | repo ref: drivers x1, docs x5 |
| M8DISP.REG | repo ref: docs x4 |
| M8BENCH.TXT | repo ref: tools x4, docs x5 |
| M8BENCH.EXE | repo ref: tools x1, docs x7 |
| V9XINST | boot/config |
| V9XREMOTE | boot/config |
| M8IDLE.EXE | repo ref: tools x18, docs x2 |
| RES1024.REG | repo ref: docs x1 |
| RES800.REG | repo ref: docs x1 |
| DX7A_EN.EXE | repo ref: docs x1 |
| SCRGRAB.BMP | repo ref: tools x2, docs x4 |
| FB16CHK.EXE | repo ref: tools x5, docs x2 |
| SCRGRAB.EXE | repo ref: docs x2 |
| M8DDB.TXT | repo ref: tools x6, docs x4 |
| M8FB16.REG | repo ref: docs x1 |
| M8DDB.EXE | repo ref: tools x3, docs x4 |
| M8SPAN.EXE | repo ref: docs x2 |
| M8CUBE.EXE | repo ref: tools x1, docs x4 |
| M8CUBE.TXT | repo ref: tools x5, docs x2 |
| FB16MON.EXE | repo ref: docs x2 |
| FB16MON.TXT | repo ref: tools x2, docs x2 |
| M8P0.EXE | repo ref: tools x1, docs x3 |
| M8D3DT.EXE | repo ref: docs x1 |
| M8D3DT.TXT | repo ref: tools x2, docs x3 |
| M8D3D | repo ref: tools x3, drivers x36, docs x41 |
| M8D3DB.TXT | repo ref: tools x2, docs x2 |
| M8D3DF.TXT | repo ref: tools x5, docs x4 |
| AUTOEXEC.D3D | repo ref: docs x1 |
| FB16CHK.TXT | repo ref: tools x4, docs x2 |
| SWAPCOMP.BAK | repo ref: tools x3, docs x2 |
| SWAPCOMP.VXD | repo ref: tools x3, drivers x1, docs x9 |
| M8D3DF.EXE | repo ref: tools x5, docs x3 |
| M8CURVE.EXE | repo ref: tools x2, docs x2 |
| M8PAGE.EXE | repo ref: docs x3 |
| M8CURVE.TXT | repo ref: tools x3, docs x2 |
| M8TEX.EXE | repo ref: tools x2, docs x2 |
| M8TEX.TXT | repo ref: tools x3, docs x2 |
| XTIDEMP.BAK | repo ref: tools x1, docs x1 |
| M8CENSUS.TXT | repo ref: tools x8, docs x4 |
| D3DS | repo ref: tools x23, docs x23 |
| M8CENSUS.EXE | repo ref: tools x15, docs x3 |
| M8ENUM.TXT | repo ref: tools x2 |
| M8JOIN.TXT | repo ref: tools x2, docs x2 |
| M8D3D.INI | repo ref: tools x3, drivers x36, docs x20 |
| M8SHAPE.EXE | repo ref: tools x2, docs x2 |
| TWIST | repo ref: tools x6, docs x11 |
| M8HIGH.EXE | repo ref: tools x2, docs x2 |
| M8JOIN.EXE | repo ref: docs x2 |
| M8TRACE.TXT | repo ref: drivers x2, docs x7 |
| M8EPOCH.TXT | repo ref: tools x2, docs x2 |
| FOXBEAR | repo ref: docs x2 |
| DOOM95 | repo ref: docs x5 |
| M8EPOCH.EXE | repo ref: docs x2 |
| DBGRUN.LOG | repo ref: tools x2 |
| SBDS.REG | repo ref: drivers x1, docs x1 |
| MONSTE~1 | repo ref: docs x1 |
| DSTEST.TXT | repo ref: tools x2 |
| DSTEST.EXE | repo ref: docs x2 |
| M8MEM.TXT | repo ref: tools x2 |
| V9XDELAY.BAT | boot/config |
| M8D3DF.GRB | repo ref: tools x5, docs x4 |
| M8FINE.TXT | repo ref: tools x2 |
| SHOT.BMP | repo ref: tools x2 |
| C400PRB.TXT | repo ref: tools x2 |
| WRTEST.TXT | repo ref: tools x2 |
| RESELTST.TXT | repo ref: tools x3 |
| T130X_OFF.REG | repo ref: docs x2 |
| PRBIRQ.TXT | repo ref: tools x2 |
| DNTEST.TXT | repo ref: drivers x2 |

Hidden boot files not shown by a plain DIR (IO.SYS, MSDOS.SYS, SYSTEM.1ST and similar) were not touched.

## MOVE (215)

RLB, AUTOEXEC.MIK, CONFIG.MIK, XTCF.BIN, RAMBASE.OLD, BENCH.BAT, TRANTOR.BIN, XTIDEROM.BIN, SERGEY.BIN, WLOAD.BAT, ATI, SCSI13, SDLPT, 3C509.COM, 3CCFG.EXE, FX, MODF, PaintSP, TSCSI.SYS, WLa.TXT, LGHT486.SYS, CYRIX, T130AB1.TXT, WLb.TXT, WLOAD.ZIP, SBPROFIX, SNPDUMP.SCR, MSDOS.BAK, SHADRAM.V1, RBa1.TXT, RBa2.TXT, CONFIG.B30, DMAINV.SCR, DMAINV.BAT, CONFIG.B29, AUTOEXEC.B29, AUTOEXEC.B30, RBb1.TXT, CONFIG.MNU, MSDOS.B30, VSTASCAN, RBb2.TXT, RBc1.TXT, RBc2.TXT, M8GLYPH.COM, KPCMS, Acrobat3, LZ4BENCH.EXE, SWAPPAGE.BIN, Nova, GearMike, GearInst, LZ4BENCH.TXT, M8D3DY.REG, WINZIP95.EXE, siv_v5.88_beta_09, PERFLOG.OLD, pl_a1.csv, pl_b1.csv, pl_a2.csv, pl_b2.csv, MEMLO0.SCR, MEMLO1.SCR, MEMLO.BAT, MEMLO0.TXT, MEMLO1.TXT, ROMPROB2.COM, plb4ra.csv, PP.TXT, README.MD, PPW.TXT, PPA.TXT, ROMPROBE.COM, RP.BAT, RP.TXT, t130mo.txt, preflog.bad, perfmo.csv, t130raof.txt, perfraof.csv, t130ya.txt, perflogya.csv, t130bc.txt, t130raon.txt, perfraon.csv, RP2.TXT, t130comp.txt, RP4.TXT, ROMPROB4.COM, RP4.BAT, ROMPROB5.COM, RP5.BAT, RP5.TXT, TXTBENCH.EXE, SHADRAMD.VXD, t130ml.txt, PAGETIME.OLD, PAGERUN.BAT, PAGERUN.OLD, NMICHK.COM, AUTOEXEC.BSR, CONFIG.BSR, AUTOEXEC.B10, LS120_95, LS120VEN, BUSLOAD.COM, BUSFLUSH.COM, TIMERRES.EXE, T130IRQ, OWFB.REG, MONITOR.REG, DISPDRV.TXT, RES.TXT, M8DDT.TXT, M8DDTEST.EXE, M8DDT2.TXT, M8BDIAG.EXE, M8DD.INI, FB16T.TXT, X.REG, ICONTEST.EXE, X.TXT, FB16TEST.EXE, RAW565.EXE, M8FB8.REG, TEST24.BMP, fbchk.txt, FB800.REG, M8FB8S.REG, m8p0.txt, M8D3DT5.EXE, M8D3DT6.EXE, M8D3DT7.EXE, M8D3DT8.EXE, V10.REG, DBGCNT.EXE, DBGCNT.TXT, C1.REG, M8D3DZ.REG, M8D3E3.REG, M8D3E4.REG, M8D3E1.REG, M8D3E2.REG, M8D3E6.REG, M8D3E7.REG, M8D3E8.REG, M8ENUM.EXE, M8D3E9.REG, PADRD.EXE, DONUTS, DBGRUN.EXE, M8DDMODE.EXE, MRES.REG, MEDIA0.REG, SBDS1.REG, MTM.REG, SBDS2.REG, SBDS3.REG, SBDS4.REG, SBDS5.REG, SBDS6.REG, SBDS7.REG, SBDS8.REG, SBDS9.REG, SBDS10.REG, SBDS11.REG, SBDS12.REG, SBDS13.REG, SBDS14.REG, DISPB.TXT, M8OUT.TXT, M8DD.REG, PAR.BAT, run2.reg, run1.reg, PAR.TXT, PARDISP.REG, RLB, DISPNOW.REG, DRVSPLT2.REG, DRVFP.REG, C5.SCR, DRVSPLIT.REG, DRVPCL.REG, MEMBENCH.BAT, SCSIREG.BAT, IOC.BAT, M8MEM.EXE, SCSIREG.TXT, SCSIENUM.TXT, ROOTSCSI.TXT, RUNKEYS.BAT, RUNKEYS.TXT, SCSIENUM.BAT, RUNSVC.TXT, BGTIME.EXE, BGTIME.TXT, M8FINE.EXE, AGDELAY.REG, AGNORMAL.REG, AINOFF.REG, MEMT0.BAT, M8D3D.B48, D95.REG, X14, C400PRB.EXE, SHOT.EXE, SCSIAD.REG, RESELTST.EXE, PRBIRQ.EXE, T130X_ON.REG, WRTEST.EXE, REGDEL.EXE, T130K.REG, DNTEST.EXE
