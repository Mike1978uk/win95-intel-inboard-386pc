# Prior art: a 32-bit Windows 9x disk driver for 8-bit XT-IDE / XT-CF

2026-12-06. Searches run from the project's tooling (web search and page fetch). Not an exhaustive
audit: no GitHub code search, no Lo-tech forum search and no VOGONS site search were available, only
a general web search that returns VOGONS, vcfed and other pages.

## Question

Before this project's `XTIDEMP.MPD` (first confirmed on the real 5160 on 2026-09-06), did any
Windows 95/98/ME protected-mode (32-bit) disk driver exist for 8-bit XT-IDE, XT-CF or Lo-tech
cards (any register map), so that Windows does not fall back to "MS-DOS compatibility mode"?

## Searches done

All by web search unless stated. Search 2026-12-06.

| # | Query | Result |
|---|---|---|
| 1 | Windows 95 XT-IDE protected mode driver 32-bit disk access 8-bit XTIDE "MS-DOS compatibility mode" | Microsoft background pages only; no XT-IDE driver |
| 2 | XT-CF Lo-tech Windows 95 driver 32-bit file access | Lo-tech wiki pages, VOGONS CF-on-PCMCIA threads; no driver |
| 3 | vogons XT-IDE Windows 3.1 Windows 95 XT hard drive 8-bit IDE protected mode driver | VOGONS threads on XUB with Windows 95; no driver |
| 4 | xtideuniversalbios Windows 95 miniport driver | XUB site and forum threads; no driver |
| 5 | "XT-IDE" OR "XTIDE" Windows 95 "compatibility mode" 8088 XT 32-bit driver none (extended) | vcfed and VOGONS threads below; this project's repo |
| 6 | github XTIDE Windows 9x driver .mpd OR .pdr XT-CF "Windows 95" | No XT-IDE driver repository. Unrelated Win9x drivers (WINUSB, boxv9x) |
| 7 | vcfed XT-IDE Windows 95 on 286 386 XT 8-bit IDE controller Windows 95 driver ESDI_506 cannot | Microsoft KBs, VOGONS threads below |
| 8 | lo-tech forum XT-CF Windows 95 Windows 98 driver | No Lo-tech forum hit; CF-on-PCMCIA threads only |
| 9 | "XT-IDE" Windows 3.11 "32-bit disk access" 8-bit card XT | VOGONS: Micro House `MH32BIT.386` used with XUB on Windows 3.11 (see below) |
| 10 | Windows 95 on IBM XT 8088 hard drive XT-IDE 386 accelerator card compatibility mode | Microsoft tuning notes; VOGONS post about an Inboard 386 in a 5160 |
| 11 | "xtide" "windows 98" OR "windows 95" protected mode driver written for 8-bit XT IDE card (extended) | Same sources; this project's repo |
| 12 | Micro House EZ-Drive OR Ontrack Disk Manager Windows 95 XT-IDE 8-bit no protected mode | Microsoft KB Q137405; overlay-software pages |

Pages fetched and read: the vcfed thread, the XTIDE Universal BIOS wiki front page, the Lo-tech
XT-CF and XT-IDE wiki pages, a dosdays XT-IDE page. A VOGONS thread (`p=1075856`) returned HTTP 403, and
two more VOGONS posts (`p=761926`, `p=684606`) could not be fetched (connection refused); those three are
known only from search-result snippets.

## Relevant pages found

| URL | What it says |
|---|---|
| https://forum.vcfed.org/index.php?threads/xtide-and-windows-95-issues.52115/ | 2016-02-29 to 2016-03-09. Windows 95 stuck in "MS-DOS compatibility mode" with XT-IDE BIOS. A BIOS patch that zeroes the drive count in the BIOS data area let Windows 95 load its own 32-bit driver (`ESDI_506.PDR`), which reads CMOS location 0x12. One poster: "I also don't think that there will be a dedicated driver for Win 9x and newer." No XT-IDE driver reported. |
| https://www.vogons.org/viewtopic.php?p=1075856 | Same-named VOGONS thread ("XTIDE and Windows 95 issues?"). Not read (HTTP 403); known from search result only. |
| https://www.xtideuniversalbios.org/wiki/WikiStart | XUB page: describes only DOS/MS-DOS 7.x use. The "Remove other hard drives" option and a `MODULE_WIN9X_CMOS_HACK` build module exist so that the Windows 9x built-in IDE driver will load. No Windows driver offered. |
| https://lo-tech.co.uk/wiki/XT-CF | No mention of Windows 3.x/9x drivers. |
| https://lo-tech.co.uk/wiki/XT-IDE | No mention of Windows 3.x/9x drivers. |
| https://www.dosdays.co.uk/topics/xt_ide_vs_ide.php | No mention of Windows drivers. |
| https://techshelps.github.io/MSDN/KB/Source/win95x/q137405.htm | Microsoft KB: `MH32BIT.386` (Micro House EZ-Drive) forces MS-DOS compatibility mode in Windows 95. Background only. |
| https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21 | This project's own issue, opened as "No 32-bit driver exists" for 8-bit XT-IDE. Not independent evidence. |

Two things that look close and are not:

- The Windows 95 built-in IDE driver (`ESDI_506.PDR`) works with standard AT IDE ports (1F0h, IRQ 14). The
  threads above show it being made to load alongside XUB, but they concern cards or ports that
  look like an AT controller, not the 8-bit XT-IDE / XT-CF register maps at 300h. Whether any
  XUB user ran an 8-bit card at an AT-style address under `ESDI_506.PDR` was not established by
  these searches.
- VOGONS snippet (`p=1132383` or neighbours, not fetched): Micro House `MH32BIT.386` used with XUB under
  Windows 3.11 for 32-bit disk access. That is a Windows 3.x overlay-driver case, not Windows 9x protected mode, and
  was not read in full.

## Not searched or not reachable

- GitHub code search (not available to the tool; only web search results mentioning GitHub).
- Lo-tech forum and XTIDE Universal BIOS issue tracker search (no direct search interface used).
- Win9x driver collections (Discmaster, WinWorld, Driverguide) were not searched page by page.
- VOGONS posts listed as not fetched above.

## Conclusion

**None found in the searches recorded here.** No page described a Windows 95/98/ME protected-mode
disk driver for an 8-bit XT-IDE, XT-CF or Lo-tech card before `XTIDEMP.MPD`. One 2016 thread has a
participant doubting that one would be written. This is a statement about these searches, not a
proof that none existed.
