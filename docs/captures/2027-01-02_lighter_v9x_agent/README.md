# A lighter V9x Remote Agent, 2027-01-02

Three changes to Michael Dale's [V9x Remote Agent](https://github.com/michaeldale/V9x-Remote-Agent) 0.21.0, tried in copies of `vm_5160_dbg`, then installed on the 5160 the same evening.

| Change | Before | After |
|---|---|---|
| Linker option `dosseg`: empty buffers stay out of the files | `V9XAGNT.EXE` 625,152 bytes, `V9XVNC.EXE` 44,544, `SETUP.EXE` 51,712 | 112,128, 30,720, 48,128 |
| The log's size is read from the handle that writes the line | two opens per log line | one; speed not measured. The log still changes over at 256 KB |
| The start of a program runs on a thread of its own | the time limit began only after the start | it covers the start too |

Everyday commands: 13 checks, the same answers from both ([current](checks_current.txt), [lighter](checks_lighter.txt)). An update in place from 0.17.0 works.

## On the 5160

Build `lighter-card1`: the three changes plus our screenshots in strips, which the 5160 already had (114,176 bytes instead of 627,200). Installed over the network in 14 s, and it came back
after a restart through the Start menu. Same checks before and after, one run each ([before](5160_current.txt), [after](5160_lighter.txt)):

| | Before | Lighter |
|---|---|---|
| Ping, median of 15 | 147 ms | 135 ms |
| `VER` | 5.8 s, then 4.3 s | 5.6 s, then 4.2 s |
| Screenshot | failed once ("helper failed"), worked on the next try | worked, 2 of 2 |

Same answers otherwise. The old agent had been up three hours and the new one half a minute, so the ping figures prove no gain. No hung start was tried here: the test can blue-screen Windows.
Back: `V9XAGNT.SAV` and `V9XSHOT.SAV` in `C:\V9XREMOTE`, copied over the `.EXE` files from DOS.

## A DOS program whose start hangs

Made by leaving a hidden DOS session half closed (`WOAEND quit`, [how](../2027-01-02_spare_dos_session/README.md)); after that no DOS program starts. Then `VER` with a 10 s limit, twice.
Two rounds, [1](round1.txt) and 2 (`round2_*.txt`: `tb` current, `tl` lighter), made with [this script](trial.ps1).

| | Current 0.21.0, 4 beds | Lighter, 4 beds |
|---|---|---|
| `VER` | 8 of 8: no answer, the connection fails after 25-35 s | 8 of 8: "timed out" after 10.5 s |
| The agent after it | answers; one crashed at the end ([picture](current_agent_crash.png)) | answers |
| Restart | refused, "execution active" | accepted, **but Windows does not restart** (2 of 2, 170 s) |

- So the gain is a clear answer, and an agent that does not end its own thread by force. It does not rescue the restart.
- A made-up 25 s hang in the start: times out on its limit, `VER` works straight after, and the late program is ended.
- Three more beds stopped answering while the session was being closed, before any hung start: one current, two lighter. Two showed the same blue screen, 0E at C025F18x ([picture](current_agent_0e.png)), one of each version. The test does that, not the agent.
