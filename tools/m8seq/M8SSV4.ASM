; M8SSV4.COM - does LINEDRAW_OPT DIR_TYPE (A2EEh bit 3) decide how EXT_SHORT_STROKE (C6EEh) reads its
; direction bits? M8SSV3 (LINEDRAW_OPT 0) drew only 45-degree diagonals: bit 7 down, bit 5 right, bit 6 no effect -
; the guide's octant reading (YDIR, YMAJOR, XDIR). The guide (9-22) says DIR_TYPE is used by short stroke vectors;
; set to 1 the bits are degrees (0-315 in 45s). Two arms of M8SSV3's 18 cases:
;   arm 0  LINEDRAW_OPT 00h (should repeat M8SSV3)
;   arm 1  LINEDRAW_OPT 08h (DIR_TYPE = degree)
; Writes M8SSV4.BIN: "M8V4" + 36 x 512 pixels (arm 0 cases 0-17, then arm 1). Run from a DOS boot; engine only.

        org     100h

        jmp     start

oname   db      'M8SSV4.BIN', 0
m_ok    db      'M8SSV4: done, results in M8SSV4.BIN', 13, 10, '$'
m_out   db      'M8SSV4: cannot write M8SSV4.BIN', 13, 10, '$'
hdr     db      'M8V4'
buf     times 36 * 512 db 0
ssv     dw      1400h, 3400h, 5400h, 7400h, 9400h, 0B400h, 0D400h, 0F400h, 0014h, 0034h, 0054h, 0074h, 0094h, 00B4h, 00D4h, 00F4h, 1F00h, 0400h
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
        mov     ax, [arm]               ; LINEDRAW_OPT: 00h or 08h (DIR_TYPE)
        mov     cl, 3
        shl     ax, cl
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
        mov     ax, [arm]
        mov     bx, 18
        mul     bx
        add     ax, [cn]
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
        cmp     word [cn], 18
        jb      .c
        inc     word [arm]
        cmp     word [arm], 2
        jb      .a
        OUTW    0A2EEh, 0               ; leave LINEDRAW_OPT as M8SSV3 found it

        mov     ah, 3Ch
        xor     cx, cx
        mov     dx, oname
        int     21h
        jc      .err
        mov     bx, ax
        mov     ah, 40h
        mov     cx, 4 + 36 * 512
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
