# Retrospective: 12-23 - 64 KB requests, and where else it applies

Read from the repo; nothing built or run. "Session" marks a figure measured 12-23 and not yet in a capture file.

## Result

SCSI card driver (`T130X.MPD`, built `-SpcSg`, `35a60ebf`) takes 64 KB disk requests, not 4 KB. Needed together:
`ScatterGather`, `BufferAccessScsiPortControlled`, 17 physical breaks (`drivers/t130b_mpd/src/t130x.c:1336`, `:1348-1349`),
and request data moved only through SCSIPORT's buffer calls. Same method as the XT-IDE disk driver
(`captures/2026-12-21_xtide_read_cost/README.md`). **Shipped 12-23.**

- Large reads about +44% (`captures/2026-12-23_t130x_large_requests/README.md`). 4 KB reads unchanged.
- 2 MB in 32 KB reads (session): 521 commands -> 66, bus polling about 235 -> 65 ms, total 8.5 -> 6.9 s. Most of the
  gain is processor time per command, not bus time.
- Yamaha CD-RW, 640 KB file (session): 185 KB/s before; 228 and 267 after, same checksum.
- Screenshots in strips (session, X54): 4.5-7.6 s, was about 29 s.
- Open: the Yamaha dropped off the bus once. Cause unknown.

What it does not fix (session):

- The BlueSCSI is waited for about 65 ms per 2 MB: more read-ahead in it has little to win.
- Explorer opening `C:\WINDOWS\SYSTEM`, 23-38 s: paging (no free pages, 25-85 page-ins a second).
- Scrolling, 4.6-6.8 s a page first time, 2.2-3.5 s again: processor at 100%, almost no disk.
- Disk cache 512-1024 KB was no better than 128-256 KB (opening 51 and 33 s against 36 and 23 s).

## Where else

| where | now | split small? | change possible | gain | cheapest test |
|---|---|---|---|---|---|
| DOS SCSI manager (`T130ASPI.SYS`) | takes up to FFF0h (`T130ASPI.ASM:416-420`), moves up to 128 blocks a pass (`:1281`) | no; the program chooses | nothing to lift | not measured | none |
| DOS dock tools | serial and print buffer 512 (`DOCKDOS.ASM:74`, `:86`); sound reads 512 (`DOCKWAV.ASM:341`) | yes | sound and print need a firmware change for more than 512 | not measured | count commands in one `DOCKWAV` run |
| BlueSCSI file tool (`TBGET`, Win32, not DOS) | sends files in 512 bytes (`tools/tbget/TBGET.C:120`) | yes | fixed by the Toolbox command; "Update BlueSCSI" in the tray already sends 8 KB (`dntray.c:92`) | not measured | none |
| LS-120, Imation driver (`SD120PPD.MPD`) | request size unknown | unknown | unknown | not measured | test when reconnected: `SGTEST` at 4 and 64 KB |
| LS-120, our driver (retired) | 3,584 bytes, 1 break, no scatter/gather (`LS120MP.ASM:98`, `:466`, `:476`) | yes | no: the ceiling is measured (`imation_ls120/MEASURED_FACTS.md`) | none | none; retired |
| XT-IDE CD-ROM (`drivers/xtide_cdrom`) | DOS driver kept as reference, `rep insw` (`xtidecd.asm:502`) | not SCSIPORT | not applicable | none | none |
| XT-IDE disk (`XTIDEMP.MPD`) | has it (`XTIDEMP.ASM:420`, `:463`, `:907`), published | no | done | 64 KB reads 394 -> 457 KB/s | done |
| Zip, Jaz, magneto-optical | same SCSI driver, so covered by the build | 4 KB on the shipped driver | done once shipped | not measured | `SGTEST` on scratch media, both drivers |
| CD writing, Yamaha | `WRITE` to a CD goes in blocks (`t130x.c:368-372`) | unknown: depends on the writing program | unknown under pass-through | not measured | one test burn with `DNTEST t130w` counts |
| Network | already several frames a command: 4 KB `READ` (`DAYNANET.ASM:1014-1015`), 8 KB `WRITE` batch (`:919-928`) | no on sends; reads average about 1.2 frames | holding a `READ` for more frames; costs delay | not measured; about 4 ms a command (`daynaport_t130x_counters_2026_12_11.md`) | count frames per `READ` in one download |
| Dock sound (`DOCKSND.VXD`) | 512 bytes a command (`DOCKSND.ASM:69`, `:588`), about 21 a second | yes | firmware and driver: larger `1C 47` | estimate, up to about a tenth of idle processor (below) | one build at 2 KB, `snd_cost.ps1` |
| Dock printer (`BSMON.DLL`) | asks for room, then sends 512 (`BSMON.C:309-332`) | yes | ask once and spend the answer (driver only); larger block (firmware) | not measured; the printer is slow | count commands for one page |
| Swap file | SWAPCNT: one 4 KB page a call, synchronous (`magnaram_and_swap_compression_2026_10_01.md:128`) | yes | not by this method; clustering of program page-ins unknown | none expected for swap | count request sizes (`XTSTATS`) while Explorer opens |
| BlueSCSI buffers | disk read-ahead 8,192 (`C:\bs\src\src\BlueSCSI_config.h:158`, outside this repo); SCSI buffer 66 KB (`bluescsi_ram_plan.md`) | n/a | smaller read-ahead would free a few KB | no speed gain expected; RAM only | disk rates at 4 KB read-ahead |

Dock sound estimate: two drivers, one run each, 73 -> 32 commands a second and about 4,800 -> 8,900 loop passes of
11,900 (`captures/2026-12-23_dock_sound_cost/README.md`). The old driver also changed in other ways, so this is rough.

## Left out or given up

- XT-IDE `build.ps1` still defaults to the small requests: `-SpcSg` and `-PhysBreaks 17` must both be passed
  (`build.ps1:54`, `:81`). The same on the SCSI driver until the switch is made the default.
- XT-IDE compatibility (latch) map with `-SpcSg`: bed only. Short reads gain nothing on either driver.
- SCSI driver: byte-wise data now goes through a 128-byte holding buffer (`t130x.c:594`, `:668-671`). Scanner data is
  all byte-wise (`:368`); its cost with this build is not measured.
- SCSIPORT may delay a request whose address range overlaps the waiting network read. No sign of it in one run set.
- Dock printing on the 5160 with `-SpcSg`: not tested. Dock sound passed.
- Writes: one `SGTEST` run. Bed reads stall 8 s on both drivers; cause unknown.

## Lessons from the closed items

| lesson | from | applies also |
|---|---|---|
| A limit the system puts on a driver can look like a hardware limit: check request sizes with a counter | this result; XT-IDE 12-21 | LS-120, CD writing |
| Do not ask again straight after filling a buffer; wait the time the data takes to drain | dock sound | printer (`BSMON` asks before every 512) |
| Queue enough to outlast a program start (over 1.5 s) | sound gaps, 0083 | DOS sound; headset already holds 3 s |
| Drop at the source what the 5160 will not use | page simplifier (0087), strip screenshots | images in the proxy, remote desktop |
| Send a whole file and check it before acting on it | "Update BlueSCSI" (0088) | DOS update, any driver put over the network |

## Worth knowing

- `worklist.md` (#50 DaynaPORT throughput) still lists several frames per `READ`/`WRITE` as next; the driver code has
  both. Corrected 12-23.
- Paging and drawing, not request size, set the Explorer times. No item here claims to improve them.

## Next steps, cheapest first

1. One restart with the scanner off, checking the Yamaha (shipped 12-23; 10 clean starts after its power cycle).
2. `SGTEST` on MO, Zip and Jaz scratch media, both drivers.
3. With the new driver: one printed page and one scan (dock sound passed 12-23).
4. Count frames per network `READ`, and request sizes while Explorer opens (existing counters).
5. `BSMON`: ask for room once, send until it is used.
6. Dock sound: 2 KB a command (firmware and `DOCKSND.VXD`), measured with `snd_cost.ps1`.
7. Make `-SpcSg` the default in both build scripts once shipped.
8. When the LS-120 is reconnected: `SGTEST` at 4 and 64 KB.
