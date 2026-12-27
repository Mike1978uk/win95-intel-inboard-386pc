# Next session - after 2026-12-27

**Opus (main):** driver code, diagnosis, card runs. **Haiku agent:** every commit and push, exact paths,
PowerShell. **Sonnet agent:** write-ups and chores, no commits, no diagnosis. **No Fable** unless the owner says so.
Card agent: `v9xctl.ps1 -Host 192.168.68.71 -ConnectTimeoutSeconds 60`; settle first: `C:\M8IDLE.EXE 10 10 600`.

On the 5160: firmware `mem1`, `T130X.MPD` md5 `37BE00C4...`, both as published. AUTOEXEC.BAT is the original. All 14 SCSI devices.
Left in `C:\WINDOWS\TEMP`: T130X.CTA, AUTOEXEC.ORG, COUNT3.WAV, BSCOLD.TXT, DYN.REG; also `C:\SIV589`.
**On hold (owner): scanning and CD-RW tests.**

## 1. First, with the owner at the machine (a hang needs the power switch)

1. **Split-request SCSI driver**, `drivers/t130b_mpd/build_cut16n/T130X.MPD` (md5 `7DFAB616...`): rollback armed, device list, network with the disk
   busy, then every disk, the Jaz several times and once after its motor has stopped. If good, publish.
   docs/captures/2026-12-27_always_split_5160/README.md
2. **#50, what is left:** start with the dock unplugged; forget and pair the headset again; Windows start-up sound; the clock's speaker icon.

## 2. Waiting on the owner

- [ ] Send Simon `tools/fdprobe/FDPROBE.EXE` with the note in `docs/draft_simon_fdprobe_2026_12_27.md`
- [ ] Offer the Future Domain card and the disconnect fix to 86Box, or wait for Simon's report (recommend: wait)
- [ ] Wording of the BlueSCSI upstream offer: `bluescsi/firmware/upstream/PR_DRAFT.md`
- [ ] MicroWeb+ on screen; tray Wi-Fi join with the key; cold start; router page; graphics trip (X45, B2-B5, X50/X51, X18/X31, X30)

## 3. Unmanned

- Explorer scrolling, X2/X3, A3 on the Mach8 bed; the Mach32 bed (bed_launch refuses it until the `uuid` line goes from its config; use `build`)
- Pauses of about 8 s in `SGTEST` with a second program on the same disk: seen with the published T130B driver too, bed only, cause not known
- Retry in `tools/bluescsi/disk_with_net.ps1` when the agent does not answer

## 4. Done 12-27

- Future Domain TMC-850M modelled in the 86Box fork (`8399e1b5d`); v8.5 BIOS and `fd8xx.mpd` work on it. docs/captures/2026-12-27_tmc950_bed/README.md
- 86Box: a target that disconnects lets go of the bus without being polled (`ed514bb53`); T130B model too
- `FDPROBE` written and run on the model. `M32DAY1` read from the wrong address: fixed, not run since
- T130X: a drive stays closed after it disconnects behind a split request; splitting only on the network's SCSI ID
- #50 headset checks, status posted. SIV files sent to Ray; replies sent to Vortex and Simon

## 5. For the retro

Check a far-pointer inline in the listing before trusting a timing. Prove the emulator's disconnect before blaming the driver. Read what the vendor driver does
before planning our own. Test every drive type, not only the one being sped up.
