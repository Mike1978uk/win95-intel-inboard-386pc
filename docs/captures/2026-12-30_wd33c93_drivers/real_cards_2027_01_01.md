# WD33C93 DOS driver on real cards (2027-01-01)

Vortex286, [VOGONS reply 123](https://www.vogons.org/viewtopic.php?t=112093&start=120), `WD33ASPI.SYS` version 1 and `WD33TEST`.

| Card | Result | Read, normal / waiting / write, KB/s |
|---|---|---|
| WDATXT-FASST, DMA 3 | works | 221 / 213 / 218 |
| WDATXT-FASST, a byte at a time | works | 216 / 216 / 237 |
| WDATXT-FASST, fast blocks | works | 217 / 217 / 220 |
| WDATXT-FASST with `SSTBIO.SYS` loaded too | DOS stops: "Bad or missing command interpreter" | - |
| CEI 3Plus | found at 320h, 330h and 340h; every command to a drive fails | - |

His PC, his drives and the 3Plus's IRQ are not stated.

## 3Plus: the cause is the BlueSCSI's SCSI-2 setting (Vortex286, 2027-01-02)

[Reply 126](https://www.vogons.org/viewtopic.php?t=112093&start=120): the drive is a BlueSCSI v2. With `EnableSCSI2=0` in its `bluescsi.ini` both versions of our driver work:

| Driver | `EnableSCSI2` | Result | Read, normal / waiting / write, KB/s |
|---|---|---|---|
| version 1 | 0 | works | 943 / 944 / 836 |
| version 3 | 0 | works; write with too little data: next block kept | 966 / 836 / 757 |
| version 3 | 1 | `nothing (14)  chip 1A at 46` | - |

- The card's own BIOS finds no drive either with `EnableSCSI2=1`, so it is not our driver alone. `PhaseChangeDelay` 5, 10 and 15 did not help the BIOS.
- **Version 1 works, so the drive does heed ATN.** The cause proposed below was wrong for this card; the version 2 change stays, as other drives may need it.
- `1A at 46`: after the data, the chip says the drive is in the command phase, where it should be in status or message.
- BlueSCSI [knows of trouble with these chips](https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Compatibility#a-note-on-the-amwd-33c93-ab-scsi-chips), and advises a 15 us `PhaseChangeDelay` instead of
  `EnableSCSI2=0`. But in its source (read 01-02) `EnableSCSI2=0` also brings a 100 us pause at each phase change, 400 us before data and 1 ms at selection.
  The pause at the phase change turned out to be the one that matters, below.

### The pause is what helps ([reply 128](https://www.vogons.org/viewtopic.php?t=112093&start=120), 2027-01-02)

Driver version 3, `EnableSCSI2=1`:

| `PhaseChangeDelay`, us | Result | Read, normal / waiting / write, KB/s |
|---|---|---|
| 25 | the card's BIOS crashes while it looks for drives | - |
| 26 | works, but the short-write test is followed by a failed read, `chip 1A at 46` | 1044 / 1022 / 959 |
| 27 | works, the lowest value that does | 1052 / 1017 / 959 |

- Faster than `EnableSCSI2=0` (966 / 836 / 757), so this is the setting we now give: 30, a little above his lowest. 30 itself was not run.
- He says the WDATXT-FASST does not need it (his runs of 01-01 had `EnableSCSI2=1`) and the WD7000 does.
- **Open:** he also says the 3Plus's BIOS is not affected, yet it failed at 5, 10, 15 and 25. That fits only if it works with no delay set. If so, our driver does something the BIOS does not.

## First reading, before that (01-01): "nothing (14)" with a drive, "nothing (11)" without

- 11 is a clean selection timeout: the chip, the card's interrupt and our way of watching it work.
- 14 is our "phase error": the chip stopped with a status we do not handle, or the drive asked for the command when we thought it was sent. The code itself is not shown.
- **Not proven, best candidate:** the drive does not answer our attention signal with a message phase, and goes straight to the command. The card's BIOS always selects
  without attention (chip command 09h), and so does the OS/2 driver's first scan; ours always uses it (08h). But the OS/2 driver also uses 08h for later commands.
- Other differences from both: the OS/2 driver sets chip register 1 to 4Ch, the BIOS and ours to 48h; the BIOS sets register 11h to 60h, ours to 20h.
- `WD33X.MPD` starts commands the same way, so expect it to fail too.
- 86Box passes the same driver, so the model is kinder than the card, or his drive is stricter than 86Box's.

Repeated in 86Box and fixed in version 2 the same day: [record](../2027-01-01_wd33c93_no_attention/README.md). Left: a run on his card.

## `SSTBIO.SYS`

Repeated in 86Box with version 3.35. Likely cause, not proven: both drive one chip. Ours writes 0 to the card's control register, which can only be written, so the setting `SSTBIO.SYS` left there
(interrupt, DMA) is lost and cannot be put back.

## 3Plus switches, as he found them (1 = towards the numbers)

| SW 1-2 | Port | SW 3-4 | IRQ | Reads at +4 |
|---|---|---|---|---|
| 01 | 330h | 11 | 5 | 9Ch |
| 10 | 340h | 01 | 10 | 9Dh |
| 11 | 320h | 10 | 11 | 9Eh |
| 00 | he says 300h | 00 | 15 | 9Fh |

The IRQ codes match ours. For 00 we keep 350h: BIOS 3.11 looks at 320h, 330h and 340h only and gives the "address conflict" message when it finds no card there,
and CE-Infosys's OS/2 disk has a profile for 350h. One run with `/A:350` would settle it.

SW 5-8, BIOS address: 1000 CC00, 0100 D400, 0101 C800, 0010 D800, 0000 DC00; 1100 and 0001 do not start (video or EMS there).

## The 3Plus BIOS needs no `PhaseChangeDelay`, our driver does (2027-01-02)

[Vortex286, reply 130](https://www.vogons.org/viewtopic.php?t=112093&start=120): the BIOS works with `EnableSCSI2=1` and no such line, which in the BlueSCSI source means a delay of 0. Our driver then stops with
chip status 1Ah at phase 46h. Read from BIOS 3.11, two differences; which one matters is not known, and 86Box does not show the fault:

- **When the chip stops early** (status 48h, 49h or 4Bh), the BIOS sets register 10h to 45h and the count to 0, and issues 08h again: the chip collects the status and the closing message itself (BIOS 156Eh).
  Ours does that only for 48h and 49h; at 4Bh it fetches each byte with a command of its own, and 1Ah comes from such a command.
- **Register 11h:** 60h in the BIOS, 20h in ours, so the BIOS allows more time per byte.

Next: a test driver that does both as the BIOS does, checked in 86Box on all three cards.
