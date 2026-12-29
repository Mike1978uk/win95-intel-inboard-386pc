# Network-drive VxD for USB cards: source notes (2026-12-29)

Reading only. Nothing built or run. Follows section 3 of [usb_storage_research_2026_12_28.md](usb_storage_research_2026_12_28.md).
"Inference" marks what no source states.

## Sources

| Tag | File | Repository and commit |
|---|---|---|
| G | `np2tool/hostdrv9x/hostdrv9x.c` (guest VxD) | [NP2kai](https://github.com/AZO234/NP2kai) `5939e0c6d598` |
| H | `generic/hostdrv9x.c` (host side, answers every request) | same |
| M | `sw/MiSTerFS/win95/mfslfn.c` (guest VxD) | [ao486_MiSTer](https://github.com/MiSTer-devel/ao486_MiSTer) `7619c26e306f` |

The MiSTer host side (`support/x86/x86_share.cpp`, Main_MiSTer repository, M:12-13) was not fetched.

**Licences.**

| Source | What the text says |
|---|---|
| NP2kai `LICENSE` | MIT, "Copyright (c) 2017 AZO" |
| NP2kai `np2tool/hostdrv9x/readme.txt`, source section | hostdrv9x follows Neko Project II's own **modified BSD** licence, not MIT |
| NP2kai `LICENSES/LICENSE.TXT` | 3-clause BSD, "1999-2025 NP2 developer team", for sources no other licence file covers |
| NP2kai G and H | No licence line found in either |
| MiSTerFS `sw/MiSTerFS/LICENSE` | MIT: Mateusz Viste, Michael Ortmann, Alexey Melnikov; `win95/README.md`:47-49 says the same |
| ao486_MiSTer root `LICENSE` | BSD for `rtl`, `ao486_tool`, `sim` only |

The research page calls NP2kai MIT. Treat hostdrv9x as 3-clause BSD: copied code needs that notice. That page is not changed here.

## a. Registration and the drive letter

| Step | NP2 | MiSTer |
|---|---|---|
| Load | static VxD, registry `StaticVxD` (`HOSTD9X.INF`), init order `FSD_Init_Order` (`hostdrv9xvxd.asm`) | static, `StaticVxD` (`MFSLFN.INF`), init order 0xA0021100 (M:1008) |
| Version check | `IFSMgr_Get_Version` >= 0x22 (G:549-551) | non-zero only (M:921) |
| Register | `IFSMgr_RegisterNet(connect, 0x22, 0x00250000)` at Device_Init (G:581, 729-735) | same, id 0x004D0000, at Device_Init (M:19, 960) |
| Letter | `IFSMgr_InitUseAdd` at Init_Complete (G:503-511, 737-746) | `IFSMgr_InitUseAdd(use, provider, 1, 0xFF)` (M:956-961) |
| Which letter | fixed, inherited from DOS, or Z: down to D: (G:630-645) | DOS driver's, else first free from E: (M:937-942) |
| DOS clash | host hides the DOS entry before IFSMgr starts (G:460-484) | blanks the DOS drive entry, restores at exit (M:952-954, 968-971) |
| Vectors | `SetVolumeFunc` on connect, `SetHandleFunc` on open and find (G:344, 351, 358) | pointers written into the request (M:610, 687, 880) |

- Connect is offered every unknown UNC name; refuse others with `ERROR_BAD_NETPATH` (M:859-867). NP2 answers
  `ERROR_BAD_NET_NAME` (H:2586-2587).
- Connect success sets resource handle, path elements used (2: server and share) and the volume table
  (M:876-880; H:2589-2590).
- **Neither removes the letter at run time.** No `IFSMgr_UseDel` call in G or M. Disconnect only answers success
  (H:2751; M:847-851).
- NP2 deregisters only on dynamic unload, with `IFSMgr_DeregisterFSD`, which original Windows 95 lacks
  (G:204-208, 685-697).
- DDK (`STORAGE.DOC`): `IFSMgr_UseDel` removes a letter, with force levels 0-3, and may be called with no request
  block and a `netuse_info`. A **static** connection cannot be removed until shutdown. M passes static = 1; ours must
  pass 0.
- `IFSMgr_InitUseAdd` has four arguments in `STORAGE.DOC`, two in the `IFSMGR.INC` comment. G pushes two (`ifsmgrsvc.h`), M four.
- NP2 also installs a small network provider DLL, which only reports the connection and UNC name
  (`np/hostd9x.c`:253-311). Inference: Explorer's Disconnect and `WNetCancelConnection2` may need more from a provider.

## b. Requests

`ir_x` are fields of `struct ioreq` (M:85-111). Each handler puts 0 or a DOS error in `ir_error` and returns it (M:406-410).
"Need" is for a read-only drive with long names (inference from both).

| Request | In | Must go back | Need / read-only answer |
|---|---|---|---|
| Connect | `ir_ppath` UNC, `ir_flags` type, `ir_options` | `ir_rh`, `ir_pathSkip`=2, `ir_vfunc`, type disk (M:860-881) | **Need** |
| Disconnect | `ir_rh` | success | **Need** |
| Query level 0 | `ir_ppath` buffer | resource name as parsed path (M:838-839; H:2605-2614) | **Need** |
| Query level 1 | same | also type disk, status 0 (M:840-843). NP2 refuses it (H:2633) | Answer it, as M |
| Query level 2 | `ir_data`, `ir_length` | file system name; `ir_length` = max path<<16 \| max name (260, 255); flags case kept 0x2 and long names 0x4000 in `ir_options`; `ir_pos` cache block: 0 (M:829-834) or 4096 (H:2625-2629) | **Need**: this is what turns long names on |
| Disk info | none used | `ir_length` bytes/sector, `ir_sectors` sectors/cluster, `ir_numfree`, `ir_size` total clusters (H:2506-2509) | **Need** |
| FindOpen | `ir_ppath` with pattern, `ir_attr` (low byte allowed, next byte required: H:1767-1777), `ir_data` | `WIN32_FIND_DATA` in Unicode, `ir_fh`, handle table. No match = file not found (M:682-688) | **Need** |
| FindNext | `ir_fh`, `ir_data` | next entry, else 18 no more files (H:2333-2351) | **Need** |
| FindClose | `ir_fh` | success | **Need** |
| Search (DOS) | `ir_flags` 0 first, 1 next; `ir_data` search block | 8.3 entry; resume key kept in the block (M:695-722). No match = no more files (M:707) | **Need** for DOS boxes and INT 21h programs |
| Attributes get | `ir_flags` 0 attr, 2 size, 4/6/8 times | `ir_attr`, `ir_size` or `ir_dostime` (M:776-788) | **Need** |
| Attributes set | `ir_flags` 1, 3, 5, 7 | - | Refuse: 19 write protect (H:1707, 1727). M ignores 1, 5, 7 |
| Dir 2 check | `ir_ppath` | success, else 3 path not found (H:1684-1687) | **Need** |
| Dir 3 / 4 | `ir_ppath` | `ir_ppath2` = same path in 8.3 / long names (M:757-761; H:1520-1638) | **Need**; M: 4 must not fail |
| Dir 0 / 1 | mkdir, rmdir | - | Refuse: 19, or 5 access denied (H:1667, 1676) |
| Open | `ir_ppath`, `ir_flags` access and share, `ir_options` action | `ir_fh`, `ir_options` action taken (1 opened), `ir_size`, `ir_attr`, `ir_dostime`, handle table (H:1173-1189; M:599-610) | **Need**. Write access or create: 19 (H:1105, 1125) |
| Read | `ir_fh`, `ir_data`, `ir_length`, `ir_pos` | `ir_length` done, `ir_pos` advanced (M:449-467). Length 0 = file about to be mapped: succeed (M:443-444) | **Need** |
| Seek | `ir_flags` 0 begin, 2 end; `ir_pos` | new `ir_pos` (M:503-514) | **Need** |
| Close | `ir_fh`, `ir_flags` | free only when `ir_flags` = 2, final (M:519; H:1199) | **Need** |
| File times | `ir_flags` 0, 4, 6 get; odd or 1, 5, 7 set | `ir_dostime` (M:531-545) | Get needed; set: 19 (H:1413) |
| Enum handle 0 / 1 | `ir_fh` | 52-byte file information / the file's parsed path (M:556-569; H:2552-2576) | **Need**. 4 resync: success (H:2577) |
| Handle info | `ir_fh` | NP2 answers success, fills nothing (H:2524-2543); M refuses (M:576) | Either |
| Flush, commit | - | success | Success (M:412-415, 855) |
| Byte-range locks | `ir_fh`, `ir_pos`, lock length | NP2 locks on the host (H:1373-1386); M accepts and ignores | Success |
| Write | - | - | Refuse: 19 (H:1225-1228) |
| Delete, rename | - | - | Refuse: 5 or 19 (H:1436, 1753) |
| Pipe, IOCTL16, disk parameters, direct disk | - | - | Refuse: 1 invalid function (H:2773-2778) |

Volume name: a search with the label attribute (0x08) returns one made-up entry (H:2176-2236, 2253-2256). M has no
label of its own and refuses opening one (M:588). Inference: Explorer shows a network drive by share and server name,
so the card's name may have to be the share name.

## c. Paths and names

- A parsed path is Unicode: 16-bit total length in bytes without the final 0, offset of the last name, then each
  name prefixed by its own length, which counts itself (M:79-81, 291-311; H:551-627).
- The server and share may or may not be in front: NP2 skips them only if they match (H:550-552).
- Names arrive upper-cased; the typed case of the last one is separate (`ir_name`/`ir_upath`), used when creating
  (M:284-287; H:505-522). A read-only drive can ignore it.
- A path element may be an 8.3 alias or a long name: NP2 tries both, component by component (H:806-956).

| | NP2 | MiSTer |
|---|---|---|
| Sent to host | ioreq's address; host walks the path | `\NAME\NAME` in UTF-16 (M:291-311) |
| Long name back | `cFileName[260]` (H:2059) | same; falls back to the 8.3 alias if the code page cannot hold it (M:331-364, uses `UniToBCS`/`BCSToUni`) |
| 8.3 back | `cAlternateFileName[14]`, generated by the host if its file system has none (H:2040-2043, 2103-2138) | from the host's alias (M:647) |
| DOS search | 13-byte OEM name (H:2165-2166) | the alias (M:718) |

For us (inference): FAT carries short names, exFAT does not, so the Pico must make aliases that stay the same from one
call to the next, and accept them in paths. Names must reach Windows as UTF-16.

## d. Reaching the host, and context

| | NP2 | MiSTer |
|---|---|---|
| Transport | address of a 16-byte block (function number, ioreq address) written to port 07E4h, "H9X100" to 07E6h; host completes it during the OUT (G:274-286) | 8 KB mailbox at 0xCE000 (M:23-36, 224-255) |
| Waiting | none: the guest CPU is inside the OUT | polls; after 30 ms gives up time slices (M:207-220) |
| One at a time | semaphore, `BLOCK_SVC_INTS` (G:278-285) | mutex, `BLOCK_SVC_INTS \| BLOCK_ENABLE_INTS` (M:229) |
| Async (`ir_pev`) | not used | not used |

- Both finish each request before returning, in the calling thread (inference: no events or queues in either).
- M copies through IFSMgr's heap, never a program's buffer to the host, because a page fault could re-enter the
  driver (M:176-178). M reads in blocks of 7936 bytes (M:61, 439).
- DDK (`STORAGE.DOC`, event management): `IFSMgr_Block` and `IFSMgr_Wakeup` exist for an FSD waiting on an
  asynchronous request.
- DDK (swap and memory-mapped files): a file system driver must cope with paging reads; a program run from our drive
  is paged through it (inference).

## e. Host silent, or volume gone

| | NP2 | MiSTer |
|---|---|---|
| Silent | no timeout; `ir_error` is preset to 1, so no answer reads as invalid function (G:303-308) | 10 s, then 21 not ready (M:226, 259-262); the next request waits 100 ms for the late answer first (M:231-232) |
| Host refuses | share off: 21 (H:2826) | host code passed through; 0xFFFF becomes 1 (M:256) |
| Volume removed | nothing | nothing |

Neither drops handles, removes the letter or notifies anyone when the media goes. Worth taking: NP2's handle number
carries a generation, so a stale handle is rejected (H:958-983). A card-change count in the same place would reject
handles from a pulled card (inference).

## f. Large files, free space, dates

| | NP2 | MiSTer |
|---|---|---|
| Over 4 GB | find and handle info carry the high dword (H:2055, 2561); open, size query and DOS search give the low dword only (H:1175, 1711, 2164); reads use a 32-bit position (H:1256) | sizes 32-bit, high dword 0 (M:645) |
| Free space | default: fakes 2 GB total, 1 GB free (G:373-374); real mode on 95: caps clusters at 65535 and grows sectors per cluster (H:2424-2451) | 16-bit total, bytes/sector, free from the host (M:814-819); README: at most 2 GB shown |
| Dates | DOS date/time in local time; `FILETIME` in find data (H:1054-1076, 2052-2054) | DOS date/time, converted by `IFSMgr_DosToWin32Time` (M:562, 644); only last-write |

`ir_pos` is 32 bits (M:102), so nothing past 4 GB can be read by either (inference for Windows 95 generally). The
2 GB display limit of retail Windows 95 is in the research page, section 1.

## g. Toolchain, and what we have

| | Builds with |
|---|---|
| NP2 VxD | Windows 98 DDK: NMAKE, MSVC `cl`, MASM, `link`, `vxdwraps.clb` (`HOSTD9X.MK`); DLL with VC6 (`np/HOSTD9X.MAK`) |
| MiSTer VxD | gcc `-m32` to ELF, `ld -m elf_i386`, `mkvxd.py` to LE; no Microsoft files (`build.sh`) |
| Our VxDs | DDK MASM 6.11c and MSVC 2.0 `LINK /VXD` ([drivers/daynaport/build.ps1](../drivers/daynaport/build.ps1)) |
| Our C drivers | MSYS2 mingw32 gcc, DDK `LINK` ([drivers/xtide_mpd/build.ps1](../drivers/xtide_mpd/build.ps1)) |

No VxD of ours is in C. Inference: gcc objects with M's `INT 20h` stubs (M:84-94, `ifs.h`:22-25), linked by DDK
`LINK /VXD`, is the shortest route; untried. M's own route needs an ELF gcc (WSL or a cross compiler).

**SCSI pass-through we already have**: `DAYNAIOS.VXD`, header of [DAYNAIOS.ASM](../drivers/daynaport/DAYNAIOS.ASM) (lines 3-59).

- A VxD finds it with `Get_DDB` by name and sends `DN_GET_API` ([DOCKSND.ASM](../drivers/docksnd/DOCKSND.ASM):170-185).
- Table: `next_dcb`, `open`, `submit`, `close`, `dock_event`. Any CDB of 1-16 bytes, up to 16384 bytes of data,
  locked buffer (DAYNAIOS.ASM:31-41, 84).
- `submit` is asynchronous; the callback may run at interrupt time or before `submit` returns. A synchronous caller
  waits on a semaphore the callback signals, as its own self-test does (`dn_selftest`).
- 4 slots shared with all users; none free gives error 170 busy (lines 88, 569-582). `open` allocates and may block.
- State-changed flag: it wakes a **Win32 program's** event only (lines 456-506). The one ring-0 callback is for dock
  serial data and DOCKCOM uses it. A VxD learns of a pulled card only through a change here, or from the tray.
  The flag is read from DaynaPORT READ replies, so something must be polling.
- No BlueSCSI vendor command for USB files exists yet.

## h. DDK definitions

Under `C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk` (Microsoft licence: names only).

| File | Names |
|---|---|
| `INC32\IFS.H` | `ioreq`, `volfunc`, `hndlfunc`, `hndlmisc`, `ParsedPath`, `PathElement`, `srch_entry`, `_WIN32_FIND_DATA`, `_BY_HANDLE_FILE_INFORMATION`, `netuse_info`, `IFSFN_*`, `RESOPT_*`, `RESTYPE_*`, `IFS_VERSION` |
| `INC32\IFSMGR.INC` | `IFSMgr_RegisterNet`, `IFSMgr_InitUseAdd`, `IFSMgr_UseAdd`, `IFSMgr_UseDel`, `IFSMgr_Block`, `IFSMgr_Wakeup`, `IFSMgr_QueueEvent`, `NotifyVolumeArrival`, `NotifyVolumeRemoval` |
| `INC32\IFS.INC` | assembly form of the structures |
| `INC32\VXDWRAPS.H` | C service wrappers |
| `DOCS\DESGUIDE\STORAGE.DOC` | IFSMgr services and FSD entry points |

`IFS.H` gives `IFS_VERSION` 0x030A, revision 0x10 with `WIN32_APIS`, and a 15-entry volume table; 0x0314 / 0x20
and 13 entries without (lines 108-114, 399-401).

## Still unknown, and the cheap test

All on a copy of a working bed, with a stub VxD whose "host" is a fixed table in its own memory, except 8.

| # | Unknown | Test |
|---|---|---|
| 1 | Does a gcc-built VxD linked by DDK `LINK` load on our Windows 95 | stub that only registers; `BOOTLOG.TXT` |
| 2 | Is a `RegisterNet` drive accepted with no network client or provider installed | same stub plus `InitUseAdd`, bed without networking |
| 3 | Does Explorer offer Disconnect for it, and does the click reach the driver | log Connect and Disconnect; try with and without a provider DLL |
| 4 | Does `IFSMgr_UseDel` from a timer or a tray call remove the letter cleanly, idle and with a file open; which context may call it | a test IOCTL in the stub, force levels 0 and 3 |
| 5 | Which name Explorer shows; whether the label search is made | log every request while opening My Computer |
| 6 | Minimum request set in practice: Explorer browse, copy, run an EXE, DOS box `DIR` | log request numbers and `ir_flags` |
| 7 | Does a 21 not ready from open or read give one error box or a retry loop | stub returns it on a switch |
| 8 | May an FSD wait for `DAYNAIOS` inside a request, including a paging read under memory pressure | real SCSI route; a bed needs a BlueSCSI-like device, else the 5160 |
| 9 | Free space and total shown for 4 GB and 32 GB figures on our Windows 95 build | change the stub's disk-info numbers |
| 10 | Is `DAYNAIOS` loaded before our Device_Init or Init_Complete | `Get_DDB` at each, log the result |
| 11 | What Windows does with a file over 4 GB in a listing | stub entry with a high size dword |
| 12 | Who notices a pulled card when DaynaPORT polling is off | read the firmware and tray code; no bed needed |
