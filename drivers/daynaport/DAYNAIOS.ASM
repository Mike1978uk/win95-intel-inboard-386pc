;******************************************************************************
;
;   DAYNAIOS.VXD - SCSI command layer for the DaynaPORT (#50)
;   https://github.com/Mike1978uk/win95-intel-inboard-386pc
;
;   Sends a CDB to any SCSI device through IOS as an IOR_SCSI_PASS_THROUGH, the
;   path WNASPI32 takes, so it reaches the device through whichever miniport owns
;   the adapter. The NDIS driver sits on top of it; Win32 programs reach it
;   through DeviceIoControl on \\.\DAYNAIOS.
;
;   Lives in SYSTEM\IOSUBSYS: IOS loads it at boot and it registers for the ILB.
;   It inserts into no calldown chain, so it never sees anyone else's requests.
;
;   Ring-0 API. A VxD finds DAYNAIOS with Get_DDB by name, then sends it
;   Directed_Sys_Control DN_GET_API; eax returns the table at dn_api:
;     +0  version (3)
;     +4  next_dcb   edx = previous DCB or 0          -> eax = next DCB or 0
;     +8  open       esi = DCB, ecx = slots (1-4)      -> eax = 0 or error
;     +12 submit     esi = DNREQ                       -> eax = 0 or error
;     +16 close      esi = DCB, ecx = slots            -> eax = 0
;     +20 dock_event eax = callback or 0               -> eax = 0, or busy
;   The dock event: an empty DaynaPORT READ reply (anyone's, usually DAYNANET's)
;   with header byte 2 bit 40h says the BlueSCSI's dock has serial bytes or
;   room. The callback (cdecl, no arguments) may come at interrupt time, so it
;   only schedules work. One callback at a time.
;   Bit 20h in the same header says the network, dock or headset state changed:
;   DAYNAIOS sets the Win32 event a program gave it with DeviceIoControl 4, so
;   the tray reads the status only when something changed.
;   Slots are shared by everyone who opened the DCB: close frees as many idle
;   slots as its caller opened, never another opener's. Version 1 freed them all.
;   Each keeps ebx, esi, edi and ebp. open allocates and may block: call it at
;   initialisation. submit allocates nothing; the request completes later by a
;   call to DNREQ callback (cdecl, DNREQ pointer on the stack), which may come at
;   interrupt time and before submit returns, so the callback only records the
;   result and schedules work. The data buffer must be locked memory.
;
;   DNREQ, caller-owned:
;     +0 DCB, +4 CDB length, +5 direction (0 none, 1 in, 2 out),
;     +6 IOR status (out, word), +8 length, +12 timeout in seconds, +16 CDB (16),
;     +32 buffer, +36 callback, +40 caller's data, +44 SRB status (out),
;     +45 SCSI status (out), +48 SRB data transfer length (out), +52 DAYNAIOS's
;
;   DeviceIoControl:
;     1  list SCSI devices: out = 32-byte entries
;          +0 DCB, +4 bus type, +5 target, +6 LUN, +7 device type,
;          +8 vendor (8), +16 product (16)
;     2  execute, synchronous: in = 32-byte header (+ data for a write)
;          +0 DCB (from code 1), +4 CDB length, +5 direction,
;          +8 length, +12 timeout in seconds, +16 CDB (16)
;        out = 32-byte header (+ data for a read)
;          +0 IOR status (word), +2 SRB status, +3 SCSI status,
;          +4 SRB data transfer length after the command, +8 sense (24)
;     3  self-test of the ring-0 API: in = code 2's header, with +6 a word count;
;        runs that many submits, each started from the last one's callback.
;        out = +0 completed, +4 errors, +8 bytes moved, +12 last IOR status (word),
;          +14 last SRB status, +15 last SCSI status
;     4  state event: in = ring-0 event handle (OpenVxDHandle), or 0 to stop.
;        One program at a time; the event is dropped when that program's handle
;        to DAYNAIOS closes, so one that ends without saying so leaves none behind.
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vwin32.inc
        include blockdev.inc
        include dcb.inc
        include sgd.inc
        include srb.inc
        include scsiport.inc
        include ior.inc
        include iop.inc
        include ilb.inc
        include isp.inc
        include drp.inc
        include aep.inc
        include ios.inc
        .list

DN_GET_API      equ     BEGIN_RESERVED_PRIVATE_SYSTEM_CONTROL + 'DN'

DN_MAX_DATA     equ     16384           ; keeps the IOP allocation inside a word
DN_SENSE        equ     24
DN_SGDS         equ     17              ; physical SGDs the criteria routine may build
DN_HDR          equ     32
DN_SLOTS        equ     4

ERROR_NOT_ENOUGH_MEMORY equ     8
ERROR_NOT_SUPPORTED     equ     50
ERROR_INVALID_PARAMETER equ     87
ERROR_BUSY              equ     170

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

; A slot is one IOS allocation laid out by dn_layout, kept for reuse.
SLOT    struc
sl_base         dd      ?               ; from ISP_CREATE_IOP; 0 = slot unused
sl_dcb          dd      ?
sl_busy         dd      ?               ; bit 0 set while a request owns it
SLOT    ends

;------------------------------------------------------------------------------

VxD_IDATA_SEG

dn_drp  DRP     <EyeCatcher, DRP_VSD_9, offset32 DN_Aer, offset32 dn_ilb, \
                 'DAYNAIOS        ', 0, 0, 0>

VxD_IDATA_ENDS

VxD_LOCKED_DATA_SEG

dn_ilb  ILB     <>

dn_api  dd      3
        dd      offset32 api_next_dcb
        dd      offset32 api_open
        dd      offset32 api_submit
        dd      offset32 api_close
        dd      offset32 api_dock_event

dn_dock_cb      dd      0
dn_state_ev     dd      0               ; the tray's ring-0 event, 0 none
dn_state_tag    dd      0               ; its process (DIOCParams tagProcess)
dn_state_evh    dd      0               ; global event scheduled to set it, 0 none

dn_slot SLOT    DN_SLOTS dup (<0, 0, 0>)

; Self-test state (DeviceIoControl 3): one test at a time.
st_req          DNREQ   <>
st_left         dd      0
st_done         dd      0
st_errors       dd      0
st_bytes        dd      0
st_sem          dd      0
st_buf          dd      0

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device DAYNAIOS, 1, 1, DN_Control, Undefined_Device_ID, \
        Undefined_Init_Order,,,dn_drp

BeginProc DN_Control
        Control_Dispatch SYS_DYNAMIC_DEVICE_INIT, DN_Init
        Control_Dispatch W32_DEVICEIOCONTROL, DN_Ioctl
        cmp     eax, DN_GET_API
        jne     dnc_done
        mov     eax, offset32 dn_api
dnc_done:
        clc
        ret
EndProc DN_Control

; IOS async events: nothing to configure, and success keeps us loaded.
BeginProc DN_Aer
        mov     eax, [esp+4]
        mov     [eax].AEP_result, AEP_SUCCESS
        ret
EndProc DN_Aer

; In: eax = ISP packet.  Calls the IOS service routine; keeps ebx, esi, edi, ebp.
BeginProc dn_isp
        push    eax
        call    [dn_ilb.ILB_service_rtn]
        add     esp, 4
        ret
EndProc dn_isp

; In: edx = previous DCB or 0.  Out: eax = next physical DCB or 0.
; Keeps ebx, esi, edi, ebp.
BeginProc dn_next_dcb
        sub     esp, size ISP_GET_FRST_NXT_DCB
dnd_again:
        mov     eax, esp
        mov     [eax].ISP_func, ISP_GET_FIRST_NEXT_DCB
        mov     [eax].ISP_result, 0
        mov     [eax].ISP_gfnd_dcb_offset, edx
        mov     [eax].ISP_gfnd_dcb_type, 0FFh
        call    dn_isp
        mov     ecx, esp
        xor     eax, eax
        cmp     [ecx].ISP_result, ax
        jne     dnd_done
        mov     eax, [ecx].ISP_gfnd_found_dcb
        or      eax, eax
        jz      dnd_done
        mov     edx, eax
        test    [eax].DCB_device_flags, DCB_DEV_LOGICAL
        jnz     dnd_again
dnd_done:
        add     esp, size ISP_GET_FRST_NXT_DCB
        ret
EndProc dn_next_dcb

; In: eax = candidate.  Out: carry clear if IOS gave it out. Never follow a
; caller's pointer blind.  Keeps ebx, esi, edi, ebp.
BeginProc dn_check_dcb
        push    eax
        xor     edx, edx
dcd_loop:
        call    dn_next_dcb
        or      eax, eax
        jz      dcd_bad
        mov     edx, eax
        cmp     eax, [esp]
        jne     dcd_loop
        pop     eax
        clc
        ret
dcd_bad:
        pop     eax
        stc
        ret
EndProc dn_check_dcb

; Bytes one allocation needs: expansion | IOP up to the IOR | IOR | SGDs |
; PORT_SRB | miniport SRB extension | sense, plus ecx extra.
; In: esi = DCB, ecx = extra.  Out: ecx = size, eax = delta to the IOR.
BeginProc dn_size
        mov     eax, [esi].DCB_expansion_length
        add     eax, IOP_ior
        add     ecx, eax
        add     ecx, size IOR + DN_SGDS * size SGD + size PORT_SRB + DN_SENSE
        movzx   edx, [esi].DCB_srb_ext_size
        add     ecx, edx
        ret
EndProc dn_size

; In: esi = DCB, ecx = extra bytes.  Out: eax = allocation or 0.
; Keeps ebx, esi, edi, ebp.
BeginProc dn_alloc
        call    dn_size
        sub     esp, size ISP_IOP_create
        mov     edx, esp
        mov     [edx].ISP_delta_to_ior, eax
        mov     [edx].ISP_IOP_size, cx
        mov     [edx].ISP_i_c_flags, 0
        mov     [edx].ISP_func, ISP_CREATE_IOP
        mov     [edx].ISP_result, 0
        mov     eax, edx
        call    dn_isp
        mov     eax, [esp].ISP_IOP_ptr
        add     esp, size ISP_IOP_create
        ret
EndProc dn_alloc

; In: eax = allocation.  Keeps ebx, esi, edi, ebp.
BeginProc dn_free
        sub     esp, size ISP_mem_dealloc
        mov     edx, esp
        mov     [edx].ISP_mem_ptr_da, eax
        mov     [edx].ISP_func, ISP_DEALLOC_MEM
        mov     eax, edx
        call    dn_isp
        add     esp, size ISP_mem_dealloc
        ret
EndProc dn_free

; In: eax = allocation, esi = DCB.
; Out: edi = IOP, ebx = SRB, edx = sense, ecx = first byte after the sense.
BeginProc dn_layout
        mov     edi, eax
        add     edi, [esi].DCB_expansion_length
        lea     ebx, [edi].IOP_ior + size IOR + DN_SGDS * size SGD
        lea     edx, [ebx + size PORT_SRB]
        movzx   ecx, [esi].DCB_srb_ext_size
        add     edx, ecx
        lea     ecx, [edx + DN_SENSE]
        ret
EndProc dn_layout

; Builds the IOR and SRB for a DNREQ.  In: esi = DCB, edi = IOP, ebx = SRB,
; edx = sense, ebp = DNREQ.  Keeps all but eax and ecx.
BeginProc dn_build
        push    edi
        push    edx
        lea     edi, [edi].IOP_ior
        mov     ecx, edx
        sub     ecx, edi
        add     ecx, DN_SENSE                   ; IOR through the sense buffer
        xor     eax, eax
        rep     stosb
        pop     edx
        pop     edi

        lea     eax, [edi].IOP_ior + size IOR
        mov     [edi].IOP_ior.IOR_sgd_lin_phys, eax
        mov     [edi].IOP_ior.IOR_func, IOR_SCSI_PASS_THROUGH
        mov     [edi].IOP_ior.IOR_flags, IORF_HIGH_PRIORITY OR IORF_BYPASS_VOLTRK \
                OR IORF_VERSION_002 OR IORF_BYPASS_QUEUE OR IORF_SRB_VALID \
                OR IORF_CHAR_COMMAND
        mov     [edi].IOP_ior.IOR_callback, offset32 dn_done
        mov     [edi].IOP_ior.IOR_req_req_handle, edi
        mov     [edi].IOP_ior.IOR_requestor_usage, ebp
        mov     al, [esi].DCB_drive_lttr_equiv
        mov     [edi].IOP_ior.IOR_vol_designtr, al
        mov     [edi].IOP_original_dcb, esi
        mov     [edi].IOP_srb, ebx

        mov     eax, [ebp].dr_timeout
        cmp     eax, 1
        adc     eax, 0                          ; at least one second
        mov     [ebx].TimeOutValue, eax
        add     eax, eax                        ; IOP timer counts half seconds
        mov     [edi].IOP_timer, ax
        mov     [edi].IOP_timer_orig, ax

        mov     word ptr [ebx], size SCSI_REQUEST_BLOCK     ; SRB length, offset 0
        mov     [ebx].Function, SRB_FUNCTION_EXECUTE_SCSI
        mov     [ebx].SrbStatus, SRB_STATUS_PENDING
        mov     al, [esi].DCB_bus_number
        mov     [ebx].PathId, al
        mov     al, [esi].DCB_scsi_target_id
        mov     [ebx].TargetId, al
        mov     al, [esi].DCB_scsi_lun
        mov     [ebx].Lun, al
        mov     al, [ebp].dr_cdblen
        mov     [ebx].CdbLength, al
        mov     [ebx].SenseInfoBufferLength, DN_SENSE
        mov     [ebx].SenseInfoBuffer, edx
        movzx   eax, [esi].DCB_srb_ext_size
        or      eax, eax
        jz      dnb_noext
        lea     eax, [ebx + size PORT_SRB]
        mov     [ebx].SrbExtension, eax
dnb_noext:
        mov     [ebx].SrbIopPointer, edi

        mov     ecx, [ebp].dr_len
        mov     [edi].IOP_ior.IOR_xfer_count, ecx
        mov     [ebx].DataTransferLength, ecx
        jecxz   dnb_nodata
        mov     eax, [ebp].dr_buffer
        mov     [edi].IOP_ior.IOR_buffer_ptr, eax
        mov     [ebx].DataBuffer, eax
        mov     eax, SRB_FLAGS_DATA_IN
        cmp     [ebp].dr_dir, 1
        je      dnb_flags
        mov     eax, SRB_FLAGS_DATA_OUT
dnb_flags:
        mov     [ebx].SrbFlags, eax
dnb_nodata:

        push    esi
        push    edi
        lea     esi, [ebp].dr_cdb
        lea     edi, [ebx].Cdb
        mov     ecx, 16
        rep     movsb
        pop     edi
        pop     esi

        ; Let IOS check alignment and build physical SGDs where the DCB demands them.
        cmp     [ebp].dr_len, 0
        je      dnb_done
        push    edx
        push    edi
        call    [dn_ilb.ILB_int_io_criteria_rtn]
        add     esp, 4
        pop     edx
        or      al, al
        jz      dnb_done
        or      [edi].IOP_ior.IOR_flags, IORF_DOUBLE_BUFFER
dnb_done:
        ret
EndProc dn_build

; Checks a DNREQ's fields.  In: ebp = DNREQ.  Out: carry set if bad.
BeginProc dn_check_req
        cmp     [ebp].dr_len, DN_MAX_DATA
        ja      dcr_bad
        mov     al, [ebp].dr_cdblen
        dec     al
        cmp     al, 16
        jae     dcr_bad
        mov     al, [ebp].dr_dir
        cmp     al, 2
        ja      dcr_bad
        or      al, al
        jnz     dcr_ok
        cmp     [ebp].dr_len, 0                 ; no direction, no data
        jne     dcr_bad
dcr_ok:
        clc
        ret
dcr_bad:
        stc
        ret
EndProc dn_check_req

; In: edi = IOP.  Copies the outcome into its DNREQ; out: ebp = DNREQ.
BeginProc dn_finish
        mov     ebp, [edi].IOP_ior.IOR_requestor_usage
        mov     ax, [edi].IOP_ior.IOR_status
        mov     [ebp].dr_ior_status, ax
        mov     eax, [edi].IOP_srb
        mov     cl, [eax].SrbStatus
        mov     [ebp].dr_srb_status, cl
        mov     cl, [eax].ScsiStatus
        mov     [ebp].dr_scsi_status, cl
        mov     ecx, [eax].DataTransferLength
        mov     [ebp].dr_xfer, ecx
        ret
EndProc dn_finish

; IOS completion of a submit, cdecl: [esp+4] = IOP. May run at interrupt time.
BeginProc dn_done
        push    ebx
        push    esi
        push    edi
        push    ebp
        mov     edi, [esp+20]
        call    dn_finish
        call    dn_dock_check
        mov     eax, [ebp].dr_slot
        btr     [eax].sl_busy, 0                ; free the slot before the caller
        mov     eax, [ebp].dr_callback          ; may submit again from here
        or      eax, eax
        jz      dnd_nocb
        push    ebp
        call    eax
        add     esp, 4
dnd_nocb:
        pop     ebp
        pop     edi
        pop     esi
        pop     ebx
        ret
EndProc dn_done

; In: ebp = finished DNREQ.  An empty DaynaPORT READ (08h) whose header has
; the state bit wakes the tray; the dock event bit calls the dock callback.
; Keeps ebx, esi, edi, ebp.
BeginProc dn_dock_check
        cmp     [ebp].dr_cdb, 08h
        jne     ddc_out
        cmp     [ebp].dr_dir, 1
        jne     ddc_out
        cmp     [ebp].dr_xfer, 6
        jb      ddc_out
        mov     eax, [ebp].dr_buffer
        cmp     word ptr [eax], 0               ; frame length: empty
        jne     ddc_out
        test    byte ptr [eax+2], 20h
        jz      ddc_dock
        call    dn_state_signal
        mov     eax, [ebp].dr_buffer
ddc_dock:
        test    byte ptr [eax+2], 40h
        jz      ddc_out
        mov     eax, dn_dock_cb
        or      eax, eax
        jz      ddc_out
        call    eax
ddc_out:
        ret
EndProc dn_dock_check

; May run at interrupt time: schedules the event that sets the tray's, once.
; Keeps ebx, esi, edi, ebp.
BeginProc dn_state_signal
        cmp     dn_state_ev, 0
        je      dsg_out
        cmp     dn_state_evh, 0
        jne     dsg_out
        push    esi
        mov     esi, offset32 dn_state_event
        VMMCall Schedule_Global_Event
        mov     dn_state_evh, esi
        pop     esi
dsg_out:
        ret
EndProc dn_state_signal

; Global event.  Reads the handle now, as the tray may have stopped since.
BeginProc dn_state_event
        mov     dn_state_evh, 0
        mov     eax, dn_state_ev
        or      eax, eax
        jz      dse_out
        VxDCall _VWIN32_SetWin32Event
dse_out:
        ret
EndProc dn_state_event

;------------------------------------------------------------------------------
; Ring-0 API

BeginProc api_next_dcb
        jmp     dn_next_dcb
EndProc api_next_dcb

; In: esi = DCB, ecx = slots wanted.  Out: eax = 0 or error.
BeginProc api_open
        push    ebx
        push    edi
        mov     eax, esi
        push    ecx
        call    dn_check_dcb
        pop     ecx
        mov     eax, ERROR_INVALID_PARAMETER
        jc      ao_out
        mov     edi, offset32 dn_slot
        mov     ebx, DN_SLOTS
ao_loop:
        jecxz   ao_ok
        cmp     [edi].sl_base, 0
        jne     ao_next
        push    ecx
        xor     ecx, ecx
        call    dn_alloc
        pop     ecx
        or      eax, eax
        jz      ao_nomem
        mov     [edi].sl_dcb, esi
        mov     [edi].sl_busy, 0
        mov     [edi].sl_base, eax              ; published last: submit checks it
        dec     ecx
ao_next:
        add     edi, size SLOT
        dec     ebx
        jnz     ao_loop
        jecxz   ao_ok
ao_nomem:
        mov     eax, ERROR_NOT_ENOUGH_MEMORY
        jmp     ao_out
ao_ok:
        xor     eax, eax
ao_out:
        pop     edi
        pop     ebx
        ret
EndProc api_open

; In: esi = DNREQ.  Out: eax = 0 (the callback will come) or an error (it will not).
BeginProc api_submit
        push    ebx
        push    esi
        push    edi
        push    ebp
        mov     ebp, esi
        mov     eax, ERROR_INVALID_PARAMETER
        call    dn_check_req
        jc      as_out
        mov     esi, [ebp].dr_dcb

        mov     edi, offset32 dn_slot
        mov     ecx, DN_SLOTS
as_find:
        cmp     [edi].sl_base, 0
        je      as_next
        cmp     [edi].sl_dcb, esi
        jne     as_next
        bts     [edi].sl_busy, 0                ; one instruction: safe from interrupts
        jnc     as_claimed
as_next:
        add     edi, size SLOT
        loop    as_find
        mov     eax, ERROR_BUSY
        jmp     as_out

as_claimed:
        mov     [ebp].dr_slot, edi
        mov     eax, [edi].sl_base
        call    dn_layout
        call    dn_build
        pushad
        mov     ebx, esi
        xor     edx, edx                        ; from the top of the calldown chain
        call    [dn_ilb.ILB_internal_request]
        popad
        xor     eax, eax
as_out:
        pop     ebp
        pop     edi
        pop     esi
        pop     ebx
        ret
EndProc api_submit

; In: esi = DCB, ecx = slots to free.  Frees that many of its idle slots.
; Out: eax = 0.
; In: eax = callback or 0.  Out: eax = 0, or ERROR_BUSY if another is set.
BeginProc api_dock_event
        or      eax, eax
        jz      ade_set
        cmp     dn_dock_cb, 0
        je      ade_set
        mov     eax, ERROR_BUSY
        ret
ade_set:
        mov     dn_dock_cb, eax
        xor     eax, eax
        ret
EndProc api_dock_event

BeginProc api_close
        push    edi
        push    ebx
        mov     ebx, ecx
        mov     edi, offset32 dn_slot
        mov     ecx, DN_SLOTS
ac_loop:
        or      ebx, ebx
        jz      ac_done
        cmp     [edi].sl_dcb, esi
        jne     ac_next
        cmp     [edi].sl_base, 0
        je      ac_next
        bts     [edi].sl_busy, 0                ; keep submit off it while it goes
        jc      ac_next
        mov     eax, [edi].sl_base
        mov     [edi].sl_base, 0
        push    ecx
        call    dn_free
        pop     ecx
        mov     [edi].sl_busy, 0
        dec     ebx
ac_next:
        add     edi, size SLOT
        loop    ac_loop
ac_done:
        pop     ebx
        pop     edi
        xor     eax, eax
        ret
EndProc api_close

;------------------------------------------------------------------------------
; DeviceIoControl

; In: esi -> DIOCParams.  Out: eax = 0 or a Win32 error.
BeginProc DN_Ioctl
        mov     ecx, [esi].dwIoControlCode
        xor     eax, eax
        cmp     ecx, DIOC_OPEN
        je      dni_ret
        cmp     ecx, DIOC_CLOSEHANDLE
        je      dn_state_closed
        cmp     ecx, 1
        je      dn_list
        cmp     ecx, 2
        je      dn_exec
        cmp     ecx, 3
        je      dn_selftest
        cmp     ecx, 4
        je      dn_state_set
        mov     eax, ERROR_NOT_SUPPORTED
dni_ret:
        ret
EndProc DN_Ioctl

; DeviceIoControl 4.  In: esi -> DIOCParams.  Out: eax = 0 or a Win32 error.
BeginProc dn_state_set
        mov     eax, ERROR_INVALID_PARAMETER
        cmp     [esi].cbInBuffer, 4
        jb      dst_ret
        mov     eax, [esi].lpvInBuffer
        mov     eax, [eax]
        mov     ecx, [esi].tagProcess
        or      eax, eax
        jnz     dst_keep
        xor     ecx, ecx
dst_keep:
        xchg    eax, dn_state_ev
        mov     dn_state_tag, ecx
        or      eax, eax
        jz      dst_ok
        VxDCall _VWIN32_CloseVxDHandle
dst_ok:
        xor     eax, eax
dst_ret:
        ret
EndProc dn_state_set

; DIOC_CLOSEHANDLE: the program that gave the state event has let DAYNAIOS go.
BeginProc dn_state_closed
        mov     ecx, [esi].tagProcess
        cmp     ecx, dn_state_tag
        jne     dsc_ok
        cmp     dn_state_ev, 0
        je      dsc_ok
        xor     eax, eax
        xchg    eax, dn_state_ev
        mov     dn_state_tag, 0
        VxDCall _VWIN32_CloseVxDHandle
dsc_ok:
        xor     eax, eax
        ret
EndProc dn_state_closed

; In: ecx = bytes returned, esi -> DIOCParams.
BeginProc dn_returned
        mov     eax, [esi].lpcbBytesReturned
        or      eax, eax
        jz      drt_none
        mov     [eax], ecx
drt_none:
        ret
EndProc dn_returned

BeginProc dn_list
        push    ebx
        push    edi
        push    ebp
        mov     edi, [esi].lpvOutBuffer
        mov     ebp, [esi].cbOutBuffer
        xor     edx, edx
dnl_loop:
        cmp     ebp, DN_HDR
        jb      dnl_done
        call    dn_next_dcb
        or      eax, eax
        jz      dnl_done
        mov     edx, eax
        mov     [edi], eax
        mov     cl, [eax].DCB_bus_type
        mov     [edi+4], cl
        mov     cl, [eax].DCB_scsi_target_id
        mov     [edi+5], cl
        mov     cl, [eax].DCB_scsi_lun
        mov     [edi+6], cl
        mov     cl, [eax].DCB_device_type
        mov     [edi+7], cl
        push    esi
        push    edi
        lea     esi, [eax].DCB_vendor_id
        add     edi, 8
        mov     ecx, 8
        rep     movsb
        lea     esi, [eax].DCB_product_id
        mov     ecx, 16
        rep     movsb
        pop     edi
        pop     esi
        add     edi, DN_HDR
        sub     ebp, DN_HDR
        jmp     dnl_loop
dnl_done:
        mov     ecx, edi
        sub     ecx, [esi].lpvOutBuffer
        call    dn_returned
        xor     eax, eax
        pop     ebp
        pop     edi
        pop     ebx
        ret
EndProc dn_list

; Copies DeviceIoControl's 32-byte request header into a DNREQ.
; In: eax -> header, ebp = DNREQ.
BeginProc dn_hdr_to_req
        push    esi
        push    edi
        mov     esi, eax
        mov     edi, ebp
        mov     ecx, 32                         ; same layout for the first 32 bytes
        rep     movsb
        pop     edi
        pop     esi
        ret
EndProc dn_hdr_to_req

; Synchronous execute: one allocation holds the IOP and a copy of the data.
DNX_REQ         equ     0               ; DNREQ
DNX_DIOC        equ     size DNREQ
DNX_BASE        equ     DNX_DIOC + 4
DNX_SENSE       equ     DNX_DIOC + 8
DNX_FRAME       equ     DNX_DIOC + 12

BeginProc dn_exec
        push    ebx
        push    edi
        push    ebp
        sub     esp, DNX_FRAME
        mov     ebp, esp
        mov     [ebp+DNX_DIOC], esi

        mov     eax, ERROR_INVALID_PARAMETER
        cmp     [esi].cbInBuffer, DN_HDR
        jb      dnx_out
        cmp     [esi].cbOutBuffer, DN_HDR
        jb      dnx_out
        mov     eax, [esi].lpvInBuffer
        call    dn_hdr_to_req
        mov     eax, ERROR_INVALID_PARAMETER
        call    dn_check_req
        jc      dnx_out
        mov     ecx, [ebp].dr_len
        add     ecx, DN_HDR
        cmp     [ebp].dr_dir, 1
        jne     dnx_not_in
        cmp     [esi].cbOutBuffer, ecx
        jb      dnx_out
dnx_not_in:
        cmp     [ebp].dr_dir, 2
        jne     dnx_not_out
        cmp     [esi].cbInBuffer, ecx
        jb      dnx_out
dnx_not_out:
        mov     eax, [ebp].dr_dcb
        call    dn_check_dcb
        mov     eax, ERROR_INVALID_PARAMETER
        jc      dnx_out
        mov     esi, [ebp].dr_dcb               ; esi = DCB from here on

        mov     ecx, [ebp].dr_len
        call    dn_alloc
        or      eax, eax
        jnz     dnx_have
        mov     eax, ERROR_NOT_ENOUGH_MEMORY
        jmp     dnx_out
dnx_have:
        mov     [ebp+DNX_BASE], eax
        call    dn_layout
        mov     [ebp+DNX_SENSE], edx
        mov     [ebp].dr_buffer, ecx            ; data follows the sense
        cmp     [ebp].dr_dir, 2
        jne     dnx_built_data
        push    esi
        push    edi
        mov     edi, ecx
        mov     esi, [ebp+DNX_DIOC]
        mov     esi, [esi].lpvInBuffer
        add     esi, DN_HDR
        mov     ecx, [ebp].dr_len
        rep     movsb
        pop     edi
        pop     esi
dnx_built_data:
        call    dn_build
        or      [edi].IOP_ior.IOR_flags, IORF_SYNC_COMMAND
        pushad
        mov     ebx, esi
        xor     edx, edx
        call    [dn_ilb.ILB_internal_request]   ; synchronous: returns when done
        popad
        push    ebp
        call    dn_finish                       ; same DNREQ: ebp unchanged
        pop     ebp

        mov     esi, [ebp+DNX_DIOC]
        mov     edi, [esi].lpvOutBuffer
        mov     ax, [ebp].dr_ior_status
        mov     [edi], ax
        mov     al, [ebp].dr_srb_status
        mov     [edi+2], al
        mov     al, [ebp].dr_scsi_status
        mov     [edi+3], al
        mov     eax, [ebp].dr_xfer
        mov     [edi+4], eax
        push    esi
        mov     esi, [ebp+DNX_SENSE]
        add     edi, 8
        mov     ecx, DN_SENSE
        rep     movsb                           ; edi now at the data
        pop     esi
        mov     ecx, DN_HDR
        cmp     [ebp].dr_dir, 1
        jne     dnx_count
        push    esi
        mov     esi, [ebp].dr_buffer
        mov     ecx, [ebp].dr_len
        rep     movsb
        pop     esi
        mov     ecx, [ebp].dr_len
        add     ecx, DN_HDR
dnx_count:
        call    dn_returned
        mov     eax, [ebp+DNX_BASE]
        call    dn_free
        xor     eax, eax
dnx_out:
        add     esp, DNX_FRAME
        pop     ebp
        pop     edi
        pop     ebx
        ret
EndProc dn_exec

; Self-test: drives the ring-0 API as a client would, so the async path and
; its callbacks run without the NDIS driver.
BeginProc dn_selftest
        push    ebx
        push    edi
        push    ebp
        mov     ebp, offset32 st_req
        mov     eax, ERROR_INVALID_PARAMETER
        cmp     [esi].cbInBuffer, DN_HDR
        jb      dst_out
        cmp     [esi].cbOutBuffer, 16
        jb      dst_out
        cmp     st_left, 0
        mov     eax, ERROR_BUSY
        jne     dst_out
        mov     eax, [esi].lpvInBuffer
        movzx   ecx, word ptr [eax+6]
        or      ecx, ecx
        jz      dst_bad
        mov     st_left, ecx
        call    dn_hdr_to_req
        mov     [ebp].dr_dir, 1                 ; reads only: the data is thrown away
        mov     [ebp].dr_callback, offset32 dn_st_cb
        xor     eax, eax
        mov     st_done, eax
        mov     st_errors, eax
        mov     st_bytes, eax

        push    esi
        mov     esi, [ebp].dr_dcb
        mov     ecx, 1
        call    api_open
        pop     esi
        or      eax, eax
        jnz     dst_clear

        cmp     st_sem, 0
        jne     dst_have_sem
        xor     ecx, ecx
        VMMCall Create_Semaphore
        jc      dst_nomem
        mov     st_sem, eax
dst_have_sem:
        push    esi
        mov     esi, [ebp].dr_dcb
        mov     ecx, [ebp].dr_len
        call    dn_alloc                        ; buffer for the reads
        pop     esi
        or      eax, eax
        jz      dst_nomem
        mov     st_buf, eax
        push    esi
        mov     esi, [ebp].dr_dcb
        call    dn_layout                       ; data area of this allocation
        mov     [ebp].dr_buffer, ecx
        mov     esi, ebp
        call    api_submit
        pop     esi
        or      eax, eax
        jnz     dst_free
        mov     eax, st_sem
        mov     ecx, Block_Svc_Ints OR Block_Enable_Ints
        VMMCall Wait_Semaphore
        xor     eax, eax
dst_free:
        push    eax
        mov     eax, st_buf
        call    dn_free
        pop     eax
dst_close:
        push    eax
        push    esi
        mov     esi, [ebp].dr_dcb
        mov     ecx, 1
        call    api_close
        pop     esi
        pop     eax
        or      eax, eax
        jnz     dst_clear
        mov     edi, [esi].lpvOutBuffer
        mov     eax, st_done
        mov     [edi], eax
        mov     eax, st_errors
        mov     [edi+4], eax
        mov     eax, st_bytes
        mov     [edi+8], eax
        mov     ax, [ebp].dr_ior_status
        mov     [edi+12], ax
        mov     al, [ebp].dr_srb_status
        mov     [edi+14], al
        mov     al, [ebp].dr_scsi_status
        mov     [edi+15], al
        mov     ecx, 16
        call    dn_returned
        xor     eax, eax
        jmp     dst_clear
dst_nomem:
        mov     eax, ERROR_NOT_ENOUGH_MEMORY
        jmp     dst_close
dst_bad:
        mov     eax, ERROR_INVALID_PARAMETER
dst_clear:
        mov     st_left, 0
dst_out:
        pop     ebp
        pop     edi
        pop     ebx
        ret
EndProc dn_selftest

; Self-test callback, cdecl: [esp+4] = DNREQ.  A short READ (SRB 12h) is a
; success, as the DaynaPORT ends every READ early.
BeginProc dn_st_cb
        push    esi
        mov     esi, [esp+8]
        inc     st_done
        mov     al, [esi].dr_srb_status
        cmp     al, SRB_STATUS_SUCCESS
        je      stc_good
        cmp     al, SRB_STATUS_DATA_OVERRUN
        je      stc_good
        inc     st_errors
stc_good:
        mov     eax, [esi].dr_xfer
        add     st_bytes, eax
        dec     st_left
        jz      stc_end
        call    api_submit
        or      eax, eax
        jz      stc_out
        inc     st_errors
stc_end:
        mov     eax, st_sem
        VMMCall Signal_Semaphore_No_Switch
stc_out:
        pop     esi
        ret
EndProc dn_st_cb

VxD_LOCKED_CODE_ENDS

;------------------------------------------------------------------------------

VxD_ICODE_SEG

; IOS calls AEP_INITIALIZE (and AEP_CONFIG_DCB for each DCB) from inside IOS_Register.
BeginProc DN_Init
        push    offset32 dn_drp
        VxDCall IOS_Register
        add     esp, 4
        cmp     dn_drp.DRP_reg_result, DRP_REMAIN_RESIDENT
        je      dn_init_ok
        cmp     dn_drp.DRP_reg_result, DRP_MINIMIZE
        je      dn_init_ok
        stc
        ret
dn_init_ok:
        clc
        ret
EndProc DN_Init

VxD_ICODE_ENDS

        end
