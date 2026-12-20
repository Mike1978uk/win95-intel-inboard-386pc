# 2026-12-20: what the dock and the network cost the 5160 at rest

`tools/winlist/SPIN.EXE` counts passes of a fixed loop in 10 s windows at normal priority; anything else using the
CPU or the bus lowers the count. Card at the desktop, BlueSCSI `join2`, `M8X55`, nothing else running.
The files were copied from the agent's output; the card's copies are deleted.

| run | state | windows | mean passes / 10 s | range |
|---|---|---|---|---|
| `spin_baseline.txt` (14:15) | dock in, network cable in (wired) | 40 | 11,794 | 11,486-11,947 |
| `spin_pull.txt` (14:35), 0-130 s | dock in, cable in | 13 | 11,758 | 11,460-11,936 |
| `spin_pull.txt`, 150-270 s | cable out: Wi-Fi joined (tray bars empty, then full) | 13 | 12,140 | 12,017-12,222 |
| `spin_pull.txt`, 280-420 s | dock unplugged, Wi-Fi | 15 | 12,156 | 12,097-12,236 |

- The dock attached but idle costs nothing measurable (cable out vs dock out: 12,140 vs 12,156).
- The wired network costs about 3% and makes the count vary by 4%: the window with the cable pulled (140 s) is
  the last low one. Nothing was addressed to the 5160, so this is the home network's broadcast and multicast
  traffic passed through to Windows. On Wi-Fi the count is steady.
- Cause: both dock chips were set to receive all multicast; the Wi-Fi chip passes only registered addresses.
  Firmware 0071 (`P2H21_mc1`) passes multicast to the 5160 only when it registers one (it registers none):

| run | state | windows | mean | range |
|---|---|---|---|---|
| `spin_mc1.txt` (14:53) | dock in, cable in (AX88772, 100 Mbit/s), firmware 0071 | 30 | 12,084 | 11,944-12,144 |

  Wired is now 0.5% under Wi-Fi (was 3%), jitter 1.7% (was 4%). What is left is likely broadcasts for other
  addresses: next, the Pico passes only those about the 5160 and answers others' pings itself.
- Tray bars with the cable out: empty while joining, full on connection (owner). The join used the saved key;
  a join with the key typed in the tray is still owed.
