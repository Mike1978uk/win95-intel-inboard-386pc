# Next session (from 2026-12-14, late)

Standing rule: prescribed work goes to a cheaper agent without being asked. Opus: diagnosis, driver code, card
runs. Haiku: every commit and push (PowerShell, exact paths, `git commit -F`). Sonnet: research and write-ups,
no commits. No Fable unless the owner says so.

## Where the card is

- BlueSCSI runs `lp1` (FW 13:46:56) = `tg3` + serial loop self-test. `bluescsi.ini` has `DockSoundTest = 0`,
  `DockSerialLoop = 1`. Wi-Fi details are in it (do not print them).
- SD card: the owner must delete the folder `D:\shared` in Explorer (the tool refuses folder deletes). It holds
  only a copy of `bluescsi.ini`. While it exists the Toolbox (`TBGET 1 5 ...`) lists, gets, puts and deletes
  in `shared/`, not the root, so the logs cannot be read remotely.
- Last good-to-recover firmware: `C:\bs\P2H21_tg3.uf2` (BOOTSEL). `lp1` is also in `D:\spare\lp1_staged.bin`.

## First steps

1. Owner: delete `D:\shared`, card back in, power up **without** the USB serial cable, no update file on the card.
2. Check .71; if silent, diagnose over the 3Com .62 first (`feedback_agent_silence_is_a_fault`).
   Question: did the last boot lose the DaynaPORT because the update at power-up held the BlueSCSI off the bus
   for 8 s? (That boot: 1,606 frames received from the LAN, 1 sent by the 5160 in 3 min; network icon gone.)
3. Once the network is back: owner plugs the CH340 cable into a dock USB port, serial end to the dock's serial
   port through the female-female adapter (now the "multiple" adapter). Read `log.txt` via the Toolbox:
   `Serial loop: dock to cable sent/received/wrong; cable to dock ...` every 5 s. Received both ways, 0 wrong =
   PL2303 + CH340 + adapter proven. Sent but 0 received = straight-through adapter; fit a null modem.
4. The BlueSCSI saves its log only on SCSI traffic (after 60 s): if the 5160 loses the device, nothing after is
   recorded.

## What 12-14 proved (tg3, 13:40:25)

All up together on a warm restart: ASIX AX88772A wired network, Targus PL2303 serial (new driver), PL2305
printer port (new USB printer-class driver), C-Media sound, and the CH340 cable present at power-up.
Interrupts ~4,000/s, down from 108,000/s (idle bulk INs passed EPX on every NAK; now a per-frame NAK mask).

## Uncommitted (commit first, via Haiku; never push C:\bs\src)

- `C:\bs\src`: `usb_dock.cpp` (PL2303, printer-class port, loop test), `usb_pegasus.cpp` (driver list),
  `usb_host_log.cpp` (control watchdog call, take-back message once a second). Export as patches 0051+ to
  `bluescsi/firmware/`.
- TinyUSB `hcd_rp2040.c`: control-transfer watchdog (`hcd_ctl_watchdog`) and the per-frame NAK mask. Export as
  `tinyusb-0.21-rp2-*.patch`.
- Project: `docs/next_session_2026_12_14.md` (late notes), `docs/worklist.md` (SD guards item), this file.
- `card_flash.ps1` failed its version check when the log rolled over 1 MB (it reads `log.txt` only).

## Work list items added

- SD guards: Toolbox refuses to delete `bluescsi.ini`, images and logs; restore a missing `bluescsi.ini` from a
  backup at start-up; scripts delete only what they staged. Also: a Toolbox `put` creates `shared/`, after which
  every Toolbox file command goes there.
- Then: Targus chip table in `docs/dock_hubs_2026_12_14.md` and `features/bluescsi.md` — PL2303 and PL2305
  "work" only after the loop test and a print.
