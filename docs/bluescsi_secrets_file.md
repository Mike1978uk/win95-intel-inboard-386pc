# BlueSCSI settings and secrets: why `bluescsi.ini` is kept from the host (2026-12-19)

Owner's decisions, 2026-12-19. Built and tested on the card 2026-12-19: firmware 0066-0067 (`set3`) and the tray
(`DNTRAY.EXE` md5 ccfb86bd). Bluetooth pairing not started.

## Why we depart from the usual BlueSCSI model

A stock BlueSCSI keeps every setting in `bluescsi.ini` in the SD card's root, and its owner edits it by taking
the card out. That suits a device whose SD card is only reached by hand.

Ours is reached from the host. The BlueSCSI Toolbox (`TBGET.EXE`) lists, fetches, writes and deletes SD files
from the 5160, and on this card its shared folder is the root. Planned work widens it: a network share, the
Pico's web page, files to and from the PC. So any program on the 5160, and later anything on the network, could:

- read the Wi-Fi password (`WiFiPassword`) and, once pairing is built, each Bluetooth device's link key, with
  which another device can pose as the paired headset;
- overwrite or delete the settings: a Toolbox delete once removed the root `bluescsi.ini` and the card started
  with none (worklist, "BlueSCSI SD guards", 12-14).

Everything stays in the one `bluescsi.ini`, where BlueSCSI users expect it, so going back to stock firmware
loses nothing. What changes is that the host reaches it only through the firmware.

## What changes

- **Toolbox and any later share or web page:** `bluescsi.ini` is not listed, fetched, written or deleted, in
  any folder, whatever the letter case.
- **Read from the host:** a command returns the settings with secret values shown as `[set]`
  (`WiFiPassword`, Bluetooth link keys).
- **Change from the host:** a command sets one setting from a fixed list (`Bluetooth`, `BluetoothTone`,
  `BluetoothDevice`, `DockSound`, `Debug`; values are digits or an address); the BlueSCSI restarts to apply it. Secrets are written only by the commands below and never read back.
- **Wi-Fi password:** a new password is saved only after it connects. A wrong one is dropped and the working
  one stays, so no "are you sure" step is needed. The tray asks for a new password ("no longer accepted")
  only after the saved one is refused twice running: the first join after start-up is refused about once in
  most boots with the right password and joins on the retry (worklist, Network, "First Wi-Fi join").
- **Bluetooth:** a pairing key is saved only after pairing succeeds, as one line per device
  (`BluetoothPaired1 = <address>,<link key>,<key type>,<name>`); Forget removes it. Stock firmware ignores
  these lines.
- **Tray:** it stops keeping joined networks' passwords in the 5160's registry (`dntray.c`,
  `Software\DaynaPORT+\Networks`), which any program there can read; the card holds the only copy.

## Commands (DaynaPORT vendor 1Ch)

| Sub | Direction | What |
|---|---|---|
| 50h | in | `bluescsi.ini` as text, secret values `[set]` |
| 51h | out | `Key=Value`, under 64 bytes; CDB[2] bit 0 restarts the BlueSCSI after the reply |
| 52h | in | Bluetooth state: 8-byte header (flags, last pairing, output, paired, listed, headset volume), 40 bytes per headset; ask for 488 |
| 53h | out | 7 bytes: 1 search, 2 pair, 3 forget, 4 use; then the headset address |

`Bluetooth`, `SoundOut` (0 dock, else headset; 1 dock; 2 headset) and `HeadsetVolume` (0-100) apply at once.
`BluetoothPaired1`.. hold the headsets with their keys and are masked like the other secrets.

`DNTEST dock ini`, `DNTEST dock set Key=Value`, `DNTEST dock setr Key=Value`.

## Tested on the card (2026-12-19, `set1`)

- `TBGET 1 5` lists no `bluescsi.ini`.
- `ini` returns the file with `WiFiPassword = [set]`.
- `set Debug=0` and `set BluetoothTone=0` saved; `WiFiPassword=abc`, `EnableLUNs=0` and `Bluetooth=3;x` refused.
- After the writes the file matches the morning's copy line for line (35 lines).

## Joining from the tray (2026-12-19)

- `set1`/`set2` failed it: a wrong key for the home network was saved. The access point let the radio back in on the
  previous session for about a second; `set1` took that link as proof. The 3 s retry also joined a garbled name: it
  pointed at the host's request after the command had ended. The printer's network gave no clear answer.
- `set3` (0067) and the tray, owner at the 5160, dock network cable out: right key connected and saved; a nonsense
  key for the network in use refused, the working network kept; a nonsense key for the printer's network refused,
  amber dot. Owner: all worked.
- Not seen: the tray's own "no longer accepted" question. Wi-Fi was already connected when the test began.
- Bus cost: none while joined. The tray reads only on a state change; a join's outcome arrives as one (the
  earlier 5 s poll during a join remains only for firmware without change reports). No scan unless asked.

## Limits, stated

- Not encryption. Anyone holding the SD card in a card reader reads the file; the aim is to keep secrets
  from the host and the network.
- Settings travel with the SD card, pairings included, as the owner set out on 2026-12-14
  (`docs/bluetooth_plan.md`, "Stored devices and secrets").

## Upstream

A later offer to BlueSCSI is its own patch with this rationale: it matters to any board whose SD card the
host can reach through the Toolbox.
