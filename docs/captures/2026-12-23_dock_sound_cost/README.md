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
- Both runs are 12 % slow because the measuring script opened DOS boxes while they played: next section.
- Not yet heard by the owner.

## Why it played slowly: programs starting on the 5160

An earlier version of this page blamed the wired network. That was wrong: the Wi-Fi run it was compared with had
nothing else running.

Firmware `btui8` counts the USB packets. In a slow stretch (the 100 s file, returned after 110.1 s) all 5,001 packets went out
in 5,001 ms, so the USB side and the other dock devices are not the limit; 987 of them had no sound to carry.
With nothing else running it was returned after 98.9 s on the wire (1.5 s early, see below), with every dock device attached.

`COUNT2.WAV`, 17.0 s (187,425 bytes at 11,025 a second), one run each, on the wire. SPIN loads the CPU; DOS boxes and
`DNTEST` are started in turn. Time until the program had all its buffers back:

| While it plays | `btui8`: 8 KB on the BlueSCSI | `btui10`: 32 KB, new driver |
|---|---|---|
| Nothing else | 15.9 s | 17.4 s |
| CPU fully busy | 15.8 s | not run |
| DOS boxes opened | 18.1 s (3): 2.3 s of gaps | 17.5 s (2): none |
| Windows programs started | 19.2 s (3): 3.3 s of gaps | 17.5 s (2): none |
| Paused for 2 s | not run | 19.4 s; the position stood still (12,512 twice, 1.5 s apart) |

- Each program start stops Windows handing over sound for longer than the 1.5 s that was queued. 32 KB on the
  BlueSCSI holds 3 s more at this rate, 1.5 s at 22 kHz. It is taken at the first sound, not before.
- The old driver gave the last buffer back when the BlueSCSI had taken it, 1.5 s before it was heard; a program that
  then opened the device again cut the end off. The new one waits until it has been heard, 0.4 s late at most here.
- With more queued, pausing has to stop the BlueSCSI, not only the feeding: vendor command 1Ch 48h, one byte.
