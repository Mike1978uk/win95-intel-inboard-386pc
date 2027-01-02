# DOS SCSI drivers: card shared with its BIOS, stuck drives, drives that ignore ATN (2027-01-02)

From the [side by side table](../../published_drivers_side_by_side_2027_01_02.md): what one DOS driver had and another did not. New versions: `T130ASPI` 6, `N53CASPI` 4, `TMCASPI` 7, `WD33ASPI` 4.
Each now shows its number when it starts.

| Fault | Before | Now |
|---|---|---|
| The card's BIOS reads a disk while a timer program calls the driver ([`TICKTEST`](../../../tools/ticktest/TICKTEST.C)) | `T130ASPI` 5 hangs the PC | 10,124 BIOS reads, 208 timer reads, 156 refused as "busy", 0 wrong |
| A drive keeps the bus after a device reset | `TMCASPI` 6 loses every drive afterwards | it resets the bus and keeps them |
| A program sends a command longer than the drive takes | `TMCASPI` 6: phase error | accepted |
| A drive ignores the attention signal (ATN) | the LUN was lost | the LUN goes in the command |

- `N53CASPI`, `TMCASPI` and `WD33ASPI` already refused calls during a BIOS disk call. `T130ASPI` does so only when it finds a Trantor BIOS, so on a card without one a network driver is not held up by another disk.
- Ignoring ATN was simulated with a [test-only change to 86Box](86box_ignore_attention_test_only.diff): with it `T130ASPI`, `N53CASPI` and `TMCASPI` pass `ASPITST`.
  In Windows `T130X.MPD` 10 and `TMCX.MPD` 5 pass `SGTEST` under it too; `N53CX.MPD` shares its source with `T130X` and was not run.

## Runs

- Standard 86Box (`version/next`, `e76a928bc`): all four pass ([1](standard_86box_dos_1.txt), [2](standard_86box_dos_2.txt)). In the first file the TMC-850M run started from the wrong disk and gave nothing; the second has it again.
- Our 86Box: [1](bed_runs_1.txt), [2](bed_runs_2.txt), [3](bed_runs_3.txt). The 8088 with the TMC-850M ran out of time there; with more time it passes (183 s).
- The 5160, `T130ASPI` 6: [output](5160_dos.txt). All 7 devices, 584 KB/s read, 364 timer reads during disk reads with none wrong or refused; DHCP at the first try and 14 of 14 pings over the BlueSCSI.
- Not run: the "before" hang on a real card, which would need a T130B with its BIOS.
