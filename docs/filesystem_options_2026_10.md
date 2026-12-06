# Filesystem options for Windows 95 OSR1 (issue #51)

Moved from the body of issue [#51](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/51)
on 2026-12-06, when the issue was cut down to its current state. No measurement exists yet; nothing
below is a finding.

## Options

1. Stay FAT16, tune cluster size.
   - Works on OSR1: yes. Effort: reformat and copy. Risk: low.
   - Smaller clusters give a larger FAT; larger give more slack.
2. FAT32 via OSR2 files (IO.SYS, VFAT, FAT32 support).
   - Works on OSR1: unverified. Microsoft says original Win95 cannot read FAT32 or boot from it, and the change touched internal structures and APIs. Mixing releases is untested here.
   - Effort: high. Risk: high (boot loss).
   - FAT32 also makes the FAT larger per volume, not smaller. Its gains are large volumes and small clusters, not fewer bus bytes.
3. WINUDF.VXD (UDF read/write IFS driver).
   - Works on OSR1: unknown. README names "Windows 95, 98, and ME" without a release. Registers via `device=WINUDF.VXD` in `[386Enh]`; GPL-3.0. Needs DOS 3.10+. CPU, memory and size are not stated.
   - Effort: medium. Risk: medium.
   - UDF is not FAT32, and it does not replace the boot volume. Possible use: a second data volume. Whether UDF reads fewer bytes than FAT16 is unknown.
4. Third-party FAT32 IFS driver for OSR1.
   - Two searches found none. The author's FAT32 driver (FATNT) is NT-only.

## What to measure first

1. Cluster size, FAT size and free space of the CF volume (`CHKDSK`, one command, no build).
2. Bytes read by the XT-CF driver for one directory listing and one file open, counted in `xtide_mpd`.
3. Metadata share of bytes in a boot or Explorer open. If under about 10%, stop: no filesystem helps.
4. Only then test option 1 on a bed.

## Sources

- https://github.com/ages2001/WINUDF — UDF IFS driver, README: registration, DOS 3.10, GPL-3.0, Win95/98/ME. No CPU, memory or size figures; ME untried; no OSR1 statement.
- https://github.com/ages2001?tab=repositories — author's repos; the only Win9x filesystem driver is WINUDF.
- https://technet.microsoft.com/en-us/cc160978(v=msdn.10) — FAT32 history: why on-disk and internal structures changed. No driver or OSR1 upgrade path.
- https://www.computerhope.com/fat32.htm — original Win95 does not recognise FAT32. No third-party driver.
- docs/magnaram_and_swap_compression_2026_10_01.md — prior compression attempt (local).
