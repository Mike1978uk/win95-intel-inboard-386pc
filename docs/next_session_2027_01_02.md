# Next session (written 2026-12-31, 21:15)

**Agents:** Opus does drivers and diagnosis; Haiku every commit and push; Sonnet research and write-ups; no Fable unless the owner says so.
Tokens count double until 3 January (owner).

## Do first

1. **Open the two 86Box requests.** The owner did the Settings check and approved the wording on 12-31. Both branches are pushed to the fork; Claude Code's permission check
   blocked the step that opens them, so nothing is on 86Box's GitHub yet. Ask the owner to allow it, or let the owner run these two from the project folder:

```
gh pr create -R 86Box/86Box --base version/next --head Mike1978uk:ncr53c400-t130b --title "SCSI: Make the Trantor T130B behave like the real card" --body-file docs/captures/2026-12-31_86box_two_requests/request_t130b.md
gh pr create -R 86Box/86Box --base version/next --head Mike1978uk:mach8-graphics-ultra --title "Mach8: Graphics Ultra fixes measured on a real card" --body-file docs/captures/2026-12-31_86box_two_requests/request_mach8.md
```

   Both merge cleanly into `version/next` of 12-31 (`25ca849c9`), which is 118 commits newer than the one tested; the merged result was not built. Then: rows in
   `features/upstream.md`, work list, and offer 86Box's storage page a link to ours.
2. **Go through the [retro](retrospective_2026_12_31b.md)** with the owner. Its suggestions are not on the work list.
3. **BlueSCSI lost-byte report:** [draft](draft_bluescsi_lost_byte_2026_12_31.md) for the owner to read and send.

## Done on 12-31 evening

Work list: 100 open at the start, 97 now. Completed items:

- Blue screen after a colour-depth change on the Mach8 (#58): fixed and published.
- `M8DD32.DLL` can be rebuilt from committed source.
- XT-IDE driver answers a refused command with a proper error: proved on the 5160, published.

Progress on items still open, and other work:

- Mach8 at 16-bit colour (`M8X64`): polygon 1.8x, ellipse 2.2x, flood fill 5x; on the 5160 and published (#49).
- Print monitor (`BSMON.DLL`) proved with a printed page, published. BlueSCSI firmware `files11` (`ack2`) loses no byte in 400 rounds, published.
- Our own 86Box: `version/next` merged, T130B ports `+6`/`+7`, Mach8 rules, one palette. Pushed (`9e00e1455`). Windows starts in 137 s before and after.
- [Session log](session_log.md), [86Box request tests](captures/2026-12-31_86box_two_requests/README.md).

## State of the machines

- **5160:** the owner is finishing for the day; shut down from Windows at about 21:15. Last start 842. Drivers: `M8X64`, XT-IDE and `BSMON.DLL` as published. `AUTOEXEC.BAT` normal.
  Old XT-IDE driver kept as `C:\WINDOWS\TEMP\XTIDEMP.OLD`.
- **Printer:** was at 192.168.68.60 on 12-31; its address moves.
- **Beds:** all closed. `vm_5160_dbg` was closed by the owner while Windows was shutting down: it may show the Startup Menu or run ScanDisk once.
- **To tidy, all made by us on 12-31:** `vm_prw95_a`, `_b`, `_base` (2 GB each; `_b` is the Windows 95 Mach8 test bed, keep it until the requests are merged), `vm_g_at`, `vm_g_dos`,
  `build_dec31` in both `86box_pr_*` folders (bad builds; `build_dec31b` is the tested one), `C:\msys64\tmp\pattfix.exe` and `scanonly.exe`.
- The program that runs beds is still `86box_next\build` (12-29). The new one is `86box_next\build_1230`; move the beds over.

## Mach8, before the Mach32 goes in

One visit with the owner at the monitor: B2-B5 clock and bus settings; X45 with the 640x400 letterbox; X50/X51 page flips and scrolling (code first); X18/X31; X30.
Without the owner: #49 leftovers (device bitmaps, colour brushes, engine polygon fill, colour compare); X2-X3 at 16 bpp; offer the palette fix to 86Box (A3).

## Waiting for answers

As in [the previous handover](next_session_2027_01_01.md): Michael Dale, Simon, rasz_pl, Microsoft's false-alarm report.
