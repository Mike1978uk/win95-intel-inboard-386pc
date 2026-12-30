# ISA SCSI cards: which to support next (2026-12-30)

## One-screen answer

- No sales figures or usage counts were found for any card. Popularity below is forum opinion, bundling notes and driver lists.
- The 8-bit cards most often named (Trantor T130B, Seagate ST01/ST02, Future Domain 8-bit) are **already covered** by our drivers.
- "Has a vendor driver" does not mean BlueSCSI network or dock works. Trantor's `T130.MPD` fails on short replies
  (`drivers/t130b_mpd/README.md`). Every "test only" card can turn into a driver job.

| # | Card | Chip | Slot | Why | In 86Box | Our code to reuse | Size | Work |
|---|---|---|---|---|---|---|---|---|
| 1 | Rancho RT1000B, with Longshine LCS-6821N, Corel LS2000, Trantor T130 | NCR 53C400 (RT1000B); others as 86Box models them | 8 | No Windows 95 driver found; one layer may run four cards | yes, all four | T130B layer, with memory access added | small | driver |
| 2 | Trantor T128 | NCR 5380, memory mapped | 8 | Called "pretty decent" for 8-bit (VCF, below) | yes | 5380 part of T130B layer | small | test vendor drivers first |
| 3 | Media Vision Pro Audio Spectrum (SCSI models) | 5380 type | 8 (first model), 16 | A sound card, so owners may have it without seeking SCSI (my inference) | yes | 5380 part of T130B layer | small to medium | test `tmv1.mpd` first |
| 4 | Adaptec AHA-154x | Adaptec bus master | 16 | Strongest popularity evidence; BlueSCSI lists the 1542C | yes | none | none | test only |
| 5 | Adaptec AHA-151x/152x, Sound Blaster 16 SCSI-2, Zip Zoom, AC-520 | AIC-6260/6360 | 16 | One family, many cards; 8-bit use is an open question | yes | none | test: none. Driver: large | test only |
| 6 | Future Domain TMC-16xx/18xx | TMC-18C50 family | 16 | Widely bundled in multimedia PCs and CD-ROM kits | no | none expected | large if a driver is needed | test only, needs a real card |
| 7 | DTC 3180/3280 | NCR 5380 family (Linux) | 16 (BlueSCSI's card) | BlueSCSI lists it | no | 5380 logic, new card layer | small to medium | test only |
| 8 | Storage Plus SCSI-AT ("Sumo") | NCR 53C80 | 8 | No Windows 95 driver seen; its ROM is already in `roms/scsi/ncr5380/` | no | 5380 logic | small | 86Box model, then driver |

**Number 1 checked in the 86Box source (12-30):** its four cards share one memory layout: a 16 KB window with the 53C80 at +3880h, data at +3900h and the 53C400 at +3980h,
the registers our T130B driver uses through ports. 86Box's model only; no real card or board tracing seen.

**Biggest uncertainty:** how many people own each card. Nothing measured was found.

**Ways to find out:** a poll in our VOGONS thread, asking for card name and chip; our release download counts per zip;
eBay sold listings counted by hand over a few weeks (not done here).

## BlueSCSI and similar: host cards listed as tested

[BlueSCSI compatibility page](https://bluescsi.com/docs/Compatibility) and
[wiki copy](https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Compatibility). No "not working" list for PC cards.

| ISA card | Slot | Note | Ours? |
|---|---|---|---|
| Adaptec AHA-1542C | 16 | DOS, Windows 95, 98 | test-only group |
| BusLogic BT-542B | 16 | DOS | test-only group |
| Data Technology DTC-3280AS | 16 | DOS | # 7 |
| SIIG SCSI Pro | 16 | DOS; chip not identified | - |
| Iomega Zoom Zip | 16 | DOS, Windows 3.11; needs Trantor software | # 5 |
| Future Domain TMC-850 | 8 | DOS | covered |
| Seagate ST02 | 8 | needs BIOS 3.2 or 3.3 | covered, not tested on a real card |

Also: [IBM PC page](https://bluescsi.com/docs/IBM-PC-Systems) names AHA-1522, 1505 and 1542C.
[DOS drivers page](https://bluescsi.com/docs/DOS-SCSI-Drivers): DTC3x80AS froze one Pentium board, worked on a 486.
[Toolbox page](https://bluescsi.com/docs/Toolbox): wants Adaptec EZ-SCSI 4.01 style ASPI.
[escsitoolbox](https://github.com/nielsmh/escsitoolbox): "variety of SCSI host adapters", none named.
[Always IN-2000 user report](https://tinkerdifferent.com/threads/bluescsi-v2-db25-on-486-always-in-2000-scsi-isa-card.3671/): disk worked after using a named image; drivers question unanswered.

ZuluSCSI, SCSI2SD: no ISA card list found. [PiSCSI compatibility](https://github.com/PiSCSI/piscsi/wiki/Compatibility/167c0f2a98b609dc4985eb943eeb120d9d4a89fb):
no ISA card seen in the search extract; the full table was not read.

## Evidence of how common cards are

All of it is anecdote or a driver list.

| Claim | Source | Weight |
|---|---|---|
| T130B: probably more "floating around" than any other 8-bit card | [VCF, Chuck(G), PAL thread](https://forum.vcfed.org/index.php?threads/1069776/) | one person's opinion |
| AHA-1540/1542 are "popular" | [Microsoft KB Q102927, mirror](https://helparchive.huntertur.net/document/46034) | vendor-neutral, no numbers |
| AHA-1542 is the usual 16-bit pick; ST01/ST02 "pretty common"; T128/T130 "pretty decent" | [VCF, bootable ISA cards](https://forum.vcfed.org/index.php?threads/bootable-scsi-isa-cards.53763/) | forum opinion |
| 8088 candidates: AHA-1020, LS2000, DTC 3150/3250, Emulex IB01, FD 8xx, LCS-6821N, ST01/02, OMTI, Trantor T100, WDATXT | [VCF, "good SCSI card for 8088?"](https://forum.vcfed.org/index.php?threads/good-scsi-card-for-8088.15801/) | one person's list |
| T130B BIOS fails on an 8088, works with a V20 | same thread | one report |
| Future Domain: TMC-840 bundled by vendors; its chips in many multimedia and CD-ROM kits | [Wikipedia](https://en.wikipedia.org/wiki/Future_Domain) | secondary |

Driver lists:

- Linux ISA support: [Hardware HOWTO, SCSI](https://tldp.org/HOWTO/Hardware-HOWTO/scsi.html) (AHA-152x/154x, AdvanSys, BusLogic,
  DPT, PAS16, QLogic, ST01, T128, UltraStor); [g_NCR5380.c](https://raw.githubusercontent.com/torvalds/linux/v2.6.12/drivers/scsi/g_NCR5380.c)
  (5380, 53C400, 53C400A, DTC3181E, DTC436); [dtc.c](https://raw.githubusercontent.com/torvalds/linux/v2.6.12/drivers/scsi/dtc.c).
- Windows 95 in the box: below.

## Windows 95 in-box drivers, ISA only

Read from `SCSI.INF` dated 1996-08-24, taken from the bed image `vm_win95_at_gap/win95_AT_working.img`.

| Driver | Cards |
|---|---|
| `aha154x.mpd` | AHA-154x, 164x, 1535 |
| `sparrow.mpd` | AVA-1502/1505/1515, AHA-151x/152x/153x, AIC-6x60 |
| `buslogic.mpd` | BusLogic MultiMaster |
| `fd16_700.mpd` | Future Domain TMC-16xx, 1695, 17xx |
| `fd8xx.mpd` | TMC-850, 860, 885 (not 830, 840, 880) |
| `ultra14f.mpd` | UltraStor 14F |
| `dptscsi.mpd` | DPT PM2011 (ISA) |
| `always.mpd` | Always IN-2000 |
| `t160.mpd` | Trantor T160 |
| `tmv1.mpd` | Trantor Media Vision (Pro Audio Spectrum SCSI) |
| `pc2x.mpd` | Iomega PC2x, 8-bit |

Not in it: T128, T130B, ST01/ST02, TMC-840, WDATXT, WD7000 ISA (`wd7000ex.mpd` is EISA), CEI, Maynard, DTC,
Rancho, Longshine, Corel.

## What 86Box emulates (ISA)

From `86box_next/src/scsi/` (our fork, branch `inboard-next`, `2bfad2283`), so it includes cards we added.
`scsi.c` holds the list. MCA, EISA, VLB, PCI and PC-98 left out.

| Chip family | Card in 86Box | Slot | Windows 95 driver | DOS ASPI | Gap | Group |
|---|---|---|---|---|---|---|
| NCR 53C400 | Trantor T130B | 8 | Trantor `T130.MPD`; ours | [Trantor `MA13B`](https://www.minuszerodegrees.net/manuals/Trantor/Trantor%20-%20SCSI%20Software%20and%20Utilities%20-%20User%20Guide%20-%20MAN-35%201.0%20-%20October%201992.pdf); ours | vendor fails short replies; BIOS needs V20+ | covered |
| NCR 53C400 | Trantor T130 | 8 | Trantor's, not tested on this model | Trantor's (inferred) | our drivers use T130B ports | driver # 1 |
| NCR 53C400 | Rancho RT1000B | 8 | none found | [vendor package with ASPI](http://www.vogonsdrivers.com/getfile.php?fileid=1836) (search extract) | no Windows 95; [TheRetroWeb](https://theretroweb.com/expansioncards/s/rancho-technology-inc-rt1000b) has no drivers | driver # 1 |
| NCR 53C400 (as modelled) | Longshine LCS-6821N | 8 | none found | not confirmed | real chip not checked | driver # 1 |
| NCR 53C400 (as modelled) | Corel LS2000 | 8 / sidecar | none found | none found | real chip not checked | driver # 1 |
| NCR 5380 | Trantor T128 | 8 | Adaptec `T128.MPD` ([archive](https://archive.org/details/T128_EXE)) | Trantor's | short replies not tested | test |
| 5380 type | Pro Audio Spectrum (`pas`) | 8 | in box `tmv1.mpd` | Trantor / Media Vision, not confirmed | XT use not tested | test |
| 5380 type | PAS Plus, PAS16 | 16 | same | same | 8-bit slot not checked (16D has no SCSI) | test |
| TMC-950 and ST01 type | TMC-840, TMC-850M, ST01 | 8 | ours; MS `fd8xx` for 850 only | ours; none found for ST01 | TMC-880, 881, 830, ST02 not tested on real cards | covered |
| WD33C93 | WDATXT-FASST | 8 | none found; ours in progress | SST | see WD33 research docs | in progress |
| WD33C93 | CEI 3Plus | see below | none found; ours in progress | DOS set not obtained | 86Box flags it ISA; real card is 16-bit | in progress |
| WD33C93 | Maynard 16-bit | 16 | ours in progress; no vendor one seen | not searched | - | in progress |
| Adaptec | AHA-154xA/B/C/CF/CP | 16 | in box | `ASPI4DOS` | [A/B need 3.35 or older](https://theretroweb.com/expansioncards/s/adaptec-aha-1542a); 8 GB limit; AT only | test |
| BusLogic | BT-542B, 542BH, 545S, 545C | 16 | in box | vendor | AT only | test |
| AIC-6360 | AVA-1505, 1505A, AHA-1520A, Zip Zoom, AC-520, on-board | 16 | in box `sparrow.mpd` (AC-520 assumed) | [`ASPI2DOS` 3.68](https://www.vogons.org/viewtopic.php?t=112947) | 8 GB limit; 8088 not checked; [8-bit slot note](aic6260_8bit_2026_12_27.md) | test |

The `bus master` cards use DMA from a 16-bit slot, so they are not XT candidates.

## Cards not in 86Box

| Card | Chip | Slot | Drivers | Group |
|---|---|---|---|---|
| Always IN-2000 | WD33C93 | 16 | in box; [DOS ASPI](https://files.retropc.se/unpacked/hardware/hdd/always/in2-as.zip/readme.doc) | test; our WD33 layer could drive it |
| Trantor T160 | Trantor's chip, T101 per a seller (uncertain) | 16 | in box | test |
| DTC 3180/3280 | 5380 family | 16 | [DOS set](https://vogonsdrivers.com/index.php?catid=79); `DTC328X.MPD` seen on a [driver site](https://www.driverguide.com/driver/detail.php?driverid=57727) | test |
| Future Domain TMC-16xx/18xx | TMC-18C50 family | 16 | in box | test |
| UltraStor 14F | UltraStor | 16 | in box | test |
| WD7000-FASST2 | WD33C93 behind a Z80 | 16 | vendor; no ISA one in box | skip: new interface |
| Storage Plus SCSI-AT | 53C80 | 8 | none read. [VCF report](https://forum.vcfed.org/index.php?threads/pc-xt-compatible-ish-at-scsi-spotted.62609/): works on XT on IRQ 3-5 | candidate # 8 |
| Iomega PC2x | not identified | 8 | in box | unknown |
| AdvanSys, QLogic FAS408, DPT | own chips | 16 | vendor | not looked at further |

## Reuse, by chip family

| Layer | Cards it could reach | State |
|---|---|---|
| 5380 / 53C400 | T130B, T130, T128, RT1000B, LCS-6821N, LS2000, PAS, DTC, Sumo, scanner-bundled 5380 cards | have, port access for T130B only |
| TMC-950 / ST01 | TMC-830 to 885, ST01, ST02 | have |
| WD33C93 | WDATXT, CEI, Maynard, IN-2000 | in progress |
| AIC-6x60 | Adaptec family, Zip Zoom, AC-520, SB16 SCSI-2 | none; vendor drivers exist |

For a BlueSCSI upstream case: each test-only card needs one run of the same three checks (disk, CD, DaynaPORT short
reply) in DOS and Windows 95. Cards 4, 5 and the PAS can be run in 86Box first; 86Box does not prove the real card or
BlueSCSI timing.

## Searched and not found

- Sales, market share or ownership numbers for any card.
- ISA card lists for ZuluSCSI or SCSI2SD.
- A BlueSCSI GitHub issue on a Trantor or AHA-1505 failure.
- Windows 95 driver for Rancho RT1000B, Longshine, Corel LS2000.
- DOS ASPI driver for Seagate ST01 from Seagate ([VOGONS posts](https://www.vogons.org/viewtopic.php?t=36001&start=20), search extract).
- Chip on the Trantor T160, Iomega PC2x, SIIG SCSI Pro.
- Whether AHA-152x drivers run on an 8088.
- Whether PAS16 SCSI works in an 8-bit slot.
- Pages that refused the fetch: a VOGONS 8-bit SCSI thread (403), Linux `pas16.c` (429), one VOGONS DTC thread (timeout).

Much of the web text above was read as search extracts or fetch summaries, not verbatim.
