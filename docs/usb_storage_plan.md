# USB sticks and cards on the 5160: plan

Owner's design, 2026-12-27. On the 5160 since 12-29 (`stick7`, firmware file `usb_storage.cpp`): the BlueSCSI mounts every slot that holds a card,
read-only, and logs its name, size and root folder. FAT12, FAT16, FAT32 and exFAT from 16 MB to 256 GB work, in one-slot and four-slot readers;
NTFS and Linux cards are refused. 1.9 KB of RAM a mounted card. Results: [captures/2026-12-29_usb_cards](captures/2026-12-29_usb_cards/README.md).
Not tried: a plain stick, xD, Memory Stick, more than four slots (the rest are ignored), two readers at once (one is used).
Windows sees them as drives and writes to them since 12-29: [reading](captures/2026-12-29_usb_drive/README.md), [writing](captures/2026-12-29_usb_write/README.md), [package](../dist/usbcards/README.md).

## What it should be like

- Plug a USB stick or card reader into the BlueSCSI: a drive appears in My Computer under the card's own name.
- Pull it, or right-click the drive in Explorer and choose Windows' own Disconnect: the drive goes. No restart either way.
  No menu of ours (owner, 12-28: as light on Windows as possible). To prove first: the click reaches our driver, so writes are finished.
- Pulled without Disconnect (owner, 12-28): the letter goes by itself, on the state change the BlueSCSI already reports. No write is held back:
  each reaches the stick before Windows is told it is done, so only a pull during a copy loses anything, and that is one error.
- The same for every size, 512 MB or 32 GB: one route, one set of instructions, less to go wrong.

## Why a network drive

| | Network drive | Removable SCSI disk |
|---|---|---|
| Size | any; the BlueSCSI reads FAT16 and FAT32 | 2 GB a letter: the original Windows 95 has FAT16 only |
| A 32 GB card | one drive | 16 letters |
| Letter | comes and goes | fixed at start-up, there when empty |
| Pulled out | a connection is lost | Windows holds a disk that has gone |
| Plain DOS | needs a DOS network client | works with a DOS SCSI disk driver |
| Work | file server or driver | little on the Windows side |

The SCSI disk is kept only as a fallback for plain DOS.

## Plain DOS (owner: extend the DOS network driver we have, 8.3 names to keep it simple)

Our DOS side moves packets; a drive letter needs a file client on top. First to try: EtherDFS, a small DOS program that makes a folder on another
machine a drive letter through a packet driver, with the BlueSCSI as its server (from memory, not checked: size, licence, 8.3 names, protocol).
`net use` in DOS needs Microsoft's own DOS client, which is larger. mTCP NetDrive already works on the 5160 but serves disk images, not a card's files.

## Route: our own small driver (owner, 2026-12-29)

Route 2 below: a network-drive driver of ours that passes file requests to the BlueSCSI over SCSI. No TCP/IP or Windows network client needed, so it
works for someone with only a BlueSCSI. The comparison that led here:

Research: [usb_storage_research_2026_12_28.md](usb_storage_research_2026_12_28.md). No small server for Windows 95's client was found; two MIT
Windows 9x drivers that pass file requests to a host were (NP2kai hostdrv9x, MiSTerFS MFSLFN), which favours route 2.

1. A small file server on the BlueSCSI for Windows 95's own network client (`net use`): no driver of ours, but the client's memory on the 5160
   and the server's on the Pico. Check whether the client is installed and what it costs.
2. Our own small driver (IFS network redirector) talking to the BlueSCSI over SCSI: less protocol, more to write.

Then the letter: who connects and disconnects it when the card changes. The tray already hears of changes without polling.

## Known limits to check

- Free space above 2 GB is probably shown wrongly by Windows 95. ScanDisk and other disk tools do not work on a network drive.
- A card pulled during a write loses that write: Eject must flush first.
- Long file names and dates across the two file systems.

## Hot plug is a test for every USB device

Found by the owner pulling the dock out while Windows ran: a shutdown first would have hidden the fault
([captures/2026-12-27_dock_tests](captures/2026-12-27_dock_tests/README.md)). For each device: plug in while running, pull out idle, pull out while
in use, plug back in several times, start with it in and without it. The owner has several devices to try.

## Drive letters (owner, 2026-12-29)

- Room for three cards. The 5160 has `LASTDRIVE=P` with A: to M: in use, so N:, O: and P: are free. DOS reads the setting only at start-up; 88 bytes a letter.
- The driver takes the first free letter. None free: the tray says so once and offers to raise `LASTDRIVE` by three (backup of `CONFIG.SYS` first) and restart.
- Buffers on the BlueSCSI for each card only while it is in.
- Lock slider on SD cards (owner): the reader reports it (MODE SENSE, write-protect bit), the card does not enforce it. Ask at every insertion; a locked card stays read-only when writing is added. Test which of the owner's readers report it.

## First test driver (bed, 2026-12-29)

`drivers/usbdrive`: a pretend card, answers from a table. In the bed: C through gcc with the DDK's MASM and LINK loads; `IFSMgr_RegisterNet` accepts it, the drive appears while Windows runs (`IFSMgr_UseAdd`), listing, copying and running a program work, a long-named file reads back byte for byte. A letter above `LASTDRIVE` gives error 15, a used one 85. Error 19 (write protected) makes a DOS session stop, so refuse writes with 5 (access denied).

## State (2026-12-29)

- Works on the 5160, read-only: [results and pictures](captures/2026-12-29_usb_drive/README.md).
- Readers: up to three at once, one code path and one read-ahead buffer. Four card slots; letters limit it to three with `LASTDRIVE=P`.
- Listing: names pass about 36 at a time (2 KB). A cap would hide files: Explorer asks until the end before it is done.
- Order from here: Explorer speed, plain DOS, writing.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 USB sticks and card readers on the BlueSCSI (owner, 12-27)** - one route for every size: a network drive named after the card, letter comes and goes with it, Eject in the tray. The BlueSCSI does FAT16 and FAT32, so a 32 GB card is one drive. 12-29: three cards in two readers, a 256 GB exFAT one among them, get letters by themselves; read-only; tray ejects one or a whole reader (docs/captures/2026-12-29_usb_drive/). Next: Explorer speed on big folders, a card pulled in use, offer to raise LASTDRIVE, plain DOS driver, then writing and card to card copies (owner), on cards the owner names as empty. -> docs/usb_storage_plan.md
