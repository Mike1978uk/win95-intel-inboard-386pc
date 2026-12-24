# Future Domain TMC-950: Simon's SCSI card, and what a Windows driver for it needs

Simon's IBM 5150 (Inboard 386/PC) loads `DCAM950.EXE` for his Future Domain card, so its chip is most likely a
TMC-950. Vortex (VOGONS, 2026-12-24): that chip is on the cards sold as TMC-850, and the Seagate ST01 is its close relative.

## The hardware

From `FD8XX.C` / `FD8XX.H`, NT 3.51 DDK, `DDK\SRC\STORAGE\MINIPORT\FD8XX`
([disc](https://archive.org/details/ntddk-351); Microsoft and Future Domain copyright: read for facts, no code taken).

| Item | Value |
|---|---|
| Access | memory, an 8 KB area. No DMA, no I/O ports |
| Control (write) and status (read) | base + 1C00h |
| SCSI data | base + 1E00h, a 512-byte window, one register |
| Interrupt | optional, 5 by default |

- **Handshake:** the card holds the bus until the drive is ready, but only for one memory refresh period. A drive slower
  than that puts the card a byte ahead ("dribbling drive"). The sample asks for the first 16 bytes of a block one at a
  time, and the last one.
- **Copying** is a byte at a time in the sample, and requests already go to 64 KB.

## Compared with our T130B driver

Same SCSI logic, different card: no FIFO blocks and no I/O ports. What could carry over is the driver frame, disconnect
handling, waits by interrupt, and wider moves (not known to work on this chip).

## Order

1. Get Windows' own `fd8xx.mpd` to start on his machine. It is the same design as the sample, and free.
2. Measure it there. Only then is a driver of ours worth starting.
3. 86Box has no Future Domain or ST01 card (its `src/scsi` list checked 2026-12-24). The chip is small, so a model is possible
   from the manual, but a model shows whether a driver works, not how fast it is on his card.
