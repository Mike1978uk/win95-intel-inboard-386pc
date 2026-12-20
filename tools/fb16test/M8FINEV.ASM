;******************************************************************************
;
;   M8FINE.VXD - wakes M8FINE.EXE when the Mach8 driver draws again
;   https://github.com/Mike1978uk/win95-intel-inboard-386pc
;
;   M8FINE refines the 16 bpp screen once it has been still, then has nothing to
;   do until something is drawn. Asking the driver on a timer costs the bus every
;   time, so it sleeps on a Win32 event instead and the driver rings this VxD's
;   protected-mode API on its first draw after a finished pass.
;
;   M8FINE loads it dynamically (CreateFile \\.\M8FINE.VXD, without
;   FILE_FLAG_DELETE_ON_CLOSE): it must stay loaded after M8FINE exits, because
;   the driver keeps the API address it found and may still call it.
;   The driver finds the API by name (INT 2Fh AX=1684h, BX=0, ES:DI -> name).
;
;   DeviceIoControl 1: in = ring-0 event handle (OpenVxDHandle), or 0 to stop.
;   PM API, any register contents: sets that event, once until it is waited on.
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vwin32.inc
        .list

ERROR_NOT_SUPPORTED     equ     50
ERROR_INVALID_PARAMETER equ     87

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

mf_ev           dd      0               ; M8FINE's ring-0 event, 0 none
mf_tag          dd      0               ; its process (DIOCParams tagProcess)
mf_evh          dd      0               ; global event scheduled to set it, 0 none

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device M8FINE, 1, 0, MF_Control, Undefined_Device_ID, \
        Undefined_Init_Order, , MF_PM_API

BeginProc MF_Control
        Control_Dispatch SYS_DYNAMIC_DEVICE_INIT, mf_ok
        Control_Dispatch W32_DEVICEIOCONTROL, MF_Ioctl
mf_ok:
        clc
        ret
EndProc MF_Control

; The driver's call.  A global event sets the Win32 event outside the caller's
; context; one is scheduled at a time.
BeginProc MF_PM_API
        push    esi
        cmp     mf_ev, 0
        je      mpa_out
        cmp     mf_evh, 0
        jne     mpa_out
        mov     esi, offset32 mf_event
        VMMCall Schedule_Global_Event
        mov     mf_evh, esi
mpa_out:
        pop     esi
        ret
EndProc MF_PM_API

; Global event.  Reads the handle now, as M8FINE may have stopped since.
BeginProc mf_event
        mov     mf_evh, 0
        mov     eax, mf_ev
        or      eax, eax
        jz      mfe_out
        VxDCall _VWIN32_SetWin32Event
mfe_out:
        ret
EndProc mf_event

; In: esi -> DIOCParams.  Out: eax = 0 or a Win32 error.
BeginProc MF_Ioctl
        mov     ecx, [esi].dwIoControlCode
        xor     eax, eax
        cmp     ecx, DIOC_OPEN
        je      mfi_ret
        cmp     ecx, DIOC_CLOSEHANDLE
        je      mf_closed
        cmp     ecx, 1
        je      mf_set
        mov     eax, ERROR_NOT_SUPPORTED
mfi_ret:
        ret
EndProc MF_Ioctl

BeginProc mf_set
        mov     eax, ERROR_INVALID_PARAMETER
        cmp     [esi].cbInBuffer, 4
        jb      mfs_ret
        mov     eax, [esi].lpvInBuffer
        mov     eax, [eax]
        mov     ecx, [esi].tagProcess
        or      eax, eax
        jnz     mfs_keep
        xor     ecx, ecx
mfs_keep:
        xchg    eax, mf_ev
        mov     mf_tag, ecx
        or      eax, eax
        jz      mfs_ok
        VxDCall _VWIN32_CloseVxDHandle
mfs_ok:
        xor     eax, eax
mfs_ret:
        ret
EndProc mf_set

; M8FINE has let go: stop setting its event.
BeginProc mf_closed
        mov     ecx, [esi].tagProcess
        cmp     ecx, mf_tag
        jne     mfc_ok
        cmp     mf_ev, 0
        je      mfc_ok
        xor     eax, eax
        xchg    eax, mf_ev
        mov     mf_tag, 0
        VxDCall _VWIN32_CloseVxDHandle
mfc_ok:
        xor     eax, eax
        ret
EndProc mf_closed

VxD_LOCKED_CODE_ENDS

        end
