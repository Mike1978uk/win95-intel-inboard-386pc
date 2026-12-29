# Handoff, 2026-12-29 00:30

Opus (main session): driver code, diagnosis, reading measurements, 5160 runs. Haiku commits, Sonnet research and bed chores. No Fable unless the owner says so.
Before this: [`next_session_2026_12_28b.md`](next_session_2026_12_28b.md) (how each result came about) and [`next_session_2026_12_29.md`](next_session_2026_12_29.md) (its section 3, unexplained BlueSCSI faults, is still open).

## Delivered on 28 December

**For anyone to download**
- DOS and Windows 95 drivers for eight-bit SCSI cards: Future Domain TMC-840, 841, 850, 880, 881 and Seagate ST01, ST02. The install list names each card. [Page](../dist/tmc850_st01/README.md)
- They run on a real card: Simon's TMC-850, in DOS and Windows 95. The TMC-840 and ST01 ran in 86Box only; the 841, 880, 881 and ST02 have not been tried.
- A slow SCSI drive no longer freezes Windows: longest freeze 27.6 s before, 0.45 s after.
- T130B drivers, DOS and Windows, that cope with long SCSI messages; both passed on the 5160. The Windows one also lets the network in during long disk reads.
- `BLCPU.SYS`, which switches on the Blue Lightning's cache and double clock from `CONFIG.SYS`, for Windows and DOS. [Page](../dist/blcpu/README.md)
- `DOSEND`, which frees a stuck DOS session, and `GAPS`, which measures how long Windows freezes.
- A release with both SCSI driver sets: [scsi-drivers-2026-12-28](https://github.com/Mike1978uk/win95-intel-inboard-386pc/releases/tag/scsi-drivers-2026-12-28)

**Merged into 86Box the same day**
- Network cards on IRQ 9 in an XT ([#10603](https://github.com/86Box/86Box/pull/10603))
- Future Domain TMC-850M ([#10604](https://github.com/86Box/86Box/pull/10604)) and its BIOS ([roms #734](https://github.com/86Box/roms/pull/734))
- Seagate ST01 ([#10608](https://github.com/86Box/86Box/pull/10608)) and its BIOS ([roms #735](https://github.com/86Box/roms/pull/735))

**Offered to 86Box, waiting for review**
- DaynaPORT SCSI network adapter ([#10619](https://github.com/86Box/86Box/pull/10619))
- A fix for 86Box's own failing builds ([#10625](https://github.com/86Box/86Box/pull/10625))
- Future Domain TMC-840 ([#10626](https://github.com/86Box/86Box/pull/10626)) and its BIOS ([roms #736](https://github.com/86Box/roms/pull/736))

**Working, not released**
- Painted desktop: colours and vanishing icons fixed. Emulator only, and a full repaint still takes 3.8 s.

**People**
- Simon has the new drivers. A VOGONS thread asks for testers; Vortex286's note on the swapped signals became TMC-840 support, and Disruptor may test a real card in about two weeks.

## Waiting for the owner

| What | Needs |
|---|---|
| Switch the 5160 on, so the BlueSCSI can be flashed with `C:\bs\P2H21_stick1`, then USB sticks | Claude may flash it (owner, 12-29); recovery file ready first |
| Message to Simon about their other devices (`docs/draft_simon_2026_12_28c.md`, local) | Approved; send when the Winstone result is in |

## First next time

1. Look at #10625. Once it is merged, rebase #10619 and #10626 (`gh pr update-branch --rebase`): the Linux builds of #10626 have failed, as #10619's did. #10619's failures were 86Box's own; read #10626's log before saying the same of it.
2. Replies: Simon (Winstone, driver version), VOGONS, VCF.
3. Work list, SCSI section: why Microsoft's driver reads faster than ours; tape drives, emulated first; the BIOS page.
4. `USER.EXE` fault at `0004:4E8E`: seen in the emulator for the first time, so it can be chased there.

## State

- **5160:** told to shut down at 00:05 and left the network; the owner switches it off. `BLCPU.SYS`, `T130X.MPD` `81ac0137`, firmware `replug7`.
- **Test machines `vm_st01w` and `vm_5160_now`:** `BLCPU.SYS` in place of `CPUSET.BAT`, as on the 5160; old files in `C:\BLCPU`. `vm_5160_now/default` still has the
  old way, so a restore brings it back. `vm_st01w` is set to the ST01 again; `86box.cfg.tmc840` has the other card.
- **Mine, to delete once the pull requests are settled:** `vm_840at`, `vm_840g_*`, `vm_aspi_840`, `vm_asw_a`, `vm_asw_b`, `vm_extmsg_*`, `vm_tmcslow`, `vm_dayna`, `86box_tmcslow`.
  Some `roms` folders are links into `vm_tmcw` and `vm_st01`: remove the link, not what it points to.
- `86box_cifix/build_full` has the TMC-840 and the build fixes together; branch `tmc840` has the card only.
- **Downloads, 12-29 00:14:** T130B.ZIP 2; TMC850.ZIP 1 before it was replaced (my own check), 3 with the earlier file. The count restarts with each new file.

## For the retro (not run yet)

- The owner found what my checks had missed: a missing ROM warning, a DOS driver naming the wrong card, a page and an install list naming one card of seven.
  Read every name a user will see as the owner of each supported card.
- A crash address is worth searching for in the work list: that tied tonight's wizard crash to one from November.
- Later items from the two earlier handoffs' retro sections still count.
