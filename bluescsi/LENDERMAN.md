# Chris Lenderman and the DaynaPORT DOS drivers (issue #50)

Status: research, 2026-12-03. Read-only; both drivers cloned and read, nothing built or run.

## Identity

GitHub `cml37`, profile blog www.retrotechchris.com (matches "RetroTech Chris"). Confirmed by the
GitHub API profile, and by Brutman's README crediting "RetroTech Chris" with a link to that site.

## His repositories (https://github.com/cml37?tab=repositories)

| Repo | What | Toolchain | Licence | Last push |
|---|---|---|---|---|
| daynaport-dos-packet-driver | DaynaPORT DOS packet driver; marked historical | C, Turbo C++ 3.x | MIT | 2026-07-26 (code 2025-06-07) |
| Win16NabuAdapter, DosNabuAdapter, JavaNabuAdapter | NABU network adapter clients (Win16, DOS, Java) | C, C++, Java | none shown | 2025-12 / 2025-01 / 2024-12 |
| vintage-computer-wifi-modem | fork of the TheOldNet WiFi modem firmware | C++ | fork | 2022 |
| dos-utils | MS-DOS utilities | C | none shown | 2025-12 |
| 3com-3c905-tx-wolconfig-dos | 3C905 Wake-on-LAN init, DOS | C | none shown | 2025-09 |
| dos-push-notifications-tsr | DOS TSR | C | none shown | 2021 |

No NDIS, Win9x, BlueSCSI or ZuluSCSI repository. Not checked: his YouTube channel, the licence
of the non-Dayna repos (API returned none), the contents of dos-utils.

## cml37 DOS driver (src/dayna.c, 603 lines)

- ASPI path: DOS ASPI manager via `SCSIMGR$` (open by name, IOCTL for the entry point). No direct
  host-adapter access. README: load the card's ASPI driver in CONFIG.SYS.
- Sequence: INQUIRY 12h (CDB[4] = length), MAC 09h (18 bytes in), enable 0Eh with CDB[5] = 80h,
  READ 08h and WRITE 0Ah with CDB[3..4] = big-endian length and CDB[5] = 80h.
- READ: buffer MAX_PACKET_SIZE + 10, one frame per command; first 6 bytes are length (BE) and
  flags, a flags word of FFFFFFFFh means lost packet; 4 CRC bytes are trimmed.
- WRITE: 4-byte-prefixed buffer (length BE), buffer and CDB length = frame length + 8.
- Polling: hooks INT 1Ch, one READ per timer tick (about 55 ms). Completion wait is up to 5 x 5 ms,
  then it carries on even if still pending; status errors ignored.
- Limits (README): no unload, high memory use, class-1 commands only, "needs testing with different
  SCSI cards", answers every packet type. Nothing on T130B or any non-Adaptec manager.

## Brutman's version: https://github.com/mbbrutman/daynaport-dos-packet-driver-asm

GPL-3.0, pure x86 assembler (Open Watcom WASM), `DP.COM`, 4 KB, last push 2026-09-07. This is
the one the cml37 README tells people to use. Changes from cml37's:

- Unload (`-u`), 4 KB resident, errorlevels, timer-based timeouts, WinPkt works for Win 3.x.
- Polls from INT 1Ch, plus DOS idle INT 28h with `-i`; optional ASPI posting `-p` (read completion
  handled outside the timer ISR).
- READ 08h: buffer 1518 + 6, CDB[5] = 80h ("polled", one frame). Batch mode (CDB[5] = C0h) was
  removed: unsafe with DOS ASPI because the buffer must hold unlimited frames.
- WRITE 0Ah: the raw frame, buffer and CDB length = frame length, CDB[5] = 00h, no 4-byte prefix.
- After enable 0Eh 80h it spins 500 ms before the first read. Also uses 0Ch (set interface
  mode / MAC), 0Dh (multicast).
- Tested adapters: Adaptec 154x, 2940, Future Domain TMC 850MEX, Mylex DCE376. Says parallel-port
  SCSI adapters do INQUIRY and MAC but "fail horribly" on data. T130B is a parallel-bus-style
  8-bit card, not listed; there is no evidence either way for T130.MPD.
- Needs BlueSCSI v2026.04.27 or later (the firmware must accept this write format).

## Windows 95 NDIS 3

Nothing from him or Brutman: no NDIS, no Win9x code, no notes. WebSearch found none. The only
Windows route is WinPkt under Win 3.x. Reusable as a command-sequence reference only; both
drivers are 16-bit real-mode ASPI.

## Differences from tools/daynaprobe/daynaprb.c

- WRITE matches Brutman's (raw frame, CDB[5] = 00h), not cml37's (prefix, +8, 80h).
- READ: 4096-byte buffer and CDB[5] = C0h (batch). Brutman removed C0h as unsafe for DOS ASPI
  and reads 1524 bytes at 80h. Our 4096 bytes under C0h is the probe for batching; for a driver,
  use 80h and about 1524 bytes first.
- No 500 ms wait after enable 0Eh; both drivers wait (Brutman) or poll slowly (cml37). A read
  straight after enable may be what fails.
- No 0Ch / 0Dh (set interface mode, multicast). Needed only for real hardware (v1.4a broadcast).
- The ASPI layer differs: DAYNAPRB uses WNASPI32 (T130.MPD's Win95 layer); theirs use DOS SCSIMGR$.
  Their results say nothing about the T130B; DAYNAPRB's run on the card is the first.

## Sources and what they lacked

- https://github.com/cml37 (API: profile, repo list) - repos above. No licence field for most.
- https://github.com/cml37/daynaport-dos-packet-driver - README and `src/dayna.c` read in full.
  No Windows, no T130B.
- https://github.com/mbbrutman/daynaport-dos-packet-driver-asm - README, `scsi.asm`, `dp.asm` read.
  No Win9x, no T130B or parallel-bus results beyond the warning.
- https://www.retrotechchris.com - front page only; no DaynaPORT or NDIS post seen in the excerpts.
- https://threadreaderapp.com/thread/1928991315104248165.html - search hit, not read.
- Not read: https://github.com/PiSCSI/piscsi/wiki/Dayna-Port-Command-Set (the command reference both
  cite), his videos.

## The rest of his profile (12-03, `gh repo list cml37`; READMEs and folder lists only, nothing run)

Own repos past the DaynaPORT driver, by use to this project:

- `dos-utils` (https://github.com/cml37/dos-utils): walkthroughs from his YouTube channel. Relevant files:
  - `network/netdrive/` - Brutman's mTCP NetDrive: a DOS drive letter backed by a disk image on a server over UDP. A
    path to "images reached over the network" for DOS without firmware work on the BlueSCSI.
  - `network/usb/usb_pi_wireless_memory_stick.txt` - a Pi as a WiFi-backed USB stick (USB gadget mode).
  - `network/serial/xtide_remote_serial_boot_procedure.txt` - XTIDE boot over serial; touches our XT-IDE work.
  - `network/smb/`, `network/rpl/` (Windows 95 RPL from NT 4.0), `network/pxeboot/` (486-safe NE2000 Etherboot ROM),
    `network/mtcp/`, `network/lantastic/`, `network/novell/`.
- `dos-push-notifications-tsr`: a DOS TSR using mTCP excerpts, Open Watcom + NASM (our toolchain).
- `Win16NabuAdapter`, `DosNabuAdapter`: NABU network adapters for Win16 and DOS (C/C++); a Win16 networking example.
- `3com-3c905-tx-wolconfig-dos`: PCI only, not for us.

Not read: the walkthrough texts themselves, his YouTube videos. No Win9x network driver anywhere in the profile.
