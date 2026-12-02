; M8SSVT.COM - what a short stroke costs on the card, against LINEDRAW, so a driver can choose.
;
; EXT_SHORT_STROKE (C6EEh) draws two vectors a write (eight directions, length 0-15) once LINEDRAW_OPT
; DIR_TYPE is set (M8SSV4). Each arm runs N iterations, waiting for FIFO room as m8dos does
; (EXT_FIFO_STATUS), timed in BIOS ticks (55 ms). Strokes go out and back, so the position stays put.
;   0  room check only                                          (the loop's own cost)
;   1  FRGD_COLOR write                                         (one plain write)
;   2  SHORT_STROKE 9EE8h 1898h: 9 px right, 9 px back
;   3  EXT_SHORT_STROKE C6EEh 1898h, same vectors
;   4  CUR_X, CUR_Y, EXT_SHORT_STROKE 1800h: one 9-pixel line   (3 writes)
;   5  LINEDRAW_INDEX 0, four LINEDRAW coordinates: one 9-pixel line (5 writes)
;   6  as 5 with LINEDRAW_OPT 0 before and 4 after, as m8dos m8_line (7 writes)
; Writes M8SSVT.BIN: "M8SC", N, then 7 tick counts (words). Engine only; DOS boot. Draws at
; (100,700)-(117,700), off any 640x480 or 800x600 screen.

        org     100h

N               equ     20000
NARM            equ     7

        jmp     start

oname   db      'M8SSVT.BIN', 0
m_ok    db      'M8SSVT: done, results in M8SSVT.BIN', 13, 10, '$'
m_out   db      'M8SSVT: cannot write M8SSVT.BIN', 13, 10, '$'
hdr     db      'M8SC'
nval    dw      N
ticks   times NARM dw 0
arm     dw      0
cnt     dw      0
t0      dw      0

%macro  OUTW 2
        mov     dx, %1
        mov     ax, %2
        out     dx, ax
%endmacro

; wait until the FIFO has room for %1 entries (EXT_FIFO_STATUS bit 15-n clear)
%macro  ROOM 1
%%w:    mov     dx, 9AEEh
        in      ax, dx
        test    ax, 8000h >> %1
        jnz     %%w
%endmacro

start:
        cld
        call    init
        mov     word [arm], 0
armlp:  call    setup
        call    idle
        call    tsync
        mov     word [cnt], N
        mov     bx, [arm]
        shl     bx, 1
        jmp     [jt + bx]
jt      dw      a0, a1, a2, a3, a4, a5, a6

a0:     ROOM    1
        dec     word [cnt]
        jnz     a0
        jmp     adone
a1:     ROOM    1
        OUTW    0A6E8h, 0Fh
        dec     word [cnt]
        jnz     a1
        jmp     adone
a2:     ROOM    1
        OUTW    9EE8h, 1898h
        dec     word [cnt]
        jnz     a2
        jmp     adone
a3:     ROOM    1
        OUTW    0C6EEh, 1898h
        dec     word [cnt]
        jnz     a3
        jmp     adone
a4:     ROOM    3
        OUTW    86E8h, 100
        OUTW    82E8h, 700
        OUTW    0C6EEh, 1800h
        dec     word [cnt]
        jnz     a4
        jmp     adone
a5:     ROOM    5
        OUTW    9AEEh, 0                ; LINEDRAW_INDEX
        OUTW    0FEEEh, 100
        OUTW    0FEEEh, 700
        OUTW    0FEEEh, 108
        OUTW    0FEEEh, 700
        dec     word [cnt]
        jnz     a5
        jmp     adone
a6:     ROOM    7
        OUTW    0A2EEh, 0
        OUTW    9AEEh, 0
        OUTW    0FEEEh, 100
        OUTW    0FEEEh, 700
        OUTW    0FEEEh, 108
        OUTW    0FEEEh, 700
        OUTW    0A2EEh, 4
        dec     word [cnt]
        jnz     a6

adone:  call    idle
        call    tread
        mov     bx, [arm]
        shl     bx, 1
        mov     [ticks + bx], ax
        inc     word [arm]
        cmp     word [arm], NARM
        jae     wrout
        jmp     armlp

wrout:  call    init
        mov     ah, 3Ch
        xor     cx, cx
        mov     dx, oname
        int     21h
        jc      .err
        mov     bx, ax
        mov     ah, 40h
        mov     cx, 4 + 2 + 2 * NARM
        mov     dx, hdr
        int     21h
        mov     ah, 3Eh
        int     21h
        mov     dx, m_ok
        jmp     .say
.err:   mov     dx, m_out
.say:   mov     ah, 9
        int     21h
        mov     ax, 4C00h
        int     21h

; Per arm: engine state for the strokes and lines. A CMD write sets LINEDRAW_OPT's line bits, so
; LINEDRAW_OPT is written after it. The CMD is a one-pixel line that gives SHORT_STROKE its draw bits.
setup:  call    init
        OUTW    0A6E8h, 0Fh             ; FRGD_COLOR
        OUTW    0BAE8h, 27h             ; FRGD_MIX: FRGD_COLOR, replace
        OUTW    86E8h, 100
        OUTW    82E8h, 700
        OUTW    96E8h, 0
        OUTW    9AE8h, 2011h            ; line, draw, write: one pixel
        call    idle
        OUTW    0CEEEh, 2211h           ; DP_CONFIG: foreground colour, draw
        OUTW    0A2EEh, 08h             ; LINEDRAW_OPT: DIR_TYPE degree
        OUTW    86E8h, 100
        OUTW    82E8h, 700
        call    idle
        ret

; Engine reset, pitch, scissors, masks, 8514/A data path (as M8SSV3).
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
        OUTW    0A2EEh, 0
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

; wait for a tick edge, remember it
tsync:  push    es
        xor     ax, ax
        mov     es, ax
        mov     ax, [es:046Ch]
.s:     cmp     ax, [es:046Ch]
        je      .s
        mov     ax, [es:046Ch]
        mov     [t0], ax
        pop     es
        ret

; AX = ticks since tsync
tread:  push    es
        xor     ax, ax
        mov     es, ax
        mov     ax, [es:046Ch]
        sub     ax, [t0]
        pop     es
        ret
