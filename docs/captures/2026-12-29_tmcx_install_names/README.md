# Card names in the Windows 95 install list, 2026-12-29

The owner asked that the install list names the reader's own card. 86Box, Windows 95, TMC-840 with its BIOS off, new `TMCX.INF` (md5 `adc1edf1ed587c33aebbb6b857b0aa37`).

| Check | Result |
|---|---|
| Have Disk lists | TMC-840/841/880/881, TMC-850 family, ST01/ST02 ([picture](install_list.png)) |
| Installing the new entry | Finishes without a question |
| Device Manager shows | "Future Domain TMC-840/841/880/881 (TMCX)" ([picture](device_manager.png)) |
| Remove | Taken out again |

All three entries install the same driver with the same settings. A disk was not run under the new entry: the machine's older entry already held the card's address,
so Windows gave the new one E8000.

**A crash on the way, not ours:** the wizard failed once in `USER.EXE` at `0004:4E8E`, after pressing S in the hardware list and before our folder was opened. End and
the arrow keys worked. It is the address of the dxdiag Music tab fault, until now seen only on the 5160.
