# Next session: writing to USB cards, and why Explorer is slow

Opus: driver code, diagnosis, readings, card runs. Haiku agent: every commit and push. Sonnet: research only. No Fable unless the owner says so.

## Where it stands (2026-12-29, end)

A 256 GB exFAT card and two others, in two readers, are N:, O: and P: on the 5160 by themselves, read-only, in Explorer and
DOS windows, wired network on: `docs/captures/2026-12-29_usb_drive/README.md`.

On the 5160: firmware `files7` (`C:\bs\src` `1d70e077`, local branch `usb-pegasus`; recovery `C:\bs\P2H21_replug7.uf2`),
`C:\DAYNA\DNTRAY.EXE` `7175E75C`, `C:\WINDOWS\SYSTEM\USBDRV.VXD` `8408BF05`. In memory until the next start: the build before it.

**A dead console session is open there** (left by a test program the agent stopped at its time limit). It blocks a normal
restart: `Restart-Card` refuses, `DOSEND end` cannot end it, and ending it by force has hung this PC before. Ask the owner
to restart at the machine. `UDTEST` and `UCTEST` are no longer console programs, so they cannot leave another.

## 1. What Explorer waits for

`build.ps1 -Trace` logs each request with its time and the part spent in the BlueSCSI; `UDTEST trace` prints the last 512.
`from` is the distance back from `ud_init`: subtract it from `_ud_init` in that build's map and find the function around it.
Not yet run on the 5160. A loaded driver stays until Windows restarts: put the trace build in `SYSTEM`, restart, open N:.
Known: the 178 names come in 0.43 s in 5 requests, so it is not the list. Suspects, not measured:

- 134 folders looked into for the "+", 16 programs opened for their icons.
- `go_to` in `usb_storage.cpp` searches the main folder from the start for each path. Keeping the last place there costs 4 bytes.

## 2. Writing (owner: copy from and to each card)

Nothing written yet. **Test in the emulator first (`-Fake`), then only on a card the owner names as empty.**

- **Data:** DaynaPORT WRITE(6) `0A 14 handle len len 20`, up to 16 KB. T130X sends opcode 0A in block mode (`block_ok`), vendor opcodes a byte at a time (11 KB/s).
- **Requests to add:** create/replace in OPEN's argument, set size, delete, make and remove folder, rename (two paths: raise the 512-byte limit for `1C 61`), attributes, time, last write error.
- **Reader:** WRITE(10) in `UsbStick::writeSectors`, with a longer wait than a read. Keep the read-ahead buffer in step. MODE SENSE page 3Fh, byte 2 bit 7 is the lock slider: slots byte 1 bit 0 then means read-only per card.
- **Open files:** a file open for writing is refused to anyone else, and open files cannot be deleted or renamed. Know a file by its folder's first sector and its place there, since it has two names.
- **Folder places** (`dir_hint`, 8.3 names made from the place) must be reset after any change to the folder.
- **Setting a larger size:** remember it and fill only when needed; programs may set the size before they copy.
- **Free space:** Explorer needs it to copy. Count FAT16 and exFAT while the bus is idle; FAT32 takes the count from its FSInfo sector.
- **Driver:** drop the forced read-only attribute, and set the time when the file is closed.

## 3. Then

A card pulled with a file open; the repair that restarts one dock port (not needed so far, so not proven); LASTDRIVE offer;
plain DOS driver; tidy `C:\WINDOWS\TEMP` (`FW*.BIN`, `UC*.BIN`) and remove `SYSTEM\USBDRB.VXD`; publish to `dist/`.
The full freeze at 13:28 on 12-29 is not explained: read the log's `SCSI:` lines if it comes back.
Icons in the Explorer picture alternate grey and yellow: ask the owner whether the monitor shows it.

## Vortex286's replies (VOGONS t=112093, replies 107 and 108): not answered yet

- Still has the TMC-830, needs to rebuild a PC to test. Draft thanks for the owner; every post says AI was used.
- For `dist/tmc850_st01/BIOS.md`: 6.02 is on minuszerodegrees, listed as SSI-011SF; 8.4 and 8.5 work on an 8088 but do not
  boot (no Int 19h replacement) unless the PC's BIOS boots 80h; 8.4+ skips removable drives, 8.2 treats them as fixed;
  ST01 3.0 is on theretroweb under seagate-st02; 3.3.1 to 3.3.5 are SyQuest versions; a 1986 V1.2 (CMS) BIOS exists.
- Two WD33C93 cards that Vortex286 says have no known drivers: **WDATXT-FASST** (8-bit; trace, interface datasheet, BIOS `atxtboot.rom` in
  `WD7000 3.33.ZIP` on VCF) and **CEI 3Plus** (16-bit; files not opened). 86Box has the chip (`scsi_wd33c93.c`,
  used by `scsi_maynard.c`). See the research brief below.

## Research brief: Vortex286's two cards (owner, 12-29: research before we commit to anything)

One **Sonnet agent**, at the start of the session, while Opus works on the cards. Read and report only: no code, no commits,
no posts, no contact with anyone. Result in `docs/research_wd33c93_cards.md`, two pages at most, a URL for every fact.

Sources: VOGONS t=112093 replies 107 and 108; the two VCF threads linked there; the attachments (`WDATXT.TXT`,
`WD83C580A.pdf`, `CEI 3Plus SCSI.zip`: ask the owner before downloading; treat as untrusted, read only, never run);
`86box_next/src/scsi/scsi_wd33c93.c`, `scsi_maynard.c` and `scsi_tmc950.c`.

For each card:

1. Are the I/O and memory addresses, IRQ, DMA and jumpers known well enough to model? List what is missing.
2. Is there a BIOS dump, which version, and does it need a V20 or a 286?
3. What does 86Box's WD33C93 model already do, and what would the card need that it lacks?
4. Is it true that no DOS, Windows 3.x or Windows 95 driver exists? Look for ASPI drivers and the WD7000 family's.
5. Could it be tested in the emulator from the card's own BIOS, before any driver of ours?
6. Who has a real card and could test?

End with one line per card: **go**, **no-go** or **ask Vortex286 for X**, and a size against the TMC-950 (545 lines in 86Box, 838 for the
Windows driver). Opus checks it, then the owner decides. Order if it is a go: 86Box first, drivers after. Until then the
reply to Vortex286 promises nothing beyond taking a look.

## Waiting on the owner

**Remind the owner at the start of the session:** retry VOGONS t=112093. It was not responding on 12-29, perhaps the browser's cache
again (private window, or clear the site's data). Save `WDATXT.TXT`, `WD83C580A.pdf`, `CEI 3Plus SCSI.zip` and `WD7000 3.33.ZIP` (VCF)
into a new empty folder. The research is done and waits on them: `docs/research_wd33c93_cards.md`.

Restart of the 5160; an empty card for write tests; the icon colours; the Vortex286 reply;
Simon's Winstone result (`draft_simon_2026_12_28c.md`). Older open work: `docs/next_session_2026_12_29b.md`.
