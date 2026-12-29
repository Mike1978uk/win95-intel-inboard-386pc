# The owner's 256 GB USB card on the 5160, 2026-12-30

5160 boot 819, up since about 22:00 on 12-29, Windows 95, card in the dock's reader as N:. Owner allowed one new folder on it;
its main folder matches his backup on the PC (178 names, all file sizes).

| Check | Result |
|---|---|
| Explorer on N: (owner) | Opens, works, no folder icons alternating grey and yellow |
| List the main folder over the network | 178 entries, long names included, 1.1 s |
| Read a 1,051,925-byte file over the network | Identical to the backup, 10.5 s |
| Make a folder, write 1 MB into it | 2.5 s and 18.8 s |
| Read it back | Identical, 10.4 s |
| Main folder afterwards | The same 178 entries plus `CLAUDE_TEST`; a second old file still identical to the backup |

The times include the network and starting the client, so they are not card speeds. Left on the card: `N:\CLAUDE_TEST\T1MB.BIN`.
Not measured: how long Explorer takes to show the card. Not asked yet: whether it appeared by itself after the restart.
