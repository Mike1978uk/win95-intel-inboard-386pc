# XT-IDE write waits halved (#57), card, 2026-12-21

Change: `XT_WR_FIRST_WAIT` and `XT_COMMIT_WAIT` 7000 -> 3500 passes (~700 -> ~350 us), the only
difference between the builds (byte compare: two constants, timestamps). Both are blind spins before
status polling starts, so a shorter one starts polling sooner and cannot accept a write early. Sized
from the corrected latencies in `docs/waits_audit_2026_12_20.md` (shortest first DRQ / commit ~0.4 ms).

Method: `M8IDLE 10 10 600` settle, then `tools/xtsect/XTWRITE.EXE <label>` (3 rounds, 2 MB in 32 KB
pieces, write-through, flushed). Base on boot 723 (shipped driver, sha256 `b356d423...`, code-identical
to `XTIDEMP_base.MPD`); w35 on boot 724 after a power cycle (sha256 `b6fbdf70...`, md5 `572de3ca...`).

| build | round 1 | round 2 | round 3 | mean |
|---|---|---|---|---|
| shipped (7000) | 299 | 291 | 306 | 299 KB/s |
| w35 (3500) | 308 | 314 | 319 | 314 KB/s |

+5 %, ranges do not overlap. Published as `dist/xtide_mpd/XTIDEMP.MPD`. The card keeps the old
driver as `C:\WINDOWS\SYSTEM\IOSUBSYS\XTIDEMP.BAK`.

Not separated: boot 724 also ran BlueSCSI firmware sw3 (proxy request parser only; the XT-CF path does
not cross the BlueSCSI). Not measured: read rate, which these waits do not touch.
