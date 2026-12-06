# Textures on the Mach8: desk reasoning (2026-11-05)

Moved from issue #58 on 2026-12-06 when its progress comments were folded, so the reasoning stays
readable. Nothing here was run; the probes it names were never made.

## Textures on the Mach8, the demoscene way

From [#58, 2026-11-05](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58#issuecomment-6646007622).

Textures on the Mach8, the demoscene way (cloud session, 2026-11-05; owner's question). Desk reasoning from the repo's measured numbers; nothing run.

**What the silicon has and lacks.** No texture unit, no per-pixel stepping through a source, no scaling blit (`mach8_3d_research.md` §1). It does have, card-proven: screen-to-screen blits from the 1 MB of 8514 memory (about 700 KB spare at 640x480x8); an extended blit source with its own shape and direction (`B2EE`/`BEEE`/`C2EE`, guide 9-42..44, M8TILE); source colour compare for transparency (`92EE`/`EAEE`); engine enlargement by whole factors (`stretch_dib`); about 7.6 us a register write.

**The two halves cannot share a frame.** The 28800 VGA half has its own 512 KB and the 38800 engine its own 1 MB (`mach8_card_coverage.md`, board inventory); no on-card path between them is known, and switching which half is shown costs a monitor re-sync of over a second (M8FLIP4, `mach8_levers.md`). So one half per mode. The VGA half's own route is CPU writes in Mode X at 1.86 us a byte (`mach8_3d_research.md` approach 4); the engine half's is below.

**Restrict the geometry to what the engine does fast:**
1. **Walls as columns (Wolfenstein/Doom style).** A vertical wall maps each screen column to one texture column scaled by its distance. Keep each wall texture pre-scaled to a set of heights in spare 8514 memory; each screen column is then a 1-pixel-wide engine blit from the right copy, about 6 register writes, roughly 45 us. 320 columns is roughly 15 ms a frame, against ~190 ms to upload a 320x200 frame from the CPU. Memory: a 64-wide texture at heights 8 to 240 in steps of 8 is ~240 KB, so a few textures fit (demo-sized, not game-sized). Adjacent columns at the same scale merge into one wider blit.
2. **Floors and ceilings flat or dithered** (engine fills, existing span path): the classic early-raycaster look. Textured floors need sampling along a diagonal through the texture, which the raster-order source stream cannot do (see 4).
3. **Sprites and billboards:** engine blits from card memory with source colour compare for transparency, enlarged by whole factors on the card. No pixels cross the bus after the first upload.
4. **The one unknown worth a probe:** whether a line draw (or a `SCAN_TO_X` span) accepts the blit source as its colour (`DP_CONFIG` foreground source = VRAM blit, the `6211h` family) and steps the source one pixel per destination pixel. If it does, a line at any angle can be painted from a texture row, which gives textured floors (constant-depth rows) and rotated texture runs at 1:1. The guide decides whether it is defined; the card decides whether it works. Check the guide (pages 9-26/27 and 9-42..44) before writing it; it is an engine command, so take the usual hang precautions (`mach8_driver_method.md` §1).

**What it means for Direct3D.** A HAL must draw any triangle. A hybrid HAL could claim texturing, draw general textured triangles correctly on the CPU (slow, uploads the visible pixels), and take the fast engine path only where the geometry allows: axis-aligned textured quads (sprites, UI), and walls if a title's geometry is wall-like. The proven, demo-sized win is a raycaster-style textured engine of our own (items 1-3), which needs no Direct3D at all and would show the card doing textured 3D at a frame rate nobody has seen from an 8514.

Probes for the local session are #59 item 9.

## The CPU as the bridge between the halves

From [#58, 2026-11-05](https://github.com/Mike1978uk/win95-intel-inboard-386pc/issues/58#issuecomment-6646046614).

Addendum: the CPU as the bridge between the halves (owner's point, 2026-11-05). Desk arithmetic; nothing run.

The halves share no on-card path, but the CPU reaches both. Copying a texture from one half to the other crosses the 8-bit bus twice (a card read is no cheaper than a write), so keep the master texture in memory the CPU reaches without the 8-bit bus; then each pixel crosses the bus once, finished.

**The L1 cache does the texturing.** 64 x 64 x 8 bpp is 4 KB; three or four fit in the 16 KB L1 with the loop. SW1 flushes L1 on port I/O, so the inner loop must use none: mode 13h (linear, no plane switches) or Mode X with the plane mask set once per pass. An affine texel loop is ~6 clocks a pixel at 83 MHz, ~1 ms for 160 x 100; the bus writes set the frame rate. The FPU can do the perspective divide once per 16 pixels.

**Fewer bus bytes, demoscene tricks** (VGA writes ~2 us a byte, measured):

| picture | how | bytes/frame | ms | fps ceiling |
|---|---|---|---|---|
| 320 x 200 | mode 13h | 64,000 | ~130 | ~8 |
| 160 x 100 full screen | Mode X, 2-plane mask (1 byte = 2 pixels), CRTC max scan line shows each row 4 times | 16,000 | ~32 | ~30 |
| 80 x 200 | Mode X, all-plane mask (1 byte = 4 pixels) | 16,000 | ~32 | ~30 |

Write mode 1 (latch copy) moves 4 pixels per byte read and written within the VGA half's spare memory, for static backgrounds and sprites.

So the routes complement each other: **VGA half + CPU textures** (floors, walls, perspective, chunky resolution) and **8514 half + engine** (walls as columns, sprites, fills, almost no pixel bytes; the comment above). A program uses one half; switching the shown half costs over a second.

Probe: #59 item 9.
