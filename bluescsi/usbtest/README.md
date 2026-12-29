# PC test of the USB card code

Runs the firmware's own `usb_storage.cpp` and `usb_storage_write.h` on a PC against card images, so a fault costs a run and not a card.
Random creates, writes, resizes, renames and deletes are checked against a copy in memory, then by the PC's own disk checker and by an independent reader.

| Mode | Checks |
|---|---|
| random | exFAT with 32 KB and 4 KB clusters, FAT32, FAT16 |
| full | the card runs out of room; all of it is free again after the deletes |
| locked | a write-protected card is never written |
| fail | the card stops taking writes part-way |

Needs WSL Ubuntu with `g++`, `exfatprogs` and `dosfstools`, and the firmware built in `C:\bs` (paths are in `prep.sh` and `run.sh`):
`MSYS_NO_PATHCONV=1 wsl -d Ubuntu -u root -- sh /mnt/c/bs/usbtest/prep.sh SEEDS STEPS`. `1 2000` takes 23 s.

Found so far: two faults in SdFat (a search on a full exFAT card that never ends; emptied files marked contiguous, which disk checkers call an error), both
fixed in our build's `CMakeLists.txt`.
