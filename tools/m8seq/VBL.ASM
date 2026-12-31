; VBL.COM - bed only: clear VBLANK (SUBSYS_CNTL bit 0), let 10 VGA frames pass, read SUBSYS_STAT.
; Writes VBL.BIN: word read straight after the clear, word read after 10 frames.
        org 100h
        mov dx, 42E8h
        mov ax, 000Fh
        out dx, ax
        in ax, dx
        mov [buf], ax
        mov cx, 10
        mov dx, 3DAh
.a:     in al, dx
        test al, 8
        jnz .a
.b:     in al, dx
        test al, 8
        jz .b
        loop .a
        mov dx, 42E8h
        in ax, dx
        mov [buf+2], ax
        mov ah, 3Ch
        xor cx, cx
        mov dx, name
        int 21h
        mov bx, ax
        mov ah, 40h
        mov cx, 4
        mov dx, buf
        int 21h
        mov ah, 3Eh
        int 21h
        mov ax, 4C00h
        int 21h
name    db 'VBL.BIN',0
buf     dw 0,0
