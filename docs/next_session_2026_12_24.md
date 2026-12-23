# Next session - after 2026-12-23

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `btui16` (patches 0083-0088), `DNTRAY.EXE`, `DOCKSND.VXD/.DRV` of 12-23, all as published in `dist/`.

## 1. Owner's checks

From the desk, Claude driving:

- [ ] Headset: `COUNT2.WAV` alone, then with programs starting (groups of 1 to 6, then two single tones). On 12-23 the radio held
  up once for 222 ms; the owner may have miscounted (docs/captures/2026-12-23_headset/README.md)
- [ ] Headset: Windows start-up sound, tiny gaps gone?
- [ ] Headset: signal far away; Bluetooth off while connected; Forget, then pair again (pairing mode by hand)
- [ ] Router: port forwarding page, nothing to the 5160

At the 5160:

- [ ] Dock unplugged: boot, a sound, a print to `DOCK:`; each gives an error, none hangs
- [ ] Volume steps and the clock's speaker icon
- [ ] MicroWeb+ on screen with the simplified pages; the same in IE
- [ ] Sound while a page prints (one sheet)
- [ ] Tray: one Wi-Fi join with the key; bars with Wi-Fi not connected
- [ ] Cold start (power off): Wi-Fi joins first time, dock ports all up
- [ ] Graphics trip, eyes on the monitor: X45, B2-B5, X50/X51, X18/X31, X30

Decisions, none urgent:

- [ ] **Yamaha CD-RW (ID 1) went missing during the T130X trial: is it switched on?** Power it off and on, then restart. Decides whether the faster `T130X.MPD` ships. docs/captures/2026-12-23_t130x_large_requests/README.md
- [x] Screenshots in strips (X54): done, on the 5160. Use `C:\Users\lycet\RiderProjects\V9x-Remote-Agent\scripts\v9xctl.ps1 screenshot`; the installed 0.12.0 script still takes the old route. LRDP stays on the list
- [ ] Wording of the BlueSCSI upstream offer (LUN patch first)

## 2. Done 12-23

- Gaps in dock sound: programs starting, not the network. docs/captures/2026-12-23_dock_sound_cost/README.md
- Page simplifier in the proxy: docs/captures/2026-12-23_page_simplifier/README.md
- "Update BlueSCSI" in the tray, used for `btui15` to `btui16`: docs/bluescsi_inplace_flash_acceptance.md
- Headset off: a sound to the Sound Mapper played on the Sound Blaster, nothing reached the BlueSCSI.
- The dock reset for a cut-off port ran on the `btui16` restart: all four chips back at 31 s.

## 3. Not proven

- The headset under load on this firmware (one skip); radio off after an empty search; a PC with no sound card.
- Dock serial sends over 1 KB since the overrun fix (0084): needs the UDS10 end.
- Remote access is slow while "Update BlueSCSI" sends (about 2 min); not measured.
- Firmware is 997,208 bytes; the bootloader takes 1,048,576 at most.

## 4. Rollback

- Sound drivers and tray: from DOS, `C:\WINDOWS\TEMP\SNDBK23.BAT`.
- Firmware: `C:\bs\P2H21_btui7.uf2`.
- Remote agent: `C:\WINDOWS\TEMP\V9XAGNT.OLD` and `V9XSHOT.OLD` (v0.19.0), copied over the `.EXE`s in `C:\V9XREMOTE` from DOS.
- T130X: the shipped driver is installed; `C:\WINDOWS\TEMP\T130X.OLD` is the same file.

## 5. Then

Retro for the 12-23 batch (Sonnet) is owed. Then the running order in `docs/worklist.md`: shared RAM pools, T130X waits, a DOS way to update.

## 6. Work list count, 12-23

94 open: 8 now (running order 1-3), 47 next, 39 later. 124 done since the list was rebuilt on 12-02. 8 GitHub issues open.

| Date | Open | Done |
|---|---|---|
| 12-06 | 77 | 86 |
| 12-13 | 94 | 96 |
| 12-18 | 109 | 102 |
| 12-20 | 100 | 112 |
| 12-23 | 94 | 124 |
