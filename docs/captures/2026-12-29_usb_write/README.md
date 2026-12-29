# Writing to USB cards on the 5160, 2026-12-29

Firmware `files9` of 17:54 (published as `files10`: the same source, a new name), `USBDRV.VXD` md5 `90f3214e0c35be0e61698710eebf37cd`. A 2 GB SD card, exFAT, 32 KB clusters, in the dock's reader, drive N:.

| Check on the 5160 | Result |
|---|---|
| Card in the reader before Windows starts | N: is there by itself, twice |
| `COPY`, `XCOPY /E` with a read-only file, `MOVE`, `REN`, `ATTRIB`, `DELTREE`, missing files and folders | pass; copies identical ([log](5160_dos_speed_random.txt)) |
| Random creates, writes, resizes, copies, renames, deletes, every byte checked (`UWTEST`) | 40, 200 and 200 steps, nothing wrong |
| Explorer: new folder, rename, copy on the card, copy from C:, delete | pass ([renamed](explorer_renamed.png), [delete](explorer_delete.png)) |
| Speed, 736,302 bytes, C: included | to the card 138-142 KB/s, back 151-152 KB/s |
| Free space after all of it | the same as before, to the byte |

| Check elsewhere | Result |
|---|---|
| The card code on a PC, 47 runs: exFAT, FAT32, FAT16, full, locked, failing cards ([log](pc_tests.txt), [test](../../../bluescsi/usbtest/README.md)) | nothing wrong; the PC's disk checker finds nothing |
| The Windows driver in 86Box with a pretend card: four random runs of 300 steps, the DOS commands above, a file too large | pass; error 112 and nothing left behind |

**Not tested on the 5160:** a card pulled during a write, a locked card, FAT cards, a full card, taking the card to a PC afterwards.

## Faults found and fixed on the way

- `DELTREE` called every folder damaged: it expects `.` and `..` at the start of a folder and the driver gave none.
- A file copied with the read-only attribute did not get it.
- SdFat (the card library): the search for room on a full exFAT card could run for ever, and an emptied exFAT file was left marked in a way disk checkers call an error.

## Not ours

Windows 95 sometimes loses a rename that only changes a short name to capitals (`abc1` to `ABC1`), on C: too (`UWTEST C: names 0`).
