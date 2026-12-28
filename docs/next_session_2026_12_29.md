# Next session - after 2026-12-28 (00:40)

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60` (3Com fallback .62); settle first: `C:\M8IDLE.EXE 10 10 600`.
Before this: [`next_session_2026_12_28.md`](next_session_2026_12_28.md).

**State:** the dock work is finished and published; #50's only open part is the browser. The 5160 was told to shut down at 00:37 and left the network.

On the 5160: firmware `replug7` (0095, .bin md5 `e3c6065b...`), `DNTRAY.EXE` `ac024c81...`, `DNTEST.EXE` `0f47e844...`, `BSMON.DLL` `37ee58ca...`,
`DOCKSND.DRV` `bb005d6e...`, `T130X.MPD` `37BE00C4...`. Way back: `C:\bs\P2H21_replug4.uf2`, `C:\DAYNA\DNTRAY.BT1`.
Windows' sound device is still the dock, with the Sound Blaster taking over when the dock is absent. The owner's default is the Sound Blaster: ask, then set it in the tray.
**On hold (owner): scanning and CD-RW tests.**

## 1. With the owner at the machine

1. **At the next start, first (owner, 12-28; a Jaz disk is already in the drive): split-request SCSI driver**, `drivers/t130b_mpd/build_cut16n/T130X.MPD` (md5 `7DFAB616...`): rollback armed, device list before and after, network with
   the disk busy, every disk, the Jaz several times and once after its motor has stopped. If good, publish. docs/captures/2026-12-27_always_split_5160/README.md
2. Default headset level in the firmware 50 -> 75, as the 5160's `bluescsi.ini` has; goes in with the next flash.
3. MicroWeb+ on screen; graphics trip before the Mach32 arrives (X45, B2-B5, X50/X51, X18/X31, X30).

## 2. Unmanned

1. **Simon's card to 86Box**, branch `tmc950-pr` (`8c1211a7f`, local; the pushed copy is older). Done: Windows 95 starts without our interrupt 9 change; `SGTEST` 0 wrong.
   Left: start from the card's own BIOS on this build; machines without the card, and other video cards, unchanged (G2, G11); attach from Settings (G3);
   the owner's hands-on check (G10); BIOS image offered to the ROM collection; wording approved. Then tell Vortex.
   In `vm_tmcpr` start with `menudefault=OFFLINE`; that bed has no network, so run tests from start-up.
2. **BlueSCSI memory:** about 38 KB of dock buffers and the 32 KB sound buffer held only while in use. docs/bluescsi_ram_plan.md
3. **USB sticks and cards** as a network drive, after 2. docs/usb_storage_plan.md
4. Browser: JPEG to small GIF in the firmware, then TLS 1.3.
5. Mach8: Explorer scrolling, X2/X3, A3.
6. Printing to any wireless printer, then the set-up guide. Own TMC-950 driver from `t130x.c`.

## 3. Unexplained, not chased

- What silenced the dock on the fourth pull. The BlueSCSI now resets a silent dock, proven in a PC replay only.
- The BlueSCSI hung at the fifth USB restart (fixed: a lock was never freed), but its watchdog did not restart it and `err.txt` had nothing. Find out why.
- `finishRead timeout` appears once at start-up in some BlueSCSI logs, also before tonight's changes.
- After a full power-off the first Wi-Fi join failed and the second worked, 22 s after power-up. Worklist, Network.
- TinyUSB, read in the source and not seen to fail: closing a device leaves its transfer running on the shared endpoint; one wait for a stop has no limit (`rp2040_usb.c`, about line 380).

## 4. Waiting on others or the owner

- Simon answered 12-28: the 8-bit card is a Zenith Z-Station module, not ISA, so drop it. Reply sent 12-28; waiting for pictures of the AHA-1510A and the Compaq card. docs/aic6260_8bit_2026_12_27.md
- The safe-list line goes in the next published Windows image.
- Upstream offers and their wording (86Box, BlueSCSI `bluescsi/firmware/upstream/PR_DRAFT.md`): the owner reviews.
- #18 stays open for Andrew's disk-change report, a different question from the drive-size fix.

## 5. Tidying

- Status blocks on #18, #47, #51, #58, #60 date from 12-06.
- `dist/daynaport/README.md`: tray update called Preview in one place and Shipped in another (the clock too); "about two minutes" against 1 MB in 11 s measured.

## 6. For the retro (not run for this batch; include the BlueSCSI memory review)

- Real pulls found three faults that commanded resets had not. Repeat an action past the count of any fixed resource: the hang needed five restarts.
- Prove the command acted before counting it: the first five "resets" did nothing, because the old `DNTEST` ignored `set`.
- Publish a changed file and its checksum together: `DNTEST` went out with a stale line in `SHA256.TXT` for one commit.
- A page audit opens every page and reads it as a newcomer.
- A PowerShell helper named `md` is `mkdir`: name helpers Verb-Noun, and prove a check can fail.
