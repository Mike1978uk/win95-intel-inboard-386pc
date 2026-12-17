# 5160 froze when a page was printed through the dock (2026-12-17)

Dock: Targus ACP45EUZ, printer chip Prolific PL2305 (USB printer class). Printer: Brother M-1009. The December prints
used the first dock (PAEPR090, USS720 chip); no print through this dock is recorded before this one.
Test page: `PTEST.TXT`, from WordPad to "Brother text" on `DOCK:`, 2,653 bytes as sent.

| Firmware (FW time) | Result |
|---|---|
| `time1` (12:49:37) | Windows handed over all 2,653 bytes (`bsmon.txt`), then the 5160 froze, BlueSCSI light on, both networks dead. USB retries 245 a second, then the log stops; no watchdog entry (`freeze_boot_log.txt`) |
| `time1`, next boot | Not printing: USB retries 24,000 a second from 20 s, no dock network (`next_boot_log.txt`). Gone after a full power cycle |
| `usbfix1` (14:01:54) | 5160 and both networks fine, but the port refused every packet; serial reads failed at the same moment (`usbfix1_*`) |
| `usbfix2` (14:34:43) | All bytes accepted; whole 64-byte packets missing on paper (`usbfix2_page.jpg`) |
| `usbfix3` (15:22:55) | All bytes sent, none refused, 93 packets held by a busy printer (`usbfix3_*`). Paper: nothing missing, line 25 twice (`usbfix3_page.jpg`); the stray line 35 at the top is the first page's last packet, left in the printer |
| `usbfix4` (15:59:47) | Clean page (owner); 86 packets held, 0 ended late (`usbfix4_print.txt`) |
| `usbfix4`, no paper | Page held over 3 minutes with status B0; both networks, disk and Windows normal; printing resumed by itself once a sheet was loaded, all bytes sent (`usbfix4_no_paper.txt`) |

## Causes

1. **Every packet refused (fixed, `usbfix2`).** The port has three alternate settings; the chip ignores bulk data until one is
   selected. Linux's [usblp.c](https://raw.githubusercontent.com/torvalds/linux/v6.12/drivers/usb/class/usblp.c) always
   selects one when there is more than one, the bidirectional first (`usblp_select_alts`, `usblp_set_protocol`). Ours did not.
2. **Chunks lost (fixed in `usbfix3`).** A packet the busy printer does not take within 500 ms is withdrawn and
   sent again. The withdrawal left the DATA0/1 toggle advanced, so the dock acknowledged the resend as a repeat and dropped it.
   With the text driver's 12-column margin every gap on the paper falls on a 64-byte boundary. T130X is cleared: it
   moves 128 bytes at a time, and some gaps are odd multiples of 64.
3. **A packet printed twice (fixed in `usbfix4`, the case has not come up since).** The packet ended just as it was being withdrawn;
   its completion was still queued and was ignored, so it was sent again. The completion now decides. "Ended late" in the log counts these.
4. **The freeze (gone in `usbfix1`, cause not proven).** Changed together: a refused packet or failed read is retried with a
   pause instead of at once; a withdrawn transfer waits at most 1 ms for the USB controller to stop (it waited for ever with
   interrupts off, which also stops the watchdog: fits the log, but the new counter for it has not fired); queued
   transfers restart at the next frame after a failure. The same refusal then ran 3 minutes with the 5160 usable.
5. **Retries at start-up without printing.** Not seen in the four flash restarts since; no full power-up tried yet. Failing network reads now move the traffic to Wi-Fi after
   about 2 s and back when they stop. That path has not run yet.

Dock unplugged: `../2026-12-17_no_dock/README.md`.
