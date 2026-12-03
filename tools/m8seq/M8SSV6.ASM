; M8SSV6.COM - GDI polylines drawn both ways, as the Windows driver draws them at 8 bpp (m8hw.c
; m8_hw_line_fast): left cell LINEDRAW with LINEDRAW_OPT 04h (LAST_PEL_OFF), right cell EXT_SHORT_STROKE
; with LINEDRAW_OPT 0Ch, CUR_X/CUR_Y at the first point, two vectors a word, an odd count padded with 00h.
; Cases (M8SSV6_GEN.py): eight directions x lengths 1, 3, 15, 16, 20, then four corners. Cells 64x64 at
; (0,600) and (64,600), first point (32,32), FRGD_COLOR 0Fh on 00h, DP_CONFIG 2211h.
; Writes M8SSV6.BIN: "M8V6", then per case the 128x64 area row by row (8,192 bytes). The probe does not judge.
; Run from a DOS boot; engine only.

        org     100h

        jmp     start

oname   db      'M8SSV6.BIN', 0
m_ok    db      'M8SSV6: done, results in M8SSV6.BIN', 13, 10, '$'
m_out   db      'M8SSV6: cannot write M8SSV6.BIN', 13, 10, '$'
hdr     db      'M8V6'
fh      dw      0
cn      dw      0
rec     dw      0

%macro  OUTW 2
        mov     dx, %1
        mov     ax, %2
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
        mov     word [cn], 0
.c:     call    init
        mov     ax, [cn]
        mov     cx, 30
        mul     cx
        add     ax, cases
        mov     [rec], ax
        ; clear 128x64 at (0,600)
        OUTW    0BAE8h, 27h
        OUTW    0A6E8h, 0
        OUTW    86E8h, 0
        OUTW    82E8h, 600
        OUTW    96E8h, 127
        OUTW    0BEE8h, 63
        OUTW    9AE8h, 40F3h
        call    idle
        OUTW    0A6E8h, 0Fh
        OUTW    0BAE8h, 27h
        OUTW    0CEEEh, 2211h
        ; left: LINEDRAW
        OUTW    0A2EEh, 04h
        OUTW    9AEEh, 0
        mov     si, [rec]
        mov     cx, [si]
        add     si, 2
.l:     lodsw                           ; x
        mov     dx, 0FEEEh
        out     dx, ax
        lodsw                           ; y
        add     ax, 600
        out     dx, ax
        loop    .l
        call    idle
        ; right: strokes from the first point, x + 64
        OUTW    0A2EEh, 0Ch
        mov     si, [rec]
        mov     ax, [si + 2]
        add     ax, 64
        mov     dx, 86E8h
        out     dx, ax
        mov     ax, [si + 4]
        add     ax, 600
        mov     dx, 82E8h
        out     dx, ax
        mov     cx, [si + 18]
        lea     si, [si + 20]
        mov     dx, 0C6EEh
.s:     lodsw
        out     dx, ax
        loop    .s
        call    idle
        ; read 128x64 back
        call    init
        OUTW    0BAE8h, 47h
        OUTW    86E8h, 0
        OUTW    82E8h, 600
        OUTW    96E8h, 127
        OUTW    0BEE8h, 63
        call    idle
        OUTW    9AE8h, 53B0h
        mov     di, buf
        mov     cx, 4096
.r:     call    dready
        mov     dx, 0E2E8h
        in      ax, dx
        stosw
        loop    .r
        call    idle
        mov     bx, [fh]
        mov     ah, 40h
        mov     cx, 8192
        mov     dx, buf
        int     21h
        inc     word [cn]
        cmp     word [cn], NCASE
        jae     .done
        jmp     .c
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

NCASE   equ     44
cases:
        dw      2, 32, 32, 33, 32, 0, 0, 0, 0, 1, 0x1100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 35, 32, 0, 0, 0, 0, 1, 0x1300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 47, 32, 0, 0, 0, 0, 1, 0x1F00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 48, 32, 0, 0, 0, 0, 1, 0x1F11, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 52, 32, 0, 0, 0, 0, 1, 0x1F15, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 33, 31, 0, 0, 0, 0, 1, 0x3100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 35, 29, 0, 0, 0, 0, 1, 0x3300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 47, 17, 0, 0, 0, 0, 1, 0x3F00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 48, 16, 0, 0, 0, 0, 1, 0x3F31, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 52, 12, 0, 0, 0, 0, 1, 0x3F35, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 31, 0, 0, 0, 0, 1, 0x5100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 29, 0, 0, 0, 0, 1, 0x5300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 17, 0, 0, 0, 0, 1, 0x5F00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 16, 0, 0, 0, 0, 1, 0x5F51, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 12, 0, 0, 0, 0, 1, 0x5F55, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 31, 31, 0, 0, 0, 0, 1, 0x7100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 29, 29, 0, 0, 0, 0, 1, 0x7300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 17, 17, 0, 0, 0, 0, 1, 0x7F00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 16, 16, 0, 0, 0, 0, 1, 0x7F71, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 12, 12, 0, 0, 0, 0, 1, 0x7F75, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 31, 32, 0, 0, 0, 0, 1, 0x9100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 29, 32, 0, 0, 0, 0, 1, 0x9300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 17, 32, 0, 0, 0, 0, 1, 0x9F00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 16, 32, 0, 0, 0, 0, 1, 0x9F91, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 12, 32, 0, 0, 0, 0, 1, 0x9F95, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 31, 33, 0, 0, 0, 0, 1, 0xB100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 29, 35, 0, 0, 0, 0, 1, 0xB300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 17, 47, 0, 0, 0, 0, 1, 0xBF00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 16, 48, 0, 0, 0, 0, 1, 0xBFB1, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 12, 52, 0, 0, 0, 0, 1, 0xBFB5, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 33, 0, 0, 0, 0, 1, 0xD100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 35, 0, 0, 0, 0, 1, 0xD300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 47, 0, 0, 0, 0, 1, 0xDF00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 48, 0, 0, 0, 0, 1, 0xDFD1, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 32, 52, 0, 0, 0, 0, 1, 0xDFD5, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 33, 33, 0, 0, 0, 0, 1, 0xF100, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 35, 35, 0, 0, 0, 0, 1, 0xF300, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 47, 47, 0, 0, 0, 0, 1, 0xFF00, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 48, 48, 0, 0, 0, 0, 1, 0xFFF1, 0x0000, 0x0000, 0x0000, 0x0000
        dw      2, 32, 32, 52, 52, 0, 0, 0, 0, 1, 0xFFF5, 0x0000, 0x0000, 0x0000, 0x0000
        dw      3, 32, 32, 37, 32, 37, 37, 0, 0, 1, 0x15D5, 0x0000, 0x0000, 0x0000, 0x0000
        dw      3, 32, 32, 42, 32, 52, 22, 0, 0, 1, 0x1A3A, 0x0000, 0x0000, 0x0000, 0x0000
        dw      3, 32, 32, 32, 47, 17, 47, 0, 0, 1, 0xDF9F, 0x0000, 0x0000, 0x0000, 0x0000
        dw      4, 28, 32, 32, 32, 32, 36, 28, 36, 2, 0x14D4, 0x9400, 0x0000, 0x0000, 0x0000

buf:
