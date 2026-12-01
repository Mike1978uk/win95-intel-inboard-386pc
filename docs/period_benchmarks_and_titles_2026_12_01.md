# Period benchmarks and titles, 2026-12-01

Research only. Nothing was run. Searches were thin: roylongbottom.org.uk
(TLS error), vogons.org p=355951 (403), the discmaster WinBench README (404)
and the Wintune help (compressed PDF, unreadable) could not be read. Facts
below are tagged **read** (page opened), **snippet** (search result only) or
**memory** (my recollection, no source found; verify before use).
Already covered in `docs/d3d_benchmarks_and_games.md` and
`docs/test_titles_2026_11_13.md`: WinBench 96/97, Final Reality, 3D WinBench,
Quake, CrystalMark, the DX SDK samples. Not repeated.

## 1. Benchmarks

| Name | Year | API | Stated minimum | Source | Measures for us | Verdict |
|---|---|---|---|---|---|---|
| Roy Longbottom VideoDD (VideoDD.exe, 32/64 variants) | 1990s-2000s | DirectDraw | not found | author site `https://www.roylongbottom.org.uk` (results page `directdraw results.htm`, unreadable here) | MPixels/s for DirectDraw copy and colour fill, plus fps. Direct numbers for Blt/fill paths | fits if the 16-bit build runs on DX3-5; check first |
| Wintune 97 (Windows Magazine) | 1997 | GDI (video analyzer: windows, text scroll, shapes, bitmaps) | not found | help text on discmaster (unreadable); Aptiva results table https://aptivasupport.com/uah/wintune.html | GDI-over-driver speed; compares against a built-in set, which is mostly Pentium | fits (GDI path, not DirectDraw) |
| 3DBench (DOS) | 1990s | DOS, software 3D | run 3DBENCH.BAT on a 486 or slower | VOGONS database thread https://www.vogons.org/viewtopic.php?p=199525 (snippet) | CPU plus VGA write speed under DOS. Reported mostly CPU-bound, and results differ under Windows 3.1 | fits as a DOS baseline; weak as a video test |
| Doom timedemo (`doom -timedemo demo3`) | 1993-94 | DOS, VGA | 486 | read: https://www.complang.tuwien.ac.at/misc/doombench.html | fps = 74690 / realtics for Doom 1.9s demo3. Real 486 VLB table below | fits; already have Doom 95, add the DOS run as the reference |
| Final Reality, PCPBench, Chris's 3D Benchmark | - | - | no source found | - | - | no (no requirements or archive found; PCPBench and "Chris's" returned nothing) |

### Published 486 / VLB numbers (read)

Source: https://www.complang.tuwien.ac.at/misc/doombench.html, Doom 1.9s
`-timedemo demo3`, realtics (lower is faster), avg fps in brackets. The page
says to use `-nosound` for a no-sound run and to submit the lowest of several
runs (about 1.7 percent spread).

- Intel 486-66, Trident 9440AGi, EMM386, PC speaker: 2159 (34.6)
- Intel 486-66, Diamond Stealth32, no memory manager: 2252 (33.2)
- Intel 486-66, S3 864, SB16: 2291 (32.6)
- Intel 486-66, Cirrus 5428: 2576 (29.0); with EMM386 2640 (28.3)
- AMD 486-66, Cirrus 5428, EMM386: 3585 (20.8)
- AMD DX4-100, Octek VL-Combo-2 (ARK1000): 2019 (36.8)
- Fastest AMD 486-100 on VLB: 1744 (42.8)

The page also notes SB Pro costs 3.3 fps on one 486-66 and a GUS 4.0 fps.
Our card is a 486BL3 at the CPU speed of a fast 486 on an 8-bit video path,
so expect it to fall well under these VLB figures; that gap is the finding.

Other 486 numbers (snippet only, need the thread to confirm config):
- 3DBench, Am5x86 + Diamond Stealth 64 VLB: 76.4
- 3DBench v1.0, AMD 486-class + S3 864 VLB: 90.9
- Thread: https://www.vogons.org/viewtopic.php?p=204749 (3DBENCH database, 296 posts)
- Wintune 97 on 486s, "average for 486 class", behind a DX4-100:
  https://www.vogons.org/viewtopic.php?p=1263799 (snippet; no figure given)
- The Ultimate 486 Benchmark Comparison (collects 3DBench among others):
  https://www.vogons.org/viewtopic.php?p=1260983 (not opened; connection refused)

### Dead ends
- DirectDraw numbers for a 486 with a VLB card: a Vogons post says an S3 VLB
  result is on Longbottom's DirectDraw results page; page unreadable here.
- WinBench 96 DirectDraw numbers for any 486: none found.
- archive.org links for 3DBench and VideoDD: none found.

### Suggested order
1. Doom `-timedemo demo3` under DOS (published 486 VLB numbers exist).
2. VideoDD, if a 16-bit or 32-bit build starts. Fetch the site by hand.
3. Wintune 97 video analyzer, and 3DBench as a CPU-plus-VGA DOS baseline.

## 2. Titles

Only the first line has a source. Everything else is **memory**; none of these
was checked against a readme. Treat the requirements as unknown until the
demo's own readme is read.

| Title | Year | Path it exercises | Minimum | Availability |
|---|---|---|---|---|
| CyberDome demo | 1996-97 | DirectX 3 build, unknown path | not found | https://www.fileplanet.com/archive/p-14180/CyberDome-Demo (snippet: labelled "Win95 - DirectX 3 version") |
| Command & Conquer, Win95 version | 1996 | DirectDraw 8 bpp, palette changes, keyed sprites, scrolling map (memory) | 486DX/66, 8 MB (memory) | demo discs; search discmaster.textfiles.com |
| 3D Pinball Space Cadet (Windows 95 Plus!) | 1995 | palette-heavy, small dirty rects (memory) | 486, 8 MB (memory) | in the Plus! pack; archive.org copies likely |
| Pandemonium (Crystal Dynamics) | 1996 | side-scroll, keyed sprites (memory) | 486DX2/66 (memory) | demo on 1996 CD-ROM magazines |
| Microsoft Flight Simulator 95 | 1996 | 640x480x8 Lock-heavy software 3D (memory) | 486DX2/66, 8 MB (memory) | commercial; not found as a demo |
| Mirror Magic II (SDL) | - | GDI-style blits under SDL (snippet: named as a 486 DX2/66-friendly Win95 SDL game) | 486DX2/66 | Vogons thread p=655948 or p=1361751, not opened |
| Diablo (1996) | 1996 | DirectDraw 640x480x8, palette fades (memory) | listed Pentium 60; 486 a long shot | demo on 1996 discs |
| Microsoft Games for Windows 95 CD | 1996 | many small DirectDraw demos | 39 trial games and demos per https://news.microsoft.com/1996/01/08/microsoft-games-for-windows-95-cd-coming-soon-to-retail-outlets/ | disc image; track list not found |
| Games Sampler 2 for Windows 95 | 1996 | Close Combat, Captain Quazar, Death Drome, Decathalon demos (snippet) https://gamesdb.launchbox-app.com/games/details/430414-games-sampler-2-for-windows-95 | not found | disc image |

Close Combat is not 486-class as I recall (Pentium); keep it off the list
unless the readme says otherwise.

### Not found
- No Direct3D flat or Gouraud title with a documented 486 minimum. A Vogons
  post (https://www.vogons.org/viewtopic.php?p=1061770) says only Lego Island
  and Lego Rock Raiders used retained mode in volume, both later and likely
  above 486. D3D coverage needs the DX SDK retained-mode samples
  (`references/d3d_programs/` already holds some).
- Shockwave Assault and Fury3 readmes already match the 486 criteria
  (486-66 / 486DX/66, 8 MB; discmaster fury3 readme) and are listed.

## 3. Gaps to close by hand
- Open `roylongbottom.org.uk` in a browser; record VideoDD requirements and
  any 486 rows.
- Read the readme of each title above before assigning it a P2 row.
