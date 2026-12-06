# Next session — 2026-12-07 (branch `t130b-miniport`)

Prescribed work goes to a cheaper agent without being asked: Opus diagnosis/driver code; Haiku every commit and
push (exact paths, `git commit -F`, push from PowerShell); Sonnet research and write-ups, no commits.

## Repo tidy, 2026-12-06 (on `master`) — read first

Repo-wide work is on `master`; feature branches only while building. Done and pushed: upstream page, download
lists with install READMEs, DaynaPORT+ for Windows on the homepage, 12 issue bodies rewritten (31 of our
comments hidden), progress page `features/progress.md` (rerun `python tools/progress_page.py` after any issue
status change). Contact: Andrei Kazialetski, [avkghost/...#1](https://github.com/avkghost/daynaport-scsilink-windows-driver/issues/1) —
report replies, never answer without the owner's word.

Owner's priority for next session (12-06): TLS, Andrei's items (receive checks, multicast test), then
exploring Bluetooth on the BlueSCSI (worklist "#50 Bluetooth on the BlueSCSI": the Pico 2 W's own radio).
USB (the Goal below) follows once the powered OTG cable arrives (expected 12-07).

Open, in order:
1. **TLS review** (Sonnet, started 12-06): `docs/bluescsi_tls_review_2026_12_06.md`. If it exists uncommitted,
   check its fit-with-our-patches table, then commit it with `docs/worklist.md` (TLS item updated) via Haiku.
2. **DAYNANET receive checks** (worklist, from avkghost's code): reject records over 1518, count garbled ones.
   Bed, then one card boot; same throughput expected. Add the multicast (0x0D) test to the worklist with it.
3. Owner decisions still open: #41 pacing of T130.MPD/3C509B; LICENSE naming the Mach8 GPL-3.0; ATI Win3.x
   binaries; patched Microsoft twist/tunnel binaries (scripts only now). The 3C509B stays fitted until the owner pulls it.

## Goal

USB on the 5160 through the BlueSCSI (#50, `bluescsi/USB_PLAN.md`, DESIGN.md §4): the Targus dock
(hub, ADM8515 Ethernet, PL2303 serial, printer port) and every USB device we can, as SCSI LUNs. Upstreaming
comes after the BlueSCSI work (owner, 12-05).

## Waiting on

**A powered OTG adapter** (owner ordering). The BlueSCSI (internal Desktop 50-pin board) feeds the Pico's VBUS
(`+5VP`) from the Berg (J3, through D2) or SCSI TERMPWR, then D1 and jumper J8 `EPWR`: the USB socket sits a
diode or two below 5 V, so two card readers stayed dark and the self-powered dock never attached. Without J8
the Pico runs from the USB socket alone. D1 keeps USB 5 V off the bus, so Berg and USB power together are
safe. **Do not fit J7 `TERM_BCKF`**: it bypasses D1 through F3 and feeds USB power out to TERMPWR and the
Berg rail. Not measured: the socket voltage (multimeter across the OTG
adapter's USB-A pins 1 and 4).

## Card state now

- BlueSCSI runs firmware `_v` = DaynaPORT `_m` + patch 0009 (USB host, `BLUESCSI_USB_HOST=ON`). Network
  unchanged and working. `log.txt` shows `USB host: running`; no `USB port: device connected` yet.
- Roll back: `tools\bs_flash.ps1 -Image dist\daynaport\BlueSCSI_Pico_2_DaynaPORT.bin -Suffix m`.
- DaynaPORT the only NIC (3C509B disabled); DNTRAY at startup. Agent `v9xctl.ps1 -Host 192.168.68.71`.

## Done 12-05 (late)

- `dist/daynaport/` package + install steps, write-up with the 3C509B comparison
  (`docs/daynaport_network_writeup.md`); `dist/mach8/` refreshed to the card's m8x52 build.
- `.gitignore` no longer hides EXEs under `dist/`; SCSICACH.EXE and ECPPROBE.COM added.
- Firmware patch `bluescsi/firmware/0009-*`: host build, logs root-port connect/disconnect, then per
  device VID:PID, strings, interfaces and endpoints. Default build still byte-identical to the shipped `.bin`.
- `tools/bs_flash.ps1`: flash from the 5160; reboots only when the SD copy reads back identical, then
  fetches `log.txt`. Put 685 KB in 60 s (block mode; was 109 s).

## Next, in order

1. Powered OTG adapter in; plug the dock (then a card reader); `tools\bs_flash.ps1` is not needed - read
   `log.txt` (`TBGET 1 5` lists it; any SCSI command saves the log). Expect connect, then one block per device.
2. If nothing connects with 5 V present: check the host build's port setup (RP2350 host init, the
   tuh_task call from `platform_poll`) before anything else.
3. From what the dock reports, pick phase 2: ADM8515 Ethernet as a DaynaPORT back end, or USB storage LUN.

## Builds

- Firmware: `bash /c/bs/build_p2h.sh` (host, `C:\bs\P2H`), `bash /c/bs/build_p2d.sh` (device, `C:\bs\P2D`).
  Source `C:\bs\src`, local branch `daynaport-doorbell` (commit 9034dca), identity per command.
- Log privacy: `log.txt` names the WiFi SSID; do not copy it into `docs/` unredacted.
