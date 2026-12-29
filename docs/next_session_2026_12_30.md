# Next session: look at the wallpaper, then Explorer's wait on big cards

Opus: driver code, diagnosis, readings, card runs. Haiku agent: every commit and push. Sonnet: research and bed chores. No Fable unless the owner says so.

## Where it stands (2026-12-29, end)

- **USB cards read and write on the 5160**, published: `dist/usbcards/`, results `docs/captures/2026-12-29_usb_write/README.md`.
  On the 5160: firmware `files10` (source `C:\bs\src` `8782512a`, local branch `usb-pegasus`; recovery `C:\bs\P2H21_replug7.uf2`),
  `DNTRAY.EXE` `7175E75C`, `USBDRV.VXD` `90F3214E`. The 2 GB card may be written; **no other card without the owner's word**.
- **Painted Desktop**, published: `dist/paintdesk/`. Not left on the 5160: its own painted desktop is back.
- **86Box beds use `86box_next`** from now on. Its two commits (`d6c88a7ab`, `2bfad2283`) are local: the branch has no upstream.
- TMC-850 and ST01 driver reads faster than Microsoft's in 86Box: `docs/captures/2026-12-29_tmcx_read_speed/`. Simon could try it.

- **A stuck DOS session is open on the 5160** (20:09 on 12-29, a hidden `COMMAND.COM`): it uses all the processor and stops a normal
  restart. `DOSEND` could not end it. Restart at the machine before any measurement, then settle.
- `vm_mach32b` and `vm_5160_now` were stopped, not shut down: ScanDisk at their next start.

## 1. With the owner

- Painted Desktop on the 5160's monitor. Next step if liked: our Mach8 driver takes the pattern, colours and text from it, so lettering needs no bitmap.
- Put the 256 GB card in, for Explorer's wait. Read only.

## 2. What Explorer waits for

`build.ps1 -Trace` logs each request with its time and the part spent in the BlueSCSI; `UDTEST trace` prints the last 512.
`from` is the distance back from `ud_init`: subtract it from `_ud_init` in that build's map and find the function around it.
A loaded driver stays until Windows restarts: put the trace build in `SYSTEM`, restart, open the card.
Known: the 178 names come in 0.43 s in 5 requests, so it is not the list. Suspects, not measured:

- 134 folders looked into for the "+", 16 programs opened for their icons.
- `go_to` in `usb_storage.cpp` searches the main folder from the start for each path. Keeping the last place there costs 4 bytes.

## 3. Then

- Cards: pulled during a write, locked, full, FAT; the 2 GB card checked in a PC; the repair that restarts one dock port; `LASTDRIVE`; plain DOS driver.
- Tidy `C:\WINDOWS\TEMP` on the 5160 (`FW*.BIN`, `UC*.BIN`) and `SYSTEM\USBDRB.VXD`.
- The full freeze at 13:28 on 12-29 is not explained: read the log's `SCSI:` lines if it comes back.
- The retro over the work since 12-24, with a one-page "what is new, what to try".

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

A cold start of the 5160 with a card already in the reader; whether the icons alternate grey and yellow on the monitor; the Vortex286 reply;
Simon's Winstone result (`draft_simon_2026_12_28c.md`). Older open work: `docs/next_session_2026_12_29b.md`.
