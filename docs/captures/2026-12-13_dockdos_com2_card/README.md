# DOCKDOS COM2 on the card, 2026-12-13

DOS boot (DOSNET, with `NETDRIVE.SYS` added), firmware `print3`, Targus ACP45EUZ dock: UDS10 serial cable on
the dock's serial port (MCT U232), the PC end (HHD COM2) held by the COMrade bridge. `DOCKDOS.COM` 5,619 bytes,
md5 6705e712c3e61a119dbd090835c8b4f9. Tests `drivers/dockdos/test/D2S.BAT`, `D2R.BAT` (`D2RX.COM`).

## Results (`D2OUT.TXT`, `D2RXO.TXT`)

- Load `/B:115200`: COM2 and LPT2 both served, COM2 at 2F8h and LPT2 at 278h in the BIOS data area;
  3,568 bytes resident. `NETDRIVE` 8,784 bytes resident alongside.
- Send: `ECHO ... >COM2`, 62 bytes (60 characters, CR LF); the dock's sent counter went 0 -> 62. The block
  went at the next `INT 14h AH=0` (`MODE COM2`), not on idle: a batch file never idles. `MODE COM2:96,N,8,1`
  kept 115200 (pinned by `/B`), LCR 03h.
- Receive: `D2RX` read 89 bytes through `INT 14h AH=2`, then a time-out (AH 80h); status `AH=3` 61h (data
  ready, transmitter empty), MSR B8h. The bytes are COMrade bridge frames from the PC (`AB 01 32 ...`),
  preceded by noise from before the line was set to 115200. Dock counters: received 89, read 89, overruns 0.

## Second run, PC end listening (owner stopped both COMrade bridges)

`D2T.BAT` with a PowerShell listener on the PC's COM2 that sent one line and Ctrl-Z after 40 s.

- 5160 -> PC: the PC received the 62-byte line exactly (`PCRX.BIN`). The idle send fired this time: sent
  before the next program ran.
- PC -> 5160: `COPY COM2 file` ended at the Ctrl-Z and holds the PC's line (`D2RX_pc.BIN`), after 304 bytes of
  COMrade frames the BlueSCSI had queued while the bridge was still running. Overruns 0.

## Not tested

- A terminal program on INT 14h; programs that drive the UART directly are not served by design.
