# Win95 print port to the ET-2850, 2026-12-10

`WORDPAD_TEXT.PRN`: two lines of text from WordPad, DeskJet 500C driver, through `BLUESCSI:` (`drivers/bsmon/`).
It is a regression input for `tools/print/pcl3pwg_c/test.sh`.

- First print (Wi-Fi): one line, then the top of the next. The 500C driver sends text rows as one combined
  command, `ESC*b12w<data>63w<data>...`, ended by the next ESC rather than an uppercase letter. Both converters
  took that ESC as the terminator and lost the following command (a `*b#Y` skip and its rows). The 12-07
  `DJ_TEST.PRN` test page was garbled the same way; the colour page has no text rows. Fixed in
  `pcl3_to_pwg.py`, `pcl3pwg.c` and firmware 0035; 48 of 48 C-vs-Python conversions match.
- Second print (firmware `P2H21_pcl4`): the card had joined the dock's wire. Converted to 27,619 bytes (same as the
  PC), `sending PRINT.PWG`, then nothing: no frames from the card's own stack, no failure or timeout. After the
  owner pulled the dock cable: `Wired Ethernet lost link: back to Wi-Fi`, the stuck send ended with lwIP error -13.
  Reprinted over Wi-Fi: both lines correct (owner).
- Cause of the hang: `platform_network_poll()` returned before `proxy_poll()` on the wired path (since 0028), so the
  Pico never sent ARP for the gateway nor fed its stack. Firmware 0036 (`P2H21_wire1`) calls it there too; printed
  over the dock 12-10, IPP status 0. The stuck send's idle check never fired for the same reason: lwIP's timers
  (`sys_check_timeouts()`) run only from `proxy_poll()`. Checked 12-10 with the printer off: the job failed in under 100 s, lwIP error -13 (the
  connection attempt gave up first), and went to `FAILED.PWG`.
- The partial print's boot had joined Wi-Fi and never logged a wired link, with the cable in: which link the card
  ends on varies between boots.
