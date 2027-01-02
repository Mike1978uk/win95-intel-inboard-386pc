# XT-IDE cards in their default "Hi-Speed" setting, 2027-01-02

**Result:** Windows 95 starts and runs from an XT-IDE Rev 2, 3 or 4 card in its default setting. Seen in 86Box only; no real XT-IDE card has been tried.

**The driver published until today was worse than unsupported.** With `5fb86f81` Windows stops while starting, at a cursor ([picture](published_driver_stuck.png)), and was still there
4 minutes later. Our notes said the driver would decline the card. It took it for a card in the "Compatibility" setting, and its first command held the disk in reset.
[Why](../../xtide_register_maps.md#telling-the-maps-apart).

**The fix.** The driver writes three values to the disk's address registers and reads them back before it sends any command. Only the right layout returns all three.

| Card in 86Box | `5fb86f81`, published until today | New `d8e73ff5` | 64 KB reads |
|---|---|---|---|
| XT-IDE Rev 2, Hi-Speed | Windows does not start | starts, twice; no wrong byte | 2199-2221 KB/s |
| XT-IDE Rev 1, Compatibility | - | starts; no wrong byte | 580-582 KB/s |
| Lo-tech XT-CF | - | starts; no wrong byte | 2197-2209 KB/s |

Hi-Speed reads are four times as fast as Compatibility here because one 16-bit read fetches both halves of a word. Writes stay byte by byte: the high half has to go first.
The emulator's prices for the bus are not a real card's, so only compare the rows with each other.

Checked from outside as well: a program sent to the bed, read straight from the disk image after Windows was shut down, was identical to the original.
[All output](runs.txt): `SGTEST C:\WINDOWS\TEMP\SGTEST.TMP 2`, `WRTEST` with no arguments.

Same source and options as the published build apart from this change: a build of the source before it differs from the published file only in dates and folder names.

**On the 5160** (real Lo-tech XT-CF, so this shows nothing was lost): `SGTEST C:\WINDOWS\TEMP\SGTEST.TMP 2`, KB/s, no wrong byte in any run.

| | `5fb86f81` | `d8e73ff5`, settled | again |
|---|---|---|---|
| write, 64 KB | 340 | 379 | 371 |
| read, 4 KB | 333 | 342 | 341 |
| read, 64 KB | 500 | 499 | 504 |
| read through the cache | 456 | 457 | 459 |

One run of the old one, without settling first; a run right after the restart gave 255, 302, 489 and 443 and is not counted. Started twice; same eight devices and 13 drive letters.

**Not tested:** a real XT-IDE card of any kind; a second disk on the card; an XT-IDE card on a PC without an Inboard.
