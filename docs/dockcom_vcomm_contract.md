# DOCKCOM.VXD: what a Windows 95 VCOMM port driver must do

Contract extracted for a polled, non-UART port (bytes move over SCSI vendor commands through
DAYNAIOS.VXD, `drivers/daynaport/DAYNAIOS.ASM:1-50`). No IRQ, no I/O port, VMM timer polling.

Citation key. `DDK` = `C:\Users\lycet\OneDrive\Desktop\XT_project\Windows95_ddk`.
`SER:` = `DDK\COMM\SAMPLES\SERIAL\`. `INC:` = `DDK\INC32\`.
`N95:n` = `DDK\NEW95DOC\COMM.DOC`, `DG:n` = `DDK\DOCS\DESGUIDE\COMM.DOC`, `K:n` = `DDK\DOCS\KERNEL\KERNEL.DOC`.
The .DOC files are binary Word; `n` is the line in a printable-strings extraction (runs of 6+ ASCII
bytes), good to a few lines. N95 is the newer text and wins where the two differ (it fixes
"threshold can be 1 to disable" to -1, N95:1687). `VCOMM.H` gives every port function as
`BOOL (*)()` with no arguments (`INC:VCOMM.H:93-124`); argument lists below come from N95 and the sample.
Marks: **[src]** stated in a source, **[sample]** what SERIAL.VXD does, **[infer]** my reading, untested.

## 1. Loading

**Registry** (`N95:582-599`, `DG:119-142`). Software (driver) key, `...\Services\Class\Ports\000n`:
`DevLoader=*vcomm` (always), `PortDriver=<vxd>` (loaded when a client opens the port by PortName),
`FriendlyDriver` (same, for open by FriendlyName; falls back to PortDriver), `PortSubClass` (01 serial),
`Contention` (static VxD, `*vcd` for COM), `Enumerator`, `ConfigDialog`, `EnumPropPages`, `DriverDesc`.
Hardware key, `Enum\Root\Ports\0000` for a manual port: `PortName`, `FriendlyName` (`N95:565`, `INC:REGSTR.H:665,670`).

**Flow** [src N95:603-622]. VCOMM is a static VxD and the PnP loader for class Ports. On devnode load it
remembers PortName and FriendlyName, assigns a PortName *if the devnode has resources*, calls the
contention handler if `Contention` is set, loads the Enumerator if set. It does **not** load the port driver
then. The driver is loaded when a client opens a matching name, and unloaded when its open count reaches 0.
Static port drivers (listed in `[386Enh]`) register at `Sys_Device_Init` and stay until exit (`N95:2241`);
PnP ones register at `Sys_Dynamic_Device_Init` (`N95:2274`).

**Sample** [sample]. `Declare_Virtual_Device SERIAL ... Undefined_Device_ID, VCD_Init_Order` (`SER:SERIAL.ASM:46-47`;
N95:2311 says Undefined_Init_Order). Control proc dispatches only `SYS_DYNAMIC_DEVICE_INIT` (`SER:SERIAL.ASM:153-162`).
Built `VXD SERIAL DYNAMIC` (`SER:MAKEFILE:50`), same form as `DAYNANET.DEF`. Init (`SER:SERINIT.ASM:90-121`):
`VCOMM_Get_Version` (CY = no VCOMM), create lists, then
`VxDCall _VCOMM_Register_Port_Driver, <OFFSET32 DriverControl>`; return NC. There is no
`Sys_Dynamic_Device_Exit` case: the default `clc` lets VCOMM unload it (`SER:SERIAL.ASM:161-162`).

**Order of events** [src N95:2275]: *inside* `_VCOMM_Register_Port_Driver`, before it returns, VCOMM calls
DriverControl, once per PnP port (once for a non-PnP driver). The driver checks the port exists and calls
`_VCOMM_Add_Port`. Registration returns TRUE/FALSE (`N95:165`).

**DriverControl** (C convention, no return value) [src N95:2330-2352, `SER:SERINIT.ASM:146-195`]:
`DriverControl(DWORD fCode, DWORD hDevNode, DWORD DCRefData, DWORD AllocIOBase, DWORD AllocIrq, char *name)`.
`fCode` must be `DC_Initialize` = 0 (`INC:VCOMM.INC:456`); the sample TRAPs on anything else (`SERINIT.ASM:154-161`).
`hDevNode` is 0 for a non-PnP driver. The sample's outer stub declares 3 args and the inner `InitFunction` reads 6;
the doc lists the last three as Name, AllocIOBase, AllocIrq but the sample's order is Base, Irq, name. Take the
sample's order and log all six on first run [infer].

**No resources** [src/infer]. The sample returns without adding the port when `AllocIrq == 0`
(`SERINIT.ASM:201-202`); that is the sample's policy, not a VCOMM rule. Nothing in the DDK says whether VCOMM
still calls DriverControl for a devnode with no I/O or IRQ, or what `name` is then. The doc only says VCOMM assigns
PortName when resources exist (`N95:607`). Do not copy the guard. First diagnostic: log the six arguments (or
that the call never came) with the INF of section 2, once with and once without a LogConfig.

**`_VCOMM_Add_Port`** [src N95:153, `SERINIT.ASM:325`]: `VxDCall _VCOMM_Add_Port, <DCRefData, OFFSET32 PortOpen, name>`,
C convention, TRUE/FALSE. `DCRefData` is the value VCOMM passed to DriverControl. `name` must stay valid:
the sample copies it to the VMM heap (`SERINIT.ASM:307-325`) and later string-compares it with PortOpen's name
(`SER:SERFUNC.ASM:145-154`). With one port, ignore the compare [infer]. If `name` is NULL use `"COM2"`.

**Contention handler: not needed** [infer, from src]. With none set VCOMM uses its own internal one
(`N95:627`, `DG:170`). The sample asks for it after Add_Port (`SERINIT.ASM:326-331`) and treats a NULL
handler as success: `GetCOMPort` returns NC when `ContentionHnd == 0` (`SER:SERUTIL.ASM:65-67`). A port with no
hardware has nothing to steal: omit `Contention` in the INF, skip Acquire/Release, keep `LossByte` 0 (it is the
"port was stolen" flag, `INC:VCOMM.INC:110`). PortClose must release only what PortOpen acquired (`N95:2379`).

## 2. INF: root-enumerated Ports device as COM2

No Ports-class INF is in the DDK. `INC:REGSTR.H:408` names the class key `ports`; the only INFs that set `DevLoader=*vcomm`
are the modem samples (`DDK\MODEM\SMPDATA.INF:56-85`: `DevLoader`, `PortSubClass,1,02`, `PCMCIA` adds
`PortDriver,,Serial.vxd` and `Contention,,*vcd`). `drivers/daynaport/DAYNANET.INF` shows the house style
(`Signature="$CHICAGO$"`, `Class=` by name without ClassGUID, `DestinationDirs`, `[SourceDisksFiles]`).
The following is **[infer]**, assembled from those two plus the registry list above:

```
[Version]
Signature="$CHICAGO$"
Class=Ports
Provider=%V_PROJECT%
[Manufacturer]
%V_PROJECT%=DOCK
[DOCK]
%DOCKCOM.Desc%=DOCKCOM.Inst, DOCKCOM        ; made-up ID; do not use *PNP0500 (the real COM ID)
[DOCKCOM.Inst]
CopyFiles=DOCKCOM.Copy
AddReg=DOCKCOM.Reg
;LogConfig=DOCKCOM.LC                       ; option A below
[DOCKCOM.Reg]
HKR,,DevLoader,,*vcomm
HKR,,PortDriver,,dockcom.vxd
HKR,,PortSubClass,1,01
HKR,,ConfigDialog,,serialui.dll              ; stock COM config; used by CommConfigDialog
HKR,,EnumPropPages,,"serialui.dll,EnumPropPages"
[DOCKCOM.Copy]
dockcom.vxd
[DestinationDirs]
DOCKCOM.Copy=11                               ; SYSTEM, as daynanet.vxd
;[DOCKCOM.LC]
;ConfigPriority=NORMAL
;IOConfig=2F8-2FF
```

**Picking COM2** [src N95:607-609]. With resources, PortName comes from the base address: 3F8 COM1,
2F8 COM2, 3E8 COM3, 2E8 COM4, 3220 COM3 (PS/2), any other base COM5 and up. VCOMM matches a client's
`"COM2"` against PortName (`N95:620`). Without resources VCOMM assigns none (`N95:607`), so:
- **A (declare 2F8-2FF)**: a LogConfig/`IOConfig=2F8-2FF` gives PortName COM2 by the table. Cost: the range is
  reserved in Configuration Manager; DriverControl then gets `AllocIrq = 0`. COM1 only is fitted
  on the 5160 per the project config, so 2F8 should be free; check for COMrade/bridge use of COM2 first.
- **B (write PortName yourself)**: set `PortName=COM2` (and `FriendlyName`) in the *hardware* key. HKR in a
  device AddReg lands in the software key, where `DevLoader` and `PortDriver` live (`N95:582`), so an INF
  `HKR,,PortName` probably misses the right key. Write `Enum\Root\Ports\0000` from a .REG or the setup
  tool, with the instance number checked on the machine.
Try A first (no registry hand-editing); B is the fallback. Confirm with regedit which key each value landed in.

Placement [infer]: `dockcom.vxd` in SYSTEM (11). DAYNAIOS stays in `IOSUBSYS` (12); IOS loads it at boot
(`DAYNAIOS.ASM:7-8`), so it is present before the first PortOpen.

## 3. `_PortFunctions` table (`INC:VCOMM.INC:56-82`, order matters)

All C calling convention: arguments pushed right to left, **caller pops**, result in EAX, EBX/ESI/EDI/EBP preserved
(every sample function pushes what it uses, e.g. `SER:SERFUNC.ASM:141-143`). `hPort` = the pointer PortOpen returned
(first member is `_PortData`). Return TRUE (the sample uses 1) or FALSE, with the reason in `pData.dwLastError`
(each function writes it, 0 on success, `N95:2424`). Entries for functions you do not provide must be NULL (`N95:2479`).
`PDNumFunctions` = `SIZE _PortFunctions / 4` = 23 (`SERINIT.ASM:236`; the sample table has 22 entries plus a
zero for `pPortDeviceIOCtl`, `SER:SERIAL.ASM:61-86`).
"Ints" = doc says **must be callable at interrupt time**, so it must sit in locked code (the sample puts these in
`VxD_Locked_Code_Seg`, `SER:SERFUNC.ASM:920-1859`).

| # | Function | Arguments | What VCOMM expects; sample | Polled port |
|---|---|---|---|---|
| 0 | PortSetCommState (Ints, `N95:2587`) | hPort, DCB*, ActionMask | Copy only DCB fields named by mask bits `fBaudRate`... (`INC:VCOMM.INC:426-444`); FALSE + `IE_BAUDRATE`/`IE_BYTESIZE` on bad value (`SERFUNC.ASM:996-1009,1291-1301`); `SetCom100` does the copy (`SER:SERIAL.ASM:265-354`) | Copy fields, return TRUE, drive no hardware |
| 1 | PortGetCommState | hPort, DCB* | memcpy `SIZE _DCB / 4` dwords from the stored DCB (`SERFUNC.ASM:346-374`) | Trivial |
| 2 | PortSetup | hPort, RxQ, RxLen, TxQ, TxLen | See section 5 (`SERFUNC.ASM:1330-1425`) | Needed |
| 3 | PortTransmitChar (Ints) | hPort, char | One-slot "send before the queue". FALSE with `dwLastError = IE_TRANSMITCHARFAILED (4000h)` if slot full (`SERFUNC.ASM:1450-1463`) | Needed (slot sent first in the next batch) |
| 4 | PortClose | hPort | TRUE. Waits for TX drain with timeout, frees internal queues, cancels timer, frees the port struct (`SERFUNC.ASM:388-427`, `SERIAL.ASM:1195-1239`) | Needed; cancel timer, wait out an in-flight submit |
| 5 | PortGetQueueStatus (Ints) | hPort, COMSTAT* | Fill `BitMask`, `cbInque`=QInCount, `cbOutque`=QOutCount (`SERIAL.ASM:745-785`). NULL pointer tolerated there | Needed |
| 6 | PortClearError (Ints) | hPort, COMSTAT* (may be NULL), DWORD* err | Same fill as 5; `*err = xchg(dwCommError, 0)` (`SERFUNC.ASM:1487-1511`) | Needed |
| 7 | PortSetModemStatusShadow | hPort, EventMask, BYTE* | Doc has 3 args (`N95:2914`); the sample declares 2 and stores the 2nd (the EventMask) as the shadow pointer (`SERFUNC.ASM:446-459`), which looks wrong. Only the Win16 COMM.DRV path calls it (`N95:2931`) | Return TRUE, ignore |
| 8 | PortGetProperties | hPort, COMMPROP* | memcpy a static `_COMMPROP`, then set `dwCurrentRxQueue/TxQueue` (`SERFUNC.ASM:60-80,477-502`) | Needed; values in section 7 |
| 9 | PortEscapeFunction (Ints) | hPort, func, InData, OutData* | FALSE + `IE_EXTINVALID` for unknown codes (`SERFUNC.ASM:1546,1580-1581`) | Section 7 |
| 10 | PortPurge (Ints) | hPort, queue (0 = TX, 1 = RX) | Zero that queue's Count/Get/Put (`SER:SERIAL.ASM:1269-1319`) | Needed |
| 11 | PortSetEventMask | hPort, mask, DWORD* loc | Store mask; if `loc != 0` it is the new event-word address (`SERFUNC.ASM:520-542`) | Needed |
| 12 | PortGetEventMask (Ints) | hPort, mask, DWORD* old | Under cli: `*old = events; events &= ~mask` (`SERFUNC.ASM:1615-1642`). Doc says the 3rd arg "can be NULL" (`N95:2878-2892`); the sample does not test it | Needed; test NULL |
| 13 | PortWrite (Ints) | hPort, buf, n, DWORD* written | Never blocks; see section 5 | Needed |
| 14 | PortRead (Ints) | hPort, buf, n, DWORD* read | Never blocks; see section 5 | Needed |
| 15 | PortEnableNotification | hPort, proc, refdata | Store proc and refdata; NULL disables. If enabled events are already pending, call the proc at once with CN_EVENT (`SERFUNC.ASM:559-595`) | Needed |
| 16 | PortSetReadCallBack | hPort, RxTrigger, proc, refdata | See section 6 (`SERFUNC.ASM:615-664`) | Needed |
| 17 | PortSetWriteCallBack | hPort, TxTrigger, proc, refdata | See section 6 (`SERFUNC.ASM:685-738`) | Needed |
| 18 | PortGetModemStatus (Ints) | hPort, DWORD* | Sample reads the MSR masked with `MS_Modem_Status` 00F0h (`SERFUNC.ASM:752-767`) | Return a constant (section 7) |
| 19 | PortGetCommConfig | hPort, COMMCONFIG*, DWORD* size | If `*size` too small: store required size and FALSE per N95:2522; sample returns TRUE with size only. Uses `VCOMM_Map_Ring0DCB_To_Win32` (`SERFUNC.ASM:792-840`) | Copy the sample |
| 20 | PortSetCommConfig (Ints) | hPort, COMMCONFIG*, size | `VCOMM_Map_Win32DCB_To_Ring0` then PortSetState with mask -1 (`SERFUNC.ASM:860-886`) | Copy the sample |
| 21 | PortGetWin32Error | hPort, DWORD* | Sample is an empty stub that leaves EAX unset (`SERFUNC.ASM:902-912`) | Set `*err = 0`, return TRUE |
| 22 | PortDeviceIOCtl (`INC:VCOMM.INC:80`) | n/a | NULL in the sample | NULL |

Not in the table: **PortOpen**, which is passed to `_VCOMM_Add_Port` (`N95:2496`).

## 4. PortOpen and the port struct

`_PortData *PortOpen(char *PortName, DWORD VMId, DWORD *lpError)` [src N95:2496-2512, `SERFUNC.ASM:134-138`].
`PortName` is non-NULL for open-by-name, NULL for open-by-number. Return the struct pointer, or 0 with
`*lpError` set to an `IE_*` code (`INC:VCOMM.INC:131-141`): sample uses `IE_OPEN` (-2) already open, `IE_HARDWARE`
(-10) device absent, `IE_DEFAULT` (-5) generic (`SERFUNC.ASM:122-131,170-177,302-304`). It writes `*lpError`
on success too (0). The handle VCOMM hands the client is not this pointer (`N95:2512`). The doc says call
`_VCOMM_Acquire_Port` here and `_VCOMM_Release_Port` in PortClose (`N95:2510`); we skip it (section 1).

**Layout** [src `INC:VCOMM.INC:92-129`, `INC:VCOMM.H:134-188`]: the first member of the per-port struct must be
the 148-byte `_PortData`; append driver fields after it (sample: `_PortData`, `_DCB`, then notify handles,
triggers, flags, `SER:INTERNAL.INC:20-84`). The driver fills only the `PD*` fields; VCOMM owns the rest
(`N95:2424`). On open the sample sets:

| Field | Value | Where |
|---|---|---|
| `PDLength` / `PDVersion` | `SIZE _PortData` / `010Ah` (one dword write) | `SERINIT.ASM:234` |
| `PDfunctions` / `PDNumFunctions` | table address / 23 | `SERINIT.ASM:235-236` |
| QIn/QOut Count, Get, Put | 0 (six dwords) | `SERFUNC.ASM:231-242` |
| `dwCommError`, `dwLastError`, `LossByte` | 0 | `SERFUNC.ASM:246,299-300,309` |
| DCB: `BitMask`, `XonLim`, `XoffLim`, `ByteSize` | `fBinary`, -1, -1, 8 | `SERFUNC.ASM:249-253,281` |
| DCB `XonChar`/`XoffChar` | 11h/13h | `SERINIT.ASM:237` |
| `RecvTrigger` -1, `SendTrigger` 0, `NotifyFlags` 0 | disabled thresholds | `SERFUNC.ASM:244-250` |
| event word, MSR shadow, rx-time pointers | address of `dwDetectedEvents`, `bMSRShadow`, `dwLastReceiveTime` | `SERFUNC.ASM:290-295` |

`ValidPortData` is compared with `'SMTF'` to detect "already open" (`SERFUNC.ASM:158`) but the six sample files never
write it, so VCOMM sets it [infer]; keep your own open flag. The sample allocates one port struct per port
at DriverControl and frees it in PortClose (`SERFUNC.ASM:418`, `SERINIT.ASM:359-386`); this works because VCOMM
unloads and reloads the driver around each open (`N95:621`). PortOpen does not allocate queues (QInSize stays 0
until PortSetup), so it relies on VCOMM calling SetupComm; the doc says "if you do not call this service,
the port driver uses default queues" (`N95:512`). **Allocate default queues in PortOpen** (for
example 4096 each) [infer] and let PortSetup replace them.

## 5. Queues, PortRead, PortWrite

**PortSetup(hPort, RxQ, RxLen, TxQ, TxLen)** [src N95:2623-2640, `SERFUNC.ASM:1330-1425`]. Discards queued data
(zero the six count/index dwords). If `RxQ` is NULL the driver allocates `RxLen` bytes with `_HeapAllocate(len, 0)` (or
`_HeapReallocate` if it already owns one) and remembers that it must free it; otherwise it uses the caller's
buffer. Same for TX, except `TxQ == NULL && TxLen == 0` means no TX queue (`SERFUNC.ASM:1382-1383`).
Sets `QInAddr/QInSize/QOutAddr/QOutSize`; returns TRUE; FALSE + frees RX on allocation failure.
`DAYNAIOS` needs a locked data buffer (`DAYNAIOS.ASM:21`); the VMM heap is not paged [infer], so the driver's own queue
is the buffer to hand to SCSI, never the caller's.

**Queue mechanics** [sample]. Byte rings. RX producer (the driver): store at `QInPut`, wrap to 0 at `QInSize`, `QInCount++`
(`SER:SERIAL.ASM:1838-1850`); full when `QInCount >= QInSize`, then drop and OR `CE_RXOVER` into `dwCommError`
(`SERIAL.ASM:1739-1741,1764`). RX consumer = PortRead: copy from `QInGet` in at most two pieces, then
**under cli** write `QInGet` and `QInCount -= n` (`SERIAL.ASM:942-977`). TX is the mirror: PortWrite copies at `QOutPut`
(`SERIAL.ASM:1110-1137`), the transmitter drains at `QOutGet` and decrements `QOutCount` (`SERIAL.ASM:2116-2129`).
`N95:2442` says VCOMM also modifies these fields, so keep byte-offset and count semantics exact.

**PortRead(hPort, buf, n, *nRead)** [src `N95:2696-2712`, `N95:2291`]: returns at once with up to `n` bytes. Less than `n`,
or 0, with TRUE, is normal. If `dwCommError != 0` it returns 0 bytes and FALSE with `dwLastError` set, unless the
IGNOREERRORONREADS escape was received (`SERIAL.ASM:934-937`, `SERFUNC.ASM:1751-1761`). Updates `QInGet`
(and `QInCount`). Clears the "receive notify sent" flag so a later arrival can notify again (`SERIAL.ASM:977`).

**PortWrite(hPort, buf, n, *nWritten)** [src `N95:2734-2750`, `N95:515`]: copies what fits, returns TRUE with the count even
if short. When the queue is full it sets `CE_TXFULL` in `dwCommError` and returns the partial count
(`SERIAL.ASM:1097-1099,1153-1159`, `SERFUNC.ASM:1704-1709`). Then it kicks the transmitter (`KickTx`). The no-queue branch
(`SERFUNC.ASM:1677-1697`) uses the caller's buffer directly: avoid it.

**Win32 ReadFile timeouts** [not in the DDK]. The files here say nothing about how VCOMM implements `COMMTIMEOUTS`
for `ReadFile`. What they do show: `_PortData` carries `cmto` and `lpReadRequestQueue`/`lpWriteRequestQueue`
(`INC:VCOMM.INC:123-126`) and the request services are "internal use only" (`N95:713`); when VCOMM opens a port for a
Win32 program it sends the CLRTIMERLOGIC escape, switching off the driver's own periodic notification (`N95:2831`);
it sends SETUPDATETIMEADDR so the driver can write "the most recently updated system time each time new
characters arrive" there (`N95:2836-2837`, `SER:SERIAL.ASM:1685-1687`, `SERFUNC.ASM:1574-1578`). So the Win32 timing is VCOMM's, driven by
your CN_RECEIVE callbacks and that timestamp [infer]. Whether it polls PortRead is unknown. Log PortRead/PortWrite/
callback-set calls on the first HyperTerminal run to settle it. **Update `*RxTimeAddr` with `Get_Last_Updated_System_Time` whenever
bytes are appended to the RX queue**, and honour the callback thresholds below.

## 6. Notifications

**Client callback** [src N95:818-884, `SER:SERUTIL.ASM:821-853`]: C convention, caller pops:
`proc(DWORD hPort, DWORD RefData, DWORD lEvent, DWORD lSubEvent)`, no return value. The sample pushes
subevent, event, refdata, hPort, calls, then `add esp,16`, inside `pushad/popad`. So the callback may trash registers
(preserve them yourself) and may re-enter your driver (the doc says it must be reentrant).

| lEvent | Value | RefData is the one given to | lSubEvent |
|---|---|---|---|
| CN_RECEIVE | 1 | PortSetReadCallBack | ignored (sample passes the event word) |
| CN_TRANSMIT | 2 | PortSetWriteCallBack | ignored |
| CN_EVENT | 4 | PortEnableNotification | detected enabled events, `EV_*` |

`INC:VCOMM.INC:415-417`. The client may call only asynchronous services and VCOMM calls it "at interrupt time with
interrupts enabled" (`N95:884`); for time-consuming work it schedules events.

**Where you may call it from.** `Set_Global_Time_Out` is not an async time-out: its callback runs at "unrestricted event
time", not hardware-interrupt time (`K:6403`; async ones are `Set_Async_Time_Out`, `K:6563`). A CommNotifyProc call from there is allowed (event time is less restricted than interrupt time) and has precedent: SERIAL calls `Notify_Owner` from its
100 ms `Set_Global_Time_Out` callback (`SER:SERUTIL.ASM:872-910`, `SERFUNC.ASM:1785-1819`). The callback re-arms itself
(`SERUTIL.ASM:905-910`). `DAYNANET.ASM:791` calls its own `Set_Global_Time_Out` poll callback "interrupt time"; per K:6403 it runs at event time (the code is safe either way).

**Read threshold** (`SERFUNC.ASM:615-664`): `RxTrigger == -1` disables (`N95:1687`); clamp to `QInSize`; a NULL proc
also disables (stores -1); stores proc, refdata, trigger under cli; if the RX queue is empty zero `*RxTimeAddr`.
Fire CN_RECEIVE when `QInCount >= RecvTrigger` and the "sent" bit is clear (`SERIAL.ASM:1879-1889`); clear the
bit when PortRead drains (`:977`) or the count drops below the trigger (`:1892`). The sample also has a 100 ms timer
that notifies if any byte is waiting and no notification was sent, so low-volume input is still delivered; it is
what CLRTIMERLOGIC turns off (`SERUTIL.ASM:872-898`).

**Write threshold** (`SERFUNC.ASM:685-738`): `-1` disables; stored as a low-water mark; fire CN_TRANSMIT when
`QOutCount` falls below it (`SERIAL.ASM:2138-2147`), once per rise above it (bit cleared in PortWrite when the count reaches
the trigger, `SERIAL.ASM:1138-1140`; set at registration if already below, `SERFUNC.ASM:721-726`).

**Events** [`INC:VCOMM.INC:143-160`]. Detected events are OR-ed into the word at `AddrEvtDWord` (default
`&dwDetectedEvents`; PortSetEventMask may move it). `EV_RXCHAR` 1 on every received byte (`SERIAL.ASM:1729-1730`),
`EV_TXEMPTY` 4 when the TX queue empties (`:2070-2071`), `EV_TXCHAR` 4000h per byte sent (`:2135-2136`), `EV_ERR` 80h,
`EV_CTS/DSR/RLSD` 8/10/20, `EV_BREAK` 40h. After each pass: `events &= EvtMask`; if CN_EVENT notification is enabled and
the masked word has bits that were not set before, call `proc(hPort, RefData, CN_EVENT, events)`
(`SERIAL.ASM:1469-1483`). `PortEnableNotification` replays pending events immediately (`SERFUNC.ASM:576-585`).
Everything else (EV_RXFLAG for `EvtChar1`, `SERIAL.ASM:1825-1828`) is optional.

## 7. State, properties, escapes, status

**DCB** (`INC:VCOMM.INC:196-217`, ring-0 layout, not the Win32 one; Win32 form is `INC:VCOMMW32.INC:44-62` and is
converted by `VCOMM_Map_*DCB_*`, `N95:300-320`). Baud may be a real rate or a `CBR_*` index 0FF10h.. (`INC:VCOMM.INC:219-231`).
Store the fields and return TRUE for any rate/size/parity you can ignore; HyperTerminal sets a real DCB at open.

**COMMPROP** (`SERFUNC.ASM:60-80` verbatim, 64 bytes = `SIZE _COMMPROP`, `INC:VCOMM.INC:267-287`): length 64, version 2,
service mask `SP_SERIALCOMM`, max Tx/Rx 0 (no fixed limit), max baud 10000000h (`BAUD_USER`), `PST_RS232`, capabilities
0FFh, settable params 007Fh, settable baud 1000FFFFh, data bits 0Fh, stop/parity 01F07h. Then fill
`dwCurrentRxQueue/TxQueue` from `QInSize/QOutSize`. Reporting RS-232 with a user baud makes stock tools
offer every setting; the real rate is ours to ignore [infer].

**Escapes** [src `N95:2794`: "a driver emulating a common port type should return success for extended functions that apply
to the emulated type, even if they do not apply to the hardware"]. Codes `INC:VCOMM.INC:384-412`. Return TRUE, no action:
`Dummy 0`, `SETXOFF 1`, `SETXON 2`, `SETRTS 3`, `CLRRTS 4`, `SETDTR 5`, `CLRDTR 6`, `SETBREAK 12`, `CLEARBREAK 13`.
`GETCOMBASEIRQ 10/11` returns (IRQ<<16)|base (`SER:SERUTIL.ASM:799-806`): return 0. Needed because VCOMM sends them:
`CLRTIMERLOGIC 16`, `ENABLETIMERLOGIC 21` (flip a "timer logic off" flag), `SETUPDATETIMEADDR 19`
(`InData` = DWORD* to store in `RxTimeAddr`), `IGNOREERRORONREADS 20` (PortRead skips the `dwCommError` check),
`PEEKCHAR 200` (first byte of the RX queue into `*OutData`, FALSE if empty, `SERFUNC.ASM:1547-1557`). Anything else:
FALSE with `dwLastError = IE_EXTINVALID` (-20). `GETPORTHANDLE`/`GETCLOSEPROP`/`SETCLOSEPROP` are documented
(`N95:1369-1375,2828`) but not defined in the DDK INC or handled by the sample; ignore.

**Modem status** (`INC:VCOMM.INC:178-182`): return `MS_CTS_ON|MS_DSR_ON|MS_RLSD_ON` = 00B0h, and initialise `bMSRShadow` to
the same, so `fOutxCtsFlow`/`fDsrSensitivity` programs do not stall [infer]. `PortSetCommState` then ignores the handshake bits.

**COMSTAT** (`INC:VCOMM.INC:352-363`): `BitMask` 0 is acceptable for a port with no handshake; counts from `QInCount`/`QOutCount`.
**Error word** `dwCommError` bits `CE_*` (`INC:VCOMM.INC:161-176`); PortClearError returns and clears it. Set `CE_RXOVER` when
the RX ring is full, `CE_TXFULL` when PortWrite is cut short; PortRead refuses to deliver while an error is pending, so
clear promptly (callers use `ClearCommError`).

## 8. Interrupt time, locking, critical sections

- Functions marked Ints in section 3, the notification callbacks, and anything the timer/completion path
  touches must be in locked code and data and call only async services (`N95:2309`, `K:6563`). The sample puts exactly those
  in `VxD_Locked_Code_Seg` and everything else (PortOpen, GetState, Close, SetEventMask, EnableNotification, Set*CallBack,
  GetModemStatus, Get/SetCommConfig, GetProperties) in a pageable segment (`SERFUNC.ASM:88-914`). Our `.DEF`s declare only
  `_LTEXT/_LDATA/_ITEXT/_IDATA` (`DAYNANET.DEF`): keep everything in `VxD_LOCKED_*_SEG`, as `DAYNANET.ASM:105,250` does.
  Do not use the `VxD_My_Pageable_*` macros (`INC:VCOMM.INC:458-495` maps them to locked only under `WIN31COMPAT`, which also removes
  the last four table entries and several VCOMM services).
- The sample uses no `Begin_Critical_Section`; it brackets shared-state updates with `cli`/`sti` (`SERFUNC.ASM:574-579,643-648,1679-1695`,
  `SERIAL.ASM:972-979`) and relies on the ISR having interrupts off. Our producer is a timer/completion path
  (event time), so `cli`/`sti` around the queue-count updates is enough, as in `DAYNANET.ASM:760-775` (`pushfd; cli ... popfd`).
- DAYNAIOS completion may arrive at interrupt time and before `submit` returns (`DAYNAIOS.ASM:21-24`): the callback only records
  the result and schedules work (`Schedule_Global_Event` is async, `K:1123`); do the queue copy and `CommNotifyProc` call from that event or the
  timer callback.
- `_HeapAllocate`/`_HeapFree` are used from PortSetup (locked code, called at interrupt time by contract) in the sample; allocate
  default queues in PortOpen where it is safe and avoid heap calls in PortSetup if you can [infer].
- PortClose and Sys_Dynamic_Device_Exit must cancel the poll timer (`Cancel_Time_Out`, `SERFUNC.ASM:1800-1804`) and not let a late SCSI
  completion write to freed queues; the sample frees the struct after `ManageTimer` (`SERFUNC.ASM:414-418`).

## Minimum driver

For HyperTerminal and `CreateFile/ReadFile/WriteFile` with `COMMTIMEOUTS` on COM2:

1. VxD `DYNAMIC`, `Undefined_Device_ID`; control proc answers `Sys_Dynamic_Device_Init` (register) and `Sys_Dynamic_Device_Exit`.
2. `_VCOMM_Register_Port_Driver(DriverControl)`; DriverControl: `fCode == 0` only, read six args, allocate port struct,
   `_VCOMM_Add_Port(DCRefData, PortOpen, "COM2")`. No IRQ/base guard. No contention handler.
3. INF + PortName: section 2 option A, or option B for the hardware key.
4. PortOpen: fill the table of section 4, allocate default RX/TX queues, start the poll timer, return the struct or 0 + `IE_*`.
5. PortClose (TRUE; cancel timer; free), PortSetup (own queues), PortSetCommState/GetCommState (store/return DCB, TRUE),
   PortGetProperties (sample's COMMPROP), PortGetCommConfig/SetCommConfig (via the `Map_*DCB_*` services).
6. PortRead and PortWrite, non-blocking, partial counts, ring semantics of section 5; `CE_RXOVER`/`CE_TXFULL`; `*RxTimeAddr` updated on arrival.
7. PortSetReadCallBack/SetWriteCallBack/EnableNotification/SetEventMask/GetEventMask and CN_RECEIVE/CN_TRANSMIT/CN_EVENT delivery
   from the timer or completion event, `proc(hPort, RefData, event, subevent)` cdecl, `add esp,16`.
8. PortGetQueueStatus, PortClearError, PortPurge, PortTransmitChar, PortGetModemStatus (00B0h), PortEscapeFunction (section 7 list).
9. Table: 22 entries (+ NULL DeviceIOCtl), `PDNumFunctions` 23, `PDLength = SIZE _PortData`, `PDVersion = 010Ah`.
10. Everything in locked segments; log DriverControl arguments and every PortSet*/Escape call on first run.

Open until tried on a machine: whether DriverControl runs for a resource-less devnode; whether `HKR,,PortName` reaches
the hardware key; how VCOMM implements ReadFile timeouts on top of the callbacks.
