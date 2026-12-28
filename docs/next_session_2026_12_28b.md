# Handoff, 2026-12-28 evening

Opus (main session): driver code, diagnosis, reading measurements, 5160 runs. Haiku commits, Sonnet research and bed chores.

## Waiting for the owner

| What | Where |
|---|---|
| 5160: start once from a DOS entry of the boot menu, check it comes up and the CPU is at full speed | `CPUSHOW` in DOS, never under Windows |
| Flash the BlueSCSI firmware `C:\bs\P2H21_stick1`, near the machine, recovery file ready | then USB sticks |

Offered to 86Box 12-28 and all merged the same day (IRQ 9 into `master`, the cards into `version/next`): [#10603](https://github.com/86Box/86Box/pull/10603) network cards on IRQ 9, [#10604](https://github.com/86Box/86Box/pull/10604) TMC-850M,
[roms #734](https://github.com/86Box/roms/pull/734) its ROM, [#10608](https://github.com/86Box/86Box/pull/10608) Seagate ST01 (builds on #10604), [roms #735](https://github.com/86Box/roms/pull/735) its ROM.

## 5160
- On start 807, idle at the desktop. `BLCPU.SYS` now sets the CPU for every boot entry (`CONFIG.SYS` `[common]`, right after HIMEM);
  `CPUSET.BAT` is no longer called. Full speed measured in LEAN on two starts: 12,049-12,087 and 11,933-12,150 passes per 10 s.
- Two clean restarts from the Start menu. The failed shutdown was most likely the DOS session I had left stuck; nothing logged it.
- To undo: copy `CONFIG.LEA`, `AUTOEXEC.LEA`, `CONFIGWN.OLD` from `C:\BLCPU` over `C:\CONFIG.SYS`, `C:\AUTOEXEC.BAT`, `C:\CONFIG.WIN`.
- `BLCPU.SYS` checked in DOS (all settings right, twice) and published: `dist/blcpu/`. The single 90 read earlier did not come back.
- **One-off DOS jobs:** AUTOEXEC's `:DOSNET` part now runs `C:\DPTEST\VISIT.BAT` if it is there, then returns to Windows by itself. The job first puts
  `CONFIG.SYS` back. Delete `VISIT.BAT` to get the DOS network agent again. Old files: `C:\DPTEST\AUTOEXEC.BVS`, `CONFIG.BVS`.

## SCSI cards
- **TMC-850M (Simon's):** every check passes on 86Box of 12-28; the owner picked it in Settings.
- **Seagate ST01:** Windows 95 runs it, 31 MB and 2 GB disks, 0 wrong bytes, 86Box only. Driver, set-up file and page in `drivers/st01/`.
  Model merged (#10608).
- **Our own drivers for both are out:** `dist/tmc850_st01/`, DOS (`TMCASPI.SYS`) and Windows 95 (`TMCX.MPD`). 86Box only; tests in
  `docs/captures/2026-12-28_tmcaspi/` and `docs/captures/2026-12-28_tmcx/`. **Second version out the same evening:** slow
  drives no longer freeze Windows (`docs/captures/2026-12-28_tmcx_slow_drives/`). DOS driver runs on Simon's real card (`docs/captures/2026-12-28_simon_tmcaspi/`);
  reply sent. Next: the Windows driver on a real card.
- Beds: `vm_st01w` (ST01, agent port 9874, our driver installed, test CD on ID 2), `vm_tmcw` (TMC-850M, port 9876, our driver under the
  name `ST01.MPD`). `vm_tmcfinal` was stopped without a Windows shutdown.
- **T130B drivers, long messages:** fault confirmed and fixed in both (`docs/captures/2026-12-28_t130b_long_message/`), 86Box only. `T130ASPI.SYS` passed on the 5160 and
  is published. `T130X.MPD` (md5 `81ac0137`) too, on the 5160 since start 811; roll-back lines removed again.
- `86box_tmcmrg` holds today's 86Box with all three offers merged and built (`91336fd23`, local).

## Painted desktop
- `drivers/paintdesk/`: wrong colours after another program used the 256 colours are fixed. Emulator only. Slow to repaint (3.8 s a full
  screen, wallpaper 0.4): next is a copy in video memory, then the 5160 and a non-ATI driver.

- Icons no longer vanish during a repaint (256 colours tested; 65,536 colours and dragging icons not).

## Posts, for the owner
- Sent 12-28: VOGONS ([cards](https://www.vogons.org/viewtopic.php?t=112093&start=100), [DOS driver](https://www.vogons.org/viewtopic.php?p=1465113#p1465113), [Windows driver](https://www.vogons.org/viewtopic.php?p=1465123#p1465123)) and Simon (`docs/draft_scsi_win95_driver_2026_12_28.md`). Watch for replies.
- A thread of its own for the two SCSI drivers, asking for testers with a real card: https://www.vogons.org/viewtopic.php?t=113592

## For the retro
- Windows Firewall asks once for each new 86Box program path; every fresh build folder is a new path, so the prompts are ours, not a fault.
- Close a bed's window once it shows "safe to turn off"; check the process is gone before saying it is closed.
- Drawing to a 256-colour screen: go by way of a bitmap of the card's own kind.
- Windows does not look at the ST01's jumpers when it proposes an address; with no settings text the driver asks for IRQ 5, the Sound Blaster's.

- 86Box's "moved or copied" question: take the `uuid` line out of a copied machine's `86box.cfg` before its first start.
- A driver refused by Windows: I checked that the functions' names were in SCSIPORT, not that it exports them. The names are there; the exports are not.
- I collected a test's report before the test had ended, twice, and called it cut off. Wait for the last line.

## Later
- Our 86Box fork is 7,006 commits behind upstream (last caught up 10-18). It works; catch up after the offers are in.

## Late evening, 12-28

- **DaynaPORT for 86Box:** open as [#10619](https://github.com/86Box/86Box/pull/10619) (12-28). Its failed checks are 86Box's own errors; the fix is offered as [#10625](https://github.com/86Box/86Box/pull/10625) (branch `ci-fix`, worktree `86box_cifix/`). Rebase #10619 once it is merged.
- **Simon:** `TMCX.MPD` runs on the real card (12-28, first time); Winstone 96 past its old stopping place, still running. Reply sent. Pages and VOGONS
  posts updated the same evening; add the version, the Winstone result and any speed when Simon writes.
- **TMC-840, 841, 880, 881:** third version of both drivers published; reply to Disruptor and Vortex286 posted (https://www.vogons.org/viewtopic.php?p=1465166#p1465166).
- Do not measure on `vm_tmcslow`: slow with every driver (`docs/captures/2026-12-28_swapped_cards/README.md`).
- **VOGONS rule 9: say that AI was used.** The owner added it to the drivers thread (t=113592). Our older thread (t=112093) says it in later posts, not on page 1.
- **T130B long-message fix:** the Windows driver needs the 5160 with the owner about; then publish it. The DOS one is out.
- Plain 86Box stops Windows with `T130X.MPD`; use our fork for T130B work.
- Test machines `vm_extmsg_*`, `vm_tmcslow`, `vm_dayna` and `86box_tmcslow/` are mine, kept for the T130B publish, then delete (their `roms` are links into `vm_tmcw`).
