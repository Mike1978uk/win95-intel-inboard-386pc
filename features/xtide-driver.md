# 32-bit disk driver for the XT-IDE and Lo-tech XT-CF cards (`XTIDEMP.MPD`)

A Windows 95 disk driver for 8-bit XT-IDE and Lo-tech XT-CF cards, the cards that give an IBM PC/XT a CompactFlash or IDE disk. It lets Windows run the disk in 32-bit protected mode instead of through the old BIOS. It runs the real machine's `C:` drive.

**Status:** Shipped. Runs the real 5160's `C:` drive; the current build since 2026-12-21 ([README](../dist/xtide_mpd/README.md)). Tested on one card, a Lo-tech XT-CF. XT-IDE cards are untested.

Last checked against the work: 2027-01-02

## Download and install

| File | Made by | What it is | How to install |
|---|---|---|---|
| [XTIDEMP.MPD](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.MPD) · [XTIDEMP.INF](https://github.com/Mike1978uk/win95-intel-inboard-386pc/raw/master/dist/xtide_mpd/XTIDEMP.INF) | Ours | 32-bit disk driver for the XT-IDE / XT-CF card | Control Panel, Add New Hardware, **No** to the search, SCSI controllers, Have Disk, point at the folder holding both files; restart. Device Manager should then list no disk in "MS-DOS compatibility mode". Needs the [`IOS.INI` line](system-fixes.md#32-bit-disk-access-iosini) |

Detail: [`dist/xtide_mpd/README.md`](../dist/xtide_mpd/README.md).

As far as we could find, this is the first Windows 9x protected-mode driver for these cards ([search](../docs/xtide_prior_art_2026_12_06.md)).

## The problem

Windows 95 has no driver for an 8-bit XT-IDE or XT-CF card. Without one it falls back to "MS-DOS compatibility mode": every disk access goes through the old BIOS, slowly ([dist README](../dist/xtide_mpd/README.md)).

The card is also awkward to drive. Its registers sit at different addresses on different card revisions, and a 16-bit data word needs two 8-bit accesses through a latch. The three layouts are written up in [`docs/xtide_register_maps.md`](../docs/xtide_register_maps.md).

## What we built

| Name (file) | What it does | Status |
|---|---|---|
| XT-IDE / XT-CF 32-bit disk driver (`XTIDEMP.MPD`, `XTIDEMP.INF`) | Presents the card to Windows as a SCSI disk adapter, so Windows drives it itself | Shipped |
| Earlier port driver (`PORT.PDR`) | First attempt; reached the disk, then hung Windows at shutdown | Retired: [why](retired.md) |

The driver is a SCSI miniport (a small Windows driver that plugs into Windows' SCSI layer) even though the card is not SCSI. @andrew-hoffman suggested that route on [issue #21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21); [`docs/scsi_miniport_costing.md`](../docs/scsi_miniport_costing.md) records the costing and the control run that justified it. Windows' SCSI layer then handles polling, volume publishing and scatter/gather, which were the places the earlier port driver went wrong.

Two other things it does for the bus:

- **Word-wide transfers on cards that do not decode address line A0** (the Lo-tech XT-CF is one). One 16-bit access then moves two bytes.
- **Waits for the card at the times measured on the real machine** instead of polling its status constantly, so the 8-bit bus stays free for other devices while the card works. Long write commits are handed back to Windows' timer. ([`docs/xtcf_measured_wait.md`](../docs/xtcf_measured_wait.md))

## Results

Measured on the real 5160 with the XT-CF at port 300h, 512-byte transfers ([FIXES.md](../FIXES.md), 2026-09-10 revision):

| | byte-wide | word-wide |
|---|---|---|
| read | 5.87 us/byte | 3.82 us/byte |
| write | 5.70 us/byte | 3.81 us/byte |

Other figures:

- Boot to the desktop, `C:` navigable, clean shutdown with all 7 teardown stages closed, on the real machine, 2026-09-06 ([drivers README](../drivers/xtide_mpd/README.md)).
- Copy of 129 files (5,891,104 bytes) byte-identical, checked on the host against the disk image, in 86Box on both register layouts ([FIXES.md](../FIXES.md)). The same 129-file copy was also byte-identical on the real machine for the 2026-10-11 build.
- First sector of a read ready 232-313 us after the command (median 238 us); a write commit takes about 110 ms ([`docs/xtcf_measured_wait.md`](../docs/xtcf_measured_wait.md), capture `docs/captures/2026-10-10_xtlat/`).
- Write rate through the file system, 2 MB written through to the disk: 299 -> 314 KB/s with the shorter write waits of 2026-12-21 ([capture](../docs/captures/2026-12-21_xtide_w35/README.md)).
- Requests up to 64 KB instead of 4 KB (2026-12-21): 64 KB file reads 394 -> 457 KB/s, a 64-sector read 86.5 -> 80.3 ms; 4 KB reads unchanged ([capture](../docs/captures/2026-12-21_xtide_read_cost/README.md)).
- Per-command overhead 4.17 ms dominates ordinary Windows work, so the transfer gain shows most on large sequential I/O ([FIXES.md](../FIXES.md)). End-to-end copy speed against the earlier revision was not measured.
- **Known limit:** nothing else runs during a 64 KB request, so with the disk busy the network drops from 92 to about 23 KB/s in and from 117 to 26 out. A smaller limit is not the cure: Windows stops while starting ([capture](../docs/captures/2026-12-28_cf_with_network/README.md)).

## Try it

Files and install steps: [`dist/xtide_mpd/`](../dist/xtide_mpd/). You need Windows 95 and either a Lo-tech XT-CF or an XT-IDE set to its "Compatibility" register layout (Rev 1, or Rev 2/3/4 set to device type `XTIDE rev1` in the XTIDE Universal BIOS). On an Intel Inboard 386/PC, one extra setting is needed first, listed in the README.

**If you have a different XT-IDE card, please test it.** Only one XT-CF has run this driver. Report the result, working or not, in [a new issue](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/new); what to include is listed in [`dist/README.md`](../dist/README.md).

## How it was done

- Run someone else's working SCSI miniport on the same machine first, as a control: Adaptec's `T130.MPD` held a written volume through a clean shutdown on the image where the port driver hung. That showed the fault was in the port driver's layer, not the machine ([costing](../docs/scsi_miniport_costing.md)).
- Measure the card's real register layout by write and read-back on the real card ([register maps](../docs/xtide_register_maps.md)), using @andrew-hoffman's pointer to the minuszerodegrees references.
- Check that it ran, not only that it installed: the boot log must show `Init Success xtidemp.mpd`, Windows' real-mode mapper must stand down, and no `IOS.LOG` may exist ([drivers README](../drivers/xtide_mpd/README.md)).
- Time the card on the real machine, then wait on those times ([measured waits](../docs/xtcf_measured_wait.md)).
- Reference code for the card's data latch came from an XT-IDE CD-ROM DOS driver contributed by @andrew-hoffman, written by @OBattler ([`drivers/xtide_cdrom/`](../drivers/xtide_cdrom/README.md)).

## Not done yet / not tested

- Any XT-IDE card. The "Compatibility" layout passed in 86Box only ([#24](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24)).
- **Do not install it on an XT-IDE Rev 2/3/4 in its default "Hi-Speed" setting: Windows stops while starting** (seen in 86Box). Set the card to `XTIDE rev1` first. A build that supports it works in 86Box and is being tested ([results](../docs/captures/2027-01-02_xtide_hispeed/README.md)).
- Sustained heavy write load, and CPU time returned to Windows during long commits, were not measured.

## Links

- Source: [`drivers/xtide_mpd/`](../drivers/xtide_mpd/README.md); download: [`dist/xtide_mpd/`](../dist/xtide_mpd/)
- Issues: [#21](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/21), [#24](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/24)
- Docs: [register maps](../docs/xtide_register_maps.md), [measured waits](../docs/xtcf_measured_wait.md), [miniport costing](../docs/scsi_miniport_costing.md), [prior-art search](../docs/xtide_prior_art_2026_12_06.md)
- Other storage on the same machine: [storage-drivers.md](storage-drivers.md); retired work: [retired.md](retired.md)
