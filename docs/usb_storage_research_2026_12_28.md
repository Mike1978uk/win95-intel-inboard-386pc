# USB storage through the BlueSCSI: research (2026-12-28)

Reading only: nothing built, nothing run, no machine touched. Plan: [usb_storage_plan.md](usb_storage_plan.md).
"Estimate" and "inference" mean no source states it.

## Comparison

| | A. Windows 95's own client + SMB1 server on the Pico | B. Own redirector VxD over SCSI | C. DOS: EtherDFS + server on the Pico |
|---|---|---|---|
| 5160 memory | No published figure. Redirector and NetBIOS files about 298 KB on disk (file size is not resident size), plus its cache use. Needs TCP/IP loaded | Small: the nearest open example is a 7,906-byte VxD. No TCP/IP needed | 8 KB (author), plus packet driver about 4 KB and ASPI driver about 3 KB |
| Pico memory | SMB server, one TCP connection, buffers: 10-20 KB (estimate). lwIP already linked | Request buffer and open-file table: a few KB (estimate) | Open-file table and one frame: a few KB (estimate) |
| Both A-C also need | USB storage driver about 1-2 KB, plus about 2 KB per mounted volume (estimate from source) | same | same |
| Work | Write an SMB1 server (nothing usable found to copy). Program that maps and unmaps the letter | Write the VxD (about 25 entry points, two MIT examples) and the Pico side | Port an MIT server; the frames already pass through our firmware |
| Risk | Win95 dialect behaviour, name resolution, behaviour on removal | A ring-0 bug takes Windows down. SCSI from inside a file system driver is untried here | DOS internals; needs a packet driver, so conflicts with the Windows network driver |
| Limits | 2 GB shown at most on retail 95; long names work | 2 GB shown at most; long names work | 8.3 names; 2 GB shown; DOS 5.0 or later; one LAN segment |
| Needs our network link | yes (DaynaPORT, TCP/IP) | no | yes (packet driver), not TCP/IP |

Shared by all: the Pico reads FAT16/32/exFAT, so volume size does not matter to the 5160 beyond the free-space display.

## 1. Windows 95's own client

The client is not installed on the 5160 ([next_session_2026_09_29c.md](next_session_2026_09_29c.md)).

**Files.** Sizes read from the local Windows 95 cabinets dated 1996-08-24 (OSR2, not retail or 95a), in bytes:
`vredir.vxd` 156,749; `vnbt.386` 95,481; `vnetbios.vxd` 27,221; `vnetsup.vxd` 19,129; `msnp32.dll` 67,584;
`msnet32.dll` 60,416; `mpr.dll` 40,448. TCP/IP: `vip.386` 62,614; `vtcp.386` 47,377; `vdhcp.386` 27,973; `vtdi.386` 5,687.
NetBEUI (45,752) is not needed with TCP/IP, and lwIP has none.
- [Client architecture](https://techshelps.github.io/MSDN/DNWIN95/HTML/S72D8.HTM): VREDIR is the SMB redirector,
  protected mode, no conventional memory. Gives no extended-memory figure; none found elsewhere.

**Dialects.** A [1997 Samba log](https://lists.samba.org/archive/samba/1997-July/003212.html) shows Win95 offering
`PC NETWORK PROGRAM 1.0`, `MICROSOFT NETWORKS 3.0`, `DOS LM1.2X002`, `DOS LANMAN2.1`, `Windows for Workgroups 3.1a`,
`NT LM 0.12`; the server picked the last. The server chooses, so a small server may pick an older one. The log does not
name the Win95 release, or say which features are lost with an older dialect.
Strings explained: [MS-CIFS versioning](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-cifs/80850595-e301-4464-9745-58e4945eb99b)
(says nothing about Win95).

**Transport and names.** NetBIOS over TCP, port 139 ([RFC 1002](https://www.rfc-editor.org/rfc/rfc1002)); names by
broadcast, WINS or LMHOSTS. Inference: a server inside the card is best named in LMHOSTS. The RFC says nothing about Win95.

**Passwords.** Retail and 95a send plain text if the server asks. The update Vrdrupd stops that
([Q165403](https://jeffpar.github.io/kbarchive/kb/165/Q165403/)); `EnablePlainTextPassword=1` under `VxD\VNETSUP`
restores it ([Samba Win95.txt](https://sources.debian.org/src/samba/2.0.7-5/docs/textdocs/Win95.txt)). A share with no
password avoids the question (inference). Neither source covers share-level servers.

**Free space.** The first release shows at most 2 GB free, and 0 used, for a larger network drive
([Win95 troubleshooting](https://techshelps.github.io/MSDN/DNWIN95/HTML/S656B.HTM)). It says nothing about total
size, or about files over 2 GB.

**Long names.** Carried by the LANMAN 2 and later directory calls (`TRANS2`,
[MS-CIFS](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-cifs/80850595-e301-4464-9745-58e4945eb99b),
inference for Win95). Which information level Win95 asks for, and the code page on the wire, were not found.

**Letter from a program.** `WNetAddConnection2` and `WNetCancelConnection2`
([reference](https://learn.microsoft.com/en-us/windows/win32/api/winnetwk/nf-winnetwk-wnetaddconnection2a)); on 95 the
user name and password arguments must be NULL or empty. `net use X: \\name\share` and `/delete` do the same by hand.
The page allows an IP address in the path but lists only later Windows as supported: do not rely on it for 95.

**Server vanishes.** Nothing found for Win95. Inference: here the server is the card itself and stays; only the volume
goes, so it can answer "not ready" or drop the share, and the tray can cancel the letter. What Explorer then does is unmeasured.

**The link.** Our proxy already takes frames from the 5160 for the private address 172.31.86.1
(`C:\bs\src\src\proxy\proxy_lwip.h`), so the server can live there without using the LAN.
It needs TCP/IP bound to the DaynaPORT, so a BlueSCSI-only user installs our network driver too.

## 2. SMB1 server for a microcontroller

No usable one found.

| Candidate | Licence | Note |
|---|---|---|
| [layerfsd/cifssmb](https://github.com/layerfsd/cifssmb) (EBS RTSMB, SMB1 client and server, embedded) | **Proprietary**: no redistribution without consent | Cannot be used |
| [pschatzmann/TinySMB](https://github.com/pschatzmann/TinySMB) | MIT | SMB 2.0.2/2.1 only; Win95 cannot use it. No RAM figure |
| [mrWheel/smb-server](https://github.com/mrWheel/smb-server) | not checked | SMB2/3, ESP32 |
| [ksmbd](https://github.com/namjaejeon/ksmbd/blob/master/smb1pdu.c) | GPL-2.0-or-later | Linux kernel code; reference only |
| Samba | GPL-3 | Far too large; useful as the known-good server for captures |

The search was web and GitHub; it does not prove none exists.

**Smallest command set** (inference from [MS-CIFS](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-cifs/80850595-e301-4464-9745-58e4945eb99b); a capture must confirm):
- Session: NetBIOS session request; NEGOTIATE, SESSION_SETUP_ANDX, TREE_CONNECT_ANDX, TREE_DISCONNECT, LOGOFF_ANDX, ECHO.
- List: TRANS2 (FIND_FIRST2, FIND_NEXT2, QUERY_FS_INFORMATION, QUERY_PATH/FILE_INFORMATION), FIND_CLOSE2,
  QUERY_INFORMATION, QUERY_INFORMATION_DISK, CHECK_DIRECTORY.
- Read and write: OPEN_ANDX or NT_CREATE_ANDX, READ_ANDX, WRITE_ANDX, WRITE, FLUSH, CLOSE.
- Change: DELETE, RENAME, CREATE_DIRECTORY, DELETE_DIRECTORY, SET_INFORMATION, TRANS2 SET_*.
- Browsing the server in Network Neighborhood adds TRANSACTION on `\PIPE\LANMAN`; a mapped letter should not need it.

## 3. Own redirector VxD over SCSI vendor commands

**Windows 95 DDK** (local, `XT_project\Windows95_ddk`, Microsoft licence, not redistributable):
- `INC32\IFS.H`, `IFS.INC`, `IFSMGR.INC`: the whole interface. A volume table of 13 functions (15 with `WIN32_APIS`),
  read and write, 8 handle functions, find and connect. `DOCS\DESGUIDE\STORAGE.DOC` covers IFSMgr.
- `BLOCK\SAMPLES\FSD`: a **local** file system sample (`IFSMgr_RegisterMount`). No network redirector sample found.
- [IFS FAQ](https://www.digiater.nl/openvms/decus/vmslt99a/nt/ifsqlist.html): points to the PCAUSA kit, VtoolsD REGFSD
  and the books by Mitchell and Oney. All commercial or print; none fetched.

**Open-source Win9x redirectors** (both register with `IFSMgr_RegisterNet` and forward each request to another machine):

| Source | Licence | What it gives |
|---|---|---|
| [NP2kai hostdrv9x](https://github.com/AZO234/NP2kai/tree/HEAD/np2tool/hostdrv9x) | Modified BSD (its own readme; the repository is MIT) | About 800 lines of C, 7,906-byte VxD, Win95/98/Me. Forwards the raw request to the emulator, so the logic is in the host: our split, with the Pico as host. About 25 request types |
| [MiSTerFS MFSLFN](https://github.com/MiSTer-devel/ao486_MiSTer/tree/HEAD/sw/MiSTerFS/win95) | MIT | Long names, one C file, built with gcc, no Microsoft tools. Mailbox to the host. Limits stated: 2 GB shown, share locks ignored |

Neither says how much memory it uses when loaded, nor how it behaves if the other side disappears; neither talks SCSI.

**Not suitable.** [VMSMOUNT](https://github.com/eduardocasino/vmsmount) (GPL-2.0, 22,960 B resident, 8.3) and
[VBADOS VBSF](https://git.javispedro.com/cgit/vbados.git/about/) (about 17 KB, long names shortened; README states no
licence for it) are DOS redirectors, not Win9x drivers. No Win9x NFS client with source was found.

**To write:** the VxD; a request format over SCSI vendor commands; the Pico side (paths arrive as Unicode, so
conversion to the card's names); locking and share modes; removal handling. A request must complete synchronously,
so slow USB reads hold the calling program.

## 4. Plain DOS

**EtherDFS** by Mateusz Viste ([project](https://etherdfs.sourceforge.net/),
[etherdfs.txt](https://sourceforge.net/p/etherdfs/code/HEAD/tree/etherdfs/trunk/etherdfs.txt?format=raw)): MIT;
8086; MS-DOS 5.0+; 8 KB, loadable high; only needs a packet driver, can share it. No security. The text does not
mention 8.3, but DOS's redirector interface carries only 8.3 names.
Fork for DOS 3.2-3.3: [EtherDFS-3](https://github.com/CryptusDE/EtherDFS-3). Server fork that truncates long names:
[ethersrv-linux-866](https://github.com/oerg866/ethersrv-linux-866). A DOS server:
[ethersrv-dos](https://github.com/Aerotinge/ethersrv-dos).

**Protocol** (`protocol.txt` in the same tree; copy in PicoMEM): raw Ethernet, type `0xEDF5`, 60-byte header, one
request and one reply per call. Directory, open, create, close, read, write, lock, disk space, attributes, rename,
delete, find first/next, seek from end. No server announcement of removal.

**PicoMEM already has a Pico server:** [ISA-PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM) (commit 15d91a6, 2026-12-01),
`src/lib/my_etherdfs/ethersrv-pico.c` (895 lines) and `fs.c` (939 lines), over FatFs.
- Frames pass through PicoMEM's own memory and command port, not Ethernet (`pm_cmd.cpp`, `CMD_EthDFS_Send`).
- 16 open files; disk size capped just under 2 GB; reports 32 KB clusters.
- `PMDFS-outstanding-and-external-changes.md` lists data-loss bugs found and fixed (rename, move, delete, create).
  Its client is a modified EtherDFS.
- Licence: file headers are MIT (from ethersrv-linux); the repository is GPL v2 and the README gives no "or later".
  BlueSCSI is GPL-3, so start from upstream MIT ethersrv and ask before taking PicoMEM's fixes.

**Over the DaynaPORT:** EtherDFS wants an Ethernet packet driver; our `DP.COM` with the LUN option already leases and
pings on the 5160. So in principle yes: the firmware answers `0xEDF5` frames itself and sends nothing to the wire.
Not tried. EtherDFS's text says nothing about the DaynaPORT. `DP.COM` has to poll, so measure idle cost.

## 5. Pico side

**TinyUSB mass storage host** ([repository](https://github.com/hathach/tinyusb), MIT; hubs and several LUNs supported).
We build 0.21.0 with our own patches; `tusb_config.h` has 3 hubs, 8 devices, and mass storage **not** enabled.
- RAM: one record per device slot (about 100 B) plus a small endpoint buffer; with 8 slots about 1-2 KB
  (from `msc_host.c`, 0.21.0).
- All control and bulk transfers share one host endpoint on this chip (`hcd_rp2040.c`), so a stick competes with the
  dock's Ethernet, serial and printer. Our measured USB rate with TinyUSB 0.21 is about 490 KB/s each way.
- Our hub, attach, unplug and endpoint faults and patches: [dock_hubs_2026_12_14.md](dock_hubs_2026_12_14.md),
  `bluescsi/firmware/tinyusb-*.patch`.
- Reports to read: [#2064](https://github.com/hathach/tinyusb/discussions/2064) (some sticks fail, on PIO-USB, not the
  built-in port), [#4014](https://github.com/hathach/tinyusb/issues/4014) (PIO-USB),
  [#2556](https://github.com/hathach/tinyusb/issues/2556) (two devices at once). None is about mass storage behind a
  hub on RP2350; a search found no such issue, which is not proof of none.

**File system library.** SdFat is already in (MIT, [BlueSCSI fork](https://github.com/BlueSCSI/SdFat)) and reads
FAT16, FAT32 and exFAT. A second volume on a USB stick needs `USE_BLOCK_DEVICE_INTERFACE=1`, now 0
(`SdFatConfig.h`): check what that does to SD card speed. Each volume holds up to three 512-byte caches.
The other choice is [FatFs](http://elm-chan.org/fsw/ff/) (BSD-style, used by PicoMEM and PicoGUS): leaves the SD path
alone, costs a second library in flash. Flash and speed of either were not measured.

**How others do it.**
- [PicoMEM](https://github.com/FreddyVRetro/ISA-PicoMEM): FatFs over TinyUSB mass storage
  (`src/USB_Host_Driver/msc/fatfs_usb.c`, BSD-3-Clause, from Rumbledethumps), one disk at a time; 1 hub. GPL v2.
- [PicoGUS](https://github.com/polpo/picogus): TinyUSB and FatFs; credits mass storage improvements by rppicomidi and
  wbcbz7. Software GPL v2 as a collection, some files BSD/MIT. The page does not describe the improvements.
- [wbcbz7/tinyusb](https://github.com/wbcbz7/tinyusb), branch `rp2040-epx-only` (MIT): 11 commits, 2025; bulk retried at
  once after a NAK, aligned buffer copies, receive timeout. RP2040, far behind current upstream; 0.21 has its own
  endpoint switching, so read, do not merge. No speed figures given.
- [rppicomidi mass storage demo](https://github.com/rppicomidi/pico-usb-host-msc-demo): small FatFs example.

## Unknown, to measure

1. Windows 95 client's resident cost on the 5160: free RAM and boot time before and after installing it (one reboot each).
2. What retail/95a sends: capture a bed against Samba for list, copy both ways, rename, delete, long names; then with
   the server offering an older dialect.
3. Removal: Explorer and an open program when the volume goes, idle and mid-copy, for A (bed, stopping the share) and B.
4. Whether 95 connects a letter to the virtual address: LMHOSTS name, broadcast reply, or IP in the path.
5. Speed through the DaynaPORT link and through SCSI vendor commands, small files and one large file, plus idle CPU cost.
6. Whether a VxD can issue our SCSI commands from inside a file system request, with the swap file busy (route, then test).
7. Pico: RAM per mounted volume and of the SMB server (`fw_build.ps1` delta, peaks line).
8. SD card speed with `USE_BLOCK_DEVICE_INTERFACE=1`.
9. Sticks and readers behind the dock's three hubs: enumerate, pull in use, replug; dock sound and Ethernet alongside.
10. EtherDFS with `DP.COM` against a Linux `ethersrv` on the LAN first: a no-firmware test of the DOS client on this machine.
11. Licence: "or later" for PicoMEM's changes, if they are wanted.
