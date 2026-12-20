# Next session (after 2026-12-20)

Standing rule: prescribed work goes to a cheaper agent without being asked (Opus: diagnosis and drivers;
Haiku: every commit and push; Sonnet: research and write-ups). One list: `docs/worklist.md`.

## Done 12-20 (all pushed unless marked)
- #43 measured and closed: I/O byte 2.750 / word 1.916 / dword 1.491 us per byte. Plain-DOS timer probes
  since September read double (BIOS mode 3); docs, skill technique 161 and driver comments corrected.
- BlueSCSI firmware 0073 (174 KB heap), 0074 (build name in the version line), 0075 (wired / Wi-Fi switches,
  owner-tested from the tray, failover kept while Wi-Fi is on). Tray: switches, wired item only with an
  adapter, scan hidden with Wi-Fi off.
- DOS agent on the DaynaPORT (.71), 3Com fallback; `bootmode.ps1` switches unattended.
- Card disk tidy: C: free 240 -> 1,086 MB.
- Waits audit (`docs/waits_audit_2026_12_20.md`). Simon emailed about Winstone (ledger).
- X52: polygon / ellipse fills at 16 bpp fixed on the bed (`fb16.c`), see the work list.

## Next, in order
1. **XT-IDE write waits** (#57, owner: "disk really does matter"): `drivers/xtide_mpd/build/XTIDEMP_w35.MPD`
   (both write waits 7000 -> 3500 passes, only change; source edit in `XTIDETR.ASM` uncommitted). On the card:
   M8IDLE settle, `tools/xtsect/XTWRITE.EXE base` (3 rounds, 2 MB, write-through), swap the MPD (back up the
   current one; rollback = DOS boot, copy back), restart, settle, `XTWRITE w35`. Ship if faster and clean.
2. **X52 on the card**: the fixed driver is installed and running as `M8X60.DRV` (93,648 B); the bench `card_x60`
   started 12-20 at session end. Read it: `tools\m8_card_cycle.ps1 -FetchOnly -Label card_x60 -CardHost 192.168.68.71`.
   Ran 12-20 (`card_x601`), but compared by default against `card_ati1,2` (ATI driver): not valid. Re-compare with
   `-FetchOnly -Label card_x60 -Against <last M8 16 bpp run, e.g. the M8X59 label>`.
   Pass = pixels same in all tests, FB16CHK 0; then commit is already done, move X52 to done. Fail = rename back
   to the previous driver (SYSTEM.INI display.drv).
3. **Firmware sw3**: the proxy line taking `GET https://` (uncommitted in `C:\bs\src\src\proxy\proxy_http.c`).
   Flash, test, commit as 0076.
4. **MicroWeb+**: stock MicroWeb 2.1 first run in DOS on the card (`tools/microweb/stage/` -> `C:\MWEB\`,
   `MWEB http://example.com`; owner at the screen; the DOS agent holds the DaynaPORT packet driver, so exit it
   first). Then fork as MicroWeb+ (credit jhhoward/MicroWeb, offer back upstream).
5. **USB section into the README** from `docs/draft_usb_parts_2026_12_20.md`; USB-host build into `dist/` first.
6. Wi-Fi SPIN run with Wired=0 (M8IDLE first); quiet the proven log lines.
7. Retro of this batch (Sonnet), deferred from 12-20 for tokens.

## Needs the owner
- M8FINE on/off grabs to judge: not taken 12-20 (bed wrap-up). Bed agent: `vm_5160_dbg` with the DaynaPORT line commented out
  for `build_gdb`, restore the cfg after; grabs to `docs/captures/<date>_m8fine_compare/`.
- MicroWeb first run at the screen; IE on screen for the README TLS shot.
- Simon's Winstone reply, when it comes.

## Card note
Never `v9xctl kill` a DOS session (WINOA386.MOD) or a program it runs: on 12-20 it left the DOS box
half-dead, the next restart stopped on "XCOPY32: You must quit this program" and the machine froze (owner power-cycled).
Stop a DOS job by making its next step fail (a file in the way), never by killing it.

## Bed note
`vm_5160_dbg` names `net_02_card = daynaport_plus`; the 12-01 `build_gdb` exe predates DaynaPORT+ and shows
"Unsupported Hardware". Rebuild `build_gdb` or comment the line out for automation runs.
