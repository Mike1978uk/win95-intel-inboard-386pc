# 2026-12-23: what dock sound costs the 5160

`tools/bluescsi/snd_cost.ps1` on the 5160: `BEEPL.WAV` (11,025 Hz, 8-bit mono, 100 s) to the dock, wired network,
firmware `btui7`. SPIN counts passes of a fixed loop per 10 s, so more is more free CPU. One run each.

| | Commands/s | SPIN passes per 10 s | File played in |
|---|---|---|---|
| At rest | 3.2 | 11,935 / 12,029 / 12,055 | |
| Playing, `DOCKSND.VXD` of 12-17 | 73.3 | 4,731 / 4,698 / 4,851 | 111.9 s |
| At rest (after a restart) | 3.1 | 11,766 / 11,948 / 12,062 | |
| Playing, `DOCKSND.VXD` of 12-23 (md5 87dacd13) | 32.1 | 8,599 / 9,067 / 9,097 | 112.4 s |

- About 21 commands a second carry the sound. The old driver asked for room again straight after filling the
  BlueSCSI's buffer, and once more for every buffer Windows handed over.
- The new one waits for the time 2 KB take to play, with 14 KB still queued on the BlueSCSI. Between answers the
  playing position is carried on at the sound's own rate, so programs that keep time by it see no coarser clock.
- All 1,102,500 samples were played; 33 short packets counted since the firmware started, all sounds included.
- Both runs are 12 % slow. The BlueSCSI log shows 9,492-9,536 sound packets in 10 s where 10,000 is full rate,
  before any sound was sent. Not caused by the driver; not looked into.
- Not yet heard by the owner.
