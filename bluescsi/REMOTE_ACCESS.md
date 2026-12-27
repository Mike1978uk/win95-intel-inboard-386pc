# Reaching the BlueSCSI SD card from the host PC (issue #50)

Planning document from 2026-12-03; firmware update from the 5160 since built and in use. Current state: [BlueSCSI page](../features/bluescsi.md). No BlueSCSI source was read this session; the
Toolbox facts come from the project's developer wiki and need checking against
`BlueSCSI_Toolbox.cpp` before code depends on them.

## Answer

Run the existing DOS Toolbox client (escsitoolbox) on the 5160. It already lists, gets and puts
files and can switch the working directory, which probably reaches `/` (log, ini). Nothing
reaches the host over the network without new firmware. Large images are not practical over the
T130B whichever path is used.

## 1. PicoMEM (v1, v2)

- WiFi is used for an NE2000 card only (Pico W; `wifi.txt` = SSID line, password line;
  `ne2000.com`, `pm2000`). Source: https://github.com/FreddyVRetro/ISA-PicoMEM
- Disk images are `.img` files on the PicoMEM's own SD (2 floppies, 4 disks, up to 4 GB). Not
  fetched from a PC over WiFi. Same source.
- "PMDFS" maps the SD and one USB stick as a network-redirector drive, derived from Mateusz
  Viste's EtherDFS (https://mateusz.fr/etherdfs/). It runs on the PicoMEM's own firmware, in
  the PC, over the ISA bus, not over WiFi. Source: https://github.com/FreddyVRetro/ISA-PicoMEM/wiki/PicoMEM-Drivers
- The wiki lists "Web Interface (Not available)": https://github.com/FreddyVRetro/ISA-PicoMEM/wiki
- Carries over: nothing as a file-access path. The NE2000-over-WiFi idea is the same as
  BlueSCSI's DaynaPORT. A web UI would be new code on either board.
- Did NOT contain: any PC-side image server, FTP, HTTP, or SD-over-WiFi transfer. The wiki
  index and the Drivers page do not say how PMDFS carries its traffic; I did not read the
  firmware. VOGONS threads were seen only as search snippets (user reports, not read in full).

## 2. BlueSCSI Toolbox

Source: https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Toolbox-Developer-Docs ; user page
https://github.com/BlueSCSI/BlueSCSI-v2/wiki/Toolbox

Vendor opcodes, all 10-byte CDBs:

| Op | Function |
|---|---|
| D0 / D2 | LIST_FILES / COUNT_FILES (40-byte entries: index, type, 33-char name, 40-bit size; names cut at 32) |
| D1 | GET_FILE: index, 4096-byte block offset (32-bit), block count (1 byte, ~1 MB per command) |
| D3 / D4 / D5 | SEND_FILE_PREP (name as data) / SEND_FILE_10 (512-byte blocks, up to 255 per command) / SEND_FILE_END |
| D6 | TOGGLE_DEBUG (debug logging on/off; slows the board) |
| D7 / D8 / DA | LIST_CDS / SET_NEXT_CD / COUNT_CDS (images in folder `CD<id>`, up to 100) |
| D9 | METADATA: 0 list devices, 1 capabilities, 2 SET_WORKING_DIR (path up to 64 bytes), 3 GET_WORKING_DIR |
| 1C | WiFi scan/join (used for the DaynaPORT network) |

- Directory: `ToolBoxSharedDir` in `bluescsi.ini`, default `/shared`. SET_WORKING_DIR can
  override it, the wiki's example is `/`, until reboot. So log and ini are reachable if the
  override works as documented; unverified. Needs firmware v2023.10.12 or later (ours is
  2026.08.18-dev); the working-directory command is a capability flag, check it.
- Clients (wiki): classic Mac (official), Amiga, Atari (WiFi), Linux/IRIX `bstoolbox`
  (SonnyJim), FM Towns, BeOS, Apple IIgs, DOS `escsitoolbox` (nielsmh), emulators.
  No native Windows client; the wiki says Win95 and NT4 and later need no extra driver, and
  EZ-SCSI 5 plus a DOS prompt is the route for Win 3.x.
- DOS client: https://github.com/nielsmh/escsitoolbox - `SCSITB.EXE`, C/C++, Open Watcom,
  GPL v3, needs an ASPI driver (or Win9x's built-in ASPI in a DOS box). Works: info (finds
  devices as host:target:lun), list/change CD images, list/download/upload files in the shared
  directory, debug toggle. The page calls it "partially functional", does not check a target
  supports Toolbox, and states no size. DOS tools need firmware v2024.05.21 or later.
- Our own client: `tools/daynaprobe/daynaprb.c` (348 lines) already sends raw ASPI
  commands through WNASPI32 to the T130B adapter. A new Win32 console tool for D0/D1/D9 is a
  small job, roughly 200-300 lines on that skeleton, if escsitoolbox will not run. Estimate,
  not measured.
- Did NOT contain: the developer docs name no log-file command (only the debug toggle), say
  nothing on path traversal, give no maximum file size, and the LIST_FILES 100-entry sentence
  is cut off in the fetched text. The Toolbox page names no Windows client. I found no Linux or
  modern Windows host client that talks Toolbox over a PC's own SCSI; irrelevant here since
  the host has no SCSI.

## 3. WiFi and network features beyond DaynaPORT

- BlueSCSI: the 0x1C WiFi command exists for scan/join. A forum thread asks about WiFi
  features and file upload: https://tinkerdifferent.com/threads/bluescsi-v2-plans-to-implement-wifi-features-on-pico-w.2389/post-20653
  (seen as a search result only, not read). Found no web UI, FTP or HTTP in mainline or
  forks (search only; I did not read the repo tree or any fork).
- ZuluSCSI: no official web, FTP or WiFi file access found. VOGONS snippet on ZuluIDE says
  FTP via a Pico W add-on would be limited by a ~50 KB/s I2C link and users want it:
  https://www.vogons.org/viewtopic.php?p=1407854 (snippet only; ZuluSCSI docs not read).
  `scuzEMU` is a Toolbox-compatible host utility for ZuluSCSI: https://68kmla.org/bb/goto/post?id=536329
- Did NOT find: "ZuluSCSI Blaster" at all.
- Related, not read: https://github.com/czietz/picowifi/ (ISA/PicoMEM-adjacent WiFi project).

## 4. Options

| Path | Effort | Risk |
|---|---|---|
| (a) escsitoolbox on the 5160 via the V9x agent: pull `log`/`ini`, push small files, host gets them through the agent | 1-2 h: build or fetch SCSITB.EXE, run `info`, `list` with working dir `/`, one GET. Needs ASPI in a DOS box on Win95 (T130B ASPI exists for our probe; DOS-box ASPI untested) | None to firmware. Throughput about 175 KB/s at the T130B's 5.7 us/byte byte I/O (REPORT's measured I/O cost), so MB-size files only. Hosted LUN 0 must still be Toolbox-capable |
| (b) firmware: HTTP or TFTP server on the Pico 2 W over the SD | Several hundred lines (lwIP httpd/tftp is in the SDK; FatFs glue, list, read, write, ini reload). 3-5 days with the SD arbitration question | Real: the SD is shared with the SCSI data path, and BlueSCSI cannot disconnect (REPORT finding 2), so network service steals SD time from the bus. Needs the Pico's second core or idle-only service. Not upstreamable without discussion |
| (c) copy through the host: Pico's USB port presents the SD to the PC (BlueSCSI "SD over USB") | Zero code if the board allows it while the 5160 is powered | Likely disables SCSI during use; check the docs. Not verified |

Recommendation: (a) first, to prove log and ini reads; it needs no firmware. If MB-size
transfer from the host is wanted without touching the 5160, do (b) as TFTP read-only for
`log` and ini, idle-only. (c) is unverified.

## Measured on the 5160 (12-03): Toolbox over Win32 ASPI, and a write-length fault

`tools/tbget/TBGET.EXE` (Watcom, WNASPI32) lists, gets and puts files in the shared folder (`ToolBoxSharedDir = /`),
with the board fitted: COUNT/LIST/GET/SEND all complete. SCSITB from an MS-DOS Prompt finds no device. In LEAN the
LS-120 miniport does not start, so the T130B is ASPI adapter 1 (2 under FULL).

**Writes whose length is not a multiple of 128 lose their tail.** A 1,300-byte file put as 512 + 512 + 276 and read
back: bytes 0-1279 right, 1280-1299 equal to bytes 1152-1171, i.e. the last 20 bytes of the 276-byte data-out phase
were taken from 128 bytes earlier. Reads are not affected: the 280-byte LIST_FILES reply (256 + 24) carried the last
entry's size field (bytes 276-279) intact. Below the Toolbox: T130.MPD or Win95's ASPI layer, data-out only, not yet
told apart. Consequence for DaynaPORT: WRITE 0Ah of an arbitrary-length frame would send a corrupt tail; the NDIS
driver must pad data-out to a multiple of 128 (or the fault be fixed). Files put for staging (`bluescsi.ini`) are
padded with blank lines to a multiple of 128.

**A data-out shorter than 128 bytes can wedge the adapter (12-03, boot 586).** TBGET `-put` sends SEND_FILE_PREP
with a 33-byte data-out; the BlueSCSI log shows DATA_OUT, then `scsi_accel_rp2040_finishRead timeout` 5 s later
with 33 of 33 bytes unfilled (filename `''`), CHECK_CONDITION, BUS_FREE - and no SELECTION after it: every later
command (COUNT_FILES) failed on the host with SRB status 00 and never reached the target. So the fault is on the
host side (T130.MPD or ASPI), and a short write can stop the adapter until restart, not only corrupt a tail.
Every DaynaPORT write must be padded to a multiple of 128 (`DAYNAPRB` pads its ARP frame to 128 bytes).

**Both faults were T130.MPD; T130X.MPD has neither (12-03, boot 590, #61).** Through `T130X.MPD`, TBGET lists the
folder (280-byte reply), gets `log.txt` (12,703 bytes, clean text to the last line), and puts then reads back a
1,300-byte and a 33-byte file byte-exact; the adapter answers after both short writes. Padding data-out to 128 is no
longer needed for correctness. Test files `x1300.bin`, `x33.bin` left in the shared folder.

## Firmware update from the 5160 (12-04, #50)

Put the image on the SD root under a name the bootloader takes (`BlueSCSI_Pico_2_DaynaPORT*.bin`, the Toolbox
allows 32 characters), then restart the board: `TBGET 1 5 -put C:\FW.BIN BlueSCSI_Pico_2_DaynaPORT_o.bin`,
read it back and compare (`TBGET 1 5 <index> C:\FWBACK.BIN`, `FC /B`), then `TBGET 1 5 -reboot` (firmware
`0003` and later; earlier builds need a power cycle). The bootloader deletes the file after a good flash;
`log.txt` shows "Firmware update successful!". A 699 KB image takes 109 s to put and 87 s to read back.
BOOTSEL over USB stays the recovery path. Captures: `docs/captures/2026-12-04_blk_firmware_card/`.
