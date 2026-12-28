; EMMTRAP.COM - the JEMMTRAP tests through MS EMM386's own port trapping.
;
;   int 2Fh ax=4A15h bx=0  dx=first port, edx high=last port, cx=count,
;                          ds:si = table of (port, handler offset),
;                          di = size of the segment the handler needs; CF=error
;   handler: protected mode, far return; edx = port, cl = 0 for IN,
;            al = data, CF set = not virtualised
;   https://mirror.cs.msu.ru/oldlinux.org/Linux.old/docs/interrupts/int-html/rb-4852.htm
;   and SoftMPU, SRC/RESIDENT.ASM and PORTHAND.ASM, https://github.com/bjt42/softmpu
;
; The interface has no uninstall call, so the program stays resident and the
; handler declines once the tests are over. Run it once per boot.
;
; build: nasm -f bin emmtrap.asm -o EMMTRAP.COM

        cpu     386
        org     100h

%macro say 1
        mov     dx, %1
        call    puts
%endmacro

start:
        mov     al, 34h
        call    pitmode
        say     m_off
        call    thousand
        say     m_nocard
        call    adlib_plain
        say     m_tplain
        call    timeit

        mov     edx, 03890388h
        mov     cx, 2
        mov     si, table
        mov     di, prog_end
        mov     ax, 4A15h
        xor     bx, bx
        stc
        int     2Fh
        push    cs
        pop     ds
        push    cs
        pop     es
        jc      noemm
        say     m_inst

        mov     byte [active], 1
        mov     byte [status], 5Ah
        say     m_on
        call    thousand
        say     m_ecx
        mov     eax, [ecx_in]
        call    hexdword
        say     m_ecxo
        mov     eax, [ecx_out]
        call    hexdword
        say     crlf
        mov     byte [active], 0
        say     m_decl
        call    thousand

        mov     byte [active], 1
        say     m_c0
        mov     byte [second], 0C0h
        call    adlib
        say     m_00
        mov     byte [second], 00h
        call    adlib

        mov     byte [status], 5Ah
        mov     dword [reads], 0
        say     m_ttrap
        call    timeit
        say     m_hits
        mov     eax, [reads]
        call    decimal
        say     crlf
        mov     byte [active], 0
        mov     al, 36h
        call    pitmode

        say     m_done
        mov     dx, (prog_end - $$ + 100h + 15) / 16
        mov     ax, 3100h
        int     21h

noemm:  mov     al, 36h
        call    pitmode
        say     m_noemm
        mov     ax, 4C01h
        int     21h

; DS is a data alias of CS here; EMM386 builds it from the real-mode segment
handler:
        cmp     byte [active], 1
        jne     .no
        test    cl, cl
        jnz     .out
        mov     [ecx_in], ecx
        inc     dword [reads]
        mov     al, [status]
        clc
        retf
.out:   mov     [ecx_out], ecx
        inc     dword [writes]
        clc
        retf
.no:    stc
        retf

hexdword:
        push    eax
        shr     eax, 16
        call    hexword
        pop     eax
        jmp     hexword

thousand:
        mov     dword [reads], 0
        mov     dword [writes], 0
        mov     dx, 388h
        mov     cx, 1000
.w:     xor     al, al
        out     dx, al
        loop    .w
        mov     cx, 1000
.r:     in      al, dx
        loop    .r
        mov     [value], al
        say     m_reads
        mov     eax, [reads]
        call    decimal
        say     m_writes
        mov     eax, [writes]
        call    decimal
        say     m_value
        mov     al, [value]
        call    hexbyte
        say     m_h
        ret

; register al = ah
opl:    mov     dx, 388h
        out     dx, al
        mov     cx, 6
.a:     in      al, dx
        loop    .a
        inc     dx
        mov     al, ah
        out     dx, al
        dec     dx
        mov     cx, 35
.d:     in      al, dx
        loop    .d
        ret

%macro reg 2
        mov     ax, (%2 << 8) | %1
        call    opl
%endmacro

; trapped run: the handler answers 00h first, then [second]
adlib:  mov     byte [status], 00h
        reg     4, 60h
        reg     4, 80h
        mov     dx, 388h
        in      al, dx
        mov     [s1], al
        reg     2, 0FFh
        reg     4, 21h
        call    wait80us
        mov     al, [second]
        mov     [status], al
        mov     dx, 388h
        in      al, dx
        mov     [s2], al
        jmp     verdict

adlib_plain:
        reg     4, 60h
        reg     4, 80h
        mov     dx, 388h
        in      al, dx
        mov     [s1], al
        reg     2, 0FFh
        reg     4, 21h
        call    wait80us
        mov     dx, 388h
        in      al, dx
        mov     [s2], al
        reg     4, 60h
        reg     4, 80h

verdict:
        say     m_s1
        mov     al, [s1]
        call    hexbyte
        say     m_s2
        mov     al, [s2]
        call    hexbyte
        mov     al, [s1]
        and     al, 0E0h
        jnz     .no
        mov     al, [s2]
        and     al, 0E0h
        cmp     al, 0C0h
        jne     .no
        say     m_found
        ret
.no:    say     m_notfound
        ret

; two BIOS ticks, well over the 80 us the OPL timer needs
wait80us:
        push    es
        push    word 40h
        pop     es
        mov     bx, [es:6Ch]
        add     bx, 2
.w:     cmp     bx, [es:6Ch]
        jne     .w
        pop     es
        ret

pitmode:
        cli
        out     43h, al
        xor     al, al
        out     40h, al
        out     40h, al
        sti
        ret

pitread:
        xor     al, al
        out     43h, al
        in      al, 40h
        mov     ah, al
        in      al, 40h
        xchg    al, ah
        ret

; 100 batches of 100 reads, each batch well inside one PIT wrap
timeit: mov     dword [ticks], 0
        mov     bp, 100
.b:     cli
        call    pitread
        mov     bx, ax
        mov     dx, 388h
        mov     cx, 100
.r:     in      al, dx
        loop    .r
        call    pitread
        sti
        sub     bx, ax
        movzx   eax, bx
        add     [ticks], eax
        dec     bp
        jnz     .b
        mov     eax, [ticks]
        call    decimal
        say     m_ticks
        mov     eax, [ticks]
        mov     ecx, 8381
        mul     ecx
        mov     ecx, 10000
        div     ecx             ; total us
        push    eax
        call    decimal
        say     m_us
        pop     eax             ; us per access = total / 10000, 2 places
        xor     edx, edx
        mov     ecx, 10000
        div     ecx
        push    edx
        call    decimal
        say     m_dot
        pop     eax
        xor     edx, edx
        mov     ecx, 100
        div     ecx
        cmp     al, 10
        jae     .two
        push    ax
        say     m_zero
        pop     ax
.two:   movzx   eax, al
        call    decimal
        say     m_each
        ret

puts:   mov     ah, 9
        int     21h
        ret

putc:   mov     dl, al
        mov     ah, 2
        int     21h
        ret

decimal:
        mov     ebx, 10
        xor     cx, cx
.d:     xor     edx, edx
        div     ebx
        push    dx
        inc     cx
        or      eax, eax
        jnz     .d
.p:     pop     ax
        add     al, '0'
        call    putc
        loop    .p
        ret

hexword:
        push    ax
        mov     al, ah
        call    hexbyte
        pop     ax
hexbyte:
        push    ax
        shr     al, 4
        call    .n
        pop     ax
        and     al, 0Fh
.n:     cmp     al, 10
        sbb     al, 69h
        das
        jmp     putc

m_noemm    db 'int 2Fh 4A15h failed: no EMM386 port trapping',13,10,'$'
m_inst     db '4A15h handler installed',13,10,'$'
m_off      db 'before install:   $'
m_on       db 'trapped 388/389:  $'
m_decl     db 'handler declines: $'
m_ecx      db 'ECX on IN $'
m_ecxo     db '  on OUT $'
m_reads    db 'reads $'
m_writes   db '  writes $'
m_value    db '  last value $'
m_h        db 'h'
crlf       db 13,10,'$'
m_nocard   db 'AdLib test, no trap (bed card):  $'
m_c0       db 'AdLib test, trap 00h then C0h:   $'
m_00       db 'AdLib test, trap 00h then 00h:   $'
m_s1       db 's1=$'
m_s2       db ' s2=$'
m_found    db ' FOUND',13,10,'$'
m_notfound db ' NOT FOUND',13,10,'$'
m_tplain   db '10000 IN 388h untrapped: $'
m_ttrap    db '10000 IN 388h trapped:   $'
m_ticks    db ' ticks, $'
m_us       db ' us, $'
m_dot      db '.$'
m_zero     db '0$'
m_each     db ' us each',13,10,'$'
m_hits     db 'handler reads during timing: $'
m_done     db 'emulator timing, not the 5160',13,10,'$'

align 4
table   dw 388h, handler
        dw 389h, handler
reads   dd 0
writes  dd 0
ticks   dd 0
ecx_in  dd 0
ecx_out dd 0
active  db 0
status  db 0
second  db 0
value   db 0
s1      db 0
s2      db 0
prog_end:
