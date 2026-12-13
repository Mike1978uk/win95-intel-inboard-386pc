# DOCKDOS.COM on the card, 2026-12-13

DOS boot (DOSNET: `T130ASPI.SYS`, 3Com packet driver, `DPL.COM`), BlueSCSI firmware as on the card, Brother
M-1009 on the Targus PAEPR090 dock's parallel port (USS720).

## Results

- Load: `LPT2 -> BlueSCSI dock printer, ID 5 LUN 1`; LPT2 set at 278h; `MEM /C` 2,016 bytes resident (first
  build; the idle-send build is about 60 bytes more). Second load refused ("already loaded").
- `COPY DDTEST.TXT LPT2` (1,603 bytes, plain text, CR LF, form feed at the end): "1 file(s) copied". All 1,603
  bytes reached the BlueSCSI queue (`/S`: 320 printed + 1,283 waiting).
- Printer: printed the first two lines, then stood in error; after the owner power-cycled it the rest printed,
  nothing lost (`/S` later: 1,603 printed, queue empty).
- Idle send (a 45-byte line with no form feed): in the queue before the next `/S`, without a form feed. Then a
  1-byte form feed: 46 waiting.
- Those 46 bytes did not print. Queue state 05h (switching the USS720 back to PS/2 mode after the job) for
  minutes; `/S`: USB control requests 1 queued, in flight 04h (USS_SET_REG), 0 failed. The ECR write sent at
  the end of the 1,603-byte job never completed or failed: the dock's control queue is wedged.

## Reading

`DOCKDOS` delivers: every byte reached the BlueSCSI, by form feed and by idle send. The faults are in the
firmware's print queue:

1. A control request to the USS720 that never completes wedges every later request (TinyUSB control transfers
   have no time-out). The firmware logs it after 2 s (`usb_dock.cpp`, `cq_stuck_logged`) but does nothing.
2. The printer is fed one sheet at a time by hand (owner): after a page it is out of paper until the next
   sheet goes in, and a page takes minutes. The mid-job "error" is first of all paper-out (or a part-used
   sheet); the 46 bytes wait for a sheet after the first page's form feed. Suspect: the USS720 NAKs register
   writes while the printer reports paper-out/BUSY, so a paper-out wedges the whole dock control queue
   (serial too) instead of only waiting.

Next: firmware - a time-out on the control queue (abort, count a failure, call the callback with failure so
the print queue returns to idle); do not switch back to PS/2 mode after every job, only before register access;
report paper-out (USS720 status PE) in the status reply so `DOCKDOS` returns INT 17h bit 5 (DOS: "out of
paper") and BSMON can tell the print dialog; no nInit pulse for paper-out. Recovery UF2 before the flash.

## After the fix (`print3`: patch 0042 + `tinyusb-0.21-rp2-abort-xfer.patch`, `DOCKDOS` 3,347 bytes)

- Flashed with the corrected `card_flash.ps1` (staged `FWB2BBF3.BIN` = the `print3` md5). The DaynaPORT agent
  came back by itself after about 2 minutes, no Windows restart.
- Short page (164 bytes, form feed) to LPT2 with the printer out of paper: `/S` state 63h (paper out, error), 148
  waiting, 16 printed; USB control requests 0 queued, none in flight, 0 failed. No wedge.
- Sheet loaded: paper out cleared, still error (printer offline). ON LINE pressed: two more lines printed (112
  bytes taken), then error again, 52 waiting; ON LINE no longer clears it.
- Brother M-1009 quirk, not the port: after an offline the printer prints a line or two and faults until power
  cycled; the same symptom after dock power-up was cleared on 12-11 by an nInit pulse at port set-up. The M-1109
  manual (same family; `references/brother_m1109/`, appendix B "SLCT, BUSY and FAULT") lists paper empty, "motor
  abnormal operation" and the ON LINE key as what takes it offline. Possible fix, not built (owner: not worth
  hours): pulse nInit when paper-out clears and hold data until then.
