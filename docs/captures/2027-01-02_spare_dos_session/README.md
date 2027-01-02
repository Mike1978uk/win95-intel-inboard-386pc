# The hidden DOS session that stops Windows shutting down, 2027-01-02

**What it is.** Windows 95 runs console and DOS programs in a session hosted by `WINOA386.MOD`. When a hidden console program is ended by force, as the
V9x Remote Agent does at its time limit, the session stays: hidden, no title, status 8802h. The next console program uses it (3.5 s to start, against 8.6 s).

**What it does.** Start > Shut Down stops at a box headed "Win32": "You must quit this program before you quit Windows" ([picture](shutdown_blocked.png)).

| In the bed (`vm_5160_dbg`) | Sessions left |
|---|---|
| Six `VER` commands, then one console program that finished | 0 |
| The same program ended at a 3 s time limit | 1 |

**How to close it.** Send the window `WM_CLOSE`, then answer Yes in the box its host puts up. `DOSEND spare` does this and closes no other session.

**Only as the last step before shutting down.** Left alone, the session does no harm. Closed, the next DOS program can stop Windows:

| In the bed, a program ended by force each time | DOS afterwards |
|---|---|
| Session left alone | 4 of 4 worked |
| `DOSEND spare` 8 s later | worked once, then a blue screen, 0E in VCOND ([picture](vcond_0e.png)) |
| Closed by a trial agent straight after the program ended | hung; on the same disk later, 0E in VSHARE ([picture](vshare_0e.png)) |
| `DOSEND spare` once, then Start > Shut Down > Restart | 2 of 2 restarted, DOS worked after |

So an agent should close it only when asked to restart or shut down, not after each program.

**The blue screen on an agent restart was our display driver**, not the session itself ([cause and fix](../2027-01-02_mach8_after_disable/README.md)).
A trial agent that closes the session first restarted 32 of 32 times and the unchanged one 27 of 29, all with the old display driver.
With the driver fixed the agent does not need the change, so it was not offered to Michael Dale. It is kept on the local branch `close-spare-session`.

**What makes it worse**

- `WM_QUIT`, or ending `WINOA386.MOD`: the session stays half closed (481Ah) and no DOS program starts again.
- Answering Yes for a real, visible DOS prompt does the same. Type `EXIT` there.
- A DOS program whose start hangs is never timed out by the agent: its clock begins after the start. It then refuses restarts.

**Agent cost when idle, on the 5160** ([runs](IDLECOST_5160.TXT)): none that can be measured. 34,400 passes/s at 1 KB with it running, 33,650 in November without it.
The November cost with it running (26,900) was the flashing tray light, now off.

Tools: `tools/stickcon/`. Earlier: [12-29](../2026-12-29_stuck_dos_session/README.md), [01-01](../2027-01-01_sound_disk_network/README.md).
