# Cards for the USB storage test, checked on a PC, 2026-12-29

The owner's cards, labelled 1 to 9, for [USB sticks and cards on the 5160](../../usb_storage_plan.md). Read only, with
`tools/bluescsi/usb_survey.ps1` (what is there) and `usb_check.ps1` (1 MB blocks spread over the card; it cannot find a card that lies about its size).

| Card | Size | Format | Sampled | Verdict | What it tests |
|---|---|---|---|---|---|
| 1 (CF) | 2 GB | FAT16, 32 KB clusters, no name | 503 MB | good | the plain case |
| 2 | 1 GB | FAT32, "1GB" | 431 MB | good | FAT32, a name, long file names |
| 3 | 16 MB | FAT12, "MS-DOS_5" | all | good | FAT12: `stick1` was built without it |
| 4 | 2 GB | exFAT, "BLUESCSI" | 399 MB | good | exFAT name: `stick1` shows none |
| 5 | 4 GB | FAT16, 64 KB clusters, "HP200LX" | 386 MB | good | Windows 95 cannot read this as a disk; as a network drive it should |
| 6 | 32 GB | Linux installer, GPT | 192 MB of the first 3.3 GB | good | refused with one message |
| 7 | 32 GB | NTFS, GPT, second small FAT partition | 224 MB, one read took 1 s | usable | refused with one message |
| 8 | 256 GB | exFAT, 256 KB clusters, one 230 GB file | 231 MB | good | a file over 4 GB: listed, not opened |
| 9 | 256 GB | exFAT, 44,126 files in 4,580 folders | 225 MB | good | 1,098 entries in a folder, a 109-character name, a 276-character path, 16 names outside ASCII |

| 10 | 16 GB | FAT32, 8 KB clusters, "GIGABYTE" | 297 MB | good | a larger card in FAT32 |
| 11 (MMC) | 32 MB | FAT16, "MS-DOS_6" | all | good | MMC |
| 12 (CF) | 64 MB | FAT16, no name | all | good | a second slot in use |
| 13 (SmartMedia) | 128 MB | FAT16, no partition table | 65 MB | good | a volume that starts at sector 0 |

Another card gave a read error in a 210 MB sample and was put aside.

**Readers:** A is a one-slot CF reader (`3207:0300`). Every SD reader has the same chip and the same serial number (`14CD:1212`, `121220160204`),
so a serial number does not tell readers apart. E is a four-slot reader (`058F:6362`: SD, CF, SmartMedia, Memory Stick), each slot its own unit.

## On the 5160, in the dock

| Build | Test | Result |
|---|---|---|
| `stick3` | reader A empty, card 1 in, card 1 out | each step logged |
| `stick3` | cards 2 to 10, each plugged in with its reader | formats and names right; 6 and 7 refused; card 5 not seen because its reader caught on the dock, read on the second try |
| `stick3` | card 5 in: network, disk, sound | 94-97 / 124 KB/s, 108 / 155 KB/s, 12.7 commands/s, 0 failed packets: as without a card |
| `stick3` | reader E with cards 11, 12, 13, sound playing | slot 2: a read never ended, the hub stopped answering, the dock was reset; sound lost |
| `stick6` | the same | read cancelled and the reader reset, but the reader stayed silent; sound broke up, came back, dock not reset |
| `stick7` | the same, twice, the whole reader pulled between | all three cards read; the first pause met the tune's own restart, the second had no gap |

One card pulled out of reader E and put back (`stick7`, sound playing): only its slot went and came back, no break in the sound.

**Why card 13 hung the reader:** SdFat was told to try partition 1 first. Sector 0 of this card is the volume's own first sector, so its code was taken for
a partition table and a sector was asked for with no check against the card's size. That sector was not logged: the cause is read from the source, and
`stick7`, which looks at sector 0 first and refuses any sector past the end, reads the card. A reader that hangs still disturbs sound.

## What it changed

- TinyUSB 0.21 asks the first slot "ready?" without end and never looks at the others, so an empty reader would hold up the devices enumerated after it.
  Now a reader is accepted at once and our code asks one slot every half second; only a slot with a card is reported.
- FAT12 switched on; exFAT names read.
- For the drive itself: listings in batches, short names for DOS, files over 4 GB listed but not opened, free space worked out only when asked,
  one message for a format that is not supported.
