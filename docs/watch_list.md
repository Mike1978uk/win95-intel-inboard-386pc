# Watch list

Faults seen now and then. Nothing to do until one happens again: then capture it, never force it. Moved from the [work list](worklist.md) 2026-12-29.

- **X19 DirectDraw blue screen** *card trip* (#58) - GPF `0001:49DB` then `0E at 0137:BFF9A07C`. Card 12-02: pg640d, pg640d, pg640 -> CreateSurface fails; boot 549's "hang" was M8BENCH faulting in DIBENG Output on a pen with style FFFF (GDI heap overwritten) after a pg640d. Card soak 12-02 (pg640d, pg640, M8BENCH x6) hung in round 1 inside M8BENCH setup (ellipses into memory bitmaps; no dialog, hourglass); setup now logs each step. Second soak: pg640d/pg640 failed 3 of 8 (exit -1), round 5 hung at DirectDraw start (only the header line). Bed same sequence clean: card-only. Owner: likely resource exhaustion. Not forced again (owner 12-02): capture when one occurs (photo, M8BENCH/M8DDB step lines; M8DDB availphys reads 0 on every card run, so use M8MEM). #58 Distribution: X25 Have Disk INF (owner checks), refresh after X19. -> docs/directdraw_raise_bsod_2026_11_15.md

- **Yamaha CD-RW missing on some starts (12-23)** *local* - gone twice, 12-23 and 12-24 (start 787, scanner on), both after a T130X trial with heavy disk load; a power cycle brought it back on 12-23. Present on every other checked start. On hold (owner, 12-24): a scan. -> docs/captures/2026-12-23_t130x_large_requests/README.md

- **Freeze while SIV read the drives (12-24)** *local* - Windows froze in SIV's `[volumes]` section, mouse alive, BlueSCSI network silent. Again on start 784, soon after VistaScan's Scanner Test was opened from the network: desktop dead, mouse alive (arrow with hourglass), no scanner window, our agent gone, pings and file sharing answering on both networks. Ray (12-24) suspects SIV was waiting for the floppy drives: both are connected, were empty, and are temperamental (owner). 12-24: `DIR` of each empty drive gives an error in 8 s and Windows keeps answering, so empty drives alone are not the cause. Next: nothing planned; look when it happens again. Do not rerun SIV's save. 12-31 14:00: same signs (agent gone, ping and file sharing answering on both networks) while `TBGET` read 1 MB back from the BlueSCSI's SD card, on test firmware `ack1`; screen not seen. -> docs/captures/2026-12-31_lost_byte/README.md. -> docs/captures/2026-12-24_siv/README.md

- **X39 Hung before the taskbar** (*local*, to backlog 12-02: capture, do not force) - when it next hangs, read BOOTLOG.PRV: complete = shell/StartUp stage (M8FINE). Boots 548/549 clean, logs identical.

- **Windows restart around a BlueSCSI Toolbox restart (12-13)** *local* - likely the BlueSCSI's devices leaving the bus under running Windows; flashing from DOS avoids it. 12-21: `TBGET -reboot` hung the 5160. Record anything new if seen again. -> docs/captures/2026-12-21_sw3_flash/, docs/next_session_2026_12_14.md

- **`USER.EXE` fault at `0004:4E8E` (owner, 11-24)** *local* - dxdiag Music tab on the 5160; once in the bed, 12-29, in Add New Hardware on pressing S. Not repeated in 20 wizard tries and 10 dxdiag scroll-bar drags. -> docs/captures/2026-12-29_user_exe_fault/README.md, docs/next_session_2026_11_25.md

- **Blue screen `0D` at `0337:00003E3F` on shut down, bed (12-29)** *local* - once, after the Mach8 driver was put back at 256 colours and one restart. -> docs/captures/2026-12-29_user_exe_fault/README.md
