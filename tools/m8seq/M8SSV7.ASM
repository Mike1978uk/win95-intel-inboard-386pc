; M8SSV7.COM - does a LINEDRAW_OPT write race the line still drawing? The Windows driver (m8hw.c
; m8_hw_line_fast) writes LINEDRAW_OPT at the start of every line, with no wait for the engine.
; Sequence, in a 192x100 cell: LINEDRAW (5,5)-(185,40) with OPT 04h; strokes from (5,50) right 150
; (ten vectors) with OPT 0Ch; LINEDRAW (5,95)-(185,60) with OPT 04h; strokes from (5,25) down-right 15 and
; right 15. Cell A at (0,600) waits for idle between them; cell B at (0,700) writes them back to back, as
; the driver does. Writes M8SSV7.BIN: "M8V7", cell A then cell B, 192x100 each. The probe does not judge.
; Run from a DOS boot; engine only.

        org     100h

        jmp     start

oname   db      'M8SSV7.BIN', 0
m_ok    db      'M8SSV7: done, results in M8SSV7.BIN', 13, 10, '$'
m_out   db      'M8SSV7: cannot write M8SSV7.BIN', 13, 10, '$'
hdr     db      'M8V7'
fh      dw      0
yb      dw      0
waitf   dw      0

%macro  OUTW 2
        mov     dx, %1
        mov     ax, %2
        out     dx, ax
%endmacro

%macro  MAYBE_IDLE 0
        cmp     word [waitf], 0
        je      %%n
        call    idle
%%n:
%endmacro

; OUTY port, y offset: port <- [yb] + offset
%macro  OUTY 2
        mov     dx, %1
        mov     ax, [yb]
        add     ax, %2
        out     dx, ax
%endmacro

start:
        cld
        mov     ah, 3Ch
        xor     cx, cx
        mov     dx, oname
        int     21h
        jnc     .op
        jmp     .err
.op:    mov     [fh], ax
        mov     bx, ax
        mov     ah, 40h
        mov     cx, 4
        mov     dx, hdr
        int     21h
        mov     word [yb], 600
        mov     word [waitf], 1
.cell:  call    init
        OUTW    0BAE8h, 27h
        OUTW    0A6E8h, 0
        OUTW    86E8h, 0
        OUTY    82E8h, 0
        OUTW    96E8h, 191
        OUTW    0BEE8h, 99
        OUTW    9AE8h, 40F3h
        call    idle
        OUTW    0A6E8h, 0Fh
        OUTW    0BAE8h, 27h
        OUTW    0CEEEh, 2211h
        call    idle
        ; LINEDRAW 1
        OUTW    0A2EEh, 04h
        OUTW    9AEEh, 0
        OUTW    0FEEEh, 5
        OUTY    0FEEEh, 5
        OUTW    0FEEEh, 185
        OUTY    0FEEEh, 40
        MAYBE_IDLE
        ; strokes: right 150 = ten vectors of 15
        OUTW    0A2EEh, 0Ch
        OUTW    86E8h, 5
        OUTY    82E8h, 50
        mov     cx, 5
.s1:    OUTW    0C6EEh, 1F1Fh
        loop    .s1
        MAYBE_IDLE
        ; LINEDRAW 2
        OUTW    0A2EEh, 04h
        OUTW    9AEEh, 0
        OUTW    0FEEEh, 5
        OUTY    0FEEEh, 95
        OUTW    0FEEEh, 185
        OUTY    0FEEEh, 60
        MAYBE_IDLE
        ; strokes: down-right 15, right 15
        OUTW    0A2EEh, 0Ch
        OUTW    86E8h, 5
        OUTY    82E8h, 25
        OUTW    0C6EEh, 0FF1Fh
        call    idle
        ; read the cell back
        call    init
        OUTW    0BAE8h, 47h
        OUTW    86E8h, 0
        OUTY    82E8h, 0
        OUTW    96E8h, 191
        OUTW    0BEE8h, 99
        call    idle
        OUTW    9AE8h, 53B0h
        mov     di, buf
        mov     cx, 9600
.r:     call    dready
        mov     dx, 0E2E8h
        in      ax, dx
        stosw
        loop    .r
        call    idle
        mov     bx, [fh]
        mov     ah, 40h
        mov     cx, 19200
        mov     dx, buf
        int     21h
        cmp     word [waitf], 0
        je      .done
        mov     word [waitf], 0
        mov     word [yb], 700
        jmp     .cell
.done:  OUTW    0A2EEh, 0
        mov     bx, [fh]
        mov     ah, 3Eh
        int     21h
        mov     dx, m_ok
        jmp     .say
.err:   mov     dx, m_out
.say:   mov     ah, 9
        int     21h
        mov     ax, 4C00h
        int     21h

; Engine reset (clears any operation still waiting for data), pitch, scissors, masks, 8514/A data path.
init:   OUTW    42E8h, 9000h
        OUTW    42E8h, 5000h
        call    idle
        OUTW    0BEE8h, 5006h
        OUTW    76EEh, 0080h
        OUTW    72EEh, 0
        OUTW    6EEEh, 0
        OUTW    0BEE8h, 1000h
        OUTW    0BEE8h, 2000h
        OUTW    0BEE8h, 33FFh
        OUTW    0BEE8h, 43FFh
        OUTW    0AAE8h, 00FFh
        OUTW    0AEE8h, 00FFh
        OUTW    0BEE8h, 0A000h
        OUTW    0EEEEh, 0
        OUTW    0CEEEh, 0
        ret

idle:   push    cx
        mov     dx, 9AE8h
        xor     cx, cx
.i:     in      ax, dx
        test    ax, 200h
        jz      .iok
        loop    .i
.iok:   pop     cx
        ret

dready: push    cx
        mov     dx, 9AE8h
        xor     cx, cx
.d:     in      ax, dx
        test    ax, 100h
        jnz     .dok
        loop    .d
.dok:   pop     cx
        ret

buf:
