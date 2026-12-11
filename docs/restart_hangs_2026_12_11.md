# Windows start-up hangs after a restart, 2026-12-11

For #50. Card: T130X (published `dist/daynaport/T130X.MPD`), BlueSCSI `P2H21_dock5` then `cold1`/`log3`.

## Symptom

After a restart from a running Windows: desktop drawn, no taskbar, cursor frozen, keyboard dead, while the
5160 still answers ping and refuses the agent's port (TCP/IP running, agent never started).

| Boot | Start | Menu | Result |
|---|---|---|---|
| morning | restart after a registry change | FULL | hung (wallpaper, no taskbar) |
| 656 | DOSNET, `REBOOT.COM` into Windows | FULL | worked |
| 657 | restart from Windows | FULL | hung |
| 658 | power off and on | FULL | worked |
| 659 | restart from Windows, 3Com enabled | FULL | hung |
| 659' | power off and on | FULL | worked |
| 660, 661 | restart from Windows | LEAN | worked |

## Findings

- Not the BlueSCSI: `lastlog.txt` across the 659 hang shows no SCSI error, timeout or reset; the network
  kept running and only the 5160's sends stopped.
- Not the 3Com: 657 hung with it disabled.
- LEAN differs from FULL only by the LS-120 (`SD120PPD.MPD`) and Nero (`NEROCD95.VXD`) being renamed off.
  The LS-120 drive had been reconnected that day. Suspect: the LS-120 driver after a warm restart.
- The morning hang was blamed on the TCP window change (`docs/daynaport_t130x_counters_2026_12_11.md`);
  it was also a FULL restart from Windows, so that attribution is open. Not retried (owner's call).

Card left on `menudefault=LEAN` (owner, until asked otherwise); the LS-120 drive comes off at the next
power-down. Not yet done: a FULL restart from Windows with the drive disconnected, to split driver from drive.

## The SCSI stall (separate)

`scsi_accel_rp2040_finishRead timeout` seen three times: at a cold power-on during the T130B BIOS scan (5 bytes
of 6 missing), during USS720 enumeration, and in a firmware upload (15 bytes short). The firmware waits 5 s
before reporting it, so it is not USB work delaying the Pico; it looks like a lost REQ/ACK handshake with each
side waiting for the other. Not chased; the firmware now keeps three earlier boots' logs so the next one is kept.

It also hung once outright: a firmware flash's restart request arrived twice (the agent connection over the
DaynaPORT dropped as the BlueSCSI restarted), and the second start, with the 5160 busy on SCSI, stopped writing its
log at the wired link and never answered selection again; a power cycle cleared it. `lastlog2.txt` showed the
first start running normally until `Toolbox reboot requested`. `card_flash.ps1 -AgentHost 192.168.68.62` now flashes
over the 3Com, which the restart does not take away.

## Firmware changes from this

- USB host restarts if the port shows a connection but nothing enumerates within 8 s (3 tries): the dock did not
  enumerate when powered up together with the BlueSCSI.
- Three earlier boots' logs kept (`lastlog.txt`, `lastlog2.txt`, `lastlog3.txt`), each capped at 1 MB.
