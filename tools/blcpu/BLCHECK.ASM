; BLCHECK.COM - from plain DOS, show whether BLCPU.SYS's settings are in the CPU. Changes nothing.
;
; Prints registers 1000h, 1001h and 1002h of an IBM Blue Lightning, and how many passes of a small
; loop fit in 36 timer ticks (about 2 s), to compare two starts. Errorlevel 0: settings as wanted.
; For a PC known to have that CPU: it does not test for one. Refuses to run under EMM386 or Windows.
;
; Build: nasm -f bin -o BLCHECK.COM BLCHECK.ASM

        bits    16
        cpu     586
        org     100h

        smsw    ax
        test    al, 1
        mov     dx, m_v86
        jnz     fail

        mov     ecx, 1000h
        rdmsr
        mov     [r0], eax
        call    show
        mov     ecx, 1001h
        rdmsr
        mov     [r1], eax
        mov     [r1h], dl
        call    show
        mov     ecx, 1002h
        rdmsr
        mov     [r2], eax
        call    show

        push    es
        push    word 40h
        pop     es
        xor     ebx, ebx
        mov     ax, [es:6Ch]
.edge:  cmp     ax, [es:6Ch]
        je      .edge
        mov     dx, [es:6Ch]
        add     dx, 36
.pass:  mov     cx, 1000
.spin:  dec     cx
        jnz     .spin
        inc     ebx
        cmp     dx, [es:6Ch]
        jne     .pass
        pop     es
        mov     dx, m_loop
        mov     ah, 9
        int     21h
        mov     eax, ebx
        call    hex32
        call    newline

        cmp     word [r0], 8C92h
        mov     dx, m_bad
        jne     fail
        cmp     word [r1], 03FFh
        jne     fail
        cmp     byte [r1h], 0F0h
        jne     fail
        cmp     byte [r2+3], 3
        jne     fail
        mov     dx, m_ok
        mov     ah, 9
        int     21h
        mov     ax, 4C00h
        int     21h
fail:   mov     ah, 9
        int     21h
        mov     ax, 4C01h
        int     21h

; ECX = register, EDX:EAX = value
show:   push    eax
        push    edx
        mov     eax, ecx
        call    hex32
        mov     dl, ' '
        mov     ah, 2
        int     21h
        pop     eax
        call    hex32
        pop     eax
        call    hex32
newline:
        mov     dx, m_nl
        mov     ah, 9
        int     21h
        ret

hex32:  mov     cx, 8
.next:  rol     eax, 4
        push    eax
        and     al, 15
        add     al, '0'
        cmp     al, '9'
        jbe     .out
        add     al, 7
.out:   mov     dl, al
        mov     ah, 2
        int     21h
        pop     eax
        loop    .next
        ret

m_nl    db      13, 10, '$'
m_loop  db      'loop passes in 36 ticks (hex): $'
m_ok    db      'Cache on, clock 2x, as BLCPU.SYS sets them.', 13, 10, '$'
m_bad   db      'NOT as BLCPU.SYS sets them.', 13, 10, '$'
m_v86   db      'EMM386 or Windows is running: use plain DOS.', 13, 10, '$'
r0      dd      0
r1      dd      0
r2      dd      0
r1h     db      0
