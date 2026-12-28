;******************************************************************************
;
;   DOSEND.VXD - types into a DOS session that no longer answers
;
;   Loaded by DOSEND.EXE while it runs, never from SYSTEM.INI. A session waiting
;   at a DOS error prompt inside a hidden window has no keyboard, and Windows'
;   End Task cannot remove it: from here it can be given keys.
;
;   Do not add a forced close: Close_VM leaves the session marked as closing but
;   never run again, so it stays, takes no more keys and blocks new sessions.
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vwin32.inc
        .list

Declare_Virtual_Device DOSEND, 1, 0, DOSEND_Control, Undefined_Device_ID, Undefined_Init_Order

OP_LIST         equ     1               ; out: dword pairs, VM id and CB_VM_Status
OP_KEYS         equ     2               ; in: VM id, count, then scan << 8 | character, a dword each

MAX_KEYS        equ     15              ; what the BIOS keyboard buffer holds
ERR_PARAM       equ     87
ERR_BUSY        equ     170
ERR_NOT_FOUND   equ     1168

; The BIOS keyboard buffer of the session the event runs in
BDA_HEAD        equ     041Ah
BDA_TAIL        equ     041Ch
BDA_START       equ     0480h
BDA_END         equ     0482h

VxD_LOCKED_DATA_SEG
de_pending      dd      0               ; a key event is still due: its code must stay loaded
de_event        dd      0
de_count        dd      0
de_keys         dd      MAX_KEYS dup (0)
VxD_LOCKED_DATA_ENDS

VxD_LOCKED_CODE_SEG

BeginProc DOSEND_Control
        Control_Dispatch W32_DEVICEIOCONTROL, DOSEND_Dioc
        Control_Dispatch Sys_Dynamic_Device_Init, DOSEND_Ok
        Control_Dispatch Sys_Dynamic_Device_Exit, DOSEND_Exit
        clc
        ret
EndProc DOSEND_Control

BeginProc DOSEND_Ok
        clc
        ret
EndProc DOSEND_Ok

; An event still due would run in freed code
BeginProc DOSEND_Exit
        xor     esi, esi
        xchg    esi, de_event
        or      esi, esi
        jz      @F
        mov     de_pending, 0
        VMMCall Cancel_VM_Event
@@:     clc
        ret
EndProc DOSEND_Exit

; EAX = VM id. Returns EBX = its handle, carry set if there is none or it is the
; system VM, which is Windows itself.
BeginProc DE_Find
        push    eax
        VMMCall Get_Sys_VM_Handle
        mov     edx, ebx
        pop     eax
def_next:
        VMMCall Get_Next_VM_Handle
        cmp     ebx, edx
        je      def_none
        cmp     [ebx.CB_VMID], eax
        jne     def_next
        clc
        ret
def_none:
        stc
        ret
EndProc DE_Find

BeginProc DOSEND_Dioc
        mov     eax, [esi.dwIoControlCode]
        cmp     eax, OP_LIST
        je      dd_list
        cmp     eax, OP_KEYS
        je      dd_keys
        xor     eax, eax                ; open and close of the handle
        ret

dd_list:
        mov     edi, [esi.lpvOutBuffer]
        mov     ecx, [esi.cbOutBuffer]
        shr     ecx, 3
        VMMCall Get_Sys_VM_Handle
        mov     edx, ebx
        xor     eax, eax                ; bytes given
ddl_next:
        push    eax
        VMMCall Get_Next_VM_Handle
        pop     eax
        cmp     ebx, edx
        je      ddl_done
        jecxz   ddl_done
        push    [ebx.CB_VMID]
        pop     dword ptr [edi]
        push    [ebx.CB_VM_Status]
        pop     dword ptr [edi+4]
        add     edi, 8
        add     eax, 8
        dec     ecx
        jmp     ddl_next
ddl_done:
        mov     edi, [esi.lpcbBytesReturned]
        or      edi, edi
        jz      @F
        mov     [edi], eax
@@:     xor     eax, eax
        ret

dd_keys:
        cmp     de_pending, 0
        jne     dd_busy
        mov     edi, [esi.lpvInBuffer]
        mov     ecx, [edi+4]
        cmp     ecx, MAX_KEYS
        ja      dd_param
        lea     eax, [ecx*4+8]
        cmp     eax, [esi.cbInBuffer]
        ja      dd_param
        mov     eax, [edi]
        push    ecx
        call    DE_Find
        pop     ecx
        jc      dd_none
        mov     de_count, ecx
        lea     esi, [edi+8]
        mov     edi, OFFSET32 de_keys
        cld
        rep movsd
        mov     de_pending, 1
        xor     edx, edx
        mov     esi, OFFSET32 DE_Type
        VMMCall Schedule_VM_Event
        cmp     de_pending, 0           ; already run: its handle is stale
        je      @F
        mov     de_event, esi
@@:     xor     eax, eax
        ret

dd_param:
        mov     eax, ERR_PARAM
        ret
dd_busy:
        mov     eax, ERR_BUSY
        ret
dd_none:
        mov     eax, ERR_NOT_FOUND
        ret
EndProc DOSEND_Dioc

; VM event: runs with the session's own low memory in place
BeginProc DE_Type
        mov     de_event, 0
        mov     esi, OFFSET32 de_keys
        mov     ecx, de_count
        jecxz   det_done
det_key:
        movzx   edi, word ptr ds:[BDA_TAIL]
        lea     edx, [edi+2]
        cmp     dx, word ptr ds:[BDA_END]
        jb      @F
        movzx   edx, word ptr ds:[BDA_START]
@@:     cmp     dx, word ptr ds:[BDA_HEAD]
        je      det_done                ; full
        mov     eax, [esi]
        mov     word ptr [edi+400h], ax
        mov     word ptr ds:[BDA_TAIL], dx
        add     esi, 4
        dec     ecx
        jnz     det_key
det_done:
        mov     de_pending, 0
        ret
EndProc DE_Type

VxD_LOCKED_CODE_ENDS

        end
