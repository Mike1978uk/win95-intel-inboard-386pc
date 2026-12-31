# Retrospective: 12-31, evening - Mach8 at 16 bpp, two published fixes, two 86Box requests

From [session_log.md](session_log.md), the [spans](captures/2026-12-31_mach8_spans/README.md), [APIX](captures/2026-12-31_apix_crash/README.md) and
[86Box request](captures/2026-12-31_86box_two_requests/README.md) captures, [mach8_dac](mach8_dac_2026_12_29.md) and the [work list](worklist.md).
Nothing built or run for this page. **Stated** = a source says it; **inferred** = ours.

## Results

- Mach8 driver at 16 bpp (`M8X64`, 5160): polygon 1.8x, ellipse 2.2x, flood fill 5x. All 36 tests give the same picture.
- XT-IDE driver that answers refused commands, and print monitor that keeps its commands: proved on the 5160, published.
- Two 86Box requests (T130B, Mach8) tested on final builds; the owner has since approved them.
- Our own 86Box: `version/next` merged (Windows start 137 s before and after), one palette on the Graphics Ultra as on the card.
- Work list 100 open to 97, session still running when the log was written.

## Lessons

**1. A merge upstream is not the end of a fix.** `f5cd25425` dropped four measured Mach8 behaviours merged in #8289. Re-running saved card results found them.
- Rule candidate: after each upstream merge, run every saved probe and compare with the card's results.

**2. A test that cannot tell the difference proves nothing.** Our October pattern fix (#8289) took each word's bytes in the wrong order. ATI's test writes only `AAAAh` and `5555h`.
- Use values whose two bytes differ.

**3. Check what was loaded before recording a result.** `M8X60` was recorded as run on the 5160 and never loaded. The bench header named `m8x59.drv`.

## Mistakes

| Mistake | Next time |
|---|---|
| October pattern fix in 86Box had the byte order wrong | Test with bytes that differ; compare with the card |
| `M8X60` results were `M8X59` results ([record](captures/2026-12-31_mach8_selectors/README.md)) | Check the loaded driver's name first |
| A stroke check ran after a probe that left a line slope set, and a right fix looked wrong ([record](captures/2026-12-31_mach8_strokes/README.md)) | A probe sets every register it depends on, or runs alone |
| A traced 86Box build wrote to stderr, which went nowhere (session report; no written record found) | Send stderr to a file and check it is not empty before the run |
| An empty file name hung a command (session report; no written record found) | Scripts stop on an empty path |

The printer had a new address again; the BlueSCSI found it and the page printed. No action.

## What worked

- Saved card results, compared byte for byte.
- Same pictures checked alongside speed.
- Base and branch run side by side, plus machines without the card.

## Which other parts of the system could use each win

All inferred, none checked.

| Win or lesson | Could use it |
|---|---|
| Engine spans and two-colour patterns | Mach32 DirectXT work; Windows 3.x Mach8 driver |
| Row reads send nothing to the card | Other drivers that draw in RAM first, at 8 bpp too |
| Pattern byte order | Mach32 model and driver code that writes patterns |
| Refusals carry a SCSI error | T130B and Rancho Windows drivers; DOS SCSI drivers |
| Keep a command until it completes | Other ASPI programs of ours, DOS and Windows; `TBGET` ended from outside (stated open) |
| Re-run saved results after a merge | T130B, Inboard and Mach32 changes in 86Box |
| Check what was loaded | Bench scripts for disk, network and sound drivers |
| Device found by name | DOS printing; tools with a fixed network address |

## Suggested next steps

Not added to the work list.

1. One script that runs the saved probes and reports bytes that differ, for use after each merge.
2. The bench refuses a label that does not match the loaded driver.
3. Send our other SCSI drivers an unknown command and check each answers with an error.
4. Check pattern byte order wherever else we write patterns, model and drivers.
5. Write down the stderr and empty-file-name faults where the next run will read them.
