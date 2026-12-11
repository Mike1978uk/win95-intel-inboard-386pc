; REBOOT.COM - warm restart, as Ctrl-Alt-Del does. 8086.
; Disk caches are flushed first: the jump to the BIOS bypasses their Ctrl-Alt-Del hook.
.8086
_TEXT segment byte public 'CODE'
  assume cs:_TEXT, ds:_TEXT
  org 100h
start:
  mov   ah, 0Dh             ; DOS disk reset: write dirty buffers
  int   21h
  mov   ax, 4A10h           ; SMARTDRV commit; no effect without it
  mov   bx, 1
  int   2Fh
  cli
  mov   ax, 40h
  mov   ds, ax
  mov   word ptr ds:[72h], 1234h   ; warm boot: skip the memory test
  db    0EAh                ; jmp far FFFF:0000
  dw    0, 0FFFFh
_TEXT ends
end start
