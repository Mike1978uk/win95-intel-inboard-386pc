# mTCP NetDrive on the 5160 (DOS)

Goal: a PC-side disk image shows up as a drive letter on the 5160 in DOS, and one file is copied each way.
Worklist step 1 of `docs/next_session_2026_12_14.md`. Sources and hashes: `tools/netdrive/SOURCES.md`.

## What it is

Brutman's NetDrive is a DOS block device driver (`NETDRIVE.SYS`) plus a control program (`NETDRIVE.EXE`).
It reserves drive letters at boot; `NETDRIVE CONNECT` binds one to a raw 512-byte-sector image file on a
UDP server. The server holds the image as a plain file; it does not share files, only blocks.

- Driver: all DOS from 2.0, under 9 KB resident plus the packet driver (5-30 KB). Read-ahead is capped at
  4 KB for an 8088 or 80286, so a 386 counts as 8 KB.
- Image: FAT12, FAT16 or FAT16B; FAT12/FAT16 up to 32 MB, FAT16B up to 2 GB. Read-write by one client;
  several clients only if the image file is read-only (`-ro` on connect forces it).
- No encryption or authentication. Needs MTU of at least 1200 in the mTCP config.
- No Generic IOCTL: FORMAT, SYS, DISKCOPY do not work on it. Make images with the server.

## Files

| Where | What |
|---|---|
| `tools/netdrive/dl/` | the four archives and the PDF manual |
| `tools/netdrive/mTCP_2026-10-10/` | DOS client, `NETDRIVE.SYS`/`.EXE`, `ND_CACHE.EXE`, `DHCP.EXE`, `PING.EXE` |
| `tools/netdrive/mTCP_NetDrive_server-bin_2026-10-10/mTCP_NetDrive_server-bin_2026-10-10/netdrive_windows_amd64.exe` | server |
| `tools/netdrive/images/scratch16.dsk` | 16 MB FAT16 empty image, made with `netdrive create hd 16 FAT16` |
| `tools/netdrive/stage/` | the set to copy to the card, plus `MTCP.CFG` |

## PC side

The PC is 192.168.68.70. UDP 2002 must be allowed inbound by Windows Firewall (the first run prompts).
From the repo root:

    tools\netdrive\mTCP_NetDrive_server-bin_2026-10-10\mTCP_NetDrive_server-bin_2026-10-10\netdrive_windows_amd64.exe -log_file tools\netdrive\serve.log serve -port 2002 -image_dir tools\netdrive\images -timeout 30

Leave it open: it draws a console (add `-headless` to get none; Ctrl-C quits). Only the PC can touch the
image while the card has it connected; do not mount it elsewhere. Another image:
`netdrive create hd -image_dir tools\netdrive\images <MB 1-2047> <FAT12|FAT16|FAT16B> <name>.dsk`.

## 5160 side

The docs name no minimum CPU beyond "8088 or better"; the 386 is well above it.

1. Copy `tools/netdrive/stage/*` to `E:\SCRATCH\NETDRIVE\` (never the `C:\` root; the card's root has 512
   entries). `NETDRIVE.SYS` must be on a drive that exists at CONFIG.SYS time: put one copy at
   `C:\DPTEST\NETDRIVE.SYS`, as `T130ASPI.SYS` is. Owner edits CONFIG.SYS (never over COMrade).
2. In the `[DOSNET]` section of `C:\CONFIG.SYS` add after the `T130ASPI.SYS` line:

        DEVICE=C:\DPTEST\NETDRIVE.SYS

   `LASTDRIVE=P` is already set. DOS gives it the next free letter after the existing drives and
   prints it at boot (DOS 3.0 and later); ordering in the file decides the letter. Do not use DEVLOAD.
   There is no driver-less mode: without the `.SYS` there is no drive letter to connect.
   Nothing goes in `[common]` or any Windows section.
3. Boot DOS: `tools\dosagent\bootmode.ps1 dos`. DOSNET already loads `3C5X9PD.COM 0x60` (3Com, agent
   .62) and `DPL.COM 0x61 5 -l 1` (DaynaPORT).
4. NetDrive on the DaynaPORT at 0x61 leaves the agent on the 3Com untouched. At the prompt (Esc stops the
   agent loop, errorlevel 4):

        E:\SCRATCH\NETDRIVE>SET MTCPCFG=E:\SCRATCH\NETDRIVE\MTCP.CFG
        E:\SCRATCH\NETDRIVE>DHCP
        E:\SCRATCH\NETDRIVE>PING 192.168.68.70
        E:\SCRATCH\NETDRIVE>NETDRIVE CONNECT 192.168.68.70:2002 scratch16.dsk F:
        E:\SCRATCH\NETDRIVE>NETDRIVE STATUS F:

   Use the letter the boot message printed. `MTCP.CFG` has `packetint 0x61`; `DHCP.EXE` rewrites the
   file, so it must stay on a writable drive. If DHCP fails, add `IPADDR`, `NETMASK 255.255.255.0` and
   `GATEWAY 192.168.68.1` by hand with an unused address. Fall back to `packetint 0x60` (3Com) only with
   the agent stopped (`C:\V9XREMOT\OFF`), as the 3Com is the agent's NIC.
5. Each way:

        COPY E:\SCRATCH\NETDRIVE\NETDRIVE.EXE F:\TOPC.EXE     (5160 to PC)
        DIR F:
        COPY F:\FROMPC.TXT E:\SCRATCH\NETDRIVE\               (PC to 5160)

   The PC-to-5160 file has to be in the image first: disconnect, stop the server, then add it with an image
   tool (WinImage, 7-Zip on the FAT image, or mtools) and restart. Prove the first direction by hash:
   stop the server, copy `scratch16.dsk` aside, read the file out with the same tool, compare md5.
6. Done: `NETDRIVE DISCONNECT F:` (works even if the server is gone). Run `NETDRIVE STATUS` first and
   record the retry count; with 3Com-class 8-bit cards read-ahead may need `-mra 4` or `ND_CACHE TEST`.

Never answer "Abort" at an Abort/Retry/Fail prompt; use Fail, then `NETDRIVE DISCONNECT`. Never run CHKDSK on
the drive if STATUS shows retries.

## Risks

- Memory: the driver is under 9 KB and the packet driver is already loaded; DOSNET has no Windows memory
  budget. mTCP programs need conventional memory beside the agent loop.
- Loaded beside `T130ASPI.SYS`, `DPL.COM` and the agent: no known conflict, nothing tested. Both NICs share
  IRQ lines with nothing recorded; the DaynaPORT is a SCSI device behind the T130B on IRQ 3.
- Windows: NetDrive is a real-mode DOS driver and must never load on the Windows boot path
  (`docs/dos_windows_driver_pairing.md`; a DOS driver on that path puts Windows disks in compatibility
  mode). Only `[DOSNET]` gets the line; leave DOSNET by restarting (`REBOOT.COM`), never by typing `WIN`.
- Write path: large writes use IP fragments (up to 32 KB). `-mws 1` disables that if writes fail, and
  `SET_SEND_DELAY` tunes it (docs, p.115).
- Half-finished state: the server dying mid-session is like pulling a disk's plug; image may need CHKDSK.

## Protocol

Documented: "NetDrive Protocol Notes v3", a Google Doc, https://docs.google.com/document/d/1JGMRlW9ygziyoVRAIimhgimkaJ8KlrY9JtjK_pCGN6M/edit
(reached from http://www.brutman.com/mTCP/Netdrive_protocol). Not downloaded or read. The server source
(`serve.go`, `netdrive_test/`) is the reference implementation and is "relatively young; subject to change"
(server-src `00readme.txt`). It matters if the dock's printer/SCSI side ever speaks it.

## Sources

- http://www.brutman.com/mTCP/mTCP_NetDrive.html: overview, size limits, public test server, download links
  (they are on the main mTCP page). Does not give the config keys or commands.
- http://www.brutman.com/mTCP/download/mTCP_2026-10-10.pdf, pp.103-116, 164-175, 21-23: client install,
  commands, passthrough, server flags, `create`, journals; PACKETINT, MTU, MTCPCFG.
- http://www.brutman.com/mTCP/download/mTCP_NetDrive_server-src_2026-10-10.zip `00readme.txt`: protocol link.
- Not in the docs: a CPU minimum for the driver beyond the 8088 class line, the memory use of DHCP/PING,
  and any note on 8-bit ISA buses with this packet size.
- Repo: `tools/bootmenu/CONFIG.SYS` and `AUTOEXEC.BAT` (DOSNET section, `3C5X9PD.COM 0x60`, `DPL.COM 0x61 5 -l 1`).
  No mTCP config file is recorded in the repo; the agent uses `dist/dos-agent/WATTCP.CFG` (`my_ip = dhcp`).
