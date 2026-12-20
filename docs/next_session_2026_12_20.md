# Next session (after 2026-12-20)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State of the 5160

- Windows up (boot 713 or later), dock attached, **dock network cable in** (wired in use, Wi-Fi left).
- BlueSCSI runs `bc1` (`FW Version` Dec 20 15:06:55, md5 81919898, `C:\bs\P2H21_bc1.bin`) = firmware source
  0068-0072 (0071/0072: the 5160 gets only multicast it asked for and broadcasts about it). Fallback `C:\bs\P2H21_join2.bin` (0070); recovery
  `C:\bs\P2H21_ram2.uf2`. **`Bluetooth=0`** in `bluescsi.ini` (owner 12-20: never on at start-up unless the tray asks).
  Wi-Fi key re-entered by the owner 12-20 and saved (the 12-19 one was wrong).
- `C:\DAYNA\DNTRAY.EXE` = repo build (CRC 1B4665BD, bars only with the link up); previous `DNTRAY.C20`.
- Display driver `C:\WINDOWS\SYSTEM\M8X59.DRV` (md5 96e0cb04) = `dist/mach8/M8DISP.DRV`; `M8X52`-`M8X58` kept. `M8FINE.VXD` in
  SYSTEM, new `M8FINE.EXE` in StartUp (old one `C:\WINDOWS\TEMP\M8FINE.C20`).
- Tell the owner before any sound plays and wait for "go".

## Done 12-20

USB data-sequence guard proven (closed); bench noise = M8FINE, fixed and published (closed); shutdown check with no
sound (closed); tray "key refused" message seen right (owner); Wi-Fi join race and tray bars fixed (0068, DNTRAY);
dock reset now covers a device no driver took (0070, not yet needed); X54 re-diagnosed (the 16 s was the disk);
#41's T130.MPD part goes with #61. Captures: `docs/captures/2026-12-20_wifi_join/`, `2026-12-20_bench_noise/`.
Retro: `docs/retro_2026_12_20_session.md`.

## Needs the owner

1. One tray join with the key on 0068 (cable out): no false "refused"; bars empty until connected, full after.
2. Winstone 96 for Simon: a 301 MB archive whose setup installs the office programs on the card (about an hour over
   the DaynaPORT, interactive). Go or not, and which disk.
3. X54: the agent's screenshot helper is in the `Mike1978uk/V9x-Remote-Agent` fork: read the screen in strips and
   send without a file? Fork work, perhaps upstream later.
4. Sound and headset: W2 `DOCKSND.VXD` buffer-level polling (48/s), Bluetooth pairing, CM108 unmute.

## Next, in order (no owner needed)

1. Retro W-items that are desk work (W5 done 12-20: `M8X55`).
2. Graphics: X52's open probe (OS_POLYSCANLINE over fine pieces), then A3 model items on the bed (8 bpp SCRGRAB
   diff for short strokes; gate Mach32 M8CONF tests to the Graphics Ultra).
3. #18 floppy DMA above 1 MB: build the repro bed.
