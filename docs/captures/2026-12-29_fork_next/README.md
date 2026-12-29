# Fork on new upstream: bed tests, 2026-12-29

Tree `86box_next`, branch `inboard-next`, commit `28840aba4` plus 4 uncommitted files.
Exe md5 `e2f9064bc2ba18d7042736c991cc588b` (built 12-29 12:00, Qt, Release). `ninja -n`: nothing to do.
Old exe: `86box_auto`, md5 `8ab7cc6f65a0798c47c2229c18d6f3bf` (built 12-21).

## Results

| Test | Result | What was seen |
|---|---|---|
| (a) DOS prompt | pass | `C:\>` after `AUTOEXEC.BAT` ([a_dos_prompt.png](a_dos_prompt.png)) |
| (b) Windows 95, our Mach8 driver | pass | `m8x49.drv`, mode `16,800,600`; wallpaper and icons right ([b_desktop.png](b_desktop.png)) |
| (c) `T130X.MPD` and SCSI copy | pass | live device list: four CD-ROMs, Zip, DaynaPORT, disk at ID 6 (`E:`). 1 MB `C:` to `E:` and back, md5 `9b917e18...` equal; same md5 read from the disk image after shutdown |
| (d) DaynaPORT | pass | 1 MB put and got through the DaynaPORT, CRC32 `99BC2FC7` both ways; route table shows the session on the second adapter (10.0.3.15) |
| (e) Boot time, launch to agent answering | new 108.5 s, old 104.1 s | one run each, about 4% slower; second port: 109.4 s and 105.9 s |
| (f) Stock machines | pass | 386 with a VGA card stops at the BIOS setup prompt; PS/1 2121 with on-board VGA reaches POST 161/163 (blank CMOS) ([386](f_stock_386_vga.png), [PS/1](f_stock_ps1_onboard.png)) |

Not run at first: Mach8 pixel tests and `vm_simon` (now below). Not run: TMC-850M interrupt (not ported), a disconnect count for the T130B.

## Later: Mach8 pixels and `vm_simon`

`inboard-next` at `2bfad2283` (the two commits above). `ninja` exit 0, nothing to build, same md5; `bed_launch.ps1`
warns the exe predates HEAD because the commits are newer than the build.

| Test | Result | What was seen |
|---|---|---|
| M8CONF, 82 tests, DOS | same | old and new `M8CONF.BIN` identical (md5 `3373aba4...`). Against the card's run, test 58 differs (32) on both |
| M8BENCH, 36 tests, `m8x49.drv` 800x600x16 | same pixels | 0 tests differ; speed geometric mean new/old 1.004, one run each ([log](m8bench_old_new.txt)) |
| `vm_simon`, new exe | reaches Windows | started from the SCSI disk, `Init Success fd8xx.mpd`, agent answered at 88 s, shut down to "safe to turn off". Screen garbled in the upper part, desktop only at the bottom ([picture](g_simon_desktop.png)) |
| `vm_simon`, old exe | not run | the 12-21 `86box_auto` exe has no `tmc850m` and stops on "Unsupported Hardware" |

- Mach8 beds: copies of `vm_next`. Simon bed: a copy of `vm_simon` with `agent.img`; the original is untouched.
- This bed runs a Mach8 driver on a Mach32, which its README calls wrong, so the garbled screen says nothing about the fork.
- Checked instead: `vm_mach32b`, Mach32 with ATI's own driver, 256 colours. Same pictures with the old and the new exe, clock and tray
  apart ([pictures](../2026-12-29_painted_desktop/README.md)).

## How

- Beds `vm_next` (new) and `vm_next_old` (old): copies of `vm_dayna`, not `vm_5160_now`, which has no
  DaynaPORT or `T130X.MPD`. Uuid and GDB port removed; agent on host ports 9881-9884.
- `vm_next_old` config uses the old device section names for the Mach8 and XT-IDE.
- Guest `T130X.MPD` set to the published `dist/daynaport` file (md5 `81ac0137...`) in both.
- SCSI disk: new 10 MB FAT12 image `scsi.img` (the source bed's `c400test.img` has no partition).
- Stock beds `vm_stock_vga`, `vm_stock_onboard`: new minimal configs.
- Another 86Box (`vm_sbpro`, not ours) was running during both timed boots.

## Seen on the way

- `vm_next` was shut down to "safe to turn off". `vm_next_old`'s 86Box was gone 60 s after the Shut Down
  keys, config rewritten, no Windows crash event; why it exited was not checked.
- Both exes log `Illegal instruction 00008B55` once at Windows start.
- The agent's screenshot fails at 16 bpp; pictures are of the 86Box window.

## Uncommitted in `86box_next`

No compiler warnings (these files and the Mach8, SCSI and XT machine files were recompiled).

| File | Change | Item | Comments |
|---|---|---|---|
| `src/include/86box/network.h` | declares `daynaport_plus_device` | DaynaPORT+ | none added |
| `src/network/network.c` | lists `daynaport_plus` | DaynaPORT+ | none added |
| `src/network/net_daynaport.c` | DaynaPORT+: capability page, 128-byte padded READ, 63-frame queue | DaynaPORT+ | match the code. `DP_CAP_DROP_NEW` is reported only by the Plus, though the plain adapter also drops the new frame |
| `src/scsi/scsi_ncr53c400.c` | reset bit clears chip registers on its rising edge; no SCSI bus reset | T130B reset fix | match the code |

`b.log` and `cfg.log` are build logs: not for commit.
