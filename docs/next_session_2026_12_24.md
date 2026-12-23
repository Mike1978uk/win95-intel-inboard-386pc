# Next session - after 2026-12-23

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `btui16` (patches 0083-0088), `DNTRAY.EXE`, `DOCKSND.VXD/.DRV` of 12-23, all as published in `dist/`.

## 1. First, with the owner at the machine

1. Headset on: Windows start-up sound (tiny gaps before, 200 ms catch-up now), signal words near and far, Forget and Bluetooth off
   while connected.
2. Dock unplugged: boot, a sound, a print to `DOCK:`; volume steps; the clock's speaker icon.
3. MicroWeb+ on screen with the simplified pages.
4. Security review: choices in the local page (`docs/network_security.md`, not committed; owner to say whether to publish it).

## 2. Done 12-23

- Gaps in dock sound: programs starting, not the network. docs/captures/2026-12-23_dock_sound_cost/README.md
- Page simplifier in the proxy: docs/captures/2026-12-23_page_simplifier/README.md
- "Update BlueSCSI" in the tray, used for `btui15` to `btui16`: docs/bluescsi_inplace_flash_acceptance.md
- Headset off: a sound to the Sound Mapper played on the Sound Blaster, nothing reached the BlueSCSI.
- The dock reset for a cut-off port ran on the `btui16` restart: all four chips back at 31 s.

## 3. Not proven

- The headset by ear on this firmware; radio off after an empty search; a PC with no sound card.
- Dock serial sends over 1 KB since the overrun fix (0084): needs the UDS10 end.
- Remote access is slow while "Update BlueSCSI" sends (about 2 min); not measured.
- Firmware is 997,208 bytes; the bootloader takes 1,048,576 at most.

## 4. Rollback

- Sound drivers and tray: from DOS, `C:\WINDOWS\TEMP\SNDBK23.BAT`.
- Firmware: `C:\bs\P2H21_btui7.uf2`.

## 5. Then

The running order in `docs/worklist.md`: shared RAM pools, T130X waits, a DOS way to update.
