; Forwards to the DIB Engine for the entry points that never touch the screen.
;
; Copyright (c) 2026 the win95-intel-inboard-386pc project. GPL-3.0-or-later.
; The macros are Michal Necasek's, from boxv9x/vmdisp9x dibthunk.asm (MIT, see
; LICENSE-MIT.txt).

; DIB_xxxExt takes one extra last parameter: pop the return address, push the
; parameter, put the return address back, jump. AX, ECX and ES carry no
; Pascal arguments, so they are free.
;
; param is NULL after Disable, and the DIB Engine reads through it unchecked. GDI
; still calls then: a DOS session's window outlives the screen at shutdown. So the
; answer is 0, with the caller's argbytes taken off the stack.
DIBTHK  macro   name, param, argbytes
local   live
extrn   DIB_&name&Ext : far
public  name
name:
        mov     ax, DGROUP
        mov     es, ax
        assume  es:DGROUP
        cmp     word ptr param+2, 0
        jne     live
        xor     ax, ax
        xor     dx, dx
        retf    argbytes
live:
        pop     ecx
        push    param
        push    ecx
        jmp     DIB_&name&Ext
        endm

DIBFWD  macro   name
extrn   DIB_&name : far
public  name
name:
        jmp     DIB_&name
        endm

; As DIBFWD, after M8PXFLUSH writes any screen-to-memory proxy back to its
; bitmap (screen.c): these entries read or write bitmap bits themselves.
PXFWD   macro   name
extrn   DIB_&name : far
public  name
name:
        call    far ptr M8PXFLUSH
        jmp     DIB_&name
        endm

_DATA   segment public 'DATA'
extrn   _m8_pdevice : dword
extrn   _m8_palettized : word
_DATA   ends

DGROUP  group   _DATA

_TEXT   segment public 'CODE'

extrn   M8PXFLUSH : far
extrn   DIB_DibBltExt : far

.386
assume  ds:nothing, es:nothing

; DibBlt is GetDIBits / SetDIBits on a bitmap.
public  DibBlt
DibBlt:
        call    far ptr M8PXFLUSH
        mov     ax, DGROUP
        mov     es, ax
        assume  es:DGROUP
        pop     ecx
        push    _m8_palettized
        push    ecx
        jmp     DIB_DibBltExt
        assume  es:nothing

; The driver's SetCursor is M8SetCursor in C: windows.h declares USER's
; SetCursor with another signature.
extrn   M8SETCURSOR : far
public  SetCursor
SetCursor:
        jmp     M8SETCURSOR

DIBFWD  ColorInfo
DIBFWD  EnumDFonts
DIBFWD  DeviceMode
DIBFWD  GetCharWidth
DIBFWD  DeviceBitmap
DIBFWD  SetAttribute
DIBFWD  CreateDIBitmap
DIBFWD  SelectBitmap
PXFWD   BitmapBits
DIBFWD  Inquire

_TEXT   ends

; The entries that hand on _m8_pdevice. Not in _TEXT: it is within bytes of 64 KB.
M8DD_TEXT segment public 'CODE'
assume  ds:nothing, es:nothing

extrn   M8PXREALIZE : far
extrn   DIB_RealizeObjectExt : far

DIBTHK  EnumObj,                _m8_pdevice, 14
; RealizeObject(lpDestDev, iStyle, lpInObj, lpOutObj, lpTextXForm), Pascal: a
; pattern brush reads its bitmap, so M8PXREALIZE(iStyle, lpInObj) looks first.
; It acts only on a bitmap's deletion and a BS_PATTERN brush: every other
; object (each solid brush is realized and deleted per use) goes straight on.
public  RealizeObject
RealizeObject:
        push    bp
        mov     bp, sp
        mov     ax, [bp+18]
        cmp     ax, -5                  ; -OBJ_BITMAP (M8_OBJ_BITMAP, screen.c)
        je      rlz_px
        cmp     ax, 2                   ; OBJ_BRUSH
        jne     rlz_fwd
        les     bx, [bp+14]
        mov     ax, es
        or      ax, bx
        jz      rlz_fwd
        cmp     word ptr es:[bx], 3     ; LOGBRUSH.lbStyle == BS_PATTERN
        jne     rlz_fwd
rlz_px:
        push    word ptr [bp+18]
        push    word ptr [bp+16]
        push    word ptr [bp+14]
        call    far ptr M8PXREALIZE
rlz_fwd:
        mov     dx, [bp+18]
        pop     bp
        mov     ax, DGROUP
        mov     es, ax
        assume  es:DGROUP
        ; After Disable (see DIBTHK) nothing new is realized. A deletion, style
        ; below 0, goes on: the DIB Engine does not read the device for one.
        cmp     word ptr _m8_pdevice+2, 0
        jne     rlz_live
        test    dx, dx
        js      rlz_live
        xor     ax, ax
        retf    18
rlz_live:
        pop     ecx
        push    _m8_pdevice
        push    ecx
        jmp     DIB_RealizeObjectExt
        assume  es:nothing
DIBTHK  GetPalette,             _m8_pdevice, 8
DIBTHK  SetPaletteTranslate,    _m8_pdevice, 4
DIBTHK  GetPaletteTranslate,    _m8_pdevice, 4

M8DD_TEXT ends

end
