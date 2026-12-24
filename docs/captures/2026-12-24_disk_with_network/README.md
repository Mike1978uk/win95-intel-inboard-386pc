# 2026-12-24: the BlueSCSI's disk and network at the same time

5160, wired network, firmware `mem1`. `tools/bluescsi/disk_with_net.ps1`: 512 KB each way over the network, compared,
alone and while a 4 MB file is copied from the BlueSCSI disk to `NUL` again and again. Command times are the
BlueSCSI's own (`DNTEST time`). One run each.

| | Shipped driver, 64 KB limit | Trial, 16 KB limit |
|---|---|---|
| Network alone, to / from the 5160 | 85 / 116 KB/s | 82 / 112 KB/s |
| Network with the disk busy | **15 / 28 KB/s** | **38 / 62 KB/s** |
| Disk alone, 4 MB copy | 273 KB/s | 212 KB/s |
| Disk command holds the bus | 137-144 ms | 12 ms |
| Commands for the 4 MB copy | 77 | 1,032 |

All network files came back identical.

- With the disk busy, the network waits for one disk command after another. Shorter commands let it in sooner.
- How much of the drop is the processor being busy with the copy was not separated: the 3Com under the same load would show it.
- **A lower limit is not the fix.** With 16 KB asked for (`build.ps1 -MaxKB 16`, md5 `20BFDFF8...`), Windows sent 4 KB
  commands: 4 MB in 1,032. That is the state before 12-23, so the disk loses 22% here. Not shipped.
- 64 KB holds the bus 9.0 ms for each 4 KB, a 4 KB command 11.9 ms: about 3 ms a command. Estimate: the driver cutting
  a 64 KB request into four 16 KB commands itself, with the network let in between, adds about 6% bus time and cuts
  the longest wait to about 40 ms. Not built.

## The trial

Rollback as on 12-23 (`docs/captures/2026-12-23_t130x_large_requests/README.md`); not needed, the driver was put back by
hand. Starts: 785 shipped, 786 trial, 787 shipped (md5 `37BE00C4...` read back).

- **The Yamaha CD-RW (ID 1) was missing on start 787**, present on 785 and 786. The other 13 devices, the scanner
  included, were there. As on 12-23 it followed a T130X trial with heavy disk load; cause unknown.
- The restart into 787 needed help: the script's copy loop was still running and Windows would not close it, so its
  DOS session was ended by hand. The script now ends its loop and checks. A disk reading taken over that loop was discarded.
