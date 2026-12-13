; D2RX.COM - test client: COM2 status (INT 14h AH=3), then read bytes (AH=2) until a
; time-out, printed as hex, then the count. 8086.
.8086
code segment word public 'CODE'
  assume cs:code, ds:code, es:code, ss:code
  org 100h
start:
  mov   dx, offset m_st
  mov   ah, 9
  int   21h
  mov   ah, 3
  mov   dx, 1
  int   14h
  push  ax
  mov   al, ah
  call  phex
  pop   ax
  call  phex
  mov   dx, offset m_crlf
  mov   ah, 9
  int   21h
  xor   di, di
rx:
  cmp   di, 1200
  jae   done
  mov   ah, 2
  mov   dx, 1
  int   14h
  test  ah, 80h
  jnz   done
  call  phex
  inc   di
  test  di, 0Fh
  jnz   rx
  mov   dx, offset m_crlf
  mov   ah, 9
  int   21h
  jmp   rx
done:
  push  ax
  mov   dx, offset m_n
  mov   ah, 9
  int   21h
  mov   ax, di
  xchg  al, ah
  call  phex
  xchg  al, ah
  call  phex
  mov   dx, offset m_last
  mov   ah, 9
  int   21h
  pop   ax
  mov   al, ah
  call  phex
  mov   dx, offset m_crlf
  mov   ah, 9
  int   21h
  mov   ax, 4C00h
  int   21h
phex proc near
  push  ax
  push  cx
  mov   cl, 4
  mov   ah, al
  shr   al, cl
  call  pdig
  mov   al, ah
  and   al, 0Fh
  call  pdig
  pop   cx
  pop   ax
  ret
phex endp
pdig proc near
  push  ax
  push  dx
  add   al, '0'
  cmp   al, '9'
  jbe   pd1
  add   al, 7
pd1:
  mov   dl, al
  mov   ah, 2
  int   21h
  pop   dx
  pop   ax
  ret
pdig endp
m_st   db 'COM2 status AH AL: $'
m_n    db 'bytes read: $'
m_last db 'h, last AH $'
m_crlf db 13, 10, '$'
code ends
end start
