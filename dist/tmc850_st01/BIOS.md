# Which BIOS for these SCSI cards

For Future Domain TMC-820, 830, 840, 841, 850, 850M, 880, 881, 950 and Seagate ST01, ST02. The three that 86Box's cards use (8.5, 5.0C
and Seagate 3.2) are in [`roms/`](../../roms/README.md#scsi-cards-we-added-to-86box); for the rest, the links go to other sites. Our drivers are on the [main page](README.md). Checked 2026-12-29.

**Source marks:** **maker** = Future Domain (through Adaptec) or Seagate; **reported** = the person named; **tested** = here, in 86Box, not on a
real card.

## By card

| Card | BIOS versions | Source |
|---|---|---|
| TMC-820 | 4.1D, 4.1E, 4.0I, 4.0J, 4.0K, 4.0L | maker [1] |
| | ST01 BIOS: **not tested**. Future Domain's founder, Jack Allweiss, says the [TMC-820 and ST01 were 100% compatible](https://www.hoa.org/blog/jack-allweiss/seagate-technology/) | reported |
| TMC-830 | 4.0I to 4.0L, 5.0B, 5.0C, 5.2D, 6.0A, 7.0 | maker [1] |
| | 8.2 and 8.5 also run | reported by Vortex286 [2] |
| TMC-840, 841 | 5.0B, 5.0C, 5.2D | maker [1] |
| | 5.0C on a TMC-840: lists the disk and starts DOS on an AT | tested [3] |
| TMC-880, 881 | 5.0B, 5.0C, 5.2D | maker [1] |
| TMC-850 | 6.0A, 6.01, 6.02, 7.0, 8.0, 8.2, 8.4, 8.5 | maker [1] |
| TMC-850M | 7.0, 8.0, 8.2, 8.4, 8.5 | maker [1] |
| | 8.5: lists the disk; starts DOS on an AT | tested [4] |
| TMC-950 | This is the chip on the TMC-850 family, not a card in the maker's list. A real TMC-950 card (Simon's) carries 8.2 | [5] |
| ST01, early (8 KB ROM) | 1.7 | [The Retro Web](https://theretroweb.com/expansioncards/s/seagate-st01-a) |
| ST01 late, ST02 (16 KB ROM) | 2.0 or later; 3.2 and 3.3 are dumped. Older boards cannot take the 3.3 ROM | maker [6] |
| | 3.2 on an ST01: finds the disk | tested [7] |

The maker's list also has TMC-860, 885 (6.0A to 8.2), 860M, 885M (7.0 to 8.2), 870, 871 (4.1D to 6.0A) and 875 (6.0A, 7.0).

**Notes**

- Starting a PC from a Future Domain card: IBM's 1986 XT BIOS does not ask the card's disk (tested with 8.5) [4]. Seagate's 3.2 starts such a PC itself [7].
- A disk prepared on another card may not start on 5.0C ("Missing operating system") [3].
- With a second disk controller, the card's BIOS puts its own disk first [3].
- For 8088 PCs, 8.2 is the one to get: reported by
  [hargle](https://www.vcfed.org/forum/forum/genres/pcs-and-clones/9588-future-domain-850mer-on-an-8088), and Vortex286 calls it the best [2].
- ST01 with a 16 KB ROM: the card answers at two addresses 8 KB apart, and is listed twice (reported by Vortex286) [2].

- 8.4 and 8.5 run on an 8088, but do not start the PC from the card's disk unless the PC's own BIOS asks hard disks itself (reported by Vortex286 [2]).
- Removable disks: 8.2 treats them as fixed disks and notices a changed disk; 8.4 and later leave them out (reported by Vortex286 [2]).

## By version

"Over 1 GB / 8 GB" is what the BIOS does with a large disk. **md5** is of the file at the link, computed here on 2026-12-29. Files were not run,
except 3.2, 5.0C and 8.5 inside 86Box.

### Future Domain

Disk shapes are reported by Vortex286 [2] as heads x sectors.

| Version | File size | Disks over 1 GB / 8 GB | Host ID and known faults | md5 | Get it |
|---|---|---|---|---|---|
| 1.2 (CMS), 1986, the oldest known | 8 KB, 4 KB used | One disk shape only, 613 x 4 x 17 (21 MB); short commands only [2] | Made for Colorado Memory Systems, with the ST01's addresses. Does not ask the drives what they are; IDs 0 and 1 only [2] | `b48351431a9b00b84dc79dc2afa4ec24` | [VCF, `futdom.zip`](https://forum.vcfed.org/index.php?posts/216157/) |
| 4.1D, 4.1E, 4.0J, 4.0K, 4.0L | not known | not known | not known | - | no dump found |
| 4.0I | 8 KB | 4.0: always 17 sectors; wrong above 127 heads (about 1.1 GB, our arithmetic) | No host ID, no arbitration (BIOS up to 5.0) [2] | `eb0ef29f890474497cf54ef26e8bb39b` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20SCSI%20Disk%20Drive%20ROM%20BIOS%20V4.0I.bin) |
| 5.0B, 5.2D | not known | 5.0: as 4.0 | as 4.0I for 5.0; 5.2D not known | - | no dump found |
| 5.0C | 8 KB | 17 sectors (also read from its code) [5]; wrong above 127 heads | No host ID, no arbitration [2] | `71d0bbb5c853d1b42e4105813c3a5dbc` | [The Retro Web](https://theretroweb.com/expansioncards/s/future-domain-tmc-841) |
| 6.0A | not known | 6.0: 17, 34 or 63 sectors; wrong above 127 heads (about 4 GB, our arithmetic) | 6.0: host ID 6 | - | no dump found |
| 6.01 | 8 KB | not known | not known | `844ce9f337e82ce62967b35e71156b6a` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20SCSI%20Disk%20Drive%20ROM%20BIOS%20V6.01.bin) |
| 6.02 | 8 KB | not known | not known | `720efddf55f446be04db9dbcb6b28cd1` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/SSI-011SF_bios_v6.02.zip), listed as SSI-011SF, a copy of this card (found by Vortex286) |
| 7.0 | 8 KB | as 6.0 | Host ID 6 | `bac134160944423a3ebf659999208ff7` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20SCSI%20ROM%20BIOS%20950%20AT%20V7.0.bin), [The Retro Web](https://theretroweb.com/expansioncards/s/future-domain-tmc-850) (same file) |
| 8.0 | not known | Over 8 GB: cylinder count wrong (all 8.x) | Fault finding devices above ID 4 | - | no dump found |
| 8.2 | 8 KB | 63 x 32 under 1 GB, 127 x 32 under 2 GB, 255 x 32 under 4 GB, else 255 x 63. Over 8 GB: cylinder count wrong | Fault finding devices above ID 4; error code at 40:74 never updated | `f7c38aaa772e6d1587b3f306d019209b` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20950%20SCSI%20ROM%20BIOS%20v8.2.bin) |
| 8.4 | 8 KB | 63 x 32 under 1 GB, 127 x 63 under 4 GB, else 254 x 63; has LBA. Over 8 GB: cylinder count wrong | Takes the last KB of conventional memory; scans in reverse from ID 6 | `26ef3977ae6d5b3a43d906f31115e839` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20SCSI%20ROM%20BIOS%20for%209C50_950%20V8.4.bin) |
| 8.5 | 8 KB | as 8.4 | as 8.4 | `d24ab2065e9f9d41171f7f83b1708658` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Future%20Domain/Future%20Domain%20-%20SCSI%20ROM%20BIOS%20for%209C50_950%20v8.5.bin) |

- Later BIOSes reuse the disk shape found in the partition table [2].
- Our one 8.5 run, on a 31 MB disk, reported 64 heads (highest head number 63) and 32 sectors [4]; the "63 x 32" above may be the highest head number.
- 3.3.1 to 3.3.5 of the Seagate BIOS are SyQuest's versions, for its SQ5110 cartridge drive (reported by Vortex286 [2]).
- BIOS up to 8.2 needs 256 bytes of RAM on the card; an ST01 has 128 (reported by Vortex286) [2].
- 8.3 is not in the maker's list. hargle believes it is [bad on 8088](https://forum.vcfed.org/index.php?threads/future-domain-tmc-840-scsi-help.10057/).

### Seagate

All 16 KB. The Seagate BIOS uses only short (6-byte) disk commands, so it stops at 1 GB (reported by Vortex286 [2]; checked here by reading 3.2,
which gives an error past that point [8]). None of these reaches 8 GB.

| Version | Disks over 1 GB | Known faults | md5 | Get it |
|---|---|---|---|---|
| 1.7 (8 KB), 2.0 | not known | not known | - | no dump found |
| 3.0 | not known | not known | `be39e38875c5a5ac02663f9b28436ee5` | [The Retro Web, ST02](https://theretroweb.com/expansioncards/s/seagate-st02-20917) (found by Vortex286) |
| 3.2 | Error past 1 GB | not known | `884d181151d721808c47a6e2c972e378` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Seagate/Seagate%20ST02%20-%20BIOS%20version%203.2.bin), [The Retro Web](https://theretroweb.com/expansioncards/s/seagate-st01-a). The Retro Web's [ST02 page](https://theretroweb.com/expansioncards/s/seagate-st02-21100) has it four times over in a 64 KB file |
| 3.3 | Error or stop past 1 GB expected. Seagate: handles [over 1,024 cylinders](https://www.minuszerodegrees.net/manuals/Seagate/Seagate%20ST01_ST02%20Installation%20Guide.txt), but its short commands stop at 1 GB, reported by Vortex286 [2] | not known | `66aff9951546fe4e76f9df0f3b021467` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/Seagate/Seagate%20ST02%20-%20BIOS%20version%203.3.bin), [The Retro Web](https://theretroweb.com/expansioncards/s/seagate-st01-a) |
| 3.3.2 (SyDOS) | not known | not known | `68fdaea9b1b762e46747a497735b095a` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/SyDOS/SyDOS%20SCSI%20BIOS%20-%20Revision%203.3.2.bin) |
| 3.3.5 (SyDOS) | Disks over 500 MB work: reported by z80eu, on [minuszerodegrees](https://minuszerodegrees.net/rom/rom.htm) | not known | `7fd293c5e30d29a811dc65c05c33c470` | [minuszerodegrees](https://minuszerodegrees.net/rom/bin/SyDOS/SyDOS%20SCSI%20BIOS%20-%20Revision%203.3.5.bin) |

Windows 95 with our driver does not use the card's BIOS for disks; these limits are for DOS and for starting the PC.

## Sources

1. Adaptec, "BIOS Summary for Future Domain Products", [copy at oldskool.org](http://ftp.oldskool.org/pub/drivers/unsorted/Future%20Domain/TMC-850M/Future_Domain_BIOS.htm);
   the same table [as a picture](https://minuszerodegrees.net/rom/misc/Future%20Domain%20BIOS.png).
2. Vortex286, VOGONS, [thread from reply 100](https://www.vogons.org/viewtopic.php?t=112093&start=100), and earlier posts, as recorded in
   [our notes](../../docs/future_domain_tmc950_2026_12_24.md). Not checked here unless said.
3. [TMC-840 tests in 86Box](../../docs/captures/2026-12-28_tmc840_86box/README.md).
4. [TMC-850M tests in 86Box](../../docs/captures/2026-12-28_tmc950_gates/README.md).
5. [Our TMC-950 notes](../../docs/future_domain_tmc950_2026_12_24.md).
6. [Seagate installation guide](https://www.minuszerodegrees.net/manuals/Seagate/Seagate%20ST01_ST02%20Installation%20Guide.txt), with its addendum.
7. [ST01 tests in 86Box](../../docs/captures/2026-12-28_st01_bed/README.md).
8. [ST01 research](../../docs/seagate_st01_research_2026_12_28.md).

## Thanks

- **[Vortex286](https://www.vogons.org/viewtopic.php?t=112093&start=100)**: the chips, BIOS versions, disk shapes and limits. Most of what is known above about faults comes from them.
- **[minuszerodegrees.net](https://minuszerodegrees.net/rom/rom.htm)** and its contributors: the dumps and manuals.
- **[The Retro Web](https://theretroweb.com/)**: card pages and dumps, including 5.0C.
- **[Jack Allweiss](https://www.hoa.org/blog/jack-allweiss/seagate-technology/)**: how the cards came about.
- **hargle** ([VCF](https://www.vcfed.org/forum/forum/genres/pcs-and-clones/9588-future-domain-850mer-on-an-8088)): 8.2 and 8.3 on 8088 PCs.
- **z80eu** (quoted on minuszerodegrees): SyDOS 3.3.5.
- **Simon**: a real TMC-950 card and its report.

A version or a dump we are missing? Tell us on [VOGONS](https://www.vogons.org/viewtopic.php?p=1465088#p1465088).
