# Dock sound, BlueSCSI disk and network at once, 2027-01-01

5160, firmware `files11`, wired dock network. 100 s of beeps (11 KB/s), 4 MB copies from G: to `NUL`, 512 KB each way over the network.
One run each. The owner listened. Raw: [run.txt](run.txt).

| | Alone | All three |
|---|---|---|
| Sound | 100 s file took 100.5 s, no faults heard | took 166 s; notes missing, then it carries on; fewer gaps at the end |
| Disk | 267 KB/s | about 217 KB/s (worked out: 2,939 reads of 16 KB in 216.6 s) |
| Network, to / from | 87 / 122 KB/s | 15 / 25 KB/s, data correct |

The disk keeps about 80 % of its speed while sound gets about 60 % of what it needs, so sound does not have priority: the disk wins.
The disk held the SCSI bus about 48 % of the time (2,939 x 35.1 ms), so the bus was not full. Not measured: whether the sound driver was short of processor time.

**A DOS session was left behind.** The copy loop was started with `exec -Detach`, ended by its own flag file, and nothing cut its connection. Its
window went and the copying stopped, but `WINOA386` stayed: 2-5 % processor in all, and `DOSEND end all` could not end it (status 8802h).
At the next shutdown Windows said a program had not closed, then showed a blue screen (text not recorded), and the owner had to switch it off.
