# DaynaPORT as the 5160's only network card

## Aim

The 3C509B held an ISA slot and IRQ 9 (VPICD #42) on a 5160 whose planar has few of either. A BlueSCSI v2 on the
T130B card already in the machine can answer as a DaynaPORT SCSI/Link and reach the LAN over WiFi. Goal (#50, #61):
that as the only network card, the 3C509B removed. Package: `dist/daynaport/`.

## What was built

| Piece | Where | Job |
|---|---|---|
| T130X.MPD | `drivers/t130b_mpd/` | T130B miniport: block-mode transfers, doorbell |
| DAYNAIOS.VXD | `drivers/daynaport/` | SCSI command layer for ring 0 |
| DAYNANET.VXD | `drivers/daynaport/` | NDIS 3.0 driver |
| DNTRAY.EXE, DNTEST.EXE | `drivers/daynaport/` | tray icon, diagnostics |
| firmware 0001-0008 | `cloud/bluescsi/firmware/` | BlueSCSI v2 patches |

## How it works

**T130X.** The BlueSCSI does not disconnect, so reselection never arrives. DAYNANET asks for a doorbell
(CDB[5] bit 4, our SCSI ID in CDB[2]) on an empty READ; T130X parks that READ. When a frame arrives the target
selects the host and raises IRQ 3, and the READ completes. A send may go through while a READ is parked.
Data moves in 128-byte blocks with the T130B's block-mode handshake instead of byte PIO. Counters: `DNTEST t130x 5 0`.
Plan: `docs/t130b_miniport_plan.md`.

**DAYNANET.** Every queued frame goes into one WRITE: 4-byte header per frame, a zero header ends the list, and
the WRITE is padded to whole blocks when the firmware reports feature bit 0 (`1C 7F`, byte 54). Without T130X the
READ is not parked; an empty READ waits 4 ms, doubling to 32 ms, and traffic resets it. NDIS calls run from one
VMM event, not at interrupt time. It stops its READs at Sys_VM_Terminate (a fault at shutdown before that).

**Firmware.** Patches against BlueSCSI-v2 `5e64e3b`: hosted LUNs (`EnableLUNs`, image `NE51.hda` = ID 5 LUN 1);
block-friendly DaynaPORT READs; a Toolbox reboot command; records padded to 128-byte blocks; the doorbell;
doorbell and send counters; WiFi power save off after joining; the padding of a block-mode WRITE.

## DaynaPORT against the 3C509B, same 5160

| | DaynaPORT | 3C509B |
|---|---|---|
| 1 MB PC to 5160 | 89-100 KB/s | 36 KB/s |
| 1 MB 5160 to PC | 117-127 KB/s | 166 KB/s |
| Ping, 32 B | 8-32 ms busy | 4-17 ms |
| Ping, 1472 B | mean 21 ms | - |
| ISA slot, IRQ | none (T130B, IRQ 3) | slot, IRQ 9 |

Sources: `docs/captures/2026-12-05_blockwrite_card/README.md` (boot 631, five runs each way after a warm-up; 1472 B
ping), `docs/next_session_2026_12_06.md` (3C509B figures, 32 B ping). The 3C509B was measured with both cards
enabled; two cards on one subnet broke TCP connects, so DaynaPORT runs had the 3C509B disabled.

## How 5160 to PC went from 15 to 127 KB/s

| Step | KB/s | Cause |
|---|---|---|
| first DaynaPORT build | 15 | a WRITE went by byte PIO (`block_ok` allowed only READs); not frame loss |
| WRITEs in block mode (boot 626-627) | 65-69 | ping 1472 B 122 ms to 33-36 ms |
| several frames per WRITE (boot 628) | 80-121 | 2,561 frames in 1,403 WRITEs |
| byte counter, boot 629 | 115-119 | PIO was 4-6 % of time; showed the cost of unpadded tails |
| WRITEs padded to whole blocks (boot 631) | 102-127 | 2,340,224 B out in block mode, 0 PIO |

PC to 5160 went 82-87 KB/s before, 70-82 KB/s in the 629 run, 89-100 KB/s padded; the first transfer after boot
is slower (34 KB/s). The 3C509B still sends faster to the PC (166 vs 127 KB/s); it holds a slot and an IRQ.

## Not done

Other SCSI adapters; stock firmware on the card; the no-polling path on any adapter but the T130B. See
`dist/daynaport/README.md`.
