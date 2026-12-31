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
