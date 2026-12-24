# In-place BlueSCSI firmware update: what it must pass before it is offered

Owner, 2026-12-13: flashing from the host with no teardown is the selling point, so it has to work every
time. Upstream has the file upload (Toolbox) but no restart and no host-side flash
(`docs/bluescsi_upstream_inplace_update_2026_12_13.md`). Nothing here goes upstream until every row passes
on the 5160 and on one PS/2 Model 80.

| # | Requirement | Found 2026-12-13 | State |
|---|---|---|---|
| 1 | The image staged is the image sent | An upload that failed at its rename left the previous `C:\FW.BIN`; the script staged and "verified" it against itself, and the board was reflashed with its own firmware | Fixed in `tools/bluescsi/card_flash.ps1`: md5-named files, upload size checked, read-back to a new name |
| 2 | The host has room to stage | The 5160's C: root held 477 of 512 entries; the upload could not create its file | Fixed: staging in `C:\WINDOWS\TEMP`, root cleaned (`C:\ARCHIVE\`) |
| 3 | The running build is the one sent | The log's version line read "Dec 10 2026" (`__DATE__` in a file that is not rebuilt) | Fixed: builds carry a name (0074); the tray asks for the running version after the restart (0088) and compares it with the file's |
| 4 | The host carries on after the board restarts | After a restart the DaynaPORT agent stayed silent; the router had dropped the 5160's address reservation (owner fixed it in the Deco app). The machine also crawled until Windows restarted | Second flash (`print3`): the DaynaPORT agent came back by itself after about 2 min, no Windows restart, answering in 0.1 s. Script now waits up to 3 min. Open: why 2 min, and whether the first flash's crawl recurs |
| 5 | A failed flash can be undone without a teardown | - | Card: UF2 with BOOTSEL. Model 80s: `BlueSCSI_*.bin` on the SD card through the owner's front sled. Open: confirm the bootloader keeps running when the new image is bad |
| 6 | A user can do it without our agent | It needed our V9x agent and `TBGET` | "Update BlueSCSI" in `DNTRAY.EXE` with firmware 0088 (2026-12-23): updated `btui15` to `btui16` on the 5160 with the menu alone: about 2 min to send, network back 64 s after the restart, new version confirmed. Its message covers Windows running from a BlueSCSI drive (choose No, power off and on). DOS: `TBGETD -flash` and `-reboot`, done on the 5160 2026-12-24 |
| 7 | The wrong file is refused before the restart | - | Done 2026-12-23. Tray: size, board name and the length the image records about itself; shows both versions; older, same or without a build name (not ours) says so, older and not ours default to No. BlueSCSI: checks CRC-32, size and board before the file gets its bootable name, so a broken transfer cannot be flashed. PC test: wrong board, cut short by 1 byte, 100 KB or 400 KB, too small, too big, not firmware: all refused |
| 8 | The file can be fetched on the machine itself | Owner, 2026-12-22 | Open: the browser downloads the release to the disk, the tray picks it up. The tray also works alone with a file from a floppy, CD or network |
