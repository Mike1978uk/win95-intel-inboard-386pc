# `USER.EXE` fault at `0004:4E8E`: bed repeat, 2026-12-29

**Not repeated.** No fault in any counted try, with either display driver.

## Setup

Bed `vm_sbpro`, a fresh copy of the `vm_5160_mcp` image (Windows 95 4.00.950, DirectX 7, 5 MB, Mach8), `86box_auto` build.
"Our driver" is `m8ef.drv` at 800x600, **16 bpp**. Standard VGA is `vga.drv` at 640x480, 16 colours.

One wizard try: Add New Hardware > Next > No > Next > click in the hardware type list > press S once > screenshot > Cancel.
S moves the highlight to SCSI controllers.

## Results

| Case | Display | Tries | Faults | Evidence |
|---|---|---|---|---|
| S in the hardware type list | `m8ef.drv` | 10 | 0 | [screens](wizard_mach8_10_tries.png) |
| S in the hardware type list | standard VGA | 10 | 0 | [screens](wizard_vga_10_tries.png) |
| dxdiag Music tab, drag the port list's scroll bar up and down | `m8ef.drv` | 10 drags, one dxdiag run | 0 | [screens](dxdiag_mach8_10_drags.png) |
| S in the SCSI manufacturer and model lists | `m8ef.drv` | 1 each | 0 | |

The Music tab has no slider control; the scroll bar of the port list was taken to be what was meant.

## Discarded tries

A first batch ran twice over itself and its clicks missed the moved wizard. It ran hardware detection and installed something.
None of it is counted; the bed image was replaced by a fresh copy before the counted tries.

## Display changes in this bed

After the Mach8 tries the bed was switched to standard VGA on purpose (registry edit and restart, about 18:45).
Its wallpaper then looks broken: 16 colours. Windows also warned "Your display adapter is not configured properly" (cancelled).
The Mach8 driver was put back at 800x600, **256 colours** (it was 16 bpp before), checked, and the bed shut down.

## Not tested

- dxdiag with standard VGA.
- A wizard or dxdiag as the first thing after a cold start; 12-29's single fault had other work before it.
- Typing S more than once, or with the keyboard alone (the tries clicked in the list first).
- The real 5160.

## Another fault, at shut down

After the Mach8 driver was put back (256 colours) and one restart, the shut down stopped on a blue screen:
fatal exception 0D at `0337:00003E3F` ([picture](shutdown_blue_screen.png)). Seen once. Not diagnosed.
It is not the `USER.EXE` address. A key sent to the window did nothing, so the 86Box process was stopped by its id:
`vm_sbpro`'s disk was not shut down cleanly. An earlier shut down of this bed, on the 16 bpp image, finished normally.
