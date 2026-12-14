# Next session, from 2026-12-13

Prescribed work goes to a cheaper agent: Opus diagnoses and writes drivers; Haiku commits and pushes; Sonnet researches and writes up; no Fable unless the owner says.

## Update, end of 12-13 (later session)

Card: firmware door3 (Dec 13 18:44:33; recovery `P2H21_print3.uf2`), `DAYNAIOS.VXD` v3, `DOCKCOM.VXD` with the
doorbell, Windows LEAN.

Done: DOCKDOS published; DAYNAIOS slot bug fixed and republished; DOCKCOM; COM2 corruption traced to the USB
receive and fixed (0043); doorbell; work list regrouped 98 to 91 items. Results:
`docs/captures/2026-12-13_dockcom_card/`.

Open, in order:

1. Bursts over ~1 KB lose bytes between the U232 and the Pico: hardware flow control first.
2. Windows restarted around one BlueSCSI restart (11.7 min uptime), unexplained: capture next time.
3. `COMTEST` to `dist/`; DOCKCOM INF.
4. Then the next work-list subsystem.

Owner's standing points: polling costs the bus, so the Pico does the work; every build has a unique identity
(the FW Version line); learnings are captured at publish; the owner is a QA professional.

## Card state now

- BlueSCSI firmware `P2H21_print3` (patches through 0042, plus `tinyusb-0.21-rp2-abort-xfer.patch`).
  Recovery: `C:\bs\P2H21_print2.uf2`.
- Windows, boot menu default LEAN. DaynaPORT agent .71, 3Com .62 (the owner re-added the 5160's address
  reservation in the Deco app on 12-13; a silent .71 is checked there first).
- `C:\DOCKDOS.COM` is the 3,347-byte build (md5 245d021b...); previous one `C:\WINDOWS\TEMP\DOCKDOS.OLD`.
- C: root cleaned: 207 entries, 354 MB free. Old root files on the PC only, `card_archive/2026-12-13_root/`
  (untracked). Scratch disk = BlueSCSI disk `MS-DOS_6`, E: while the Yamaha, MO and scanner are off:
  `E:\SCRATCH\` (holds `TSCSI.SYS`). Test files never in C:\.
- Printer: Brother M-1009, one sheet by hand. Quirk: after going offline it prints a line or two, then faults
  until power-cycled (`docs/captures/2026-12-13_dockdos_card/README.md`). Owner: not worth hours.

## Done 12-13

- GitHub sweep; `repo_check.py` STALE check; retrospective for 12-11; #50 status block; BSMON in `dist/`.
- DOS/Windows pairing rule and guards: `docs/dos_windows_driver_pairing.md`.
- `DOCKDOS.COM` LPT2 on the card: every byte delivered; paper out and error reported to DOS; `/S` status.
- Firmware 0042: a NAKed control request no longer freezes the dock (proven: paper-out, no wedge).
- `card_flash.ps1`: md5-named staging in `C:\WINDOWS\TEMP`, read-back, waits up to 3 min for .71.
- In-place flash acceptance list: `docs/bluescsi_inplace_flash_acceptance.md`; upstream has no host-side
  flash (`docs/bluescsi_upstream_inplace_update_2026_12_13.md`).
- X53 on the bed (Opus): the 16 bpp screen is already a RAM frame; 16 s is conversion, paging (bed 0 KB free)
  and SHOT's file write. Faster converter pixel-identical, no bed gain; unmerged in worktree branch
  `worktree-agent-a337d4e62289548e1`. `docs/captures/2026-12-13_x53_bed/` (in that worktree).
- Owner's ideas recorded (`docs/bluescsi_remote_ideas_2026_12_13.md`, work list): files to and from old
  machines first, SCSI media archiving, LRDP (structure-only remote desktop), USB devices as native ports.

## Next, in order

1. **NetDrive on the 5160 under DOS** (owner: small). Server from brutman.com/mTCP/mTCP_NetDrive.html on the
   PC; DOS boot (`bootmode.ps1 dos`), `DP.COM` packet driver, mount an image, copy a file each way. Then ask
   Mike Brutman (via the owner) whether the protocol is documented.
2. **X53 card run** (Windows): `X53A.EXE` base vs new driver, then time SHOT against its BitBlt; keep the
   worktree diff only if the card gains. Likely real fix: a 16 bpp SHOT or an unpageable frame.
3. `[DOSPROMPT]` menu entry; COM2 in `DOCKDOS`; DOS access to the SCSI drives (`TSCSI.SYS` from E:\SCRATCH
   on `T130ASPI.SYS`).
4. Bed agent (Opus): X2, DirectDraw off-screen surfaces at 16 bpp - owner to confirm.
5. Publish `DOCKDOS` to `dist/` with a dual-boot README section (proven on the card).

## Open

- Flash acceptance rows 3 (build ID in the firmware), 5 (bad-image recovery) and 6 (tray tool).
- Why .71 takes ~2 min after a BlueSCSI restart.
- `features/bluescsi.md`: a "where this is going" section (multitool; USB devices as native ports).
- Brother quirk fix if ever wanted: nInit pulse when paper-out clears.

## Late 12-13 additions

- Retracted: "the dock's port fails at 57600". The firmware's U232 codes match Linux's for 0711:0230; the PC end is the UDS10 serial server, whose rate stays at its configured 115200 whatever the PC asks, so the garbled run was the rig. To test bursts at a slower rate, set the UDS10's serial rate (its web/telnet setup) to match, then rerun 16 KB at 57600 and 38400.
- COMTEST published (`dist/comtest/`, baud argument added); `DOCKCOM.INF` checked on the card (same keys as `DOCKCOM.REG`).
- Repo-hygiene 12-13: `features/bluescsi.md` stops at patch 0041 and does not mention DOCKDOS, COMTEST, DOCKCOM or 0043 (Sonnet job). #50 status block and a comment are owed; the draft is with the owner, not posted.

## Late 12-13, CH340 cable (second session)

- #50 status block rewritten (owner-approved), the two 12-13 comments deleted. First dock is the Targus PAEPR090 (owner); fixed in the 12-13 capture READMEs and `dist/dockdos/README.md`.
- Owner's idea: a WCH CH340 USB serial cable (1A86:7523, product "USB2.0-Ser!") in a dock USB port, looped by a female-female null modem (arrives 12-14) to the dock's serial port. Also serves BlueSCSI owners with a cable and no dock.
- Firmware, uncommitted in `C:\bs\src`: both serial chips through one `sport` each; CH340 driver from Linux `ch341.c` (`references/linux_ch341/`); 1Ch CDB byte 2 = serial unit (0: the dock's port, else the cable; 1: the cable); status byte 45 = chip; cable receive ring 4 KB (heap); descriptor log carries on past a missing manufacturer string.
- `wch1` flashed (Windows, TBGET reboot): boot 1 enumerated everything with the CH340, then the BlueSCSI log stopped at 5.7 s and Windows crawled; boot 2 (power cycle) stopped enumerating after the first dock device. CH340 unplugged, boot 3: whole dock up, MCT and USS720 up. Logs: scratchpad only, copy to captures when the test runs.
- `wch2` (`C:\bs\P2H21_wch2.bin`, FW Version Dec 13 2026 23:07:04, md5 1ab36e89...): no break-register read, which a clone refuses with a STALL (suspect). Not flashed.
- Flashing under Windows makes the BlueSCSI's devices leave the bus under the running SCSI layer (owner): flash from the DOS boot from now on. `card_flash.ps1` still restarts under Windows: change it first.
- `fw_build.ps1` gives every build a new FW Version (an incremental build had kept the old one). Card runs `wch1` now.

Next, 12-14: DOS-route flash of `wch2`; boot without the CH340, plug it in after start-up, `CH340: up` in the log; null modem; a 5160 test program for unit 1; loop both ways at 115200/57600/38400, with and without flow control; then the CH340 present at power-up.

## Late 12-13, sound test and DOS flash route

- `snd1` (`C:\bs\P2H21_snd1.bin`, FW Version Dec 13 2026 23:43:42, md5 28ac4417...): `wch2` plus a USB Audio Class 1 test tone. Only with `bluescsi.ini` [SCSI] `DockSoundTest=1`: claims the audio chip, checks 2 ch 16-bit with 48 kHz, sets the streaming alternate setting (and the rate only if the device offers several), sends a 1 kHz tone, one 192-byte packet per frame, logs packets per 10 s against 10000. Untested.
- TinyUSB 0.21 patch `bluescsi/firmware/tinyusb-0.21-rp2-iso-sof-sync.patch`: an isochronous packet waits for the next SOF (`SIE_CTRL.SOF_SYNC`), applied in the toolchain copy. The 0.21 RP2 host already sends isochronous endpoints through EPX with their type.
- Upstream TinyUSB's `audio_host` example built for RP2350 (`C:\bs\tinyusb_audio_host_pico2.uf2`, hub support on); not needed now the test is in our firmware.
- `card_flash.ps1` rewritten for the DOS route (stage in Windows, `bootmode dos`, TBGET reboot under DOS, check the log for the image's FW Version, `bootmode windows` on the entry it came from). `bootmode.ps1` finds the agent on either address (.71 Windows, .62 DOS) and keeps the current Windows entry. Both untested beyond `status`: TBGET under DOSNET's ASPI not yet run.
- Owner: one dock device at a time, or all enabled with the contention written down; the menu sets limits by machine class; a single USB device without a dock is a main case.

Next, 12-14: `card_flash.ps1 C:\bs\P2H21_snd1.bin` (first run of the DOS route: watch it); CH340 hot-plugged, loop test; then `DockSoundTest=1`, restart from DOS, headphones on the dock's audio out, read the packet counts with and without network traffic.

## 12-14 session

Logs: `docs/captures/2026-12-14_dock_sound/`. Results table: `docs/dock_sound_plan.md`.

- Dock sound works: snd2 (FW Version Dec 14 2026 10:05:08, md5 dc0ad8a9...) played a steady 1 kHz tone out of
  the dock's C-Media audio, heard on the 5160's speakers. snd1 never played: it read `DockSoundTest` before
  the SD card was mounted (snd2 reads it in `platform_post_sd_card_init()`).
- Contention, packets per 10 s of 10000: idle ~99%, disk only ~99%, disk + network ~63%, network only ~53%.
  Network bulk takes the frames, disk does not; likely the one shared EPX transfer slot, not proven. Buffering
  cannot fix a missed iso frame. Fix: iso packet first in each frame, or limit network while sound plays. Owner:
  the two rarely coincide; web audio could be cached to disk first. 157 KB/s is the fastest DaynaPORT transfer
  seen here; the old ~120 KB/s ceiling was the disk.
- Flash routes: the DOS route in `tools/bluescsi/card_flash.ps1` (63a2f82a) cannot work. `TBGET.EXE` is a Win32
  program ("This is a Windows NT character-mode executable" under DOS) and the script reported "restart sent"
  unchecked; nothing was flashed by it. snd1 went in by the owner power-cycling with the 5160 in DOS. `TBGET 1 5
  -reboot` from Windows worked 3 times on one boot (agent back after 31, 15, 31 s; no crawl). One `TBGET -put` of
  snd2 stopped at 1355 of 1657 blocks (693,760 of 848,044 bytes) while reporting success, cause unknown; the
  read-back `FC /B` caught it, the file was deleted with `TBGET -del`, the retry (74 s) verified. Owner wants both
  routes: Windows (pause DAYNAIOS.VXD, DOCKCOM.VXD, BSMON SCSI traffic, restart, resume, local on the 5160) and a
  16-bit DOS TBGET (restart + log read through the DOS ASPI driver; tested on the T130B only).
- Faults, causes unknown: Windows came up at session start without the BlueSCSI (no DaynaPORT at .71, TBGET
  status 82 = no device; agent on the 3Com .62); restarting the 5160 fixed it but stuck at "Please wait while
  your computer shuts down" and the owner powered off. wch1 logs stopped early (3.2 s, 2.6 s, after "USB port:
  device connected"). First snd1 boot: "Wi-Fi key refused once ... connection failed" with an unchanged
  `bluescsi.ini`; the next boot connected (wired Ethernet used both times).

Next: decide the sound priority (frame-priority scheduling vs the one-device selector); CH340 loop test when
the null modem arrives; repeat the tone test on the ACP45EUZ dock; DOS TBGET; Windows quiet-flash route; fix
`card_flash.ps1` (owner).

Late 12-14:

- Sound and network together done: 99.7%+ of sound packets under load (`docs/dock_sound_plan.md`, Results).
- Card runs snd9 (FW 11:39:37) with the tone off. Committed 03e47e34, 7e6beb6c.
- Small spare USB hub (Philips ISP1521 hub + USS720 parallel, no network port): Windows 11 stopped it with
  Code 43 on three ports. To be tried on the 5160.
- Next: Targus ACP45EUZ is the owner's preferred second dock.
- Hub crash found and fixed 12-14 afternoon (diagnostic build hub1): unplugging the first dock panicked the BlueSCSI (TinyUSB "buf_ctrl already available"); two other hubs at start-up kept it off the SCSI bus. Same fault; now a counted take-back.
- Targus ACP45EUZ: hot-plug, restart and unplug all work; its PS/2 device never enumerates. Small hub fine. No interrupt flood.
- Found via the 3Com agent (.62) while .71 was silent; the log is saved only between SCSI commands, so hub1 saves it in the first minute.
- Wi-Fi first join refused during USB start-up with a hub (recovered by about 11 s). Wi-Fi fallback on cable pull works (12-10); the 12-14 loss was the unplug crash. Not investigated.
- In test: AX88772 Ethernet (ax2, FW 12:58:17). Details: docs/dock_hubs_2026_12_14.md

## Late 12-14: Targus drivers, interrupt storm fixed, lp1 left the BlueSCSI off the bus

- `tg3` (13:40:25, C:\bs\P2H21_tg3.uf2) is the last good firmware: ASIX, PL2303 serial, PL2305 printer port, sound and a CH340 present at power-up all came up; interrupts ~4,000/s (was 108,000/s: idle bulk INs passed EPX between them on every NAK; fixed in hcd_rp2040.c with a per-frame NAK mask). Control-transfer watchdog (2.5 s) added in hcd_rp2040.c + usb_host_log.cpp.
- `lp1` (13:46:55) = tg3 + serial loop self-test (`DockSerialLoop=1` in bluescsi.ini, now on the SD card). After staging, the SD card listed only bluescsi.ini and the staged .bin (all logs gone); restart left the BlueSCSI answering st 04, then after a full power-off it is absent (st 82). Cause not known: lp1 itself, or the update.
- Next: recover with tg3 UF2 by BOOTSEL; read the SD card in a reader (logs, staged file); then try lp1 on the desk first. Nothing from tg1-lp1 is committed yet (C:\bs\src and the TinyUSB tree are uncommitted).
- CORRECTION, same evening: not a bad flash. With the CH340 unplugged the BlueSCSI answers the Toolbox (tg3 still runs), but the SD root holds only bluescsi.ini and the staged lp1 .bin: NE51.hda (DaynaPORT), the logs and probably the MS-DOS_6 image are gone, hence no .71. Last SD operations before: `TBGET 1 5 -del bluescsi.ini`, then `-put` of the new ini, then the lp1 staging. Suspect the Toolbox delete (also used by card_flash.ps1). Do not write to the card: owner reads it in a reader first, recover if needed, restore NE51.hda, delete the staged lp1 .bin.
