;******************************************************************************
;
;   DOCKCOM.VXD - COM2 on the BlueSCSI USB dock's serial port (#50)
;   https://github.com/Mike1978uk/win95-intel-inboard-386pc
;
;   A VCOMM port driver with no UART behind it. The dock's serial port is on the
;   BlueSCSI, reached by vendor commands on the DaynaPORT LUN through DAYNAIOS's
;   ring-0 API: 1C 40 status (52 bytes: MSR at 1, LSR at 2, bytes waiting to be
;   read at 12, waiting to be sent at 14), 1C 41 line settings, 1C 42 bytes to
;   send, 1C 43 received bytes behind a 2-byte count.
;
;   Nothing interrupts: while the port is open a 50 ms timer asks for the status,
;   and one command is in flight at a time. A status that shows work is followed
;   at once by the send or receive, and that by the next status, until there is
;   nothing to move. A write kicks the engine without waiting for the timer.
;   1C 42 takes part of a block and refuses the rest when the BlueSCSI's ring is
;   short of room, so a block never exceeds the free room the last status gave.
;
;   VCOMM loads this driver when COM2 is opened and unloads it at the last close
;   (registry: DevLoader=*vcomm, PortDriver=dockcom.vxd; DOCKCOM.INF). DAYNAIOS
;   completions can arrive at interrupt time, so they only schedule a global
;   event; the queues and the client's callbacks are handled from that event or
;   the timer, both event time.
;
;   HKLM\Software\DockCom "Log" (binary) holds DriverControl's arguments and the
;   counters, rewritten at each open and close.
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vmmreg.inc
        include vcomm.inc
        include vcommw32.inc
        include blockdev.inc
        include dcb.inc
        .list

DN_GET_API      equ     70000000h + 'DN'        ; DAYNAIOS private Sys_Control
API_NEXT_DCB    equ     4
API_OPEN        equ     8
API_SUBMIT      equ     12
API_CLOSE       equ     16
API_DOCK_EVENT  equ     20              ; version 3

DNREQ   struc
dr_dcb          dd      ?
dr_cdblen       db      ?
dr_dir          db      ?
dr_ior_status   dw      ?
dr_len          dd      ?
dr_timeout      dd      ?
dr_cdb          db      16 dup (?)
dr_buffer       dd      ?
dr_callback     dd      ?
dr_user         dd      ?
dr_srb_status   db      ?
dr_scsi_status  db      ?
                dw      ?
dr_xfer         dd      ?
dr_slot         dd      ?
DNREQ   ends

POLL_MS         equ     50
POLL_MAX        equ     800             ; every poll crosses the bus: a quiet line backs off to this
POLL_MAX_BELL   equ     5000            ; ... or to this once the dock event has been seen
QDEF            equ     4096            ; default queues, used until PortSetup gives others
BLK             equ     512             ; the most 1C 42 takes, and 1C 43 returns plus 2
RING_FREE       equ     1023            ; the BlueSCSI's serial send ring
MSR_FIXED       equ     MS_CTS_ON OR MS_DSR_ON OR MS_RLSD_ON

; Engine states
ST_IDLE         equ     0
ST_STATUS       equ     1
ST_LINE         equ     2
ST_SEND         equ     3
ST_RECV         equ     4

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

dc_port         _PortData <>            ; first: VCOMM's view of the port
dc_dcb          _DCB <>

dc_name         db      'COM2', 0
dc_namebuf      db      16 dup (0)
dc_reg_key      db      'Software\DockCom', 0
dc_reg_val      db      'Log', 0
dc_hkey         dd      0

dc_api          dd      0
dc_dcbp         dd      0               ; IOS DCB of the DaynaPORT LUN
dc_opened       db      0               ; DAYNAIOS opened on it
dc_open         db      0               ; COM2 open
dc_state        db      ST_IDLE
dc_ev           db      0               ; event scheduled
dc_done         db      0               ; command completed, not yet handled
dc_kick         db      0               ; a write wants the engine
dc_line_dirty   db      0               ; 1C 41 owed
dc_timer_off    db      0               ; CLRTIMERLOGIC
dc_ign_err      db      0               ; IGNOREERRORONREADS
dc_rx_sent      db      0               ; CN_RECEIVE given since the queue last drained
dc_tx_sent      db      0               ; CN_TRANSMIT given since the queue last rose
dc_closing      db      0
                db      0, 0
dc_th           dd      0               ; poll time-out handle
dc_poll_ms      dd      POLL_MS
dc_bell         db      0               ; DAYNAIOS calls dc_dock_cb for us
dc_bell_seen    db      0
dc_sent_n       dd      0               ; bytes in the 1C 42 out
dc_txchar       dd      -1              ; PortTransmitChar's byte, sent before the queue
dc_rx_trig      dd      -1
dc_rx_proc      dd      0
dc_rx_ref       dd      0
dc_tx_trig      dd      -1
dc_tx_proc      dd      0
dc_tx_ref       dd      0
dc_ev_proc      dd      0
dc_ev_ref       dd      0
dc_ev_mask      dd      0
dc_ev_addr      dd      0
dc_ev_last      dd      0               ; masked events already reported
dc_msr_addr     dd      0
dc_rxtime_addr  dd      0
dc_room         dd      0               ; free room in the BlueSCSI's send ring, last status
dc_waiting      dd      0               ; bytes waiting at the BlueSCSI, last status

; Log, as written to the registry
dc_log          label   dword
dc_lg_fcode     dd      0
dc_lg_devnode   dd      0
dc_lg_ref       dd      0
dc_lg_base      dd      0
dc_lg_irq       dd      0
dc_lg_name      dd      0
dc_lg_stage     dd      0               ; 1 DriverControl, 2 DAYNAIOS found, 3 opened, 4 port added
dc_lg_opens     dd      0
dc_lg_cmds      dd      0
dc_lg_fails     dd      0
dc_lg_rx        dd      0
dc_lg_tx        dd      0
dc_lg_over      dd      0
dc_lg_bells     dd      0               ; dock events from DAYNAIOS
dc_lg_polls     dd      0               ; timer polls
dc_log_len      equ     $ - dc_log

dc_req          DNREQ   <>
dc_buf          db      BLK dup (0)
dc_rxq          db      QDEF dup (0)
dc_txq          db      QDEF dup (0)

; _COMMPROP as the DDK serial sample reports it: RS-232, any baud
dc_props        dw      64, 2
                dd      1                       ; SP_SERIALCOMM
                dd      0, 0, 0
                dd      10000000h               ; BAUD_USER
                dd      1                       ; PST_RS232
                dd      0FFh, 07Fh, 1000FFFFh
                dw      0Fh, 01F07h
                dd      0, 0, 0, 0
                dw      0, 0                    ; wcProvChar
dc_props_len    equ     $ - dc_props

dc_funcs        dd      offset32 PortSetCommState
                dd      offset32 PortGetCommState
                dd      offset32 PortSetup
                dd      offset32 PortTransmitChar
                dd      offset32 PortClose
                dd      offset32 PortGetQueueStatus
                dd      offset32 PortClearError
                dd      offset32 PortSetModemStatusShadow
                dd      offset32 PortGetProperties
                dd      offset32 PortEscapeFunction
                dd      offset32 PortPurge
                dd      offset32 PortSetEventMask
                dd      offset32 PortGetEventMask
                dd      offset32 PortWrite
                dd      offset32 PortRead
                dd      offset32 PortEnableNotification
                dd      offset32 PortSetReadCallBack
                dd      offset32 PortSetWriteCallBack
                dd      offset32 PortGetModemStatus
                dd      offset32 PortGetCommConfig
                dd      offset32 PortSetCommConfig
                dd      offset32 PortGetWin32Error
                dd      0                       ; PortDeviceIOCtl
.errnz ($ - dc_funcs) - SIZE _PortFunctions

; Rates the dock's MCT U232 takes; others become 9600 on the BlueSCSI.
dc_cbr          dd      110, 300, 600, 1200, 2400, 4800, 9600, 14400, 19200, 0, 0, 38400
                dd      0, 0, 0, 56000, 0, 0, 0, 128000, 0, 0, 0, 256000

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device DOCKCOM, 1, 0, DOCKCOM_Control, Undefined_Device_ID, Undefined_Init_Order

Begin_Control_Dispatch DOCKCOM
        Control_Dispatch Sys_Dynamic_Device_Init, DC_Init
        Control_Dispatch Sys_Dynamic_Device_Exit, DC_Exit
End_Control_Dispatch DOCKCOM

BeginProc DC_Init
        VxDCall VCOMM_Get_Version
        jc      dci_fail
        VxDCall _VCOMM_Register_Port_Driver, <offset32 DriverControl>
        clc
        ret
dci_fail:
        stc
        ret
EndProc DC_Init

; A command still out, or its event still due, would come back into freed code:
; refuse the unload then.
BeginProc DC_Exit
        cmp     dc_ev, 0
        jne     dcx_busy
        cmp     dc_state, ST_IDLE
        jne     dcx_busy
        call    dc_untimer
        cmp     dc_opened, 0
        je      dcx_out
        mov     dc_opened, 0
        mov     eax, dc_api
        cmp     dword ptr [eax], 2              ; version 1's close freed every opener's slots
        jb      dcx_out
        push    esi
        mov     esi, dc_dcbp
        mov     ecx, 1
        call    dword ptr [eax+API_CLOSE]
        pop     esi
dcx_out:
        clc
        ret
dcx_busy:
        stc
        ret
EndProc DC_Exit

; Writes dc_log to HKLM\Software\DockCom "Log".  Not at interrupt time.
BeginProc dc_save_log
        pushad
        push    offset32 dc_hkey
        push    offset32 dc_reg_key
        push    HKEY_LOCAL_MACHINE
        VMMCall _RegCreateKey
        add     esp, 12
        or      eax, eax
        jnz     dsl_out
        push    dc_log_len
        push    offset32 dc_log
        push    REG_BINARY
        push    0
        push    offset32 dc_reg_val
        push    dc_hkey
        VMMCall _RegSetValueEx
        add     esp, 24
        push    dc_hkey
        VMMCall _RegCloseKey
        add     esp, 4
dsl_out:
        popad
        ret
EndProc dc_save_log

; void DriverControl(fCode, DevNode, DCRefData, AllocBase, AllocIrq, name), cdecl.
; Called inside _VCOMM_Register_Port_Driver. Finds the DaynaPORT LUN and opens it
; through DAYNAIOS here, where blocking is allowed, then adds the port.
BeginProc DriverControl
        push    ebp
        mov     ebp, esp
        push    ebx
        push    esi
        push    edi
        mov     eax, [ebp+8]
        mov     dc_lg_fcode, eax
        mov     eax, [ebp+12]
        mov     dc_lg_devnode, eax
        mov     eax, [ebp+16]
        mov     dc_lg_ref, eax
        mov     eax, [ebp+20]
        mov     dc_lg_base, eax
        mov     eax, [ebp+24]
        mov     dc_lg_irq, eax
        mov     eax, [ebp+28]
        mov     dc_lg_name, eax
        mov     dc_lg_stage, 1
        cmp     dword ptr [ebp+8], DC_Initialize
        jne     dct_out

        ; The port's name: VCOMM's, if it gave one, else COM2.
        mov     esi, [ebp+28]
        or      esi, esi
        jz      dct_named
        mov     edi, offset32 dc_namebuf
        mov     ecx, 15
dct_copy:
        lodsb
        stosb
        or      al, al
        jz      dct_copied
        loop    dct_copy
        mov     byte ptr [edi], 0
dct_copied:
        cmp     dc_namebuf, 0
        je      dct_named
        mov     esi, offset32 dc_namebuf
        jmp     dct_find
dct_named:
        mov     esi, offset32 dc_name

dct_find:
        push    esi
        call    dc_find_lun
        pop     esi
        mov     eax, [ebp+16]
        mov     ecx, offset32 PortOpen
        VxDCall _VCOMM_Add_Port, <eax, ecx, esi>
        or      eax, eax
        jz      dct_out
        mov     dc_lg_stage, 4
dct_out:
        call    dc_save_log
        pop     edi
        pop     esi
        pop     ebx
        pop     ebp
        ret
EndProc DriverControl

; DAYNAIOS's API and the first LUN whose INQUIRY vendor is "Dayna"; opens it.
BeginProc dc_find_lun
        cmp     dc_opened, 0
        jne     dfl_out
        xor     eax, eax
        mov     edi, offset32 dc_ios_name
        VMMCall Get_DDB
        or      ecx, ecx
        jz      dfl_out
        mov     eax, DN_GET_API
        VMMCall Directed_Sys_Control
        cmp     eax, DN_GET_API                 ; untouched: no API
        je      dfl_out
        or      eax, eax
        jz      dfl_out
        mov     dc_api, eax
        mov     dc_lg_stage, 2
        xor     edx, edx
dfl_next:
        mov     eax, dc_api
        call    dword ptr [eax+API_NEXT_DCB]
        or      eax, eax
        jz      dfl_out
        mov     edx, eax
        cmp     dword ptr [eax].DCB_vendor_id, 'nyaD'
        jne     dfl_next
        cmp     byte ptr [eax].DCB_vendor_id+4, 'a'
        jne     dfl_next
        mov     dc_dcbp, eax
        mov     esi, eax
        mov     ecx, 1
        mov     eax, dc_api
        call    dword ptr [eax+API_OPEN]
        or      eax, eax
        jnz     dfl_out
        mov     dc_opened, 1
        mov     dc_lg_stage, 3
dfl_out:
        ret
EndProc dc_find_lun

dc_ios_name     db      'DAYNAIOS'

;------------------------------------------------------------------------------
; Open and close

; _PortData *PortOpen(char *name, DWORD VMId, DWORD *lpError), cdecl.
BeginProc PortOpen
        push    ebp
        mov     ebp, esp
        push    esi
        push    edi
        mov     edx, [ebp+16]
        cmp     dc_open, 0
        je      po_free
        mov     dword ptr [edx], IE_OPEN
        jmp     po_fail
po_free:
        cmp     dc_opened, 0
        jne     po_hw
        mov     dword ptr [edx], IE_HARDWARE
        jmp     po_fail
po_hw:
        mov     dword ptr [edx], 0
        mov     edi, offset32 dc_port
        mov     ecx, SIZE _PortData
        xor     eax, eax
        rep     stosb
        mov     dc_port.PDLength, SIZE _PortData
        mov     dc_port.PDVersion, 010Ah
        mov     dc_port.PDfunctions, offset32 dc_funcs
        mov     dc_port.PDNumFunctions, SIZE _PortFunctions / 4
        mov     dc_port.QInAddr, offset32 dc_rxq
        mov     dc_port.QInSize, QDEF
        mov     dc_port.QOutAddr, offset32 dc_txq
        mov     dc_port.QOutSize, QDEF
        mov     dc_port.bMSRShadow, MSR_FIXED

        mov     edi, offset32 dc_dcb
        mov     ecx, SIZE _DCB
        rep     stosb
        mov     dc_dcb.DCBLength, SIZE _DCB
        mov     dc_dcb.BaudRate, 9600
        mov     dc_dcb.BitMask, fBinary
        mov     dc_dcb.XonLim, -1
        mov     dc_dcb.XoffLim, -1
        mov     dc_dcb.ByteSize, 8
        mov     dc_dcb.XonChar, 11h
        mov     dc_dcb.XoffChar, 13h

        mov     dc_ev_addr, offset32 dc_port.dwDetectedEvents
        mov     dc_msr_addr, offset32 dc_port.bMSRShadow
        mov     dc_rxtime_addr, offset32 dc_port.dwLastReceiveTime
        xor     eax, eax
        mov     dc_rx_proc, eax
        mov     dc_tx_proc, eax
        mov     dc_ev_proc, eax
        mov     dc_ev_mask, eax
        mov     dc_ev_last, eax
        mov     dc_timer_off, al
        mov     dc_ign_err, al
        mov     dc_rx_sent, al
        mov     dc_tx_sent, al
        mov     dc_closing, al
        mov     dc_kick, al
        dec     eax
        mov     dc_rx_trig, eax
        mov     dc_tx_trig, eax
        mov     dc_txchar, eax
        mov     dc_line_dirty, 1
        mov     dc_open, 1
        call    dc_bell_on
        inc     dc_lg_opens
        call    dc_save_log
        mov     dc_poll_ms, POLL_MS
        call    dc_timer
        mov     dc_kick, 1
        call    dc_schedule
        mov     eax, offset32 dc_port
        jmp     po_out
po_fail:
        xor     eax, eax
po_out:
        pop     edi
        pop     esi
        pop     ebp
        ret
EndProc PortOpen

; BOOL PortClose(hPort). Sends what is queued, up to about 2 s, then stops.
BeginProc PortClose
        push    esi
        mov     esi, 40
pc_drain:
        cmp     dc_port.QOutCount, 0
        jne     pc_wait
        cmp     dc_state, ST_IDLE
        je      pc_stop
pc_wait:
        dec     esi
        jz      pc_stop
        mov     eax, POLL_MS
        VMMCall Time_Slice_Sleep
        jmp     pc_drain
pc_stop:
        call    dc_bell_off
        mov     dc_closing, 1
        call    dc_untimer
        mov     esi, 300                        ; a command in flight ends by its 5 s time-out at the latest
pc_quiet:
        cmp     dc_ev, 0                        ; the driver may be unloaded after this:
        jne     pc_q2                           ; nothing of ours may still be pending
        cmp     dc_state, ST_IDLE
        je      pc_done
pc_q2:
        dec     esi
        jz      pc_done
        mov     eax, POLL_MS
        VMMCall Time_Slice_Sleep
        jmp     pc_quiet
pc_done:
        mov     dc_open, 0
        call    dc_save_log
        pop     esi
        mov     eax, 1
        ret
EndProc PortClose

;------------------------------------------------------------------------------
; State, queues, notifications: the VCOMM function table

; BOOL PortSetCommState(hPort, _DCB *, ActionMask)
BeginProc PortSetCommState
        push    esi
        mov     esi, [esp+12]
        mov     ecx, [esp+16]
        test    ecx, fBaudRate
        jz      pss_1
        mov     eax, [esi].BaudRate
        mov     dc_dcb.BaudRate, eax
pss_1:
        test    ecx, fBitMask
        jz      pss_2
        mov     eax, [esi]._DCB.BitMask
        mov     dc_dcb.BitMask, eax
pss_2:
        test    ecx, fByteSize
        jz      pss_3
        mov     al, [esi].ByteSize
        cmp     al, 5
        jb      pss_bad
        cmp     al, 8
        ja      pss_bad
        mov     dc_dcb.ByteSize, al
pss_3:
        test    ecx, fbParity
        jz      pss_4
        mov     al, [esi].Parity
        mov     dc_dcb.Parity, al
pss_4:
        test    ecx, fStopBits
        jz      pss_5
        mov     al, [esi].StopBits
        mov     dc_dcb.StopBits, al
pss_5:
        test    ecx, fXonChar
        jz      pss_6
        mov     al, [esi].XonChar
        mov     dc_dcb.XonChar, al
pss_6:
        test    ecx, fXoffChar
        jz      pss_7
        mov     al, [esi].XoffChar
        mov     dc_dcb.XoffChar, al
pss_7:
        test    ecx, fEvtChar1
        jz      pss_8
        mov     al, [esi].EvtChar1
        mov     dc_dcb.EvtChar1, al
pss_8:
        test    ecx, fXonLim
        jz      pss_9
        mov     eax, [esi].XonLim
        mov     dc_dcb.XonLim, eax
pss_9:
        test    ecx, fXoffLim
        jz      pss_10
        mov     eax, [esi].XoffLim
        mov     dc_dcb.XoffLim, eax
pss_10:
        test    ecx, fBaudRate OR fLCR
        jz      pss_ok
        mov     dc_line_dirty, 1
        mov     dc_kick, 1
        call    dc_schedule
pss_ok:
        mov     dc_port.dwLastError, 0
        pop     esi
        mov     eax, 1
        ret
pss_bad:
        mov     dc_port.dwLastError, IE_BYTESIZE
        pop     esi
        xor     eax, eax
        ret
EndProc PortSetCommState

; BOOL PortGetCommState(hPort, _DCB *)
BeginProc PortGetCommState
        push    esi
        push    edi
        mov     edi, [esp+16]
        mov     esi, offset32 dc_dcb
        mov     ecx, SIZE _DCB
        rep     movsb
        pop     edi
        pop     esi
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
EndProc PortGetCommState

; BOOL PortSetup(hPort, RxQ, RxLen, TxQ, TxLen). A NULL queue means ours, at
; most QDEF bytes.
BeginProc PortSetup
        pushfd
        cli
        mov     eax, [esp+12]
        mov     ecx, [esp+16]
        or      eax, eax
        jnz     psu_rx
        mov     eax, offset32 dc_rxq
        cmp     ecx, QDEF
        jbe     psu_rx
        mov     ecx, QDEF
psu_rx:
        jecxz   psu_tx
        mov     dc_port.QInAddr, eax
        mov     dc_port.QInSize, ecx
psu_tx:
        mov     eax, [esp+20]
        mov     ecx, [esp+24]
        or      eax, eax
        jnz     psu_tx2
        mov     eax, offset32 dc_txq
        jecxz   psu_reset                       ; no TX queue asked for: keep ours
        cmp     ecx, QDEF
        jbe     psu_tx2
        mov     ecx, QDEF
psu_tx2:
        jecxz   psu_reset
        mov     dc_port.QOutAddr, eax
        mov     dc_port.QOutSize, ecx
psu_reset:
        xor     eax, eax
        mov     dc_port.QInCount, eax
        mov     dc_port.QInGet, eax
        mov     dc_port.QInPut, eax
        mov     dc_port.QOutCount, eax
        mov     dc_port.QOutGet, eax
        mov     dc_port.QOutPut, eax
        mov     dc_port.dwLastError, eax
        popfd
        mov     eax, 1
        ret
EndProc PortSetup

; BOOL PortTransmitChar(hPort, char)
BeginProc PortTransmitChar
        cmp     dc_txchar, -1
        jne     ptc_full
        movzx   eax, byte ptr [esp+8]
        mov     dc_txchar, eax
        mov     dc_kick, 1
        call    dc_schedule
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
ptc_full:
        mov     dc_port.dwLastError, IE_TRANSMITCHARFAILED
        xor     eax, eax
        ret
EndProc PortTransmitChar

; Fills a _COMSTAT at edx if not NULL.
BeginProc dc_comstat
        or      edx, edx
        jz      dcs_out
        mov     dword ptr [edx], 0
        mov     eax, dc_port.QInCount
        mov     [edx+4], eax
        mov     eax, dc_port.QOutCount
        cmp     dc_txchar, -1
        je      dcs_out1
        inc     eax
dcs_out1:
        mov     [edx+8], eax
dcs_out:
        ret
EndProc dc_comstat

; BOOL PortGetQueueStatus(hPort, _COMSTAT *)
BeginProc PortGetQueueStatus
        mov     edx, [esp+8]
        call    dc_comstat
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
EndProc PortGetQueueStatus

; BOOL PortClearError(hPort, _COMSTAT *, DWORD *err)
BeginProc PortClearError
        mov     edx, [esp+8]
        call    dc_comstat
        xor     eax, eax
        xchg    eax, dc_port.dwCommError
        mov     edx, [esp+12]
        or      edx, edx
        jz      pce_out
        mov     [edx], eax
pce_out:
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
EndProc PortClearError

; BOOL PortSetModemStatusShadow(hPort, EventMask, BYTE *shadow)
BeginProc PortSetModemStatusShadow
        mov     eax, [esp+12]
        or      eax, eax
        jz      pms_out
        mov     dc_msr_addr, eax
        mov     byte ptr [eax], MSR_FIXED
pms_out:
        mov     eax, 1
        ret
EndProc PortSetModemStatusShadow

; BOOL PortGetProperties(hPort, _COMMPROP *)
BeginProc PortGetProperties
        push    esi
        push    edi
        mov     edi, [esp+16]
        mov     esi, offset32 dc_props
        mov     ecx, dc_props_len
        rep     movsb
        mov     edi, [esp+16]
        mov     eax, dc_port.QOutSize
        mov     [edi].dwCurrentTxQueue, eax
        mov     eax, dc_port.QInSize
        mov     [edi].dwCurrentRxQueue, eax
        pop     edi
        pop     esi
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
EndProc PortGetProperties

; BOOL PortEscapeFunction(hPort, func, InData, OutData *). Line control has no
; pins to drive here: a port that stands in for a UART says yes to it.
BeginProc PortEscapeFunction
        mov     eax, [esp+8]
        cmp     eax, CLEARBREAK
        jbe     pef_yes
        cmp     eax, CLRTIMERLOGIC
        je      pef_timeroff
        cmp     eax, ENABLETIMERLOGIC
        je      pef_timeron
        cmp     eax, SETUPDATETIMEADDR
        je      pef_timeaddr
        cmp     eax, IGNOREERRORONREADS
        je      pef_ignerr
        cmp     eax, STARTNONSTDESCAPES         ; PEEKCHAR
        je      pef_peek
        cmp     eax, IGNORESELECT
        je      pef_yes
        mov     dc_port.dwLastError, IE_EXTINVALID
        xor     eax, eax
        ret
pef_timeroff:
        mov     dc_timer_off, 1
        jmp     pef_yes
pef_timeron:
        mov     dc_timer_off, 0
        jmp     pef_yes
pef_timeaddr:
        mov     eax, [esp+12]
        or      eax, eax
        jz      pef_yes
        mov     dc_rxtime_addr, eax
        jmp     pef_yes
pef_ignerr:
        mov     dc_ign_err, 1
        jmp     pef_yes
pef_peek:
        cmp     dc_port.QInCount, 0
        je      pef_no
        mov     eax, dc_port.QInAddr
        add     eax, dc_port.QInGet
        mov     al, [eax]
        mov     edx, [esp+16]
        or      edx, edx
        jz      pef_yes
        mov     [edx], al
pef_yes:
        cmp     dword ptr [esp+8], GETCOMBASEIRQ
        je      pef_zero
        cmp     dword ptr [esp+8], GETCOMBASEIRQ1
        jne     pef_ok
pef_zero:
        mov     edx, [esp+16]
        or      edx, edx
        jz      pef_ok
        mov     dword ptr [edx], 0
pef_ok:
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
pef_no:
        xor     eax, eax
        ret
EndProc PortEscapeFunction

; BOOL PortPurge(hPort, queue): 0 transmit, 1 receive
BeginProc PortPurge
        pushfd
        cli
        xor     eax, eax
        cmp     dword ptr [esp+12], 0
        jne     ppu_rx
        mov     dc_port.QOutCount, eax
        mov     dc_port.QOutGet, eax
        mov     dc_port.QOutPut, eax
        mov     dc_txchar, -1
        jmp     ppu_out
ppu_rx:
        mov     dc_port.QInCount, eax
        mov     dc_port.QInGet, eax
        mov     dc_port.QInPut, eax
        mov     dc_rx_sent, al
ppu_out:
        popfd
        mov     dc_port.dwLastError, 0
        mov     eax, 1
        ret
EndProc PortPurge

; BOOL PortSetEventMask(hPort, mask, DWORD *loc)
BeginProc PortSetEventMask
        mov     eax, [esp+8]
        mov     dc_ev_mask, eax
        mov     eax, [esp+12]
        or      eax, eax
        jz      pse_out
        mov     dc_ev_addr, eax
pse_out:
        mov     dc_ev_last, 0
        mov     eax, 1
        ret
EndProc PortSetEventMask

; BOOL PortGetEventMask(hPort, mask, DWORD *old): returns the events and clears
; those in mask.
BeginProc PortGetEventMask
        pushfd
        cli
        mov     edx, dc_ev_addr
        mov     eax, [edx]
        mov     ecx, [esp+16]
        or      ecx, ecx
        jz      pge_clr
        mov     [ecx], eax
pge_clr:
        mov     ecx, [esp+12]
        not     ecx
        and     [edx], ecx
        and     dc_ev_last, ecx
        popfd
        mov     eax, 1
        ret
EndProc PortGetEventMask

; BOOL PortWrite(hPort, buf, n, DWORD *written). Never waits.
BeginProc PortWrite
        push    esi
        push    edi
        push    ebx
        mov     esi, [esp+20]
        mov     ebx, [esp+24]
        xor     edx, edx                        ; bytes taken
pw_loop:
        cmp     edx, ebx
        jae     pw_done
        mov     eax, dc_port.QOutCount
        cmp     eax, dc_port.QOutSize
        jae     pw_full
        mov     edi, dc_port.QOutAddr
        add     edi, dc_port.QOutPut
        mov     al, [esi+edx]
        mov     [edi], al
        inc     edx
        mov     eax, dc_port.QOutPut
        inc     eax
        cmp     eax, dc_port.QOutSize
        jb      pw_put
        xor     eax, eax
pw_put:
        mov     dc_port.QOutPut, eax
        pushfd
        cli
        inc     dc_port.QOutCount
        popfd
        jmp     pw_loop
pw_full:
        or      dc_port.dwCommError, CE_TXFULL
pw_done:
        mov     eax, [esp+28]
        or      eax, eax
        jz      pw_nocount
        mov     [eax], edx
pw_nocount:
        mov     eax, dc_port.QOutCount
        cmp     eax, dc_tx_trig
        jb      pw_kick
        mov     dc_tx_sent, 0
pw_kick:
        mov     dc_kick, 1
        call    dc_schedule
        mov     dc_port.dwLastError, 0
        pop     ebx
        pop     edi
        pop     esi
        mov     eax, 1
        ret
EndProc PortWrite

; BOOL PortRead(hPort, buf, n, DWORD *read). Never waits.
BeginProc PortRead
        push    esi
        push    edi
        push    ebx
        xor     edx, edx
        cmp     dc_ign_err, 0
        jne     pr_go
        cmp     dc_port.dwCommError, 0
        je      pr_go
        mov     dc_port.dwLastError, IE_DEFAULT
        xor     ebx, ebx
        jmp     pr_count
pr_go:
        mov     edi, [esp+20]
        mov     ebx, [esp+24]
pr_loop:
        cmp     edx, ebx
        jae     pr_done
        cmp     dc_port.QInCount, 0
        je      pr_done
        mov     esi, dc_port.QInAddr
        add     esi, dc_port.QInGet
        mov     al, [esi]
        mov     [edi+edx], al
        inc     edx
        mov     eax, dc_port.QInGet
        inc     eax
        cmp     eax, dc_port.QInSize
        jb      pr_get
        xor     eax, eax
pr_get:
        mov     dc_port.QInGet, eax
        pushfd
        cli
        dec     dc_port.QInCount
        popfd
        jmp     pr_loop
pr_done:
        mov     eax, dc_port.QInCount
        cmp     eax, dc_rx_trig
        jae     pr_ok
        mov     dc_rx_sent, 0
pr_ok:
        mov     dc_port.dwLastError, 0
        mov     ebx, 1
pr_count:
        mov     eax, [esp+28]
        or      eax, eax
        jz      pr_out
        mov     [eax], edx
pr_out:
        mov     eax, ebx
        pop     ebx
        pop     edi
        pop     esi
        ret
EndProc PortRead

; BOOL PortEnableNotification(hPort, proc, refdata)
BeginProc PortEnableNotification
        mov     eax, [esp+12]
        mov     dc_ev_ref, eax
        mov     eax, [esp+8]
        mov     dc_ev_proc, eax
        mov     dc_ev_last, 0
        mov     eax, 1
        ret
EndProc PortEnableNotification

; BOOL PortSetReadCallBack(hPort, trigger, proc, refdata)
BeginProc PortSetReadCallBack
        pushfd
        cli
        mov     eax, [esp+20]
        mov     dc_rx_ref, eax
        mov     eax, [esp+16]
        mov     dc_rx_proc, eax
        mov     ecx, [esp+12]
        or      eax, eax
        jnz     psr_trig
        or      ecx, -1
psr_trig:
        cmp     ecx, -1
        je      psr_set
        cmp     ecx, dc_port.QInSize
        jbe     psr_set
        mov     ecx, dc_port.QInSize
psr_set:
        mov     dc_rx_trig, ecx
        mov     dc_rx_sent, 0
        popfd
        mov     eax, 1
        ret
EndProc PortSetReadCallBack

; BOOL PortSetWriteCallBack(hPort, trigger, proc, refdata)
BeginProc PortSetWriteCallBack
        pushfd
        cli
        mov     eax, [esp+20]
        mov     dc_tx_ref, eax
        mov     eax, [esp+16]
        mov     dc_tx_proc, eax
        mov     ecx, [esp+12]
        or      eax, eax
        jnz     psw_set
        or      ecx, -1
psw_set:
        mov     dc_tx_trig, ecx
        mov     dc_tx_sent, 0
        popfd
        mov     eax, 1
        ret
EndProc PortSetWriteCallBack

; BOOL PortGetModemStatus(hPort, DWORD *): CTS, DSR and carrier always on, so
; programs that wait for a modem's handshake do not stall.
BeginProc PortGetModemStatus
        mov     eax, [esp+8]
        or      eax, eax
        jz      pgm_out
        mov     dword ptr [eax], MSR_FIXED
pgm_out:
        mov     eax, 1
        ret
EndProc PortGetModemStatus

; BOOL PortGetCommConfig(hPort, COMMCONFIG *, DWORD *size), as the DDK sample:
; a buffer too small gets only the size.
BeginProc PortGetCommConfig
        mov     edx, [esp+12]
        mov     ecx, SIZE _COMM_CONFIG
        cmp     dword ptr [edx], ecx
        mov     dword ptr [edx], ecx
        jb      pgc_out
        mov     edx, [esp+8]
        or      edx, edx
        jz      pgc_out
        xor     eax, eax
        mov     [edx._COMM_CONFIG.cc_dwProviderOffset], eax
        mov     [edx._COMM_CONFIG.cc_dwProviderSize], eax
        mov     [edx._COMM_CONFIG.cc_wcProviderData], al
        mov     [edx._COMM_CONFIG.cc_dwSize], ecx
        mov     [edx._COMM_CONFIG.cc_dwProviderSubType], 1      ; PST_RS232
        mov     [edx._COMM_CONFIG.cc_wVersion], 100h
        mov     eax, offset32 dc_dcb
        lea     edx, [edx._COMM_CONFIG.cc_dcb]
        VxDCall VCOMM_Map_Ring0DCB_To_Win32     ; eax ring-0 DCB, edx Win32 DCB
pgc_out:
        mov     eax, 1
        ret
EndProc PortGetCommConfig

; BOOL PortSetCommConfig(hPort, COMMCONFIG *, size)
BeginProc PortSetCommConfig
        cmp     dword ptr [esp+12], SIZE _COMM_CONFIG
        jb      psc_fail
        sub     esp, SIZE _DCB
        mov     edx, esp
        mov     eax, [esp+SIZE _DCB+8]
        lea     eax, [eax._COMM_CONFIG.cc_dcb]
        VxDCall VCOMM_Map_Win32DCB_To_Ring0     ; eax Win32 DCB, edx ring-0 DCB
        mov     edx, esp
        push    -1
        push    edx
        push    dword ptr [esp+SIZE _DCB+12]
        call    PortSetCommState
        add     esp, 12 + SIZE _DCB
        ret
psc_fail:
        mov     dc_port.dwLastError, IE_INVALIDPARAM
        xor     eax, eax
        ret
EndProc PortSetCommConfig

; BOOL PortGetWin32Error(hPort, DWORD *)
BeginProc PortGetWin32Error
        mov     eax, [esp+8]
        or      eax, eax
        jz      pgw_out
        mov     dword ptr [eax], 0
pgw_out:
        mov     eax, 1
        ret
EndProc PortGetWin32Error

;------------------------------------------------------------------------------
; The engine

; Schedules dc_event once.  Any context.  Keeps all registers.
BeginProc dc_schedule
        pushfd
        cli
        cmp     dc_ev, 0
        jne     dsc_out
        mov     dc_ev, 1
        push    esi
        push    edx
        mov     esi, offset32 dc_event
        xor     edx, edx
        VMMCall Schedule_Global_Event
        pop     edx
        pop     esi
dsc_out:
        popfd
        ret
EndProc dc_schedule

; The dock has serial bytes or room (DAYNAIOS, from an empty READ reply).
; cdecl, may run at interrupt time.
BeginProc dc_dock_cb
        inc     dc_lg_bells
        mov     dc_bell_seen, 1
        mov     dc_kick, 1
        jmp     dc_schedule
EndProc dc_dock_cb

; Ask DAYNAIOS (version 3 or later) for the dock event while the port is open.
BeginProc dc_bell_on
        mov     eax, dc_api
        cmp     dword ptr [eax], 3
        jb      dbn_out
        push    eax
        mov     eax, offset32 dc_dock_cb
        pop     edx
        call    dword ptr [edx+API_DOCK_EVENT]
        or      eax, eax
        jnz     dbn_out
        mov     dc_bell, 1
dbn_out:
        ret
EndProc dc_bell_on

BeginProc dc_bell_off
        cmp     dc_bell, 0
        je      dbf_out
        mov     dc_bell, 0
        mov     edx, dc_api
        xor     eax, eax
        call    dword ptr [edx+API_DOCK_EVENT]
dbf_out:
        ret
EndProc dc_bell_off

; DAYNAIOS completion, cdecl.  May run at interrupt time.
BeginProc dc_cb
        mov     dc_done, 1
        jmp     dc_schedule
EndProc dc_cb

BeginProc dc_timer
        push    esi
        push    edx
        mov     eax, dc_poll_ms
        xor     edx, edx
        mov     esi, offset32 dc_tick
        VMMCall Set_Global_Time_Out
        mov     dc_th, esi
        pop     edx
        pop     esi
        ret
EndProc dc_timer

BeginProc dc_untimer
        push    esi
        xor     esi, esi
        xchg    esi, dc_th
        VMMCall Cancel_Time_Out
        pop     esi
        ret
EndProc dc_untimer

; Poll time-out.  Event time.
BeginProc dc_tick
        mov     dc_th, 0
        cmp     dc_closing, 0
        jne     dtk_out
        cmp     dc_open, 0
        je      dtk_out
        pushad
        call    dc_timer
        ; Low-volume input still reaches a client that set no threshold low enough,
        ; unless VCOMM keeps the time itself (CLRTIMERLOGIC).
        cmp     dc_timer_off, 0
        jne     dtk_go
        cmp     dc_port.QInCount, 0
        je      dtk_go
        cmp     dc_rx_sent, 0
        jne     dtk_go
        cmp     dc_rx_proc, 0
        je      dtk_go
        mov     dc_rx_sent, 1
        mov     eax, CN_RECEIVE
        mov     edx, dc_rx_ref
        mov     ecx, dc_rx_proc
        call    dc_notify
dtk_go:
        cmp     dc_state, ST_IDLE
        jne     dtk_pop
        inc     dc_lg_polls
        call    dc_send_status
dtk_pop:
        popad
dtk_out:
        ret
EndProc dc_tick

; Calls the client: proc(hPort, refdata, event, subevent).  In: eax = event,
; ecx = proc, edx = refdata.  The client may change any register.
BeginProc dc_notify
        pushad
        mov     esi, dc_ev_addr
        push    dword ptr [esi]
        push    eax
        push    edx
        push    offset32 dc_port
        call    ecx
        add     esp, 16
        popad
        ret
EndProc dc_notify

; Fills dc_req for 1C <al>, ecx bytes, direction bl (1 in, 2 out) and submits it.
; CF set if DAYNAIOS refused.
BeginProc dc_submit
        push    esi
        push    edi
        mov     edi, offset32 dc_req
        push    eax
        push    ecx
        mov     ecx, SIZE DNREQ
        xor     eax, eax
        rep     stosb
        pop     ecx
        pop     eax
        mov     esi, offset32 dc_req
        mov     edx, dc_dcbp
        mov     [esi].dr_dcb, edx
        mov     [esi].dr_cdblen, 6
        mov     [esi].dr_dir, bl
        mov     [esi].dr_len, ecx
        mov     [esi].dr_timeout, 5
        mov     [esi].dr_cdb, 1Ch
        mov     [esi].dr_cdb+1, al
        mov     [esi].dr_cdb+3, ch
        mov     [esi].dr_cdb+4, cl
        mov     [esi].dr_buffer, offset32 dc_buf
        mov     [esi].dr_callback, offset32 dc_cb
        inc     dc_lg_cmds
        mov     dc_done, 0
        mov     eax, dc_api
        call    dword ptr [eax+API_SUBMIT]
        pop     edi
        pop     esi
        or      eax, eax
        jz      dsu_ok
        inc     dc_lg_fails
        mov     dc_state, ST_IDLE
        stc
        ret
dsu_ok:
        clc
        ret
EndProc dc_submit

BeginProc dc_send_status
        mov     dc_state, ST_STATUS
        mov     al, 40h
        mov     ecx, 52
        mov     bl, 1
        call    dc_submit
        ret
EndProc dc_send_status

; Global event: completions, kicks.  Event time.
BeginProc dc_event
        pushad
        mov     dc_ev, 0
        cmp     dc_state, ST_IDLE
        jne     dev_busy
        cmp     dc_kick, 0
        je      dev_out
        mov     dc_kick, 0
        cmp     dc_open, 0
        je      dev_out
        cmp     dc_closing, 0
        jne     dev_out
        call    dc_send_status
        jmp     dev_out
dev_busy:
        cmp     dc_done, 0
        je      dev_out
        mov     dc_done, 0
        mov     al, dc_req.dr_srb_status
        cmp     al, 1
        je      dev_good
        cmp     al, 12h
        je      dev_good
        inc     dc_lg_fails
        mov     dc_state, ST_IDLE               ; the timer tries again
        jmp     dev_out
dev_good:
        mov     al, dc_state
        mov     dc_state, ST_IDLE
        cmp     al, ST_STATUS
        je      dev_status
        cmp     al, ST_SEND
        je      dev_sent
        cmp     al, ST_RECV
        je      dev_recvd
        jmp     dev_next                        ; line set
dev_sent:
        call    dc_tx_done
        jmp     dev_next
dev_recvd:
        call    dc_rx_done
dev_next:
        cmp     dc_closing, 0
        jne     dev_out
        call    dc_send_status
        jmp     dev_out
dev_status:
        call    dc_after_status
dev_out:
        call    dc_events
        popad
        ret
EndProc dc_event

; A status came back: send the line settings, then bytes out, then bytes in.
BeginProc dc_after_status
        cmp     dc_closing, 0
        jne     das_out
        movzx   eax, word ptr dc_buf+14
        mov     ecx, RING_FREE
        sub     ecx, eax
        jnc     das_room
        xor     ecx, ecx
das_room:
        mov     dc_room, ecx
        movzx   eax, word ptr dc_buf+12
        mov     dc_waiting, eax
        ; Anything moving, or waiting either way, polls at once again; a quiet line doubles the interval.
        or      ax, word ptr dc_buf+14
        or      eax, dc_port.QOutCount
        jz      das_quiet
        mov     dc_poll_ms, POLL_MS
        jmp     das_err
das_quiet:
        mov     eax, dc_poll_ms
        add     eax, eax
        mov     edx, POLL_MAX
        cmp     dc_bell_seen, 0
        je      das_max
        mov     edx, POLL_MAX_BELL
das_max:
        cmp     eax, edx
        jbe     das_slow
        mov     eax, edx
das_slow:
        mov     dc_poll_ms, eax
das_err:
        mov     al, dc_buf+2                    ; LSR: overrun, parity, framing, break
        test    al, 1Eh
        jz      das_line
        test    al, 2
        jz      das_l1
        or      dc_port.dwCommError, CE_OVERRUN
das_l1:
        test    al, 4
        jz      das_l2
        or      dc_port.dwCommError, CE_RXPARITY
das_l2:
        test    al, 8
        jz      das_l3
        or      dc_port.dwCommError, CE_FRAME
das_l3:
        mov     edx, dc_ev_addr
        or      dword ptr [edx], EV_ERR
das_line:
        cmp     dc_line_dirty, 0
        je      das_tx
        mov     dc_line_dirty, 0
        call    dc_line
        jnc     das_out
das_tx:
        call    dc_tx_start
        jnc     das_out
        call    dc_rx_start
das_out:
        ret
EndProc dc_after_status

; 1C 41 from the DCB.  CF set if nothing was sent.
BeginProc dc_line
        mov     eax, dc_dcb.BaudRate
        cmp     eax, CBR_110
        jb      dln_baud
        cmp     eax, CBR_256000
        ja      dln_baud
        sub     eax, CBR_110
        mov     eax, dc_cbr[eax*4]
        or      eax, eax
        jnz     dln_baud
        mov     eax, 9600
dln_baud:
        mov     dword ptr dc_buf, eax
        mov     al, dc_dcb.ByteSize
        sub     al, 5
        and     al, 3
        cmp     dc_dcb.StopBits, ONESTOPBIT
        je      dln_par
        or      al, 4
dln_par:
        movzx   ecx, dc_dcb.Parity
        cmp     ecx, SPACEPARITY
        ja      dln_set
        or      al, dln_ptab[ecx]
dln_set:
        mov     dc_buf+4, al
        mov     dc_buf+5, 3                     ; DTR and RTS
        mov     dc_buf+6, 0                     ; no CTS flow
        mov     dc_buf+7, 0
        mov     dc_state, ST_LINE
        mov     al, 41h
        mov     ecx, 8
        mov     bl, 2
        call    dc_submit
        ret
dln_ptab        db      0, 08h, 18h, 28h, 38h
EndProc dc_line

; 1C 42 with as much of the queue as the BlueSCSI has room for.  CF set if
; nothing was sent.
BeginProc dc_tx_start
        mov     ecx, dc_port.QOutCount
        cmp     dc_txchar, -1
        je      dts_n
        inc     ecx
dts_n:
        or      ecx, ecx
        jz      dts_none
        cmp     ecx, dc_room
        jbe     dts_n2
        mov     ecx, dc_room
dts_n2:
        cmp     ecx, BLK
        jbe     dts_n3
        mov     ecx, BLK
dts_n3:
        or      ecx, ecx
        jz      dts_none
        mov     dc_sent_n, ecx
        mov     edi, offset32 dc_buf
        cmp     dc_txchar, -1
        je      dts_copy
        mov     eax, dc_txchar
        stosb
        dec     ecx
        jecxz   dts_go
dts_copy:
        mov     esi, dc_port.QOutAddr
        mov     edx, dc_port.QOutGet
dts_l:
        mov     al, [esi+edx]
        stosb
        inc     edx
        cmp     edx, dc_port.QOutSize
        jb      dts_w
        xor     edx, edx
dts_w:
        loop    dts_l
dts_go:
        mov     dc_state, ST_SEND
        mov     al, 42h
        mov     ecx, dc_sent_n
        mov     bl, 2
        call    dc_submit
        ret
dts_none:
        stc
        ret
EndProc dc_tx_start

; The 1C 42 went: take its bytes off the queue.
BeginProc dc_tx_done
        mov     ecx, dc_sent_n
        add     dc_lg_tx, ecx
        cmp     dc_txchar, -1
        je      dtd_q
        mov     dc_txchar, -1
        dec     ecx
dtd_q:
        mov     eax, dc_port.QOutGet
        add     eax, ecx
dtd_wrap:
        cmp     eax, dc_port.QOutSize
        jb      dtd_set
        sub     eax, dc_port.QOutSize
        jmp     dtd_wrap
dtd_set:
        mov     dc_port.QOutGet, eax
        pushfd
        cli
        sub     dc_port.QOutCount, ecx
        popfd
        mov     edx, dc_ev_addr
        or      dword ptr [edx], EV_TXCHAR
        cmp     dc_port.QOutCount, 0
        jne     dtd_cb
        or      dword ptr [edx], EV_TXEMPTY
dtd_cb:
        cmp     dc_tx_proc, 0
        je      dtd_out
        cmp     dc_tx_sent, 0
        jne     dtd_out
        mov     eax, dc_port.QOutCount
        cmp     eax, dc_tx_trig
        jae     dtd_out
        mov     dc_tx_sent, 1
        mov     eax, CN_TRANSMIT
        mov     edx, dc_tx_ref
        mov     ecx, dc_tx_proc
        call    dc_notify
dtd_out:
        ret
EndProc dc_tx_done

; 1C 43 for what is waiting, as far as the receive queue has room.  CF set if
; nothing was asked for.
BeginProc dc_rx_start
        mov     ecx, dc_waiting
        or      ecx, ecx
        jz      drs_none
        mov     eax, dc_port.QInSize
        sub     eax, dc_port.QInCount
        jbe     drs_full
        cmp     ecx, eax
        jbe     drs_n
        mov     ecx, eax
drs_n:
        cmp     ecx, BLK - 2
        jbe     drs_go
        mov     ecx, BLK - 2
drs_go:
        add     ecx, 2                          ; exactly what is waiting: never a short reply
        mov     dc_state, ST_RECV
        mov     al, 43h
        mov     bl, 1
        call    dc_submit
        ret
drs_full:
        or      dc_port.dwCommError, CE_RXOVER
drs_none:
        stc
        ret
EndProc dc_rx_start

; The 1C 43 came back: bytes into the receive queue. The count must fit what
; really moved: a short reply leaves an older reply's bytes in dc_buf.
BeginProc dc_rx_done
        movzx   ecx, word ptr dc_buf
        or      ecx, ecx
        jz      drd_out
        mov     eax, dc_req.dr_xfer
        sub     eax, 2
        jb      drd_bad
        cmp     ecx, eax
        ja      drd_bad
        mov     eax, dc_req.dr_len
        sub     eax, 2
        cmp     ecx, eax
        jbe     drd_take
drd_bad:
        inc     dc_lg_fails
        ret
drd_take:
        add     dc_lg_rx, ecx
        mov     esi, offset32 dc_buf+2
        mov     edi, dc_port.QInAddr
drd_l:
        mov     eax, dc_port.QInCount
        cmp     eax, dc_port.QInSize
        jb      drd_put
        or      dc_port.dwCommError, CE_RXOVER
        inc     dc_lg_over
        jmp     drd_next
drd_put:
        mov     edx, dc_port.QInPut
        lodsb
        mov     [edi+edx], al
        cmp     al, dc_dcb.EvtChar1
        jne     drd_adv
        mov     eax, dc_ev_addr
        or      dword ptr [eax], EV_RXFLAG
drd_adv:
        inc     edx
        cmp     edx, dc_port.QInSize
        jb      drd_set
        xor     edx, edx
drd_set:
        mov     dc_port.QInPut, edx
        pushfd
        cli
        inc     dc_port.QInCount
        popfd
        loop    drd_l
        jmp     drd_got
drd_next:
        inc     esi
        loop    drd_l
drd_got:
        mov     edx, dc_ev_addr
        or      dword ptr [edx], EV_RXCHAR
        VMMCall Get_Last_Updated_System_Time
        mov     edx, dc_rxtime_addr
        or      edx, edx
        jz      drd_cb
        mov     [edx], eax
drd_cb:
        cmp     dc_rx_proc, 0
        je      drd_out
        cmp     dc_rx_sent, 0
        jne     drd_out
        mov     eax, dc_rx_trig
        cmp     eax, -1
        je      drd_out
        cmp     dc_port.QInCount, eax
        jb      drd_out
        mov     dc_rx_sent, 1
        mov     eax, CN_RECEIVE
        mov     edx, dc_rx_ref
        mov     ecx, dc_rx_proc
        call    dc_notify
drd_out:
        ret
EndProc dc_rx_done

; New events in the client's mask: CN_EVENT.
BeginProc dc_events
        cmp     dc_ev_proc, 0
        je      dvs_out
        mov     edx, dc_ev_addr
        mov     eax, [edx]
        and     eax, dc_ev_mask
        mov     ecx, eax
        xor     ecx, dc_ev_last
        and     ecx, eax
        jz      dvs_out
        mov     dc_ev_last, eax
        mov     eax, CN_EVENT
        mov     edx, dc_ev_ref
        mov     ecx, dc_ev_proc
        call    dc_notify
dvs_out:
        ret
EndProc dc_events

VxD_LOCKED_CODE_ENDS

        end
