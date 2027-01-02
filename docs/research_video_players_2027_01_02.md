# Video players for 386/486 ISA machines: web research, 2027-01-02

Reading only (pages and one datasheet); no programs downloaded, nothing tested. Some lines rest on search summaries, not opened pages. Adds to `video_on_the_5160.md`,
`video_playback_plan_2026_11_12.md`, `video_via_pico_research_2026_12_07.md`, `directdraw_research_2026_11_01.md`.

## Summary

1. No source gives a measured 486 speed for MPEG-4 v3 (MP43), H.263/Spark or RealVideo. It has to be measured.
2. Official minimums are high: Media Player 6.4 asks for a Pentium 90; WarpStream's own figure is the same class.
3. QuickView (DOS, 386+, shareware, closed) decodes MP43 and H.263, but does not read ASF, FLV or RealMedia.
4. An i486 DOS build of FFmpeg 5.1.4 exists. It should read ASF and FLV directly and time the decode. Best first test.
5. FFmpeg's decoders are LGPL 2.1+ (GPL-3 compatible); MP43 and H.263 support half, quarter and eighth resolution.
6. Cheaper decoding is built in there too: skip non-key frames, skip IDCT, grey only.
7. Telenor's small H.263 decoder is "no fee" but has no clear modify/redistribute grant; no small MP43 decoder found.
8. Common ISA cards do no YUV conversion or scaling found so far; Cirrus 5440 video is VL/PCI, not ISA.
9. So the general route is: decode small, convert in software, copy to the card (DirectDraw/GDI, or VGA/VESA in DOS).
10. RealVideo: no open DOS/486 route looked up or found beyond the period RealPlayer (486/66 for early versions).

## 1. Players

| Player | Minimum CPU | Codecs of interest | Drawing | Licence / source |
|---|---|---|---|---|
| QuickView Pro 2.61 (DOS) | 386 + VGA | MP43, H.263; Cinepak; no FLV | VESA 1.2+, linear or banked (`-UB`) | shareware, no source found |
| MPlayer DOS builds | not found | FFmpeg-based | VESA | GPL project; 486 use not found |
| MPlayer Windows 9x builds | i486 (older "stable" builds) | FFmpeg-based | DirectX | open; Windows 95 not claimed |
| Windows Media Player 6.4 | Pentium 90 (official) | MP43 streams | DirectShow | Microsoft, closed |
| RealPlayer 4.0 / 5.0 | 486/66 (4.0); Pentium for 28.8k video (5.0) | RealVideo | not found | closed |
| XingMPEG 2.03 (Win95) | 386 (listing) | MPEG-1 only | DirectDraw overlay if present | closed |
| VMPEG 1.2a (DOS/Win) | 386 | MPEG-1 only | VESA; WinG | free, unmodified only, no source |
| TCPMP | not found for 486 | MP43, H.263; FLV by plugin | see the earlier note | GPL up to 0.72RC1 (sources disagree) |
| Mpxplay (DOS) | ~DX2 for audio | DOS build: audio only (forum claim) | - | open, on SourceForge |
| LVP | not found | not found | not found | not found |

- QuickView manual: http://www.multimediaware.de/qv/qvdok.htm : 386 minimum; MP43 and H.263 listed; containers AVI, MOV, MP4, MPG, animations (no ASF); skips frames by default, `-D` stops that and mutes; `-Q3` grey; MP1/2/3 audio; three-week trial.
- QuickView author page: http://www.multimediaware.com/qv/ : Pro 2.61, DIV3/DIV4/DX50/MP43.
- MPlayer Win9x: https://retrosystemsrevival.blogspot.com/2020/10/mplayer-windows-9x2000xp.html : stable builds need i486, latest i586; Windows 98 or later named.
- MPlayer Windows builds: https://oss.netfarm.it/mplayer/ : a "486 or better" build, but requires XP; a separate experimental Win98 SE build.
- MPlayer DOS: https://bttr-software.de/forum/mix_entry.php?id=8648 : community DJGPP build; slowest tester in the search summary was a K6-600. Not a minimum.
- Media Player 6.4: https://learn.microsoft.com/en-us/previous-versions/bb676150(v=technet.10) : minimum Pentium 90, 16 MB; on Windows 95 "audio, illustrated audio, and some video".
- RealPlayer 5.0: https://sites.cc.gatech.edu/data_files/public/doc/realplayer/doc/sysreq.htm : Pentium for 28.8/56.6 video.
- RealPlayer 4.0: https://www.tal.org/vintage/software/realplayer-401-32-bit : 486/66 minimum, Pentium recommended.
- XingMPEG: https://winworldpc.com/product/xingmpeg-player : minimum 386; could use a DirectDraw overlay.
- VMPEG manual: https://discmaster.textfiles.com/view/1231/MPEG%20Toolkit.iso/win/vmpeg12a/vmpeg.doc : 386 minimum, VESA, WinG.
- TCPMP: https://en.wikipedia.org/wiki/The_Core_Pocket_Media_Player : GPL up to 0.72 RC1; H.263 and MS-MPEG4 v3.
- Mpxplay: https://en.wikipedia.org/wiki/Mpxplay (search summary; direct fetch failed) and https://mpxplay.sourceforge.net : DOS wants a fast 486 for audio; FFmpeg video is in the Windows GUI version.
- DOS FFmpeg: https://www.bttr-software.de/forum/mix_entry.php?id=21424 : FFmpeg 5.1.4 built `--arch=i486 --cpu=i486`, `--enable-gpl`.
- DOS FFmpeg 6.1.4: https://sourceforge.net/projects/djgpp-ffmpg-6-1-4/ : ffmpeg.exe and ffprobe.exe, no ffplay; CPU target not stated.

## 2. Speeds on 386/486

| Codec | Figure found |
|---|---|
| MPEG-4 v3 (MP43) | not found |
| H.263 / Sorenson Spark | not found |
| RealVideo | not found |
| MPEG-1 | 21 fps, 160x120 I-frames only, 386DX/33 (VMPEG manual above) |
| Cinepak | 320x240 ~12 fps on a 486/40 (forum anecdote, already in the Pico note) |
| Video 1 | not found |

- https://www.vogons.org/viewtopic.php?t=76322 : (search summary) Indeo 3 needs more than Cinepak, still within a 486.
- Cheapest to decode, on qualitative evidence only: Video 1 and Cinepak, then Indeo, then MPEG-1. No source ranks MP43 or H.263 against them; both are transform codecs and I would expect them to be dearer.

## 3. Decoders in C

| Source | Covers | Licence | With GPL-3 | Build for 486 |
|---|---|---|---|---|
| FFmpeg libavcodec | MP43, H.263, FLV1, and the ASF/FLV containers | LGPL 2.1+ (some parts GPL 2+) | yes | DOS i486 build exists; Win95 build not found |
| Telenor tmndecode | H.263 only (not checked for Spark) | "no fee, as is"; patent warning | unclear, treat as no | not found |
| h263-rs | Spark (Rust, not C) | MIT or Apache-2.0 | yes | not suited |
| Small stand-alone MP43 decoder | not found | | | |

- https://ffmpeg.org/legal.html : LGPL 2.1 or later; GPL parts optional.
- https://raw.githubusercontent.com/FFmpeg/FFmpeg/master/libavcodec/msmpeg4dec.c : LGPL header; `ff_msmpeg4v3_decoder` has `max_lowres = 3`.
- https://ffmpeg.org/doxygen/trunk/libavcodec_2h263dec_8c_source.html : H.263 decoder, `max_lowres = 3`, honours skip_frame.
- https://www.gnu.org/licenses/license-list.html : LGPLv2.1 is compatible with GPLv2 and GPLv3.
- https://raw.githubusercontent.com/raschupkinr/H263/master/getbits.c : mirror of the Telenor header.
- https://github.com/awayfl/playerglobal/pull/60 : h263-rs wrapped for Spark, MIT or Apache-2.0.
- Code size of a cut-down FFmpeg decoder, and integer-only operation: not checked.

## 4. Getting pixels to general cards

- https://techshelps.github.io/MSDN/HDGWIN97/D1/Sdf.htm : Microsoft asks for a linear frame buffer for DirectDraw.
- https://www.os2museum.com/wp/undocumented-vflatd/ : VFLATD makes banked memory look flat (search summary; that ISA SVGA cards rely on it is my reading).
- https://www.drdobbs.com/high-speed-win32-animation/184403210 : (search summary) CreateDIBSection replaces WinG on Windows 95.
- DCI, off-screen memory, flips: covered in `directdraw_research_2026_11_01.md`.

| Chip | ISA | Video hardware |
|---|---|---|
| Cirrus CL-GD5434 | yes | blitter; no video window listed for it |
| Cirrus CL-GD5440 / 5436 / 5430 | no (VL, PCI only) | 5440: YUV conversion and zoom |
| S3 Vision868, Trio64V+ | listed as VL/PCI | YUV conversion and scaling |
| Tseng ET4000/W32 | yes | blitter; YUV conversion not found |
| Trident (8900, 9680) | 8900 yes | no video feature found |
| Oak OTI | yes | not found |
| Plain VGA | yes | none (general knowledge, no source fetched) |

- https://ia601503.us.archive.org/4/items/bitsavers_cirrusLogiSheet_5487902/GD543x_DataSheet_text.pdf : "CL-GD5430/'36/'40 ... VL-Bus or PCI bus only. Additionally, the CL-GD5434 ... ISA".
- https://dosdays.co.uk/media/s3/Trio64V+/Trio64V+_Product_Overview.pdf and https://www.dosdays.co.uk/topics/Manufacturers/s3.php : Trio64V+ video engine; ISA entries are older chips.
- https://en.wikipedia.org/wiki/Tseng_Labs_ET4000 : W32 added BitBLT and hardware cursor.

## 5. Cutting decode work

- https://raw.githubusercontent.com/FFmpeg/FFmpeg/master/doc/codecs.texi : `lowres` 1/2/3 = half, quarter, eighth; `skip_frame` (includes non-key); `skip_idct`; `flags gray` = luma only (a build option may be needed; not checked); `idct int`.
- VMPEG manual (above): `-d1` grey, `-x1` skip B, `-x2` I-frames only: period players did exactly this.
- QuickView manual (above): drops frames by default on slow machines.
- Unchanged-block skipping: no separate source; the display-side saving is in the 11-12 plan's 12-02 update.

## 6. Recommended route and first test

Route: a small player of our own around FFmpeg's ASF/FLV readers and MP43/H.263/MP2 decoders. Half resolution (88x72)
or full 176x144, frame dropping, software YUV to palette/grey, then one back end per path: VGA/VESA in DOS,
DirectDraw or GDI in Windows 95. No hardware scaling assumed. Decide only after the test below.

Cheapest first test, no build and no second machine preparing content:
1. Save one WarpStream 56k clip (ASF) to the 5160's disk.
2. Run the i486 DOS FFmpeg there, decode to nothing and time it: `ffmpeg -i clip.asf -an -f null -`.
3. Repeat with `-lowres 1`, `-flags gray`, `-skip_frame nokey` before `-i`, one at a time; then audio alone (`-vn`).
4. Compare seconds of decode with seconds of clip. Over 1.0 at every setting means MP43 is out for smooth video.

Risks, unverified: the DOS build may need more RAM or a DPMI host, or fail on this CPU; its timing is not optimised
for a 486 beyond `--cpu=i486`.

Second, if wanted: Media Player 6.4 on the same clip (already in the Pico note as "next"). It tests the shipped
Windows path but cannot separate decode from drawing.
