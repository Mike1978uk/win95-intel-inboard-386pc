# Handoff, 2026-12-28 evening

Opus (main session): driver code, diagnosis, reading measurements, 5160 runs. Haiku commits, Sonnet research and bed chores.

## Waiting for the owner

| What | Where |
|---|---|
| Post to Vortex and Disruptor on VOGONS | `docs/draft_vogons_scsi_cards_2026_12_28.md` |
| 5160: start once from a DOS entry of the boot menu, check it comes up and the CPU is at full speed | `CPUSHOW` in DOS, never under Windows |
| Flash the BlueSCSI firmware `C:\bs\P2H21_stick1`, near the machine, recovery file ready | then USB sticks |

Offered to 86Box 12-28, wording approved by the owner: [#10603](https://github.com/86Box/86Box/pull/10603) network cards on IRQ 9, [#10604](https://github.com/86Box/86Box/pull/10604) TMC-850M,
[roms #734](https://github.com/86Box/roms/pull/734) its ROM, [#10608](https://github.com/86Box/86Box/pull/10608) Seagate ST01 (builds on #10604), [roms #735](https://github.com/86Box/roms/pull/735) its ROM. Watch for review comments; replies are the owner's.

## 5160
- On start 807, idle at the desktop. `BLCPU.SYS` now sets the CPU for every boot entry (`CONFIG.SYS` `[common]`, right after HIMEM);
  `CPUSET.BAT` is no longer called. Full speed measured in LEAN on two starts: 12,049-12,087 and 11,933-12,150 passes per 10 s.
- Two clean restarts from the Start menu. The failed shutdown was most likely the DOS session I had left stuck; nothing logged it.
- To undo: copy `CONFIG.LEA`, `AUTOEXEC.LEA`, `CONFIGWN.OLD` from `C:\BLCPU` over `C:\CONFIG.SYS`, `C:\AUTOEXEC.BAT`, `C:\CONFIG.WIN`.
- Publish `BLCPU.SYS` to `dist/` after the DOS check.

## SCSI cards
- **TMC-850M (Simon's):** every check passes on 86Box of 12-28; the owner picked it in Settings.
- **Seagate ST01:** Windows 95 runs it, 31 MB and 2 GB disks, 0 wrong bytes, 86Box only. Driver, set-up file and page in `drivers/st01/`.
  Model offered as #10608 (branch `st01`, `8df8840fc`). Once #10604 merges, rebase it so only its own commit shows.
- Next: our own driver for both, DOS (ASPI) and Windows, with what the T130B's does.
- `86box_tmcmrg` holds today's 86Box with all three offers merged and built (`91336fd23`, local).

## Painted desktop
- `drivers/paintdesk/`: wrong colours after another program used the 256 colours are fixed. Emulator only. Slow to repaint (3.8 s a full
  screen, wallpaper 0.4): next is a copy in video memory, then the 5160 and a non-ATI driver.

- Icons no longer vanish during a repaint (256 colours tested; 65,536 colours and dragging icons not).

## Posts, for the owner
- To Vortex and Disruptor: ready to send, link included.

## For the retro
- Windows Firewall asks once for each new 86Box program path; every fresh build folder is a new path, so the prompts are ours, not a fault.
- Close a bed's window once it shows "safe to turn off"; check the process is gone before saying it is closed.
- Drawing to a 256-colour screen: go by way of a bitmap of the card's own kind.
- Windows does not look at the ST01's jumpers when it proposes an address; with no settings text the driver asks for IRQ 5, the Sound Blaster's.

## Later
- Our 86Box fork is 7,006 commits behind upstream (last caught up 10-18). It works; catch up after the offers are in.
