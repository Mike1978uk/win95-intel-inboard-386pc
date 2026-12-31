# The two 86Box requests: Windows 95 and the vertical blank - 2026-12-31

Base `7ab894126`. Beds `vm_prw95_*`: copies of `vm_extmsg_w` (the 5160's own Windows 95, Inboard, Mach8, T130B, SCSI disk at ID 6).

## Mach8 (`mach8-graphics-ultra`)

| Test | Base | Branch |
|---|---|---|
| `M8A2`, DOS, against the 5160 (`../2026-10-11_m8probes/M8A2_5160.BIN`, 4,618 bytes) | 3 bytes differ, all the blank flag | **same** |
| `VBL`: blank flag straight after it is cleared / 10 frames later | set / set | clear / set |
| `M8SSV4`, 36 stroke cases against the 5160 | 13 differ | [same](../2026-12-31_mach8_strokes/README.md) |
| Windows 95, 800x600x16, `M8BENCH`, 36 tests | - | pixels the same as base in 36, speed 0.997x |

### Measured behaviour that upstream no longer has, and one new fix

The rebased branch was run through every saved probe and compared with the 5160 and with our October build. Upstream
`f5cd25425` (2026-11-06) had dropped four things merged in #8289 (2026-10-11). They are back on the branch, with patterns in
block fills added, which 86Box never had. Graphics Ultra only:

| What the card does | Shown by |
|---|---|
| A one-colour pattern starts at PATT_INDEX in one-row fills | `COL.EXE`, Windows 95 |
| New: the same in block fills, from the start of each row | `COL.EXE`, Windows 95 |
| Mix 1Fh: a sum above FFh gives FFh, otherwise half the sum | `M8MIX` |
| The order of the DP_CONFIG and FRGD_MIX writes alone decides which colour source SCAN_TO_X uses | `M8SRC` |
| A copy from video memory leaves the drawing position at its end | ATI's `TEST.COM` sequence 1 |

Bytes that differ from the 5160:

| Probe | October | Upstream now + our first three fixes | Branch now |
|---|---|---|---|
| `M8MIX` | 0 | 256 | 0 |
| `M8SRC` | 0 | 2 | 0 |
| `M8TS1` | 6 | 134 | 6 |
| `M8SEQ5` | 904 | 7240 | 904 |
| `M8TSX` | 75 | 459 | 75 |
| `M8ROW6` | 8 | 14 | 8 |
| `COL.EXE`, Windows 95: wrong pixels | - | 432 (one-row fix only) | 0 |

The pattern fix is not the one from #8289. That one took the high byte of each word first; the card takes the low byte first.

Windows 95, `M8BENCH` with `M8X64`: pixels the same in all 36.

Final build (six commits), on its own: `M8A2` and `M8SSV4` equal the 5160, `VBL` clear then set. Against the same base without
the Mach8 commits: Mach32 49 results, IBM 8514/A 26 and 8514/ULTRA 26, all the same (the ATI sequence probes stall on the 8514/A, with and
without our commits, and were left out there). Plain 386 machines with VGA, ET4000AX and GD5428 start to `C:\>`.

## T130B: our Windows driver in standard 86Box

`WRTEST` (writes of 1, 3 and 8 sectors, read back) and `SGTEST D: 1 pairs` (1 MB, six read patterns):

| `T130X.MPD` | Base | Mach8 branch (same SCSI code as base) | T130B branch, "disconnect" on |
|---|---|---|---|
| before version 8 (in the copied image) | disk not readable | disk not readable | pass |
| **version 9, published** (md5 `c5143a99`) | **pass** | **pass** | **pass** |

## T130B: Trantor's own Windows driver (`T130.MPD`, md5 `9cc53279`)

Standard 86Box refuses it: `Init Failure` in `BOOTLOG.TXT`, no disk. Its check of the card (file offset 17ABh) writes 80h to
the control register and takes the card as present only if exactly 80h reads back. Since upstream `cc70d1b6b`
(2026-11-25) a card reset also raises an interrupt, so 81h comes back. The Rancho RT1000B needs that interrupt, so our
branch leaves it out on the T130B only.

Our branch, rebased on `059974114` (clean MINGW64 build):

| Driver | Disconnect | Start | `WRTEST` | `SGTEST D: 1 pairs` |
|---|---|---|---|---|
| Trantor `T130.MPD` | on | Init Success | pass | 0 wrong in the reads it reached; stopped by my 60 s limit |
| Trantor `T130.MPD` | off | Init Success | pass | the same |
| ours, version 9 | off | Init Success | pass | pass, 1 MB, six patterns |
| ours, version 9 | on | Init Success | pass | pass |

The build also has data ports +6 and +7, as the card does ([measured](../2026-12-31_t130b_32bit/README.md)); no test here was written for them.

DOS and plain machines, same builds:

| Test | T130B branch | Mach8 branch |
|---|---|---|
| Trantor's DOS drivers: 1 MB written, 1 MB read, a CD file | all the same | - |
| Card's own BIOS on a 386 AT, T130B / Longshine LCS-6821N / Rancho RT1000B: 1 MB copy, floppy to disk and back | all the same | - |
| No such card: DOS on a 386 with plain VGA and with ET4000AX | starts | starts |

`T130B` changes tested as an uncommitted build of `df4fa1fba`, committed unchanged afterwards as `c8314e9eb` and `048483080`
(local, not pushed).

Untouched machines (G11), 386 with VGA, ET4000AX and Cirrus GD5428, both builds, one at a time:

- Clean Windows 95 disk: all six reach the same `C:\>`. A DOS start, not Windows.
- Windows 3.11 disk: no use here. It loads `INBRDPC.SYS`, and both builds stop there on machines without an Inboard.

Not run: Settings by hand (G3), the Corel LS2000 beyond reading its first sector (12-29), the T130.
