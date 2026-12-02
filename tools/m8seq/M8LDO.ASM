; M8LDO.COM - which engine operations reset LINEDRAW_OPT's LAST_PEL_OFF (04h).
;
; m8dos draws polygon outlines with LINEDRAW after writing LINEDRAW_OPT 04h once, while other
; polygons in the same batch go as SCAN_TO_X spans and fills start from DEST_Y_END. A CMD write is
; known to reset the line bits (M8SSV4). Each arm writes LINEDRAW_OPT, runs one operation away from
; the line, then draws LINEDRAW (100,y)-(108,y) in colour 0Fh on its own row y = 300 + 2 * arm:
;   0  nothing between            (LAST_OFF kept: 8 pixels, x 108 clear)
;   1  CMD: a one-pixel line       (known reset: x 108 drawn)
;   2  DEST_Y_END rectangle fill
;   3  SCAN_TO_X span
;   4  LINEDRAW_OPT 0, nothing     (control: 9 pixels)
; Then reads x 96-111 of each row. Writes M8LDO.BIN: "M8LD", then 5 rows x 16 pixels.
; Engine only; DOS boot. Draws on rows 298-312, x 96-255.

        org     100h

NARM            equ     5
RES             equ     1000h

        jmp     start

oname   db      'M8LDO.BIN', 0
m_ok    db      'M8LDO: done, results in M8LDO.BIN', 13, 10, '$'
m_out   db      'M8LDO: cannot write M8LDO.BIN', 13, 10, '$'
hdr     db      'M8LD'
arm     dw      0
row     dw      0
recp    dw      0

%macro  OUTW 2
        mov     dx, %1
        mov     ax, %2
        out     dx, ax
%endmacro

start:
        cld
        call    init
        call    clr
        mov     word [recp], RES
        mov     word [arm], 0
armlp:  mov     ax, [arm]
        shl     ax, 1
        add     ax, 300
        mov     [row], ax
        call    idle
        OUTW    0A6E8h, 0Fh             ; FRGD_COLOR
        OUTW    0BAE8h, 27h             ; FRGD_MIX: FRGD_COLOR, replace
        OUTW    0CEEEh, 2211h           ; DP_CONFIG: foreground colour, draw
        mov     ax, 4
        cmp     word [arm], 4
        jne     .o
        xor     ax, ax
.o:     mov     dx, 0A2EEh              ; LINEDRAW_OPT
        out     dx, ax
        call    idle
        mov     bx, [arm]
        shl     bx, 1
        jmp     [jt + bx]
jt      dw      line, a1, a2, a3, line

a1:     OUTW    86E8h, 200              ; CUR_X
        mov     ax, [row]
        mov     dx, 82E8h               ; CUR_Y
        out     dx, ax
        OUTW    96E8h, 0                ; MAJ_AXIS: one pixel
        OUTW    9AE8h, 2011h            ; CMD: line, draw, write
        jmp     line
a2:     OUTW    86E8h, 200              ; CUR_X
        OUTW    0A6EEh, 200             ; DEST_X_START
        OUTW    0AAEEh, 210             ; DEST_X_END
        mov     ax, [row]
        mov     dx, 82E8h               ; CUR_Y
        out     dx, ax
        inc     ax
        mov     dx, 0AEEEh              ; DEST_Y_END: starts the fill
        out     dx, ax
        jmp     line
a3:     mov     ax, [row]
        mov     dx, 82E8h               ; CUR_Y
        out     dx, ax
        OUTW    86E8h, 200              ; CUR_X
        OUTW    0CAEEh, 210             ; SCAN_TO_X
line:   call    idle
        OUTW    9AEEh, 0                ; LINEDRAW_INDEX
        OUTW    0FEEEh, 100
        mov     ax, [row]
        mov     dx, 0FEEEh
        out     dx, ax
        OUTW    0FEEEh, 108
        mov     ax, [row]
        mov     dx, 0FEEEh
        out     dx, ax
        call    idle
        call    readrec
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
        mov     cx, 4
        mov     dx, hdr
        int     21h
        mov     ah, 40h
        mov     cx, [recp]
        sub     cx, RES
        mov     dx, RES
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

; rows 298-312, x 96-255, to 00h
clr:    call    idle
        OUTW    0BAE8h, 27h
        OUTW    0A6E8h, 0
        OUTW    86E8h, 96
        OUTW    82E8h, 298
        OUTW    96E8h, 159
        OUTW    0BEE8h, 14
        OUTW    9AE8h, 40F3h
        call    idle
        ret

; record [row], x 96-111, at [recp]
readrec:
        call    idle
        OUTW    0BAE8h, 47h
        OUTW    86E8h, 96
        mov     ax, [row]
        mov     dx, 82E8h
        out     dx, ax
        OUTW    96E8h, 15
        OUTW    0BEE8h, 0
        call    idle
        OUTW    9AE8h, 53B0h
        mov     cx, 8
        mov     di, [recp]
.r:     call    dready
        mov     dx, 0E2E8h
        in      ax, dx
        stosw
        loop    .r
        mov     [recp], di
        call    idle
        OUTW    0BAE8h, 27h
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

dready: push    cx
        mov     dx, 9AE8h
        xor     cx, cx
.d:     in      ax, dx
        test    ax, 100h
        jnz     .dok
        loop    .d
.dok:   pop     cx
        ret
