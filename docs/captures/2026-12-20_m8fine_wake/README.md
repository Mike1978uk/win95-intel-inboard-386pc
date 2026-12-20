# 2026-12-20: M8FINE woken by the driver, no polling

M8FINE asked the driver every 250 ms while it had work and once a second when it had none, all day, crossing the
bus each time. Now, once a pass finds nothing to refine, M8FINE sleeps on a Win32 event; `M8FINE.VXD`
(`tools/fb16test/M8FINEV.ASM`, loaded by M8FINE, the DAYNAIOS doorbell pattern) sets it when the driver rings its
protected-mode API, found by name (INT 2Fh 1684h, BX=0). The driver rings at the next call on the screen after a
piece that can be refined lost its fine dither. Without the VxD M8FINE behaves as before.

Card, 800x600x16, `M8FINE 250 all` logging every call:

| driver | ring when | idle log |
|---|---|---|
| `M8X56` | any drawing call | woke every ~5.5 s, 4 calls, nothing to do |
| `M8X57` | drawing on the screen only | same: something touches the screen every ~5.5 s |
| `M8X58` | a piece lost its fine mark | same: the 5.5 s caller forgets pieces (fingerprint cleared, never refined) |
| `M8X59` | a refinable piece lost its fine mark | **no call for 88 s** until Notepad opened; refined it and the restored desktop, then waited |

`M8X59`: bench against `M8X56` geomean 1.010, pixels same in all tests. `SPIN` 120 s with M8FINE waiting: mean
12,316 loop passes per 10 s (12,206 with M8FINE asking once a second, firmware 0072; `../2026-12-20_idle_cost/`).
A change followed by no further screen call waits for the next one (clock, tray) to be refined: cosmetic.
Not found: what touches the screen every 5.5 s and forgets pieces there (tray or agent icon drawn directly).
