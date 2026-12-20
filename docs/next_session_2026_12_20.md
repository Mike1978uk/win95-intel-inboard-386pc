# Next session (after 2026-12-20)

Standing rule: Opus does diagnosis and drivers; Haiku does every commit and push (PowerShell, exact paths);
Sonnet does research and write-ups, no commits; no Fable unless the owner says so.

## State of the 5160

- Windows at the desktop, dock attached, network cable in (wired in use, Wi-Fi left).
- BlueSCSI runs `bc1` (`FW Version` Dec 20 15:06:55, md5 81919898, `C:\bs\P2H21_bc1.bin`) = firmware source
  0068-0072 (local commits to `dbcf1fcb`, branch usb-pegasus, never pushed; patches in `bluescsi/firmware/`).
  Fallback `C:\bs\P2H21_join2.bin` (0068-0070); recovery `C:\bs\P2H21_ram2.uf2`.
  **`Bluetooth=0`** in `bluescsi.ini` (owner: never on at start-up unless the tray asks). Wi-Fi key re-entered
  by the owner 12-20 and saved (the 12-19 one was wrong).
- `C:\DAYNA\DNTRAY.EXE` = repo build (bars only with the link up); previous `DNTRAY.C20`.
- Display driver `C:\WINDOWS\SYSTEM\M8X59.DRV` (md5 96e0cb04) = `dist/mach8/M8DISP.DRV`; `M8X52`-`M8X58` kept.
  `M8FINE.VXD` in SYSTEM, new `M8FINE.EXE` in StartUp (old one `C:\WINDOWS\TEMP\M8FINE.C20`).
- `C:\WINDOWS\TEMP\SPIN.EXE` = `tools/winlist/SPIN.EXE`, the idle-cost counter.
- Tell the owner before any sound plays and wait for "go".

## Done 12-20, and what each brought

| Change | What it brought | Record |
|---|---|---|
| Firmware 0068 + DNTRAY | A tray Wi-Fi join is no longer undone by the network it left (the owner's first join was refused with the right key); bars only with the link up (the owner saw full bars before connecting). Bars proven by the owner: empty while joining, full when connected | `docs/captures/2026-12-20_wifi_join/` |
| Firmware 0069, 0070 | The log prints the chip's real address; a dock device no driver took (printer "absent") now counts as not started, so the 0065 reset covers it (not yet needed) | `bluescsi/firmware/README.md` |
| Firmware 0071 | Wired dock chips pass multicast only if Windows asks (it never does): idle 5160 11,794 -> 12,084 loop passes / 10 s | `docs/captures/2026-12-20_idle_cost/` |
| Firmware 0072 | Only broadcasts about the 5160 (ARP for/from it, DHCP replies, NetBIOS for its own names): 12,206, jitter 4% -> 1.7%. Pings still pass: a Pico answer would hide a hung Windows | same |
| Mach8 `M8X55`, M8FINE stamps | Bench noise found: M8FINE refined while the bench drew off screen (`mem_to_mem` 64 -> 270 ops/s) | `docs/captures/2026-12-20_bench_noise/` |
| `M8X59` + `M8FINE.VXD` | M8FINE sleeps until the driver draws something refinable: no call in 88 s idle; SPIN 12,316 (+4.4% on the morning) | `docs/captures/2026-12-20_m8fine_wake/` |
| `SPIN.EXE`, `SHOT time` | Idle cost measured per state; full-screen read-back timed without the file (X54: the 16 s was the disk) | `tools/winlist/` |
| Closed | USB data-sequence guard (proven), bench noise, shutdown check, M8FINE polling | `docs/worklist_done.md` |

Retro: `docs/retro_2026_12_20_session.md` (W5 done; W1-W4, W6-W11 open).

## Needs the owner

1. Tray Wi-Fi join with the key typed in, on 0068: clear the saved key first so the join uses the typed one
   (find a way to clear it without the card reader: `DNTEST dock set` or the tray).
2. M8FINE on/off picture compare at 16 bpp, side by side, so the owner can judge the finer dither.
3. Sound and headset: W2 `DOCKSND.VXD` buffer-level polling (48/s), Bluetooth pairing, CM108 unmute.
4. X54 strip screenshots in the `Mike1978uk/V9x-Remote-Agent` fork: owner said yes 12-20; fork work, perhaps
   upstream later.
5. Winstone 96: on ice. First ask Simon his set-up (real-mode drivers, memory manager, cards, disk).
Done at session end: status blocks for #50 and #49 posted (owner approved); #41 (pace polling) closed on the owner's
decision: our drivers replaced T130.MPD, the floppy driver completes by interrupt, the 3Com driver is the fallback.

## Waiting on the owner: close, keep or park (raised 12-20; rule: raise these at every session end)

| Issue | State | Recommendation |
|---|---|---|
| #61 own T130B driver | `T130X.MPD` runs daily on the card; still called a preview; the "hold the read until a frame" item is covered by the doorbell | Publish as shipped, close; any new work under #50 |
| #51 filesystem cuts bus bytes | Not started since 09; first step is one CHKDSK and a metadata count | Keep, but as one cheap card measurement; close if metadata < 10% |
| #52 WINDISK learnings for xtide_mpd | Not started; READ MULTIPLE already ruled out | Fold into #57 (learnings for our drivers), close |
| #43 IOCHRDY cost | Not started; one card probe would answer it | Keep for the next card trip, or park under Later |
| #18 floppy after disk change (Andrew's emulator report) | Parked; card reads and writes fine | Build the bed set-up once, or close with thanks |
| #60 AVI playback, #47 FastDoom with sound | Not started | Keep: both are graphics/sound goals; park under Later until X52/A3 are done |

## Next, in order (no owner needed)

1. Wi-Fi SPIN run on 0072 (cable out), and check whether any DOS game here needs IPX broadcasts (0072 drops them).
2. Find what touches the screen every 5.5 s and forgets pieces there (costs nothing now; the tray or agent icon).
3. Card disk tidy: list C: against a clean install and against git; list to the owner before moving anything.
4. BlueSCSI RAM tightening before any new feature (TLS 1.3 needs it: wolfSSL vs mbedTLS, XPModernNetwork noted).
5. Graphics: X52's open probe, then A3 model items on the bed.
6. Retro W-items that are desk work; next retro asks where else the doorbell or a wake event replaces a poll.
