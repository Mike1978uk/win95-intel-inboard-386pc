# 86Box offers (2026-12-28)

Texts 1 to 3 approved by the owner and posted 12-28: [#10603](https://github.com/86Box/86Box/pull/10603), [#10604](https://github.com/86Box/86Box/pull/10604), [roms #734](https://github.com/86Box/roms/pull/734), under
86Box's own headings and tick list. Texts 4 and 5 (ST01) approved and posted the same day: [#10608](https://github.com/86Box/86Box/pull/10608), [roms #735](https://github.com/86Box/roms/pull/735). Checks:
[captures/2026-12-28_86box_master_checks](captures/2026-12-28_86box_master_checks/), [tmc950 gates](captures/2026-12-28_tmc950_gates/README.md).

## 1. Network cards on IRQ 9 in an XT (branch `xt-irq9-pr`)

Title: `PIC: Deliver IRQ 9 as IRQ 2 with one controller`

```
On a PC or XT, an ISA card set to IRQ 9 never interrupts, so it does not work.

Slot pin B4 is IRQ 2 on a PC/XT and IRQ 9 on an AT. With a single interrupt controller, 86Box drops everything above IRQ 7, so a card set to "IRQ 9" is silent. This change delivers it as IRQ 2, the line that pin is wired to on those machines. Machines with two controllers are not affected.

Tested on current master, with and without the change:
- IBM XT with the Inboard 386/PC, 3C509B on IRQ 9, Windows 95: without it Windows reports that the adapter is not working properly; with it the network works, and 1 MB copied each way comes back identical.
- IBM XT (8088), NE2000 8-bit on IRQ 9, DOS: DHCP times out without it; DHCP and ping work with it. On IRQ 3 it works either way.
- 486 AT (ami495), 3C509B on IRQ 9, DOS: works either way.

Not tested: other cards, PC-98 machines. The NE2000's own "IRQ 2" setting still does nothing, because that card's code skips IRQ 2; I left that alone.

We made this for our project running Windows 95 on an IBM 5160, and it lets others try that setup in 86Box. The real 5160 runs its 3C509B on this line.
```

## 2. Future Domain TMC-850M (branch `tmc950-pr`)

Title: `SCSI: Add the Future Domain TMC-850M`

```
Adds the Future Domain TMC-850M, an 8-bit ISA SCSI card built on the TMC-950 chip. It works in a PC or XT, and Windows 95 includes a driver for it.

The card is an 8 KB memory window: BIOS, 1 KB of RAM, a control/status register and a data register. It uses no I/O ports and no DMA. The BIOS address and BIOS on/off can be set in Settings.

Tested merged with current master (9b2b775f9):
- The card's BIOS v8.5 lists the disk, and an AT-class machine (ASUS ISA-386C) starts from it.
- Windows 95 with its own fd8xx.mpd, on an IBM XT with the Inboard 386/PC: 1 MB written and read back in six ways, no wrong bytes.

Tested on this branch as it is, on slightly older master (0c28b1649):
- DOS 5: FDISK /MBR and FORMAT C: /S.
- Machines without the card start as before.

Not modelled: the interrupt. The card only interrupts when a target reselects it, which the SCSI bus code does not do.
Not tested: CD-ROM drives, Windows NT, more than one card.

It needs roms/scsi/futuredomain/TMC850M.BIN; I will open a pull request in the roms repository for it.
```

## 3. The ROM, to 86Box/roms (after 2 is open)

Title: `Add the Future Domain TMC-850M BIOS`

```
Adds scsi/futuredomain/TMC850M.BIN, the v8.5 BIOS of the Future Domain TMC-850M SCSI card, for 86Box PR #<number>.

8192 bytes, SHA-256 7c4cc79969de9b038dfff39069ebe47ccace920e81d707c744f5fbc18c31d368
```

## 4. Seagate ST01 (branch `st01`)

Title: `SCSI: Add the Seagate ST01`

```
Adds the Seagate ST01, an 8-bit ISA SCSI card for the PC, XT and AT.

This builds on #10604 (Future Domain TMC-850M), so please look at that one first. The two cards' chips have the same registers at different addresses, and both cards share one source file. Until #10604 is merged, its three commits also show here; the ST01 itself is the last commit.

The card modelled is the version with the 16 KB BIOS: a 16 KB memory window with 128 bytes of RAM, and no DMA. The BIOS address and BIOS on/off can be set in Settings.

Tested merged with master (9b2b775f9):
- DOS 5 starts from the card's disk on an AT (ASUS ISA-386C) and on an IBM XT with the Inboard 386/PC.
- Windows 95 on that XT: 1 MB written and read back in six ways on a 2 GB disk, no wrong bytes. Windows 95 has no driver for this card; this used Microsoft's fd8xx.mpd with its register addresses changed.

Tested on the first version of this branch: DOS 5 FORMAT C: /S.

Not modelled: the interrupt, as in #10604.
Not tested: the older card with an 8 KB BIOS (not modelled), CD-ROM drives, or against a real card.
A disk that ends up with 64 sectors per track does not start DOS with this BIOS. 86Box reports one more than the setting, so use 62 or fewer.

It needs roms/scsi/seagate/ST01_V32.BIN; I will open a pull request in the roms repository for it.
```

## 5. Its ROM, to 86Box/roms (straight after 4)

Title: `Add the Seagate ST01 BIOS`

```
Adds scsi/seagate/ST01_V32.BIN, the v3.2 BIOS of the Seagate ST01 SCSI card, for 86Box PR #<number>.

16384 bytes, SHA-256 1d5b1e483e8f0561472c49fc4ec5f8de3abf3f21487889517c56cbb856a84bb1
```
