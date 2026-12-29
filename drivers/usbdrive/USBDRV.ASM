; USBDRV.VXD - device block and control procedure. The file system is in usbdrv.c.
; Loaded at start-up, or by the first program that opens \\.\USBDRV.VXD. IFSMgr on Windows 95
; cannot deregister a file system, so it refuses to unload.

        .386p
        .xlist
        include vmm.inc
        include vwin32.inc
        .list

extrn   _ud_init:near
extrn   _ud_ioctl:near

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

VxD_LOCKED_CODE_ENDS

        end
