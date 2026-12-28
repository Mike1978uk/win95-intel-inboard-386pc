# IRQ 9 on one-controller machines: bed checks, 2026-12-28

BASE = `86box_tmcmrg` build, FIXED = `86box_irq2` build (both on 9b2b775f9).
On the network = packet driver loads, mTCP DHCP gets 10.0.2.15 from SLiRP, 4/4 pings to 10.0.2.2.
Evidence per row: `irq_<run>.txt` (PKT, DHCP, PING output), `irq_<run>.cfg`, `<run>.png`.

| Machine | Card | Card IRQ (driver told) | Exe | Result | Run |
|---|---|---|---|---|---|
| ami495 (486DX) | 3C509B, 3C5X9PD | 9 (reads card, reports 2) | BASE | pass, 4/4 | `at_irq9_base` |
| ami495 (486DX) | 3C509B, 3C5X9PD | 9 (reads card, reports 2) | FIXED | pass, 4/4 | `at_irq9_fixed` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 9 (2) | BASE | fail, DHCP 3 timeouts | `xt_irq9_base` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 9 (2) | FIXED | pass, 4/4 | `xt_irq9_fixed` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 3 (3) | BASE | pass, 4/4 | `xt_irq3_base` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 3 (3) | FIXED | pass, 4/4 | `xt_irq3_fixed` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 2 (2) | BASE | fail, DHCP 3 timeouts | `xt_irq2_base` |
| ibmxt86 (8088) | NE2000 8-bit, NE2000XT.COM | 2 (2) | FIXED | fail, DHCP 3 timeouts | `xt_irq2_fixed` |

The `irq = 2` rows were an added control: the card option "IRQ 2" does not work on the XT with either exe. Not diagnosed.

3C509B was not used on the XT: 3Com's 3C5X9PD requires a 286, and the Crynwr `3c509.com` source
(`references/3c509b_nestor/tail.asm`) rejects interrupt numbers above 7 on one-controller machines (not run).
NE2000XT.COM came from `tools/microweb/dl_v2.1/freedos.boot.disk.720K.img`.

Not tested: IRQ 5, other cards, other machines (PC, Inboard), Windows.
