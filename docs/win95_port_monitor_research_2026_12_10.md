# Windows 95 port monitor: research, 2026-12-10

Goal: a "BlueSCSI:" print port on Win95 whose bytes we send ourselves.

- A Win95 port monitor is one 32-bit DLL exporting `InitializeMonitorEx` and `DllEntryPoint`. No 16-bit part.
- The DDK has full sample source (`LOCALMON`, the real default monitor) and a reference for every entry point.
- Entry points are not NT 4's: `InitializeMonitorEx` fills a `MONITOR` function table, as in `WINSPLP.H`.
- Install by `AddMonitor()` or by the printer INF `PortMonitor=` key. The registry key path is in `REGSTR.H`.
- Open: the exact values under `Print\Monitors\<name>` (not in the DDK), and whether our ASPI/VxD path works from the spooler process (inference only).

DDK root: `C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk` (written `DDK\` below).

## 1. Entry points and signatures

32-bit, not 16-bit. The DDK says printer drivers are 16-bit but "the Windows 95 spooler process is 32-bit code"
and a port monitor "needs to build a separate DLL that is callable by the spooler DLL"
(`DDK\DOCS\DESGUIDE\PRINTER.DOC`). The sample is built `BUILD_BITS=32` (`LOCALMON\MAKEFILE`).

Exported by name (`LOCALMON.DEF`, `PJLMON.DEF`): only `DllEntryPoint` and `InitializeMonitorEx`.
PRINTER.DOC: "Only two APIs have to be exported". The names differ from NT on purpose
("InitializeMonitorEx and OpenPortEx ... because the parameter lists ... are incompatible").
Link with `/ENTRY:DllEntryPoint`.

```
BOOL WINAPI InitializeMonitorEx(LPTSTR pRegisterRoot, LPMONITOR pMonitor);
```

`pRegisterRoot` is a full HKLM key path where the monitor may keep its own data; the spooler deletes it when
the monitor is deleted. `pMonitor` is filled with these pointers (`DDK\INC32\WINSPLP.H`, struct `_MONITOR`):

```
BOOL pfnEnumPorts(LPTSTR pName, DWORD Level, LPBYTE pPorts, DWORD cbBuf, LPDWORD pcbNeeded, LPDWORD pcReturned);
BOOL pfnOpenPort(LPTSTR pName, PHANDLE pHandle);            // port monitors
BOOL pfnOpenPortEx(LPTSTR pPortName, LPTSTR pPrinterName, PHANDLE pHandle, struct _MONITOR *pMonitor); // language monitors; set NULL
BOOL pfnStartDocPort(HANDLE hPort, LPTSTR pPrinterName, DWORD JobId, DWORD Level, LPBYTE pDocInfo);
BOOL pfnWritePort(HANDLE hPort, LPBYTE pBuffer, DWORD cbBuf, LPDWORD pcbWritten);
BOOL pfnReadPort(HANDLE hPort, LPBYTE pBuffer, DWORD cbBuffer, LPDWORD pcbRead);
BOOL pfnEndDocPort(HANDLE hPort);
BOOL pfnClosePort(HANDLE hPort);
BOOL pfnAddPort(LPTSTR pName, HWND hWnd, LPTSTR pMonitorName);
BOOL pfnConfigurePort(LPTSTR pName, HWND hWnd, LPTSTR pPortName);
BOOL pfnDeletePort(LPTSTR pName, HWND hWnd, LPTSTR pPortName);
BOOL pfnGetPrinterDataFromPort(HANDLE hPort, DWORD ControlID, LPTSTR pValueName, LPTSTR lpIn, DWORD cbIn, LPTSTR lpOut, DWORD cbOut, LPDWORD lpcbReturned);
BOOL pfnSetPortTimeOuts(HANDLE hPort, LPCOMMTIMEOUTS lpCTO, DWORD reserved /*0*/);
```

Differences from NT 4: no `InitializeMonitor`/`InitializePrintMonitor`; functions are not exported by name, only
via the table; extra `pfnGetPrinterDataFromPort` and `pfnSetPortTimeOuts`. `LOCALMON.C` sets all but `OpenPortEx`;
`PJLMON.C` (language monitor) sets the reverse. A minimal port monitor needs EnumPorts, OpenPort, StartDocPort,
WritePort, EndDocPort, ClosePort; Add/Configure/DeletePort are needed if the user adds the port by hand;
ReadPort can fail (no bi-di). Behaviour rules (PRINTER.DOC): all functions return FALSE on failure after
`SetLastError`; DeletePort is never called on an open port; the monitor "does not need to know the printer name
when OpenPort is called", it arrives in StartDocPort.

EnumPorts (`LOCALMON.C` `LocalmonEnumPorts`): Level 1 or 2 (`PORT_INFO_1`/`_2`); return
`ERROR_INSUFFICIENT_BUFFER` with `*pcbNeeded` set when `cbBuf` is too small; strings are packed from the end of
the buffer. Local ports are named with a trailing colon (`LPT1:`, `FILE:`); the sample's StartDocPort strips it.
The spooler calls all monitors in turn to build the port list.

## 2. Install, registry, Details tab

- Key path constant: `REGSTR_PATH_MONITORS "System\\CurrentControlSet\\Control\\Print\\Monitors"`
  (`DDK\INC32\REGSTR.H` line 1114; also `...\Print\Printers`, `\Providers`, `\Environments`).
- Two install methods (`DDK\DOCS\PROGUIDE\DEVINST.DOC`): Win32 `AddMonitor` (also `AddPrinterDriver`, `AddPrinter`,
  `AddPrintProcessor`), or the printer INF extensions. MS docs for AddMonitor say all monitor files must already
  be in the system directory before the call
  ([AddMonitor](https://learn.microsoft.com/windows/win32/printdocs/addmonitor), NT-era wording; not checked for Win95).
- INF: in the printer's install section, `PortMonitor = display-name, filename` (no commas in the name), e.g.
  `PortMonitor=%BS_MON%` with `BS_MON="BlueSCSI Port Monitor,BSMON.DLL"` and the DLL in `CopyFiles`.
  Default if absent: the in-box monitor in SPOOLSS.DLL (DEVINST.DOC). Related keys: `RetryTimeout` (default 15 s),
  `NotSelectedTimeout` (default 45 s).
- Details tab: the list is built from every installed monitor's `EnumPorts` (PRINTER.DOC: "calls all installed
  monitors in turn"). The "Add Port" button calls the monitor's `AddPort`, "Port Settings" calls `ConfigurePort`,
  "Delete Port" calls `DeletePort`. So a monitor that returns "BlueSCSI:" from EnumPorts shows it in the list; no
  further registration of the port is needed. Persist custom ports under `pRegisterRoot`
  (`LOCALMON` instead uses WIN.INI `[ports]`).
- Not in the DDK: the value names under `Print\Monitors\<name>` (expected `Driver=<dll>`, as on NT; unverified
  for Win95). Cheapest check: run `AddMonitor` once on a test Win95 and read the key with REGEDIT.
- Hard limit (KB Q151889, [local copy of the KB](https://techshelps.github.io/MSDN/KB/Source/win32ddk/q151889.htm)):
  LPT1-9 and COM1-9 always go to the in-box LOCALMON first and cannot be taken over. A new name like "BlueSCSI:" is fine.

## 3. Sample source

- `DDK\PRINTER\SAMPLES\SPOOLER\LOCALMON\` : full default port monitor (LOCALMON.C 48 KB, LOCALMON.H, SPLTYPES.H,
  DATA.C, UTIL.C, DIALOGS.C/.H/.DLG, HELPER.ASM, LOCALMON.DEF/.RC, MAKEFILE). Best template.
- `DDK\PRINTER\SAMPLES\SPOOLER\PJLMON\` : language monitor layered on a port monitor; shows how a stacked monitor
  receives the underlying `LPMONITOR` in `OpenPortEx` and forwards calls. We do not need it.
- `DDK\PRINTER\SAMPLES\SPOOLER\WINPRINT\` : the print processor (not needed).
- Build: `cl -DIS_32 -D_X86_ -DWIN32 ...`, link with `/SUBSYSTEM:windows /ENTRY:DllEntryPoint`, libs `winspool.lib
  libc.lib advapi32.lib mpr.lib`; needs MSVC 2.0 (`DDK\MSVC20`) or a newer MSVC with the Win95 headers.
  `LOCALMON.H` includes `INIMONPORT` as a per-port handle: the handle returned by OpenPort is just your own struct pointer.
- Public Win95 monitors as evidence of the model (no source seen): ACITS LPR "add-in Print Monitor"
  ([ACITS LPR](https://ftp.gwdg.de/pub/linux/tux/net/lprng/WINDOWS/acitsplr/acitslpr.html): port named
  `LPR:queue name`, installer needs no reboot from v2.4); IBM LPR client
  ([readme](https://public.dhe.ibm.com/printers/products/netprt/lpr/readme.txt), `INSTLPR.EXE`, reboots). Neither
  page gave file lists, registry values or bitness.

## 4. Threading and context

- SPOOL32.EXE is the spooler process (PRINTER.DOC, steps 6-7). The router, local print provider and default
  monitor are one DLL, SPOOLSS.DLL, loaded in it; our monitor DLL is loaded by SPOOLSS.DLL in that process
  (inference from "separate DLL that is callable by the spooler DLL"; the DDK does not name the loading process explicitly).
- Despooling runs on a background thread of the spooler ("background thread ... playback"), one per job; the
  print processor calls WritePrinter, which reaches `WritePort`. Several threads can call the monitor, so
  lock your tables (`LOCALMON` uses a critical section, `EnterMonSem`).
- WritePort may block. `LOCALMON` blocks inside `WriteFile`; on failure it retries in a loop until the
  not-selected (15 s) / retry (45 s `DEFAULT_TX_TIMEOUT`) timeouts expire (`TransmitTimeout`). Per PRINTER.DOC,
  on FALSE the spooler shows the user a dialog ("If an error is returned, the spooler displays a dialog box")
  and the job is retried.
- Error codes the sample sets: `ERROR_OUT_OF_PAPER`, `ERROR_IO_DEVICE`, `ERROR_NOT_READY` (device not selected),
  `ERROR_COUNTER_TIMEOUT`, `ERROR_BUSY` (StartDocPort when already open). Use these so the shell text is sensible.
  Return `*pcbWritten = 0` on failure; a partial count is allowed.
- Buffer sizes: the DDK states none. The sample's overlapped variant (compiled out) clamps each WritePort to a
  4 KB `OUT_QUEUE_SIZE`. A monitor must accept any `cbBuf` and may write less; the caller loops. Spooler may call
  `WritePort` with `cbBuf == 0` before EndDocPort (LOCALMON.C comment). Real sizes: measure with a debug counter.
- `StartDocPort`'s `pDocInfo` (Level 2, `DOC_INFO_2`) carries `pOutputFile`; if set, the sample writes to that
  file instead of the port.

## 5. VxD / ASPI from the monitor

The DDK says port monitors "typically communicate with VCOMM ... but may also call different interfaces such as
Windows Sockets, SCSI, etc." (PRINTER.DOC, component table) and that printer makers with SCSI-attached printers
"will have to develop a port monitor". So SCSI from a monitor is the intended use.
Specifics are inference, not in the DDK:
- The monitor is an ordinary Win32 DLL in a 32-bit process, so `CreateFile("\\\\.\\OURVXD")` then
  `DeviceIoControl` works as from any Win32 program (the sample itself calls `DeviceIoControl` in
  `LocalmonGetPrinterDataFromPort`). Dynamic VxDs need the VxD to be in `[386Enh]`/dynamically loadable.
- `WNASPI32.DLL` `SendASPI32Command` is callable from any 32-bit thread, subject to our own ASPI path actually
  being exposed as WNASPI32 (not yet checked here). Use the SRB's own event (post routine/event) rather than
  polling from inside the spooler so a hang is a timeout, not a frozen spooler.
- Limits to expect: WritePort runs on a spooler thread, so a SCSI command that never completes stalls that job
  and, via the port lock, others; the sample's timeout/retry pattern is the answer. No UI from worker threads
  except via the spooler's error dialog. Test on the bed first; not tested on hardware.

## 6. Simplest alternative

LOCALMON already prints to a file: StartDocPort uses `pOutputFile` or a port named as a path (anything that is not
LPT/COM, "if pPortName is actually a filename"; `LOCALMON.C` `IsFileName`), and the Add Port dialog accepts a
free name. So: point the printer at a path such as `C:\SPOOL\BS.PRN` (or `FILE:` and answer the prompt), and run a
small watcher/service that picks up each closed file and sends it over our SCSI path. Cost: no live error
reporting to the print dialog, and the job is "done" once the file is written. Alternative with proper port
semantics and no monitor: a VCOMM port driver VxD that registers a port named e.g. `LPT3`-style, which LOCALMON
then drives with `CreateFile` (`DDK\DOCS\DESGUIDE\COMM.DOC`, `_VCOMM_Register_Port_Driver`/`_VCOMM_Add_Port`);
more work than the monitor, so not recommended.

## Sources

| Source | URL / path | Gave | Did not have |
|---|---|---|---|
| WINSPLP.H | `DDK\INC32\WINSPLP.H` | `MONITOR` table, `InitializeMonitorEx`, `PRINTPROVIDOR` | comments on threading |
| REGSTR.H | `DDK\INC32\REGSTR.H` l.1111-1121 | `Print\Monitors` path | value names under it |
| LOCALMON sample | `DDK\PRINTER\SAMPLES\SPOOLER\LOCALMON\*` | full working monitor, retry/timeouts, error codes, DEF/MAKEFILE | its own registry use (uses WIN.INI) |
| PJLMON sample | `DDK\PRINTER\SAMPLES\SPOOLER\PJLMON\*` | language-monitor layering, `pRegistryPath` use | n/a |
| Printer chapters | `DDK\DOCS\DESGUIDE\PRINTER.DOC` (text extracted) | entry-point reference, spooler architecture, SPOOL32.EXE, SCSI monitor statement | sizes, Details-tab behaviour |
| INF/install | `DDK\DOCS\PROGUIDE\DEVINST.DOC` | `PortMonitor=`, `AddMonitor` install options, timeouts | registry layout |
| Samples index | `DDK\NEW95DOC\INTRO.DOC` | LOCALMON integrated in SPOOLSS.DLL | n/a |
| VCOMM | `DDK\DOCS\DESGUIDE\COMM.DOC` | port-driver alternative | n/a |
| DDK help | `DDK\DOCS\DDPR.HLP`, `DDPR.CNT` | topic list only; HLP is compressed, not decoded (text came from the .DOC copies) | HLP body text |
| KB Q151889 | https://techshelps.github.io/MSDN/KB/Source/win32ddk/q151889.htm | LPT/COM cannot be replaced; SPOOLSS.DLL holds LOCALMON | monitor install steps |
| Win95 DDK web copy | https://techshelps.github.io/MSDN/WIN95DDK/HTML/S2ECD.HTM | spooler packaging | bitness, threading |
| AddMonitor | https://learn.microsoft.com/windows/win32/printdocs/addmonitor | files in system dir before call | Win95-specific behaviour |
| ACITS LPR | https://ftp.gwdg.de/pub/linux/tux/net/lprng/WINDOWS/acitsplr/acitslpr.html | existence of a Win95 add-in print monitor | internals |
| IBM LPR | https://public.dhe.ibm.com/printers/products/netprt/lpr/readme.txt | existence of a Win95 LPR monitor | internals |
| VOGONS, old MSDN KBs | not searched beyond the above | | |
