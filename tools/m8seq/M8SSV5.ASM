; M8SSV5.COM - EXT_SHORT_STROKE (C6EEh) details a driver needs before using it, degree mode (M8SSV5).
; From (30h, area + 8) in a cleared 32x16 area, FRGD_COLOR 0Fh, DP_CONFIG 2211h. Case: LINEDRAW_OPT, stroke word:
;   0-3  08h  1000h, 1100h, 1200h, 1F00h   right, length 0, 1, 2, 15 (pixels per length)
;   4    08h  14D4h                        right 4 then down 4 (the corner: drawn once or twice? same colour,
;                                          so the record shows only where; case 5 shows the order)
;   5    08h  0400h then 00D4h             right 4 as a MOVE, then down 4: does a move advance the pen?
;   6    0Ch  1400h                        right 4 with LAST_PEL_OFF: 4 or 5 pixels?
;   7    0Ch  14D4h                        the corner with LAST_PEL_OFF
; Case 5 writes its second word separately (high byte a null vector). Writes M8SSV5.BIN: "M8V5" + 8 x 512 pixels.
; Run from a DOS boot; engine only.

        org     100h

        jmp     start

oname   db      'M8SSV5.BIN', 0
m_ok    db      'M8SSV5: done, results in M8SSV5.BIN', 13, 10, '$'
m_out   db      'M8SSV5: cannot write M8SSV5.BIN', 13, 10, '$'
hdr     db      'M8V5'
buf     times 8 * 512 db 0
ssv     dw      1000h, 1100h, 1200h, 1F00h, 14D4h, 0400h, 1400h, 14D4h
ssv2    dw      0, 0, 0, 0, 0, 00D4h, 0, 0
lopt    dw      8, 8, 8, 8, 8, 8, 0Ch, 0Ch
cn      dw      0
arm     dw      0
ybase   dw      0

%macro  OUTW 2
        mov     dx, %1
        mov     ax, %2
        out     dx, ax
%endmacro

start:
        cld
        mov     word [arm], 0
.a:     mov     word [cn], 0
.c:     call    init
        mov     ax, [cn]
        mov     cl, 4
        shl     ax, cl
        add     ax, 600
        mov     [ybase], ax
        ; clear 32x16 at (20h, ybase) to 00h
        OUTW    0BAE8h, 27h
        OUTW    0A6E8h, 0
        OUTW    86E8h, 20h
        mov     dx, 82E8h
        mov     ax, [ybase]
        out     dx, ax
        OUTW    96E8h, 31
        OUTW    0BEE8h, 15
        OUTW    9AE8h, 40F3h
        call    idle
        OUTW    0A6E8h, 0Fh             ; FRGD_COLOR
        OUTW    0BAE8h, 27h             ; FRGD_MIX: FRGD_COLOR, replace
        OUTW    0CEEEh, 2211h           ; DP_CONFIG: foreground colour, draw
        mov     bx, [cn]                ; LINEDRAW_OPT for the case
        shl     bx, 1
        mov     ax, [lopt + bx]
        mov     dx, 0A2EEh
        out     dx, ax
        call    idle
        OUTW    86E8h, 30h              ; CUR_X
        mov     dx, 82E8h               ; CUR_Y
        mov     ax, [ybase]
        add     ax, 8
        out     dx, ax
        mov     bx, [cn]
        shl     bx, 1
        mov     ax, [ssv + bx]
        mov     dx, 0C6EEh              ; EXT_SHORT_STROKE: two vectors
        out     dx, ax
        mov     ax, [ssv2 + bx]
        or      ax, ax
        jz      .one
        out     dx, ax
.one:
        call    idle
        ; read the area back
        call    init
        OUTW    0BAE8h, 47h
        OUTW    86E8h, 20h
        mov     dx, 82E8h
        mov     ax, [ybase]
        out     dx, ax
        OUTW    96E8h, 31
        OUTW    0BEE8h, 15
        call    idle
        OUTW    9AE8h, 53B0h
        mov     ax, [cn]
        mov     cl, 9
        shl     ax, cl
        add     ax, buf
        mov     di, ax
        mov     cx, 256
.r:     call    dready
        mov     dx, 0E2E8h
        in      ax, dx
        stosw
        loop    .r
        call    idle
        inc     word [cn]
        cmp     word [cn], 8
        jb      .c
        inc     word [arm]
        cmp     word [arm], 1
        jb      .a
        OUTW    0A2EEh, 0               ; leave LINEDRAW_OPT as M8SSV3 found it

        mov     ah, 3Ch
        xor     cx, cx
        mov     dx, oname
        int     21h
        jc      .err
        mov     bx, ax
        mov     ah, 40h
        mov     cx, 4 + 8 * 512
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
