; JEMMTRAP.COM - show that a DOS program can trap the AdLib ports under Jemm.
; Needs JEMM386/JEMMEX with QPIEMU.DLL loaded (JLOAD QPIEMU.DLL).
;
; QPI subset and callback registers as in Jemm's JLM/QPIEMU/QPIEMU.ASM and
; JLM/QPIEMU/Test/TESTQPI.ASM, https://github.com/Baron-von-Riedesel/Jemm
;   int 2Fh ax=1684h bx=4354h   al=0, es:di = entry
;   ah=03h  version in bx       ax=1A06h/1A07h  get/set callback es:di
;   ax=1A09h/1A0Ah dx=port      trap / untrap
;   callback: dx=port, cl bit 2 = OUT, al = data; ends with retf
;
; build: nasm -f bin jemmtrap.asm -o JEMMTRAP.COM

        cpu     386
        org     100h

%macro say 1
        mov     dx, %1
        call    puts
%endmacro

start:
        mov     ax, 1684h
        mov     bx, 4354h
        int     2Fh
        or      al, al
        jnz     noqpi
        mov     [qpi], di
        mov     [qpi+2], es
        push    cs
        pop     es

        say     m_ver
        mov     ah, 3
        call    far [qpi]
        mov     ax, bx
        call    hexword
        say     crlf

        mov     ax, 1A06h
        call    far [qpi]
        mov     [oldcb], di
        mov     [oldcb+2], es
        push    cs
        pop     es
        mov     di, callback
        mov     ax, 1A07h
        call    far [qpi]
        jc      fail

; --- 1: counts and value, trap on then off
        call    trap
        jc      fail
        mov     byte [status], 5Ah
        say     m_on
        call    thousand
        call    untrap
        say     m_off
        call    thousand

; --- 2: AdLib presence test
        say     m_nocard
        call    adlib_plain
        call    trap
        jc      fail
        say     m_c0
        mov     byte [second], 0C0h
        call    adlib
        say     m_00
        mov     byte [second], 00h
        call    adlib
        call    untrap

; --- 3: 10000 reads of 388h, PIT channel 0 in mode 2
        mov     al, 34h
        call    pitmode
        say     m_tplain
        call    timeit
        call    trap
        jc      fail
        mov     byte [status], 5Ah
        mov     dword [reads], 0
        say     m_ttrap
        call    timeit
        say     m_hits
        mov     eax, [reads]
        call    decimal
        say     crlf
        call    untrap
        mov     al, 36h
        call    pitmode

        les     di, [oldcb]
        mov     ax, 1A07h
        call    far [qpi]
        say     m_done
        mov     ax, 4C00h
        int     21h

noqpi:  say     m_noqpi
        mov     ax, 4C01h
        int     21h
fail:   say     m_fail
        mov     ax, 4C02h
        int     21h

callback:
        test    cl, 4
        jnz     .out
        inc     dword [cs:reads]
        mov     al, [cs:status]
        retf
.out:   inc     dword [cs:writes]
        retf

trap:   mov     dx, 388h
        mov     ax, 1A09h
        call    far [qpi]
        jc      .r
        mov     dx, 389h
        mov     ax, 1A09h
        call    far [qpi]
.r:     ret

untrap: mov     dx, 388h
        mov     ax, 1A0Ah
        call    far [qpi]
        mov     dx, 389h
        mov     ax, 1A0Ah
        call    far [qpi]
        ret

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

m_noqpi    db 'QPI not available (QPIEMU not loaded)',13,10,'$'
m_fail     db 'QPI call failed',13,10,'$'
m_ver      db 'QPI version $'
m_on       db 'trapped 388/389:  $'
m_off      db 'trap removed:     $'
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
qpi     dd 0
oldcb   dd 0
reads   dd 0
writes  dd 0
ticks   dd 0
status  db 0
second  db 0
value   db 0
s1      db 0
s2      db 0
