; BLCPU.SYS - switch on the cache and the 2x clock of an IBM Blue Lightning 486 from CONFIG.SYS.
;
;   DEVICE=C:\WINDOWS\HIMEM.SYS
;   DEVICE=C:\BLCPU.SYS             after HIMEM.SYS, before EMM386.EXE
;
; After HIMEM: memory above 1 MB becomes cacheable here, and HIMEM tests the A20 line by comparing
; memory at 0 and at 1 MB. With A20 masked outside the CPU, the cache would keep the wrong copy.
; Before EMM386: the registers can only be reached while the CPU is in real mode.
;
; Hold Shift to skip it. Nothing stays in memory: it reports itself as a block device with no
; units, which DOS drops.
;
; Build: nasm -f bin -o BLCPU.SYS BLCPU.ASM

        bits    16
        cpu     586             ; for RDMSR and WRMSR
        org     0

OPREG     equ     1000h           ; processor operation: cache, snooping, OUT behaviour
CRCR    equ     1001h           ; which memory is cacheable
CLOCKR    equ     1002h           ; clock multiplier

        dd      -1
        dw      0               ; block device
        dw      strategy
        dw      interrupt
        db      0
        times 7 db 0

request dd      0

strategy:
        mov     [cs:request], bx
        mov     [cs:request+2], es
        retf

interrupt:
        pushf
        push    ds
        push    es
        push    bx
        les     bx, [cs:request]
        cmp     byte [es:bx+2], 0
        jne     unknown
        mov     byte [es:bx+13], 0      ; no units
        mov     word [es:bx+14], 0      ; resident part ends where it starts
        mov     [es:bx+16], cs
        mov     word [es:bx+3], 0100h
        push    ax
        push    cx
        push    dx
        push    si
        push    cs
        pop     ds
        cld
        call    set_up
        mov     ah, 9
        int     21h
        pop     si
        pop     dx
        pop     cx
        pop     ax
        jmp     short leave_it
unknown:
        mov     word [es:bx+3], 8103h
leave_it:
        pop     bx
        pop     es
        pop     ds
        popf
        retf

; Returns DX -> the message to print. No 386 instruction runs until a 386 is known to be there.
set_up:
        push    es
        mov     ax, 40h
        mov     es, ax
        test    byte [es:17h], 3
        pop     es
        mov     dx, m_skip
        jnz     .out

        mov     dx, m_cpu
        pushf                           ; bits 12-14 of FLAGS: all ones on an 8086, zero on a 286
        pop     ax
        mov     cx, ax
        and     ax, 0FFFh
        push    ax
        popf
        pushf
        pop     ax
        and     ax, 0F000h
        cmp     ax, 0F000h
        je      .out
        mov     ax, cx
        or      ax, 7000h
        push    ax
        popf
        pushf
        pop     ax
        push    cx
        popf
        test    ax, 7000h
        jz      .out

        smsw    ax
        test    al, 1
        mov     dx, m_v86
        jnz     .out

        push    eax
        push    ebx
        push    ecx
        push    edx
        call    registers
        pop     edx
        pop     ecx
        pop     ebx
        pop     eax
        mov     dx, [result]
.out:
        ret

registers:
        mov     word [result], m_cpu
        pushfd                          ; a CPU with CPUID is not a Blue Lightning, and may
        pop     eax                     ; raise exception 13 (IRQ 5's vector) for RDMSR
        mov     ecx, eax
        xor     eax, 200000h
        push    eax
        popfd
        pushfd
        pop     eax
        push    ecx
        popfd
        xor     eax, ecx
        test    eax, 200000h
        jnz     .out

        cli
        push    es
        push    word 0
        pop     es
        push    dword [es:6*4]
        mov     word [es:6*4], no_msr
        mov     [es:6*4+2], cs
        mov     byte [fault], 0
        mov     ecx, OPREG
        rdmsr                           ; 2 bytes, stepped over by no_msr
        cmp     byte [fault], 0
        jne     .restore

        ; What is cacheable first, the cache itself last.
        mov     ecx, CRCR
        rdmsr
        mov     eax, 000003FFh          ; the low 640 KB, and no read-only areas
        mov     dl, 0F0h                ; 1 MB to 16 MB
        wrmsr
        mov     ecx, CLOCKR
        rdmsr
        and     eax, 00FFFFFFh
        or      eax, 03000000h          ; 2x
        wrmsr
        mov     ecx, OPREG
        rdmsr
        mov     ah, 8Ch
        wrmsr
        invd                            ; written through, so nothing is lost
        mov     al, 92h                 ; cache on, with snooping: never one without the other
        wrmsr

        mov     word [result], m_bad
        rdmsr
        cmp     ax, 8C92h
        jne     .restore
        mov     ecx, CRCR
        rdmsr
        cmp     ax, 03FFh
        jne     .restore
        cmp     dl, 0F0h
        jne     .restore
        mov     ecx, CLOCKR
        rdmsr
        shr     eax, 24
        cmp     al, 3
        jne     .restore
        mov     word [result], m_ok
.restore:
        pop     dword [es:6*4]
        pop     es
        sti
.out:
        ret

no_msr:
        push    bp
        mov     bp, sp
        add     word [bp+2], 2
        pop     bp
        mov     byte [cs:fault], 1
        iret

result  dw      0
fault   db      0
m_ok    db      'BLCPU: cache on, clock 2x', 13, 10, '$'
m_bad   db      'BLCPU: the CPU did not keep the settings', 13, 10, '$'
m_cpu   db      'BLCPU: not a Blue Lightning CPU, nothing changed', 13, 10, '$'
m_v86   db      'BLCPU: put this line above EMM386.EXE, nothing changed', 13, 10, '$'
m_skip  db      'BLCPU: skipped (Shift held)', 13, 10, '$'
