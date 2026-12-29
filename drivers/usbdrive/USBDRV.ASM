; USBDRV.VXD - device block and control procedure. The file system is in usbdrv.c.
; Loaded at start-up, or by the first program that opens \\.\USBDRV.VXD. IFSMgr on Windows 95
; cannot deregister a file system, so it refuses to unload.

        .386p
        .xlist
        include vmm.inc
        include vwin32.inc
        include blockdev.inc
        include dcb.inc
        include vtd.inc
        .list

extrn   _ud_init:near
extrn   _ud_ioctl:near
public  _heap_get, _heap_free, _sem_create, _sem_wait, _sem_signal, _hold_thread, _free_thread, _ticks
public  _ios_api, _ios_next, _is_blue, _ios_open, _ios_submit, _ios_close

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device USBDRV, 1, 0, UD_Control, Undefined_Device_ID, FSD_Init_Order

BeginProc UD_Control
        Control_Dispatch Device_Init, UD_Init
        Control_Dispatch Sys_Dynamic_Device_Init, UD_Init
        Control_Dispatch Sys_Dynamic_Device_Exit, UD_Stay
        Control_Dispatch W32_DEVICEIOCONTROL, UD_Ioctl
        clc
        ret
EndProc UD_Control

BeginProc UD_Init
        pushad
        cld
        call    _ud_init
        popad
        clc
        ret
EndProc UD_Init

BeginProc UD_Stay
        stc
        ret
EndProc UD_Stay

; In: esi = DIOCParams.  Out: eax = Win32 error, 0 for success.
BeginProc UD_Ioctl
        push    ebx
        push    esi
        push    edi
        push    ebp
        cld
        push    esi
        call    _ud_ioctl
        add     esp, 4
        pop     ebp
        pop     edi
        pop     esi
        pop     ebx
        ret
EndProc UD_Ioctl

; Services that take registers, as C functions. All keep ebx, esi, edi and ebp.

BeginProc _heap_get
        mov     eax, [esp+4]
        VMMCall _HeapAllocate, <eax, HeapZeroInit>
        ret
EndProc _heap_get

BeginProc _heap_free
        mov     eax, [esp+4]
        VMMCall _HeapFree, <eax, 0>
        ret
EndProc _heap_free

BeginProc _sem_create
        mov     ecx, [esp+4]
        VMMCall Create_Semaphore
        jnc     short sc_out
        xor     eax, eax
sc_out: ret
EndProc _sem_create

BeginProc _sem_wait
        mov     eax, [esp+4]
        mov     ecx, Block_Svc_Ints OR Block_Enable_Ints
        VMMCall Wait_Semaphore
        ret
EndProc _sem_wait

BeginProc _sem_signal
        mov     eax, [esp+4]
        VMMCall Signal_Semaphore_No_Switch
        ret
EndProc _sem_signal

BeginProc _ticks
        VxDCall VTD_Get_Real_Time
        ret
EndProc _ticks

BeginProc _hold_thread
        VMMCall _EnterMustComplete
        ret
EndProc _hold_thread

BeginProc _free_thread
        VMMCall _LeaveMustComplete
        ret
EndProc _free_thread

DN_GET_API      equ     70000000h + 'DN'
ud_ios_name     db      'DAYNAIOS'

BeginProc _ios_api
        push    ebx
        push    esi
        push    edi
        xor     eax, eax
        mov     edi, offset32 ud_ios_name
        VMMCall Get_DDB
        xor     eax, eax
        jecxz   short ia_out
        mov     eax, DN_GET_API
        VMMCall Directed_Sys_Control
        cmp     eax, DN_GET_API         ; untouched: no API
        jne     short ia_out
        xor     eax, eax
ia_out: pop     edi
        pop     esi
        pop     ebx
        ret
EndProc _ios_api

BeginProc _ios_next
        mov     eax, [esp+4]
        mov     edx, [esp+8]
        call    dword ptr [eax+4]
        ret
EndProc _ios_next

BeginProc _is_blue
        mov     edx, [esp+4]
        xor     eax, eax
        cmp     dword ptr [edx].DCB_vendor_id, 'nyaD'
        jne     short ib_out
        cmp     byte ptr [edx].DCB_vendor_id+4, 'a'
        jne     short ib_out
        inc     eax
ib_out: ret
EndProc _is_blue

BeginProc _ios_open
        push    esi
        mov     eax, [esp+8]
        mov     esi, [esp+12]
        mov     ecx, 1
        call    dword ptr [eax+8]
        pop     esi
        ret
EndProc _ios_open

BeginProc _ios_submit
        push    esi
        mov     eax, [esp+8]
        mov     esi, [esp+12]
        call    dword ptr [eax+12]
        pop     esi
        ret
EndProc _ios_submit

BeginProc _ios_close
        push    esi
        mov     eax, [esp+8]
        mov     esi, [esp+12]
        mov     ecx, 1
        call    dword ptr [eax+16]
        pop     esi
        ret
EndProc _ios_close

VxD_LOCKED_CODE_ENDS

        end
