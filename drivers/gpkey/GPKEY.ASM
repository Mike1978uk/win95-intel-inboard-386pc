;******************************************************************************
;
;   GPKEY.VXD - keypad half of the ALPS GlidePoint Keypad under Windows 95
;
;   The touchpad stays with VMOUSE on COM1. The keypad sends no serial data: it is
;   a shift register clocked by DTR and read on CTS and DSR (two keys per slot),
;   with RTS held up because it powers the touchpad. Protocol and key map:
;   docs/glidepoint_keypad.md.
;
;   Parked between scans, a held key drives CTS or DSR directly, so idle costs one
;   Modem Status Register read per tick. A scan runs only when a line goes active,
;   then every other tick until all keys are up. Keys go to the focus VM through
;   VKD_Force_Keys exactly as if typed.
;
;   SYSTEM.INI [386Enh]: device=gpkey.vxd   GPKeyBase=3F8 (optional, COM1 default)
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vkd.inc
        .list

Declare_Virtual_Device GPKEY, 1, 0, GPKEY_Control, Undefined_Device_ID, Undefined_Init_Order

SLOTS           equ     12
TICK_MS         equ     50
REPEAT_SCANS    equ     5               ; scans (100 ms apart) before a held key repeats

MCR_DTR         equ     01h
MCR_LOOP        equ     10h
MSR_KEYS        equ     30h             ; CTS (bit 4) and DSR (bit 5)

; The delays count Modem Status Register reads, not CPU loops: an ISA read takes
; about a microsecond whatever the CPU clock, and the shift register's lines need
; time to charge. These are the counts KEYSCAN proved on the 5160.
WAIT_LOW        equ     3
WAIT_HIGH       equ     40

VxD_LOCKED_DATA_SEG

gp_mcr          dd      3FCh
gp_msr          dd      3FEh
gp_down         dd      0               ; bit (slot * 2 + line) set while that key is down
gp_busy         dd      0               ; a scan event is scheduled
gp_phase        dd      0
gp_last         dd      -1              ; last key made: the one that repeats
gp_held         dd      0               ; scans it has been held since
gp_buf          db      2 dup (0)

; Set 1 scan code per bit; 0E0xxh = extended. Bit = slot * 2, +1 for DSR.
gp_codes        dw      0E01Ch, 0052h   ; slot 0: Enter  0
                dw      0053h, 0051h    ; slot 1: .  3
                dw      004Ch, 0050h    ; slot 2: 5  2
                dw      0045h, 0047h    ; slot 3: NumLock  7
                dw      004Dh, 004Eh    ; slot 4: 6  +
                dw      004Bh, 004Fh    ; slot 5: 4  1
                dw      0048h, 0049h    ; slot 6: 8  9
                dw      0E035h, 0037h   ; slot 7: /  *
                dw      004Ah, 0        ; slot 8: -
                dw      6 dup (0)       ; slots 9-11: unused

gp_key_name     db      'GPKeyBase', 0

VxD_LOCKED_DATA_ENDS

VxD_LOCKED_CODE_SEG

BeginProc GPKEY_Control
        Control_Dispatch Init_Complete, GPKEY_Init_Complete
        clc
        ret
EndProc GPKEY_Control

; ECX = number of MSR reads. Uses AL, ECX.
BeginProc GP_Wait
        push    edx
        mov     edx, gp_msr
@@:     in      al, dx
        loop    @B
        pop     edx
        ret
EndProc GP_Wait

; DTR is the only bit changed: OUT2 gates the UART's interrupt for VMOUSE and RTS
; powers the touchpad, so both must keep their values.
BeginProc GP_Pulse_Short
        mov     edx, gp_mcr
        in      al, dx
        and     al, NOT MCR_DTR
        out     dx, al
        mov     ecx, WAIT_LOW
        call    GP_Wait
        in      al, dx
        or      al, MCR_DTR
        out     dx, al
        mov     ecx, WAIT_HIGH
        jmp     GP_Wait
EndProc GP_Pulse_Short

; The long low pulse loads the register.
BeginProc GP_Pulse_Long
        mov     ecx, WAIT_LOW
        call    GP_Wait
        mov     edx, gp_mcr
        in      al, dx
        and     al, NOT MCR_DTR
        out     dx, al
        mov     ecx, WAIT_HIGH
        call    GP_Wait
        in      al, dx
        or      al, MCR_DTR
        out     dx, al
        mov     ecx, WAIT_LOW
        jmp     GP_Wait
EndProc GP_Pulse_Long

; Leaves the register where a held key shows on CTS/DSR without clocking.
BeginProc GP_Park
        push    ebx
        mov     ebx, SLOTS
@@:     mov     edx, gp_mcr
        in      al, dx
        and     al, NOT MCR_DTR
        out     dx, al
        mov     ecx, WAIT_HIGH
        call    GP_Wait
        in      al, dx
        or      al, MCR_DTR
        out     dx, al
        mov     ecx, WAIT_LOW
        call    GP_Wait
        dec     ebx
        jnz     @B
        pop     ebx
        ret
EndProc GP_Park

; Returns EAX = bitmap of keys down. Uses EBX, ECX, EDX, ESI.
BeginProc GP_Scan
        mov     edx, gp_mcr
        in      al, dx
        and     al, NOT MCR_LOOP
        or      al, 3                   ; DTR and RTS
        out     dx, al
        mov     ebx, SLOTS
@@:     call    GP_Pulse_Short
        dec     ebx
        jnz     @B
        call    GP_Pulse_Long
        xor     esi, esi
        xor     ebx, ebx
gs_slot:
        or      ebx, ebx
        jz      @F
        call    GP_Pulse_Short
@@:     mov     ecx, WAIT_LOW
        call    GP_Wait
        mov     edx, gp_msr
        in      al, dx
        shr     al, 4
        and     eax, 3
        lea     ecx, [ebx * 2]
        shl     eax, cl
        or      esi, eax
        inc     ebx
        cmp     ebx, SLOTS
        jb      gs_slot
        mov     eax, esi
        ret
EndProc GP_Scan

; EAX = key bit, BL = 0 for make or 80h for break.
BeginProc GP_Send
        movzx   eax, gp_codes[eax * 2]
        or      eax, eax
        jz      gsend_done
        mov     esi, OFFSET32 gp_buf
        xor     ecx, ecx
        or      ah, ah
        jz      @F
        mov     byte ptr [esi], 0E0h
        inc     ecx
@@:     or      al, bl
        mov     [esi + ecx], al
        inc     ecx
        VxDCall VKD_Force_Keys
gsend_done:
        ret
EndProc GP_Send

; Global event: scan, send what changed, repeat a held key, park when all are up.
BeginProc GP_Event
        pushad
        call    GP_Scan
        mov     edi, eax                ; keys down now
        mov     ebp, gp_down

        mov     edx, ebp                ; released: breaks first
        mov     eax, edi
        not     eax
        and     edx, eax
gev_break:
        bsf     eax, edx
        jz      gev_makes
        btr     edx, eax
        push    edx
        mov     bl, 80h
        call    GP_Send
        pop     edx
        jmp     gev_break

gev_makes:
        mov     edx, edi                ; pressed
        mov     eax, ebp
        not     eax
        and     edx, eax
        jz      gev_repeat
gev_make:
        bsf     eax, edx
        jz      gev_store
        btr     edx, eax
        mov     gp_last, eax
        mov     gp_held, 0
        push    edx
        xor     bl, bl
        call    GP_Send
        pop     edx
        jmp     gev_make

gev_repeat:
        mov     eax, gp_last
        or      eax, eax
        js      gev_store
        bt      edi, eax
        jnc     gev_store
        inc     gp_held
        cmp     gp_held, REPEAT_SCANS
        jb      gev_store
        xor     bl, bl
        call    GP_Send

gev_store:
        mov     gp_down, edi
        or      edi, edi
        jnz     @F
        mov     gp_last, -1
        call    GP_Park
@@:     mov     gp_busy, 0
        popad
        ret
EndProc GP_Event

; Global time-out, every TICK_MS. Idle: one MSR read. The scan itself runs as a
; global event, outside the timer interrupt.
BeginProc GP_Tick
        pushad
        mov     eax, TICK_MS
        xor     edx, edx
        mov     esi, OFFSET32 GP_Tick
        VMMCall Set_Global_Time_Out
        cmp     gp_busy, 0
        jne     gt_done
        cmp     gp_down, 0
        jne     gt_held
        mov     edx, gp_msr
        in      al, dx
        test    al, MSR_KEYS
        jz      gt_done
        jmp     gt_schedule
gt_held:
        xor     gp_phase, 1             ; held: scan every other tick
        jz      gt_done
gt_schedule:
        mov     gp_busy, 1
        xor     edx, edx
        mov     esi, OFFSET32 GP_Event
        VMMCall Schedule_Global_Event
gt_done:
        popad
        ret
EndProc GP_Tick

VxD_LOCKED_CODE_ENDS

VxD_ICODE_SEG

; Init_Complete, not Device_Init: VMOUSE may still be probing the serial mouse on
; this port's control lines until its own Init_Complete, which runs before ours.
BeginProc GPKEY_Init_Complete
        mov     eax, 3F8h
        xor     esi, esi                ; [386Enh]
        mov     edi, OFFSET32 gp_key_name
        VMMCall Get_Profile_Hex_Int
        lea     edx, [eax + 4]
        mov     gp_mcr, edx
        lea     edx, [eax + 6]
        mov     gp_msr, edx
        call    GP_Park
        mov     eax, TICK_MS
        xor     edx, edx
        mov     esi, OFFSET32 GP_Tick
        VMMCall Set_Global_Time_Out
        clc
        ret
EndProc GPKEY_Init_Complete

VxD_ICODE_ENDS

        end
