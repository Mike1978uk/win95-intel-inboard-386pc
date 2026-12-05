# Retrospective: 12-05 DaynaPORT network on the card (block-mode WRITE, batching, shutdown, restart)

Static read; nothing built or run. Results: `docs/captures/2026-12-05_blockwrite_card/README.md`. Applies: Y yes,
N no, ? unsure. Confidence H read from code, M code plus a measurement, L guess.

## F1: a fast path enabled for one direction only

`t130x.c:289-300` `block_ok`: READ-only for DaynaPORT until 12-05; 5160 -> PC ran by byte PIO at 15 KB/s. The
whitelist form (opcode lists, `t == 3` special case) fails closed in the direction nobody thought of.

| where | today | applies | line |
|---|---|---|---|
| `t130x.c:296-297` disk/CD whitelist | READ 08/28/A8/BE/B9, WRITE 0A/2A/AA/2E; no `0x2F` (verify), `0x3B` (write buffer), `0x15`/`0x55` (mode select) | N: those move < 128 B or are rare | - |
| `t130x.c:293` DaynaPORT other opcodes | `1C 7F` stats, `0E` enable, `0D` multicast go by PIO | N: short | - |
| `drivers/xtide_mpd` `XTIDEMP.ASM:109` | `rep insw/outsw` both ways, same path | N (H) | - |
| `drivers/xtide_cdrom` `xtidecd.asm:502, 549` | insw and outsw both exist; CD-ROM never writes | N | - |
| `drivers/imation_ls120` `MEASURED_FACTS.md:43` | "EPP write / ECP read": two modes by direction; vendor driver lists "ECP Read", "ECP Write" separately (`README.md:96-98`) | ?: ECP write is not in our shipped path, and what ECP write would gain is unmeasured | W1 |
| `drivers/mach8_display/src` | reads over PIX_TRANS are read-back only (`m8dos.c:1906` per the 12-03 retro); every fast path there is a send | ?: no read-back fast path was looked for | - |
| `tools/c400prb/c400prb.c:129-156` | probes READ(6) only; no WRITE case | Y: the WRITE tail fault (`T130MPD.md:44-64`) has no probe on the bed | W2 |

- W1 `drivers/imation_ls120`: **ECP write unmeasured** - list which of the vendor's ten modes (`README.md:96`) have a
  direction we do not use; one line in MEASURED_FACTS, no run. *local*
- W2 `tools/c400prb`: **WRITE twin of c400prb** (whole block, then 8 and 120 B tail, with and without `CSR_RESET`),
  the bed repro of the data-out fault already on the work list (#50 line "bed repro of the <128-byte data-out fault"). *local*

## F2: leaving block mode for PIO mid-transfer

Vendor T130.MPD stays in block mode for the tail (`T130MPD.md:44-64`); we reset (`t130x.c:486`). Other chip-mode
switches in the file:

| where | what | applies |
|---|---|---|
| `t130x.c:181, 247, 275, 1010` | four more `CSR_RESET`, init and error paths | ?: not read for "is a block transfer in flight"; after a reset mid-READ the target's pointer is lost, as in the 12-03 short-READ fault |
| `t130x.c:481-483` READ side | tail after a block READ is not reset, only because READs are whole blocks (CDB[5] 0x20) | Y: a firmware that returns a short block (queue shrinks) leaves the 53C400 in block mode; no guard in `block_ok` beyond the CDB bit |
| `tools/c400prb/busrst.c:13`, `holdtst.c:67-69` | reset and block-mode reads of CSR | N: probes |
| XT-CF / LS-120 transports | no block/PDMA mode (`XTIDEMP.ASM:109` uses plain rep ins) | N |

- W3 (checked, Opus): **not needed** - `blocks_in` already resets the 53C400 when a READ ends short (`t130x.c:246-249`), and the firmware pads every flagged READ to whole blocks.

## F3: per-command overhead once bytes are cheap

One WRITE per frame -> all queued frames in one WRITE: 65-69 -> 117-121 KB/s. 2,561 frames / 1,403 WRITEs = 1.8 a WRITE.

| where | today | applies |
|---|---|---|
| `docs/t130b_miniport_plan.md:173-175` | table lists "one packet per READ" -> "several per READ" as a plan | Y: READ side still one frame per READ in `network.c` (`case 0x08`); WRITE batching proved the gain, READ twin is owed. Confidence M |
| `docs/t130b_miniport_plan.md:259` | DOS packet drivers: "READ(6) always asks 1,524 bytes, one packet per READ (batch removed: the device ignored the limit)" | ?: DOS has no queue to batch from on send; receive batch needs the host to parse the header |
| `cloud/bluescsi/DESIGN.md:194-199` | USB reuses the one event channel, one held READ | Y: the header format with a per-frame length (`network.c:474-486`) is the model; carry "zero header ends it" into the USB design |
| `drivers/imation_ls120_mpd`, `xtide_mpd` | SCSIPORT gives one request at a time (`t130b_miniport_plan.md:142`); sector counts come from Windows | N: batching is up to the caller, we cannot |
| `m8hw.c` command FIFO | already writes-per-command work (strokes, X4); the lesson is the same | N: covered by `retro_2026_12_03_batch.md` |

- W4 (checked, Opus): **already done** - DAYNANET's READ asks for several frames (CDB[5] 40h, 4,096 B) and `nd_receive` walks every record; plan line 175 is a 12-04 measurement, not the current path.

## F4: stop before the world goes away

`DAYNANET.ASM:256-258, 593-599`: `ND_Stop` on three controls clears `nd_up`; `:791, 879, 1129` test it.

| where | stops at | applies |
|---|---|---|
| `drivers/daynaport/DAYNAIOS.ASM:147-157` | only `SYS_DYNAMIC_DEVICE_INIT` and `W32_DEVICEIOCONTROL`; no exit control | Y: IOS async events with no stop; a completion after `System_Exit` is the same shape. Confidence L (it issues no I/O itself) |
| `custom_vkd/src/VKD.ASM:1102-1103, 1376, 1407` | Sys_VM_Terminate and System_Exit dispatched; 8 `Set_VM_Time_Out`/`Set_Global_Time_Out` users (e.g. `:2574, 2591, 3906`) | ?: stock Microsoft VKD structure; cancels at `:4578, 4910` only. Not checked that each timer is cancelled on exit |
| `drivers/mach8_display` | no `SetTimer`/`timeSetEvent` found by grep in `src/*.c` (M8FINE timer is `M8_ESC_FB16FINE`, `fb16.c:2003`) | ?: Win16 driver unload with the fine timer pending is unread |
| `drivers/xtide_mpd` `XTIDEMP.ASM:629-631` `RequestTimerCall` | commit-wait timer; `XtResetBus` cancels (`:626-632`) | ?: no shutdown hook; SCSIPORT stops the miniport, read for that |
| Win16 fault in Msgsrv32 (`next_session_2026_11_25.md:18`, `plan_2026_12_01.md:14`) | 16-bit sound callbacks | ?: same class (a callback after teardown) is one hypothesis; not shown. Dr. Watson log still unread. Alert only |

- W5 `DAYNAIOS.ASM:147`: **add System_Exit/Sys_VM_Terminate stop** or write down why none is needed. #50
- W6 `custom_vkd`, `m8*`: **timer exit audit** - one table: each timer, who cancels it, at which control. *local*

## F5: device state set once, lost on a target reset

`DAYNANET.ASM:144, 973-982, 1080-1089`: ENABLE re-sent after a failed READ (UNIT ATTENTION).

| where | state | applies |
|---|---|---|
| `XTIDEMP.ASM:626-632` `XtResetBus` | completes the SRB with BUS_RESET; no re-issue of SET FEATURES/INIT PARAMS | ?: CF cards keep geometry across SRST on most parts; the 12-05 case was a power cycle of the target. Not tested |
| `xtidecd.asm:2492` `CD_ResetDrive` | resets; mode (e.g. speed, lock) not restored | ? |
| `LS120MP.ASM:632-642` | pulses SRST, tells SCSIPORT `ResetDetected` so it rescans | N: rescans, which restores |
| Zip, scanner, tape | Windows class drivers own state | N for our code |
| `FWSWAP.BAT` (`next_session_2026_12_06.md:23`) | "never a bare TBGET reboot" | Y: stale after 12-05; the bare reboot now works. Alert only |

- W7 `next_session_2026_12_06.md:23`: **drop the FWSWAP warning** after one more bare-reboot run. #50

## F6: method

| lesson | skill | verdict |
|---|---|---|
| Prove the new binary loaded | Technique 74 (`SKILL.md:3033`), 70 (`:2905`), 149 (`:8521`) | Covered for files and BOOTLOG. Not covered: a **reboot that did not happen** (old driver still answers) |
| A capture must be shown non-empty | none (grep "non-empty": only unrelated hits at `:746, :4803`) | New |

Proposed Technique 157 text:

```
Technique 157: a reboot or a capture counts only after its own counter moved
A test after "reboot" is void until the agent's BootCounter is higher than before; a hung shutdown leaves the
old driver answering pings. Likewise a capture handed on as evidence is first shown non-empty
(pktmon counters, packet count, filter address checked against the host's own). 12-05: filter 192.168.68.7
not .71 held zero packets, and the file went into a handoff as data.
```

- W8 `.claude/skills/inboard-hw-debug/SKILL.md`: **add Technique 157** (text above) after owner approval. *local*

## F7: counters

Firmware counters (`1C 7F`, 54 bytes) and DNTEST `t130x`/`bell`/`net` found the fault in minutes.

| driver | counters | applies |
|---|---|---|
| `xtide_mpd` | `XTIDE_ReqCount` only (`XTIDEMP.ASM:776, 804`) | Y: no per-opcode, per-direction, timeout or reset counts |
| `imation_ls120_mpd` | `LSTRACE.SCR` script, not driver counters | ? |
| `xtide_cdrom` | none found | Y |
| Mach8 driver | bench counters, `m8_fallback_tally.py` | N: has them |
| `t130x.c` | stats build exists; none for block-vs-PIO bytes by opcode | Y: the PIO tail estimate below needs it |

- W9 `xtide_mpd`, `xtide_cdrom`: **per-direction byte and timeout counters** behind an ioctl or `DNTEST`-style reader. *local*

## Remaining levers for the network path, ranked

Only the first two are priced; the rest are not measured.

1. **Pad WRITE to whole 128-byte blocks** (CDB[5] bit like the READ's 0x20). Today a WRITE is whole blocks plus a
   PIO tail (`t130x.c:486`), and an ACK-only frame (~60 B with header) is all PIO. 1,403 WRITEs, tail averaging ~64 B
   = ~90 KB PIO. At 5.695 us per I/O byte (`iowidth` note) with 1 to 5 accesses a byte: 0.5 to 2.5 s across the
   counters' ~1 MB each way, of roughly 8 s a MB at 120 KB/s: **~3-15 %, L**. Needs a counter first (W9).
   Firmware: `network.c:458-486` breaks at a zero header and never reads the pad, so it must drain
   `size - consumed` before status, or the data phase stays open.
2. ~~Several frames per READ~~: already done (W4).
3. **PC -> 5160 first-after-boot 27 KB/s vs 85-90 later** (`blockwrite_card/README.md`, boot 628): unexplained;
   cold state is a lever of unknown size. Do not diagnose here.
4. **Receive filter in the firmware** (already `worklist.md:72`): fewer frames crossing the bus.
5. **Queue depth and ACK coalescing**: unpriced.

- W10 `docs/worklist.md` #50: **pad data-out to 128** - firmware drain + `block_ok` all-blocks WRITE; counter first. #50

## Top carry-overs

W1/W2 (WRITE probe), W5/W6 (exit audit), W8 (Technique 157), W9 (counters),
W10 (pad data-out). W7 is a doc fix.
