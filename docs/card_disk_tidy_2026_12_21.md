# Card disk tidy: what is on C: and what could leave (2026-12-21)

Listing: `DIR C:\ /S /A` on the 5160 through the V9x agent (boot 720), 67 s. C: holds 1,507 MB in 11,346 files;
**241 MB free**. F: (the BlueSCSI scratch disk `MS-DOS_6`) has ~369 MB free. Nothing has been moved; the owner
picks per row. "Move" means to F: or to the PC, never delete, unless the row says the PC already has it.

## 1. Ours, and the PC has the originals (99 MB)

| What | Size | Why it is there | Proposal |
|---|---|---|---|
| `C:\WINDOWS\TEMP\FW*.BIN`, `FB*.BIN`, 108 files | 99.3 MB | `tools/bluescsi/card_flash.ps1` staged two 1 MB copies per flash and never deleted them; every image is in `C:\bs` on the PC | Delete. The script now deletes its own two copies once each step is verified |
| `C:\WINDOWS\TEMP` logs, WAVs, other | 5.5 MB | test captures (BSL2.TXT, BEEPQ/BEEPL.WAV, ...) | Keep until the items they belong to close |

## 2. A second copy of something kept (106 MB)

| What | Size | Proposal |
|---|---|---|
| `C:\Software_to_try\SIV\siv_v5.88_beta_10` | 106.0 MB | Same size as `beta_11` beside it; V5.88 release in `C:\SIV588` (21 MB). The SIV item holds Beta-10 until red-ray replies: move to F: rather than delete |

## 3. Installation CDs of programs already installed (445 MB)

| What | Size | Installed copy | Proposal |
|---|---|---|---|
| `C:\Nova` (APPS in 9 languages x DOS/Win16/Win32/OS2, MANUALS) | 268.4 MB | `Program Files\NovaBack SE for Windows 95 - SCSI` (6.6 MB) | Keep the English Win32 installer only (~3-6 MB); the rest to the PC |
| `C:\Creative_WebCam\WIN9X\WEBCAM2` | 177.1 MB | camera on LPT is a Later item | Move to F: |

## 4. Parked titles and test media (108 MB)

| What | Size | Parked by | Proposal |
|---|---|---|---|
| `C:\Software_to_try\MTMTRIAL` + `C:\MTM` | 45 + 26 MB | X13 Monster Truck Madness, parked 11-13 | Move to F: |
| `C:\Goodtime\GOODTIME.MPG` | 36.7 MB | #60 video playback, Later | Move to F: |

## Not proposed

`WIN95` (35.7 MB, setup files Windows asks for), `WIN386.SWP` (33.5 MB, swap), `GAMES` (216 MB, the test and IPX
list), `WINDOWS\SYSTEM`, our driver folders (`DAYNA`, `M8*`, `T130AB`, ...: in use or the rollback copies).
`M8SEQ\OLDROOT` (7.4 MB, root files moved there 12-0x) is small; leave for the next tidy.

F: cannot take sections 2-4 together (391 MB against 369 MB free): the webcam CD goes to the PC first.

Total if every proposal is taken: ~750 MB, C: free 241 -> ~990 MB. Sections 1 and 2 alone: ~205 MB.
