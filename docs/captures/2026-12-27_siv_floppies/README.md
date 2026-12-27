# SIV 5.89 [ Volumes ] with floppies in both drives, 5160, 2026-12-27

Start 791, run from the network agent, for Ray's request of 12-24. One pass.

- **No freeze.** The Volumes window opened between 40 and 51 s after the click and listed all 13 letters, A: to M:
  ([picture](volumes_1.png)). Windows and the agent answered throughout.
- The multi-line tooltip on CPU-0 shows ([picture](tooltip_cpu0.png)).
- This fits Ray's idea that the 12-24 freeze was SIV waiting on empty drives, but does not prove it: `[ Volumes ]` alone is
  not Save Local, and it was not run with the drives empty.
- The 3Com address (.62) missed three pings just after the window opened and answered about a minute later. Cause not looked at.

## The disks

`DIR` before the test, from the agent, no error reported for either (A: 6.7 s, B: 6.1 s):

- **A: is not read properly:** nonsense label and one nonsense file of 1,008,127,232 bytes. SIV shows the same label.
- B: one file, `AUTOEXEC.BAT`, 1,829 bytes, but 129,024 bytes free of a 1.16 MB total in SIV; serial 0000-0000.

Owner: the disks are old, the drives are known to be temperamental, and the file on B: was copied from A:. Which is at fault was
not looked into; the test did not depend on it.
