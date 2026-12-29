# 2026-12-20: Wi-Fi join race, tray bars, dock printer not taken

Card, firmware `set3` (0067) at the start. Network names masked; the key never appears in the logs.

## What was seen

| log | build | what it shows |
|---|---|---|
| `bslog_1220.log` | `set3`, Bluetooth 3 | Saved key refused at 87 s and 710 s; dock cable out, so `.71` silent (3Com `.62` answered). Two USB data-sequence errors recovered by the guard; the card carried on. |
| `bslog_1220b.log` | `set3`, Bluetooth 0 | Same refusal with the radio's Bluetooth off: Bluetooth ruled out. `USB 3: configuration descriptor read failed`. |
| `bslog_1220d.log` | `set3` | Owner's tray join with the right key: refused once, then accepted. See below. |
| `bslog_join1.log` | `join1` (0068-0069) | Saved key joins first time (4.9 s). Printer chip (067B:2305) enumerated but no driver took it: `DNTEST dock` "parallel absent", and the 0065 port check counted it as started. |
| `bslog_join2.log` | `join2` (0068-0070) | Wi-Fi first time again (4.95 s), printer up at 8.9 s, no dock reset on a healthy dock. |

The saved key was wrong: 12-19's wrong-key tests ran on 0066, which kept a key after a one-second link; the
owner had not re-entered it ("already connected"). The 12-19 handoff line "the card saved the right Wi-Fi key"
was wrong.

## The owner's first join (`bslog_1220d.log`)

| ms | event |
|---|---|
| 529237 | tray join starts: leave, then join |
| 529262 | the leave's disassociation arrives after the join started; the driver's join state is cleared (`cyw43_ctrl.c`, `CYW43_EV_DISASSOC`) |
| 539238 | the reconnect timer rejoins with the **saved** key and ends the host's join as failed |
| 539916 | saved key refused once, retry in 3 s |
| 540797 | link up |
| 543589 | the 3 s retry fires after the link came up: "authentication failure" |
| 582251-595239 | owner's second join: up in 3 s, saved after 10 s |

## Fixes

- 0068: until a host's join has a result only the host's key is tried (rejoined up to 3 times when cut short);
  a link coming up cancels a pending refusal retry; info state byte bit 7 = link up (the driver reports
  "joined" from the start of a join); the signal is no longer re-read every 5 s (owner: no new polling, the
  tray reads it when the link comes up). DNTRAY: bars only with bit 7, empty otherwise.
- 0069: the network chip's "receiving" line prints the address programmed, not the one it held before.
- 0070: a device one of our drivers is for counts as started only once the driver holds it, so the 0065
  reset covers a configured but untaken device; a failed printer endpoint open is logged.

## Proven / not yet

- Proven: the USB data-sequence guard (two errors, card carried on); the tray's "key refused" message on a saved
  key (owner); no false dock reset on `join2`.
- Not yet: a tray join on 0068 (needs the owner and the key); empty bars while not connected (needs Wi-Fi in
  use, cable out); the 0070 reset (needs a start where a driver misses its device).

## From the work list (moved 12-29)

Item text as it stood before it was cut to what is left.

- **#50 First Wi-Fi join after boot reports a bad key (local, 12-07)** - 7 of 8 BlueSCSI logs since 12-04: BADAUTH, then the retry with the same key joins. Risk: patch 0015 could tell the tray "Key refused" for a right key. Patch 0017 (12-07) waits 3 s and retries: the bad-key message is gone, but the retry ends "connection failed" and the normal reconnect then joins, so the tray could still see a failure. 12-11 logs: refused in 3 of 7 saved logs (two may be one start), with and without the USB dock enumerating alongside, so not USB load. Also seen with a hub during USB start-up (12-14, recovered by ~11 s; docs/dock_hubs_2026_12_14.md). 12-20: joined first time on two flash restarts (`join1`, `join2`); that morning's refusals were a wrong saved key, not this. 12-20 re-read (W6): every refusal in the 12-20 logs was the wrong saved key, and one "failure" came 3 s after a join (the leave-then-join that 0068 fixed); both right-key starts joined in ~5 s. 12-23: the cold start joined first time (5.5 s), but a flash restart later that day had the right key refused once before the wire took over, so it stays open. -> docs/captures/2026-12-20_wifi_join/
