# Session log

One entry per session, newest first: the work list before and after (`python tools/worklist_count.py`), what closed, what was added, what was delivered.
Detail stays in the linked pages.

## 2027-01-02

### Evening

Open items: 48 at the start, 49 at the end.

**Closed:** our published drivers, checked side by side. Its leftover, a skill for the next driver, is its own item. maniek86 thanked.

**Delivered:**

- DOS drivers `T130ASPI` 6, `N53CASPI` 4, `TMCASPI` 7, `WD33ASPI` 4 ([tests](captures/2027-01-02_dos_drivers_shared_card/README.md)): a hang with the T130B's BIOS, and a stuck drive that took the others away. `T130ASPI` 6 proved on the 5160.
- A version number in the five Windows disk drivers ([how](captures/2027-01-02_driver_versions/README.md)); `T130X` 11 and `XTIDEMP` 10 run on the 5160.
- [`TICKTEST`](../dist/ticktest/README.md), a test for a driver and a card's BIOS at once.
- The five ZIPs replaced: `T130B` and `N53C400` at 2 downloads, `TMC850`, `WD33C93` and `XTIDE` at 1.
- A lighter V9x agent, in 86Box and on the 5160: 112 KB instead of 625, and a hung DOS start now times out ([tests](captures/2027-01-02_lighter_v9x_agent/README.md)).
- maniek86 told of two faults in the M8SBC-486 disk BIOS ([post](https://github.com/maniekx86/M8SBC-486/discussions/4)).

**Corrected:** the 3Plus fault was not a drive that ignores ATN. Vortex286 has a BlueSCSI, and `EnableSCSI2=0` makes even version 1 work; he then found `PhaseChangeDelay=27` is enough, and faster
([results](captures/2026-12-30_wd33c93_drivers/real_cards_2027_01_01.md)). Only WD33C93 cards are affected; the 5160 is not. The card's own BIOS needs no delay at all, so our driver can do better: added to the list. [Told and thanked](https://www.vogons.org/viewtopic.php?p=1466164#p1466164).

### Morning

Open items: 98 at the start, 44 after the sort with the owner: 9 finished or answered and moved out, the rest merged by area (the sort had buried some of the owner's ideas: preservation of old disks and network disks got their own items back, and three parked ideas joined the list), 5 dropped or folded into the retro rule. 1 waits for a keep or drop.
Fewer lines, not less work: most items now hold several jobs (owner).
Added to existing items: WarpStream as the video target, a player for any card, our own CD writer.
Full text of the old items: [list before the merge](archive/worklist_before_merge_2027_01_02.md).

### Afternoon

Open items: 45 at the start, 48 at the end.

**Added:** our BlueSCSI features on the cards BlueSCSI lists; a pretend BlueSCSI and dock in 86Box; other machines that run our Windows 95.

**Closed:** the blue screen on restart, seen since December; the short-write fix in the other five SCSI drivers; the tray program without a BlueSCSI.

**Delivered:**

- Mach8 driver version 10: no blue screen when Windows shuts down or restarts ([cause](captures/2027-01-02_mach8_after_disable/README.md)). On the 5160.
- `N53CX`, `N53CASPI`, `TMCX` with the short-write fix, and the tray program, in the repository and the release. The release counts for `N53C400.ZIP` (2) and `TMC850.ZIP` (3) start again.
- XT-IDE driver for cards in the default "Hi-Speed" setting: [works in 86Box](captures/2027-01-02_xtide_hispeed/README.md), same speed as before on the 5160, published; `XTIDE.ZIP` replaced at 3 downloads.
- maniek86's homebrew 486 board, which runs our Windows 95: page and sources read ([notes](resources_and_sources.md), section 11); named on the front page.
- DOS drivers for the Future Domain, Seagate and WD33C93 cards: a lost byte is noticed on slow reads too ([tests](captures/2027-01-02_lost_byte_check/README.md)). `TMC850.ZIP` and `WD33C93.ZIP` replaced at 1 download each.
- Simon and [Vortex286](https://www.vogons.org/viewtopic.php?p=1466153#p1466153) told about the new DOS drivers.
- Michael Dale told that both of his fixes work here ([reply](https://github.com/michaeldale/V9x-Remote-Agent/pull/4#issuecomment-8310303248)).
- Michael Dale merged the screenshot strips for his next release; his two fixes tried here, same speed on the 5160.

**Corrected:** the Windows SCSI drivers were thought to need the same check; Windows reads again by itself. Our pages said the XT-IDE driver declines a "Hi-Speed" card. Windows stops starting instead. The pages warn now.

**Problems:** the first answer to the blue screen, closing the DOS session first, only hid it: 32 good restarts of 32 with the fault still there.

### Later the same day

Open items: 44 at the start, 45 at the end.

**Closed:** the T130B write fault (Windows and DOS); Nero off the 5160, with 77 registry keys its uninstaller left; stuck DOS sessions: cause found.

**Added:** quiet mode for archiving and CD writing; a lighter V9x agent.

**Delivered:**

- `T130X.MPD` 10 and `T130ASPI.SYS` 5: a write with too little data no longer spoils the next sector ([tests](captures/2027-01-02_short_write/README.md)). Found by [comparing our drivers](published_drivers_side_by_side_2027_01_02.md). The Windows one runs on the 5160.
- The hidden DOS session that blocks shutdown ([what it is](captures/2027-01-02_spare_dos_session/README.md)).
- Screenshots in strips offered to the V9x Remote Agent ([pull request 4](https://github.com/michaeldale/V9x-Remote-Agent/pull/4)).
- Background for XT-IDE error recovery ([notes](research_xtide_error_recovery_2027_01_02.md)).

**Problems:** closing the hidden session and then using DOS again crashes Windows; it is safe only as the last step before a restart. The agent's own fix has to be built that way.

**Corrected:** the agent's idle cost was called high; measured, it is nothing.

## 2027-01-01

Open items: 97 at the start, 98 at the end.

**Closed:** 32-bit transfers in our SCSI drivers; the two 86Box requests.

**Added:** Dawicontrol MACH 1 and MACH 2 in 86Box (parked); 86Box after the merges; Trantor T128 in 86Box (low priority).

**Delivered:**

- Both 86Box requests opened and merged the same day, T130B and Mach8 (35 merged now): [#10841](https://github.com/86Box/86Box/pull/10841), [#10842](https://github.com/86Box/86Box/pull/10842).
- First real-card results for the WD33C93 DOS driver (Vortex286). His 3Plus failure repeated in 86Box and fixed in version 2, DOS and Windows ([record](captures/2027-01-01_wd33c93_no_attention/README.md)).
  `WD33C93.ZIP` replaced at 4 downloads, so its count starts again.
- The Dawicontrol cards: port map read from the maker's BIOS ([notes](research_dawicontrol_2027_01_01.md)).
- Trantor T128: its BIOS shows the card has no block buffer, unlike 86Box's model ([notes](research_t128_2027_01_01.md)).
- Dock sound, disk and network at once on the 5160: sound loses notes, the disk wins ([run](captures/2027-01-01_sound_disk_network/README.md)).

**Problems:** the 5160 froze while idle, cause unknown ([record](captures/2027-01-01_idle_freeze/README.md)); a DOS session stuck after the sound test blocked shutdown.

**Corrected:** the 12-29 freeze was blamed on a BlueSCSI file list; the Yamaha CD-RW was wrongly reported missing (the tool used never lists CD drives).

## 2026-12-31, evening

Open items: 100 at the start, 97 at the end.

**Closed:** Mach8 blue screen after a colour-depth change; `M8DD32.DLL` from committed source; XT-IDE refused commands.

**Delivered:**

- Mach8 driver at 16-bit colour: shapes about 2x, flood fill 5x, on the 5160 and [published](captures/2026-12-31_mach8_spans/README.md).
- XT-IDE driver that answers refused commands, and the print monitor that keeps its commands: proved on the 5160, [published](captures/2026-12-31_apix_crash/README.md).
- Both [86Box requests](captures/2026-12-31_86box_two_requests/README.md) tested on final builds, wording approved, branches pushed; not opened yet. Four measured Mach8 behaviours that upstream had lost are back.
- Our own 86Box: `version/next` merged (Windows start 137 s before and after), one palette on the Graphics Ultra as on the card.

**Corrected:** our October pattern fix in 86Box read each word the wrong way round; `M8X60` had never been loaded on the 5160.

## 2026-12-31

| | Current | Later | Open |
|---|---|---|---|
| Start | 62 | 34 | 96 |
| End | 66 | 34 | 100 |

**Closed:**

- T130B drivers: the fixes from the Rancho drivers.
- One SCSI page.

**Added:**

- Published drivers: missing fixes, and one run each in standard 86Box (from the retro).
- A byte lost while reading the BlueSCSI through the T130B: find the cause.

- 32-bit transfers in our SCSI drivers.
- Blue screen in `APIX`; the Mach8 colour-depth blue screen; `M8DD32.DLL` from committed source.

**Delivered:**

- One kind of page for each SCSI card, cards grouped together on the front pages; releases corrected.
- Rancho thread: the T130B added to the first post; rasz_pl's unknown chip answered (NCR 53C90 family).
- T130B drivers: DOS version 3, Windows version 8. The DOS one works in standard 86Box, where the published one failed; both proved on the 5160 at the same speed as before.
- XT-IDE driver: own VOGONS thread and a zip on Releases, so downloads are counted. Home-page line on three older posts.
- `WD33X.MPD` reported to Microsoft as a false alarm; Vortex286 told.
- How long the disk drivers hold Windows up, measured: 72-78% of the time during heavy disk work, either disk.
- Downloads: `T130B.ZIP` replaced, so its count starts again at 0 (it was 5).
- [Retro](retrospective_2026_12_31.md).
- T130B card proved to take 32-bit reads: 445 to 586 KB/s in DOS. Test only, not published.
- T130B drivers again: DOS version 4, Windows version 9. 32-bit moves (DOS reads 445 to 581 KB/s, writes 434 to 559), and a [lost byte](captures/2026-12-31_lost_byte/README.md)
  is noticed and read again; the older DOS version could hand it over as good. `T130B.ZIP` replaced at 2 downloads, so its count starts again.
- Boot drive speed: driver at about 90% of the bus limit, two Windows settings tried and put back, slow opens in big folders found ([figures](captures/2026-12-31_xtide_speed/README.md)).
- The [lost byte](captures/2026-12-31_lost_byte/README.md) traced to the BlueSCSI's handshake: test firmware loses none in 400 rounds, 18 before. Not final: the 5160 stalled once while it ran.
- Rancho, Longshine and Corel drivers version 2, DOS and Windows: 32-bit moves, a lost byte is noticed; 86Box only. `N53C400.ZIP` replaced at 5 downloads.
- Future Domain and Seagate DOS driver version 5, 32-bit reads, 86Box only; `TMC850.ZIP` replaced at 3 downloads. Its test program timed too coarsely; corrected, and the older figures marked.
- The 14:00 stall was a [blue screen in Windows' ASPI layer](captures/2026-12-31_apix_crash/README.md), most likely set off by our `TBGET`; `TBGET.EXE` version 2 published. The same fix made in the print monitor and seven other programs, not run yet.
- Sent: Simon (VCF, new DOS driver and test program), Michael Dale ([GitHub](https://github.com/michaeldale/V9x-Remote-Agent/pull/2#issuecomment-8258492308), screenshots, Mach8 and DirectX links).
- 61 old test folders deleted, 24.9 GB freed.
