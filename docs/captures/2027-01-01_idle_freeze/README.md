# The 5160 froze while idle, 2027-01-01

Mouse and keyboard dead, both networks (BlueSCSI .71 and 3Com .62) silent. Restarted by the owner. Cause not known.

| Time | What | Source |
|---|---|---|
| 22:22:31 | Windows up | agent's `EVENTS.LOG` |
| 22:50:05 | last command, `TBGET 1 5` (BlueSCSI file list), ended normally | our side |
| 22:52:00 | agent writes "Idle": Windows still working, nobody connected | `EVENTS.LOG` |
| 23:21 | no answer on either network | ping |
| 23:32:38 | up again after the restart | `EVENTS.LOG` |
| 23:34 | the same `TBGET 1 5` works | our side |

- **Not the file list.** Windows ran for about two minutes after it ended, and it froze with no command of ours running.
- **12-29:** at about 13:27 the 5160 accepted our connection, then never replied, and the agent did not log it. So Windows stopped at about
  that moment; whether `TBGET` started is not known.
- **Not a stuck DOS session, as far as we can tell:** on 01-01 nothing we ran in that start opened one, and with one stuck later the same evening
  Windows and the network carried on.
- **BlueSCSI log of that start:** no bus reset after the first, no command stuck for over 3 s, last line at 22:23. It restarted with the
  5160, so anything it had not yet saved is gone.
- **It is not every time:** in the agent's log since 12-11, Windows was idle for 10 minutes or more and still answered 52 times.
- **Different from 12-24 and 12-31 14:00:** there the mouse moved (12-24) and pings were answered.

Loaded while idle: `DNTRAY`, `M8FINE`, `SYSTRAY`, the agent.

Next time: note the taskbar clock and the 3Com's link light before restarting. The BlueSCSI's blue light is switched off in its settings, so it shows nothing.
