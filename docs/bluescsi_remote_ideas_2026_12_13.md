# BlueSCSI as the 5160's remote hand: ideas in order (owner, 2026-12-13)

For #50. The owner's list from 12-13, ordered so each step builds the next. Rule as before: the Pico does
the work, the 5160 issues whole-block commands. Budget to watch throughout: the Pico 2 W's 520 KB RAM
already holds the DaynaPORT queues, the proxy and (when built in) TLS; each piece states its RAM cost.

## Order

0. **Dock devices to DOS and Windows first** - LPT2, COM2 (`docs/dock_ports_dos_and_com2_plan.md`), then the
   PA075's PS/2 keyboard and mouse, then sound. Already on the work list.

1. **The Pico's own web page (no 5160 needed)** - grows from "management over its own network address":
   status, log, restart; **firmware upload and flash from the PC's browser** (A/B slot on the RP2350, old
   image kept on failure); **disk-image upload and swap** for the virtual CD and floppy (the LUN reports "no
   medium" while it changes, so no reboot). Works while the 5160 is hung. Everything later reuses this page.
   A tray "flash from a local file" on the 5160 is the same upload issued over SCSI (`TBGET` already sends
   files to the board).

1b. **Files to and from the old machine (owner, 12-13: "the bigger issue is files to and from")** - ahead of the
   remote view. Windows 95 cannot use modern SMB shares, so:
   - the BlueSCSI's own disk reachable from the network (Pico page or share): read-only while the 5160 has it
     mounted, writable while ejected;
   - a network LUN: the Pico serves a LUN from an image on the PC, so DOS and Windows 95 see a plain SCSI disk
     with no new driver;
   - DOS: mTCP NetDrive (https://www.bttr-software.de/forum/forum_entry.php?id=20910) mounts PC-side images over
     UDP; one-way, no Windows 95 client. Ask Mike Brutman (via the owner) whether its protocol is documented;
   - archival: raw sector images of SCSI media (MO, Zip, Jaz, the owner's other drives) read through the 5160's
     T130B and streamed to the PC; also check upstream BlueSCSI initiator mode (may not share a bus with the T130B).
     Complements flux tools (Greaseweazle, KryoFlux, FluxEngine), which read floppies below the controller and
     cannot read SCSI media whose controller is in the drive. Prior-art search (e.g. ddrescue on a Linux SCSI box)
     before any public claim; proof = one MO and one Zip image mounted on the PC.
2. **A light 5160 agent over SCSI** - a small Windows service (and DOS TSR) that takes typed records from
   the Pico: run a command and return its output, shut down or restart from whatever is on screen,
   inject keys and mouse moves (Windows: VKD/VMD; DOS: the BIOS keyboard buffer), replay a macro. The
   heavy half - TCP/IP, the protocol, compression - moves to the Pico; the 5160 keeps no Winsock socket
   and nothing polls once the doorbell bit (COM2 plan, step 3) exists. Measure first: the V9x agent takes up
   to half the CPU in 3D work (memory `project-agent-takes-d3d-time`); this item is done when that cost is
   measured lower. The ISA bus is still the one path: one status read per batch, as in graphics.

3. **Phone as keyboard, mouse and gamepad** - a page on the Pico (step 1) with a text box (the phone's own
   keyboard), a touch pad and buttons; no app, no install. Feeds step 2's injection. Bluetooth gamepad
   later (Bluetooth item). Gamepad as joystick needs a VJOYD mini-driver on Windows.

4. **LRDP, lightweight remote desktop protocol (owner, 12-13)** - structure first: one record per window (title,
   position, state, ~1 KB a desktop), sent only on change (window create/close/activate notifications); menus and
   controls on request; clicks sent as "press this control", typing into the focused field; raw click at a
   position only as a fallback. Self-drawn windows (games, video) show as a labelled box. A real view on request:
   the 5160 run-length codes native pixels from the RAM frame (X53: the 16 bpp screen is already in RAM) and sends
   them over SCSI to the Pico, which makes the JPEG/PNG - never JPEG on the 5160. Then pixels - a screenshot to the Pico, then a slow-refresh view on the
   phone/PC page with step 3's input. Cost is the 5160 reading its screen back (800x600 at 16 bpp takes 16 s
   today, X53); serve it from the driver's RAM frame and send only dirty rectangles (the driver already
   knows them, memory `project-describe-dont-scan`). Short video: at a few frames a minute only.

5. **Network storage** - the Pico fetches a CD or floppy image from a LAN share or URL to its SD card and
   swaps it in (step 1's swap). Streaming an image on demand (HTTP range reads) is possible for read-only
   CD images later. The 5160's live disk is never shared to the network while mounted (two writers to one
   FAT); read-only export of an unmounted image is fine.

6. **Parallel devices (Zip, LS-120, webcam) through the Pico** - check first: the ACP45EUZ's parallel chip
   (PL2305) is USB printer class and cannot do EPP or nibble register access, so these devices cannot run
   behind it. Routes: the PA075's parallel chip if its descriptors show a vendor mode with register access;
   a USB-parallel adapter that has one; or the USB version of the device (USB Zip, USB LS-120) as a
   removable LUN, which needs only USB storage. Mode chosen from the Control Panel item.

7. **USB video capture and webcam** - blocked on isochronous USB on the RP2350 (work list, webcam item).

## Not on the list, and why

- A full RDP server: the 5160 cannot encode it; step 4 is the light version.

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 Light 5160 agent over SCSI; phone as keyboard, mouse and gamepad (owner, 12-13)** - the Pico carries TCP and the protocol; a small 5160 service/TSR takes typed records: command prompt, shutdown/restart from any screen, key/mouse injection, macros. Done when the agent's CPU cost is measured below the V9x agent's. Phone as keyboard, mouse and gamepad: a page on the Pico, no app; feeds the injection. After the doorbell bit. -> docs/bluescsi_remote_ideas_2026_12_13.md
- **#50 Files to and from the 5160 over the network (owner, 12-13)** - BlueSCSI disk reachable from the network, a network LUN from a PC image, mTCP NetDrive under DOS, raw images of SCSI media for archiving. NetDrive works on the card 12-13 over the DaynaPORT (DOSNET, `DPL.COM` 0x61): a file each way, md5 equal (docs/captures/2026-12-13_netdrive_card/); next: timing, then the network LUN. Disk images from the network (owner, 12-13): the Pico fetches a CD/floppy image from a LAN share or URL and swaps it in; streaming CD images later. -> docs/bluescsi_remote_ideas_2026_12_13.md
