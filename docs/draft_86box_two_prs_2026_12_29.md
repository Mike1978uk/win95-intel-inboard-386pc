# Two 86Box requests: drafts for the owner (2026-12-29)

Real hardware only (owner, 12-29). DaynaPORT+ is our own design and stays on the fork. The Super PC BIOS is dropped: 86Box has 3.1 already (owner). Nothing pushed or opened.
Base `7ab894126` (`version/next`). Target `version/next`, as #10619 and #10626. **[ ]** = test still to run; fill in or remove before posting.

| Branch | Folder | Commits | Lines |
|---|---|---|---|
| `ncr53c400-t130b` | `86box_pr_t130b` | 4 | +247 -23 |
| `mach8-graphics-ultra` | `86box_pr_mach8` | 3 | +37 -9 |

## 1. SCSI: Make the Trantor T130B behave like the real card

```
The emulated Trantor T130B is more forgiving than the real card. A driver that loses data on real hardware can work perfectly in 86Box, and drives never let go of the SCSI bus while they are busy. This makes the model match a real T130B, so a driver that works here is much more likely to work on the card.

Nothing new appears for most users. People writing or testing SCSI drivers get a more honest card, plus one new T130B setting, off by default.

What changes:

1. Data moves in whole 128-byte blocks. The real card only hands over a full block, and loses one that the drive cuts short. The model used to know the drive's own length and hand over the short block. Measured on a real T130B, and the model now gives the same results in the same test.
2. New setting, "Targets disconnect before data". A drive that has the driver's permission lets go of the bus, then calls the card back, which raises the 5380's selection interrupt. This is standard SCSI behaviour that the model did not have. The 1 ms before the drive calls back is my own choice, standing in for a seek, not a measurement.
3. The card's interrupt line now needs a real pending interrupt. Before, switching the line on raised one with nothing waiting, and the next real one was lost.
4. The card's reset bit clears the card's own registers only. Before, it also reset the SCSI bus and dropped the command in progress.

1, 3 and 4 are in the NCR 53C400 code, so they also affect the other cards that use it. Only the T130B has been compared with real hardware.

Tested: [ ] Windows 95 with Trantor's driver, [ ] with my own driver and the new setting on and off, [ ] DOS with Trantor's driver, [ ] the other 53C400 cards starting from their own BIOS, [ ] machines without a SCSI card.

Not tested: a real drive that disconnects on a real T130B (mine never does), and the other 53C400 cards against real ones.

This was written with AI help (Claude) and checked against my own card.
```

## 2. Mach8: Three Graphics Ultra fixes measured on a real card

```
Three fixes to the ATI Graphics Ultra (Mach8), each found by running the same test on a real card and in 86Box and comparing the results.

1. Outlines for filled shapes were not drawn. Programs that draw a polygon by outlining it and then filling it got nothing on screen. The outline is now drawn as the 8514/A already does here: the last pixel of each line it crosses.
2. The vertical blank flag. Programs that wait for the screen refresh now see the flag set by the refresh itself. Before, it was made up when the program asked, and it was missing while the VGA side drove the screen.
3. Short lines sent in pairs (EXT_SHORT_STROKE) could go the wrong way, because the model ignored the setting that chooses how the direction is written. All 36 cases now match the card.

These only apply to the Graphics Ultra, except the third, which is in code shared by the ATI cards. I have a Graphics Ultra but not the 8514/ULTRA add-on, so I have left the others as they were. If you would rather they all behave the same way, I am happy to change it.

Tested: [ ] the test programs against the real card's results, [ ] Windows 95, [ ] Mach32, IBM 8514/A and the 8514/ULTRA add-on for changes, [ ] plain VGA and SVGA machines.

Not tested: a real 8514/ULTRA or Mach32.

This was written with AI help (Claude) and checked against my own card.
```

## Results so far, 12-29

`docs/captures/2026-12-29_86box_two_requests_gates/README.md`. T130B: passes on the T130B and Longshine; the Rancho hangs without our change and
works with it, and DOS and our new drivers then run on it (12-30). **Mach8: the third fix is right (12-31):** all 36 cases match the card when
the test runs on its own, as it did there (`docs/captures/2026-12-31_mach8_strokes/`). It also reaches the Mach32 and the 8514/ULTRA add-on, which the text says. Windows 95 not run for either request.

## Before any is opened

`repo-hygiene` section 10, G1 to G11. Done: G1 (no debug left on), applies to today's `version/next`.
Check too: does the third Mach8 fix reach the Mach32 and the add-on (`c6ee` in `vid_ati_mach8.c`), and is that right for them?
