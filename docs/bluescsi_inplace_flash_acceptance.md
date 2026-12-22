# In-place BlueSCSI firmware update: what it must pass before it is offered

Owner, 2026-12-13: flashing from the host with no teardown is the selling point, so it has to work every
time. Upstream has the file upload (Toolbox) but no restart and no host-side flash
(`docs/bluescsi_upstream_inplace_update_2026_12_13.md`). Nothing here goes upstream until every row passes
on the 5160 and on one PS/2 Model 80.

| # | Requirement | Found 2026-12-13 | State |
|---|---|---|---|
| 1 | The image staged is the image sent | An upload that failed at its rename left the previous `C:\FW.BIN`; the script staged and "verified" it against itself, and the board was reflashed with its own firmware | Fixed in `tools/bluescsi/card_flash.ps1`: md5-named files, upload size checked, read-back to a new name |
| 2 | The host has room to stage | The 5160's C: root held 477 of 512 entries; the upload could not create its file | Fixed: staging in `C:\WINDOWS\TEMP`, root cleaned (`C:\ARCHIVE\`) |
| 3 | The running build is the one sent | The log's version line still reads "Dec 10 2026" (`__DATE__` in a file that is not rebuilt) | Open: a build ID (image md5 or git hash) in the firmware, reported over Toolbox or the status reply, compared after every flash |
| 4 | The host carries on after the board restarts | After a restart the DaynaPORT agent stayed silent; the router had dropped the 5160's address reservation (owner fixed it in the Deco app). The machine also crawled until Windows restarted | Second flash (`print3`): the DaynaPORT agent came back by itself after about 2 min, no Windows restart, answering in 0.1 s. Script now waits up to 3 min. Open: why 2 min, and whether the first flash's crawl recurs |
| 5 | A failed flash can be undone without a teardown | - | Card: UF2 with BOOTSEL. Model 80s: `BlueSCSI_*.bin` on the SD card through the owner's front sled. Open: confirm the bootloader keeps running when the new image is bad |
| 6 | A user can do it without our agent | Today it needs our V9x agent and `TBGET` | Open: a tray item (pick a file, stage, verify, restart, check the build ID) and a DOS command |
| 7 | The wrong file is refused before the restart | - | Open: check the file is BlueSCSI firmware for this board (Pico 2 W, DaynaPORT build), its size and its build name; show the running and the new build and ask. Older than the running one: warn, default No, still allowed (going back is the way out of a bad release). Same build: say so. Another maker's or an unreadable version: warn that features may be lost. Needs a version number that orders releases, not the build date |
| 8 | The file can be fetched on the machine itself | Owner, 2026-12-22 | Open: the browser downloads the release to the disk, the tray picks it up. The tray also works alone with a file from a floppy, CD or network |
