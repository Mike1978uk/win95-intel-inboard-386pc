; M8COLS.COM - what a one-pixel-wide column blit costs, and which registers a run of them must rewrite.
;
; A textured raycaster or a Doom-style wall draws one screen column per blit from pre-scaled texture
; columns in spare card memory (docs/mach8_frame_rate_plan.md G3, Z27). Source: 256 columns at
; (0,600), column x in colour x, top row FFh. Each arm copies N columns, column i & 255 to the same
; x at y 0, waiting for FIFO room as m8dos does, timed in BIOS ticks (55 ms):
;   0  CUR_X, CUR_Y, DESTX, DESTY, MAJ_AXIS 0, MIN_AXIS H-1, CMD   (7 writes)  H = 64
;   1  as 0 with H = 128                                            (per-pixel cost)
;   2  CUR_X, CUR_Y, DESTX, DESTY, CMD                              (5 writes)  sizes kept from set-up
;   3  CUR_X, DESTX, CMD                                            (3 writes)  Y and sizes kept
; After each arm, rows 0-129 of columns 0-15 are read back: they show whether the shorter arms
; still land where they should. Writes M8COLS.BIN: "M8CL", N, 4 tick counts (words), then per arm
; 130 rows x 16 pixels. Engine only; DOS boot.

        org     100h

N               equ     20000
NARM            equ     4
RROWS           equ     130
RES             equ     1000h

        jmp     start

oname   db      'M8COLS.BIN', 0
m_ok    db      'M8COLS: done, results in M8COLS.BIN', 13, 10, '$'
m_out   db      'M8COLS: cannot write M8COLS.BIN', 13, 10, '$'
hdr     db      'M8CL'
nval    dw      N
ticks   times NARM dw 0
arm     dw      0
cnt     dw      0
col     dw      0
row     dw      0
hgt     dw      0
t0      dw      0
recp    dw      0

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

; DX = port, AX = [col]
%macro  OUTCOL 1
        mov     dx, %1
        mov     ax, [col]
        out     dx, ax
%endmacro

start:
        cld
        call    init
        call    mksrc
        mov     word [recp], RES
        mov     word [arm], 0
armlp:  call    clrdst
        mov     word [hgt], 64
        cmp     word [arm], 1
        jne     .h
        mov     word [hgt], 128
.h:     ; set-up shared by all arms: blit from screen, sizes, Y
        OUTW    0BAE8h, 67h             ; FRGD_MIX: source = screen, replace
        OUTW    82E8h, 600              ; CUR_Y (source)
        OUTW    8AE8h, 0                ; DESTY
        OUTW    96E8h, 0                ; MAJ_AXIS: one pixel wide
        mov     ax, [hgt]
        dec     ax
        mov     dx, 0BEE8h              ; MIN_AXIS
        out     dx, ax
        call    idle
        call    tsync
        mov     word [cnt], N
        mov     word [col], 0
        mov     bx, [arm]
        shl     bx, 1
        jmp     [jt + bx]
jt      dw      a0, a0, a2, a3

a0:     ROOM    7
        OUTCOL  86E8h
        OUTW    82E8h, 600
        OUTCOL  8EE8h
        OUTW    8AE8h, 0
        OUTW    96E8h, 0
        mov     ax, [hgt]
        dec     ax
        mov     dx, 0BEE8h
        out     dx, ax
        OUTW    9AE8h, 0C0F3h
        call    next
        jnz     a0
        jmp     adone
a2:     ROOM    5
        OUTCOL  86E8h
        OUTW    82E8h, 600
        OUTCOL  8EE8h
        OUTW    8AE8h, 0
        OUTW    9AE8h, 0C0F3h
        call    next
        jnz     a2
        jmp     adone
a3:     ROOM    3
        OUTCOL  86E8h
        OUTCOL  8EE8h
        OUTW    9AE8h, 0C0F3h
        call    next
        jnz     a3

adone:  call    idle
        call    tread
        mov     bx, [arm]
        shl     bx, 1
        mov     [ticks + bx], ax
        OUTW    0BAE8h, 27h
        mov     word [row], 0
.r:     call    readrec
        inc     word [row]
        cmp     word [row], RROWS
        jb      .r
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

; next column (i & 255); ZF set when N are done
next:   mov     ax, [col]
        inc     al
        mov     [col], ax
        dec     word [cnt]
        ret

; Source columns: column x = colour x over 128 rows at (x, 600), then row 600 = FFh.
mksrc:  mov     word [col], 0
.c:     call    idle
        OUTW    0BAE8h, 27h
        mov     ax, [col]
        mov     dx, 0A6E8h
        out     dx, ax
        OUTCOL  86E8h
        OUTW    82E8h, 600
        OUTW    96E8h, 0
        OUTW    0BEE8h, 127
        OUTW    9AE8h, 40F3h
        inc     word [col]
        cmp     word [col], 256
        jb      .c
        call    idle
        OUTW    0A6E8h, 0FFh
        OUTW    86E8h, 0
        OUTW    82E8h, 600
        OUTW    96E8h, 255
        OUTW    0BEE8h, 0
        OUTW    9AE8h, 40F3h
        call    idle
        ret

; Destination: 256 x 130 at (0,0) to 00h.
clrdst: call    idle
        OUTW    0BAE8h, 27h
        OUTW    0A6E8h, 0
        OUTW    86E8h, 0
        OUTW    82E8h, 0
        OUTW    96E8h, 255
        OUTW    0BEE8h, RROWS - 1
        OUTW    9AE8h, 40F3h
        call    idle
        ret

; record [row], x 0-15, at [recp]
readrec:
        call    idle
        OUTW    0BAE8h, 47h
        OUTW    86E8h, 0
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

tread:  push    es
        xor     ax, ax
        mov     es, ax
        mov     ax, [es:046Ch]
        sub     ax, [t0]
        pop     es
        ret
