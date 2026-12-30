# Retrospective: 12-29 to 12-30 - two WD33C93 cards, the 256 GB USB card

From the repo and Vortex286's [VOGONS replies 112-114](https://www.vogons.org/viewtopic.php?t=112093&start=100). Nothing built or run for this page.
**Stated** = a source says it; **inferred** = ours. No "Check" below has been done unless it says so.

## Results

- WDATXT-FASST (86Box #10682) and CEI 3Plus (#10686) merged. Run in 86Box only by us ([WDATXT](captures/2026-12-29_wdatxt_86box/README.md),
  [CEI](captures/2026-12-29_cei3plus_86box/README.md)). Vortex286: the WDATXT-FASST works on a real PC; the CEI has never been tested.
- 256 GB USB card on the 5160: 1 MB read and written, both identical ([capture](captures/2026-12-30_usb_256gb_card/README.md)).

## First: our CEI model may allow what the card cannot

**Settled the same day:** Vortex286 is right; 16-bit slots only, sent to 86Box as [#10724](https://github.com/86Box/86Box/pull/10724).

- **Stated:** on their traced board the high memory chip has no path to the low half of the ISA bus. They do not think it works in an XT, and think the
  BIOS's 8-bit code is for a sister card.
- **Against it:** our model takes an 8-bit slot on their earlier suggestion (marked "?"), and our XT test with a patched BIOS passed.
- **Applies to:** `src/scsi/scsi_cei3plus.c` (merged), the CEI capture page, any CEI driver. Nothing changed: owner's call.
- **Check:** ask which trace lines settle it, or whether they can try the card in an 8-bit slot. Until then, promise no XT support.
- **Lesson (inferred):** a BIOS with code for a case is not proof the board does it, and a model built to satisfy the BIOS cannot show it.

## Lessons

**1. Firmware has faults of its own.** Stated: WDATXT BIOS 3.33 loses the high byte of the data counter at one point in DMA mode; the 3.35 drivers fix
it. Our runs with 3.33 passed in both DMA modes, so they did not show it (inferred).
- Applies to: the coming WDATXT DOS driver; `drivers/tmc_aspi`, `drivers/t130b_aspi` wherever a length is counted.
- Check: transfers over 256 bytes and over 64 KB, compared byte for byte, in the new driver's first test.

**2. Old vendor software tests what the card's BIOS does not.** The 1993 DOS drivers stopped at a short INQUIRY: our model could not resume (stated).
`ASPITST` has run on `TMCASPI.SYS` and `T130ASPI.SYS` in 86Box (stated).
- Applies to: `drivers/tmc_mpd`, `drivers/t130b_mpd`; the TMC and T130B models.
- Check: the handoff's "more short-reply lengths in `ASPITST`"; a Windows short-reply test for `TMCX.MPD`, not found in its README.

**3. Fixed addresses belong to other cards too.** Stated: the 3.33 drivers crash a WD7000 at 350h; the BIOS takes 340h/350h/360h as three card kinds;
the CEI BIOS stops at 350h with "I/O address conflict".
- Applies to: `T130ASPI.SYS /P:`, `T130X.MPD` `PORT=`, the card search in `tmcx.c` and `TMCASPI.ASM`, the WDATXT driver to come.
- Check: WDATXT driver defaults to 340h and takes an address; it writes nothing to an address before recognising the card (inferred).

**4. "Reserved" bits can be live.** Stated: W1 pins 13-16 read back at base+8 bits 6 and 7. Our model returns them as open jumpers (source read).
- Applies to: any driver of ours that reads a jumper or status register, first the WDATXT one.
- Check: mask to the documented bits before using or comparing the value (inferred).

**5. An XT is not a small AT.** Stated: the CEI BIOS needs a V20 or better, and waits forever on port 61h bit 4, which an XT does not toggle.
- `TMCASPI.ASM` and `T130ASPI.ASM` read 61h but discard the value and time by the 8253: not affected (source read). Both are `.8086`.
- Applies to: `dist/` pages: 86Box filters cards by slot, not processor (stated). Check: each card's page states both.

**6. Gates can pass without touching what changed.** Maynard and WDATXT runs shared the chip code but only started the card (stated). The XT settings
dialog offers IRQ 10, 11 and 15, which the code says an 8-bit slot lacks (stated, merged as such).
- Applies to: the open T130B and Mach8 requests ([draft](draft_86box_two_prs_2026_12_29.md)).
- Check: for each shared file, name one run that moves data through the changed lines.

**7. Where firmware and data sheet disagree, mark it.** The BIOS uses commands 94h and 96h as initiator; the sheet lists 14h/16h for the target only.
The model follows the BIOS (inferred, unseen on hardware).
- Applies to: the WD chip layer of both coming drivers. Check: the question is already on the list for Vortex286.

**8. Writing to a real card: compare with a copy on the PC.** One new folder, the main folder's names and sizes checked before and after (stated).
- Applies to: `drivers/usbdrive` next tests (pull during a write, FAT cards, card-to-card), `drivers/xtide_mpd` retry work.
- Check: same method for the pull test, on a card that can be lost. Not yet done: the pull, FAT cards, any timing of the 256 GB mount.

**Cheapest next, in order:** ask about the CEI in an 8-bit slot; add the length and short-reply cases to `ASPITST`; owner decides on the CEI model, capture page and XT dialog.
