# Two 86Box requests: drafts for the owner (2026-12-29)

Real hardware only (owner, 12-29). DaynaPORT+ is our own design and stays on the fork. The Super PC BIOS is dropped: 86Box has 3.1 already (owner). Nothing pushed or opened.
Both branches rebased 12-31 on `059974114` (`version/next`). Target `version/next`, as #10619 and #10626. **[ ]** = test still to run; fill in or remove before posting.

| Branch | Folder | Commits | Lines |
|---|---|---|---|
| `ncr53c400-t130b` | `86box_pr_t130b` | 6 | +265 -25 |
| `mach8-graphics-ultra` | `86box_pr_mach8` | 6 | +59 -12 |

## 1. SCSI: Make the Trantor T130B behave like the real card

```
The emulated Trantor T130B is more forgiving than the real card. A driver that loses data on real hardware can work perfectly in 86Box, and drives never let go of the SCSI bus while they are busy. This makes the model match a real T130B, so a driver that works here is much more likely to work on the card. It also brings back Trantor's own Windows driver, which stopped finding the card in November.

Nothing new appears for most users. People writing or testing SCSI drivers get a more honest card, plus one new T130B setting, off by default.

What changes:

1. Data moves in whole 128-byte blocks. The real card only hands over a full block, and loses one that the drive cuts short. The model used to know the drive's own length and hand over the short block. Measured on a real T130B, and the model now gives the same results in the same test.
2. New setting, "Targets disconnect before data". A drive that has the driver's permission lets go of the bus, then calls the card back, which raises the 5380's selection interrupt. This is standard SCSI behaviour that the model did not have. The 1 ms before the drive calls back is my own choice, standing in for a seek, not a measurement.
3. The card's interrupt line now needs a real pending interrupt. Before, switching the line on raised one with nothing waiting, and the next real one was lost.
4. The card's reset bit clears the card's own registers only. Before, it also reset the SCSI bus and dropped the command in progress.
5. On the T130B, a card reset no longer raises an interrupt. Trantor's Windows driver writes 80h to the control register and expects exactly 80h back. Since cc70d1b6b it reads 81h and gives up. That change is needed by the Rancho RT1000B, so the other cards keep it.
6. The T130B now answers at ports +6 and +7 too, as the real card does, so 32-bit reads and writes work.

1, 3 and 4 also affect the other cards that use the same chip. Only the T130B has been compared with real hardware.

Tested in 86Box: Windows 95 with Trantor's driver and with my own, each with the new setting on and off; DOS with Trantor's drivers (disk and CD); the T130B, Longshine and Rancho cards starting from their own BIOS; and DOS on 386 machines with VGA, ET4000AX and Cirrus GD5428 and no SCSI card.

Not tested: a real drive that disconnects on a real T130B (mine never does), the other 53C400 cards against real ones, and the Corel LS2000. Ports +6 and +7 were measured on the real card but have no test of their own here.

This was written with AI help (Claude) and checked against my own card.
```

## 2. Mach8: Graphics Ultra fixes measured on a real card

```
Fixes for the ATI Graphics Ultra (Mach8), each found by running the same test on a real card and in 86Box and comparing the results. Two of them put right filled shapes and dithered or hatched colours.

1. Outlines for filled shapes were not drawn. Programs that draw a polygon by outlining it and then filling it got nothing on screen. The outline is now drawn as the 8514/A already does here: the last pixel of each line it crosses.
2. The vertical blank flag. Programs that wait for the screen refresh now see the flag set by the refresh itself. Before, it was made up when the program asked, and it was missing while the VGA side drove the screen.
3. Short lines sent in pairs (EXT_SHORT_STROKE) could go the wrong way, because the model ignored the setting that chooses how the direction is written. All 36 cases now match the card.
4. One-colour patterns always started at the same bit, so hatched and dithered shapes came out wrong. The card starts each row where PATT_INDEX says. My own fix for this in #8289 read each word the wrong way round and only covered one-row fills. This one is right, and covers block fills too.
5. Three smaller things from #8289 that went missing in f5cd25425, put back: mix 1Fh gives FFh when the sum goes over FFh, a copy from video memory leaves the drawing position at its end, and the order of the DP_CONFIG and FRGD_MIX writes alone decides where SCAN_TO_X takes its colour from. With these, ATI's own TEST.COM sequence 1 is back to the result it had after #8289.

These only apply to the Graphics Ultra, except the third, which is in code shared by the ATI cards. If any of the three in point 5 was changed on purpose, tell me and I will take it out. I have a Graphics Ultra but not the 8514/ULTRA add-on, so I have left the others as they were. If you would rather they all behave the same way, I am happy to change it.

Tested in 86Box: about 50 small DOS test programs, compared with results saved from my card; Windows 95 with my own Mach8 driver, where 36 drawing tests give the same picture as before and the pattern test went from 432 wrong pixels to none; the same DOS programs on the Mach32 (49), IBM 8514/A (26) and 8514/ULTRA (26), with no change from the current code; and DOS on 386 machines with VGA, ET4000AX and Cirrus GD5428.

Not tested: a real 8514/ULTRA or Mach32, ATI's own Windows driver with this version, and the third fix on those two cards, where it does change short lines sent in pairs. Some programs still differ from the card, as they did after #8289.

This was written with AI help (Claude) and checked against my own card.
```

## Results so far, 12-29

`docs/captures/2026-12-29_86box_two_requests_gates/README.md`. T130B: passes on the T130B and Longshine; the Rancho hangs without our change and
works with it, and DOS and our new drivers then run on it (12-30). **Mach8: the third fix is right (12-31):** all 36 cases match the card when
the test runs on its own, as it did there (`docs/captures/2026-12-31_mach8_strokes/`). It also reaches the Mach32 and the 8514/ULTRA add-on, which the text says. Windows 95 has since run for both (`docs/captures/2026-12-31_86box_two_requests/README.md`).

## Before any is opened

`repo-hygiene` section 10, G1 to G11. Done: G1 (no debug left on), applies to today's `version/next`.
Check too: does the third Mach8 fix reach the Mach32 and the add-on (`c6ee` in `vid_ati_mach8.c`), and is that right for them?
