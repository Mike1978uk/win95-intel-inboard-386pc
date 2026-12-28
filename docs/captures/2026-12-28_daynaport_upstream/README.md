# DaynaPORT SCSI/Link for 86Box: tests, 2026-12-28

`net_daynaport.c` from our fork without the DaynaPORT+ extras, on 86Box `version/next` (16350c46d). Branch `daynaport-pr` in `86box_dayna`, not pushed.
IBM XT with the Inboard 386/PC, Windows 95, Seagate ST01 with [`TMCX.MPD`](../../../dist/tmc850_st01/), DaynaPORT on ID 5 with `DAYNANET.VXD`, SLiRP network.

| Test | Result |
|---|---|
| Windows finds the DaynaPORT and gets an address by DHCP | yes |
| 1 MB each way | identical; 29 KB/s in, 57 KB/s out |
| 1 MB each way while `SGTEST` runs on a disk on the same card | identical, 32 and 48 KB/s; disk PASS |
| 256 KB each way after moving to the newest `version/next` | identical |
| Hard reset, then the network again | yes, 256 KB each way identical |
| A machine without a DaynaPORT (IBM XT, TMC-850M, DOS) | starts and runs as before |

First use of our TMC-850/ST01 Windows driver with the DaynaPORT: it works.

**Not tested:** Dayna's own DOS and Mac drivers, a real DaynaPORT beside it, other SCSI cards.

## Found on the way

- **Plain 86Box stops Windows with our T130B driver `T130X.MPD`, DaynaPORT or not.** Its T130B lacks the interrupt when a device selects the card and the
  disconnects that our fork has. The published driver was the one tested. To do: offer those T130B changes to 86Box, or let the driver do without.
- `version/next` does not build at 16350c46d: `SettingsPcmcia` has two destructors. Worked round locally, left out of the commit;
  someone else's fix is open: [#10618](https://github.com/86Box/86Box/pull/10618).
- To move a DaynaPORT to another SCSI card in Windows 95: remove it in Network first, or Windows refuses the second one ("only 1 instance").
