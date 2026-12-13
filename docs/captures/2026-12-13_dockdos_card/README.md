# DOCKDOS.COM on the card, 2026-12-13

DOS boot (DOSNET: `T130ASPI.SYS`, 3Com packet driver, `DPL.COM`), BlueSCSI firmware as on the card, Brother
M-1009 on the Targus ACP45EUZ dock's parallel port (USS720).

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
2. The printer goes into error mid-job; the 12-11 notes record the same after a dock power-up, which `print2`'s
   nInit pulse was meant to cure. Here the BlueSCSI had not restarted (printed count kept across the 5160's
   restart). Suspect: the USS720 NAKs register writes while the printer holds BUSY/ERROR, which would make 1
   follow from 2.

Next: firmware - a time-out on the control queue (abort, count a failure, call the callback with failure so
the print queue returns to idle); do not switch back to PS/2 mode after every job, only before register access;
read the printer status at the end of a job and pulse nInit when ERROR is held. Recovery UF2 before the flash.
