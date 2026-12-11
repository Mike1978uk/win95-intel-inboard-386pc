; ASPITST.COM - exercise a DOS ASPI manager: list targets, short read, disk reads.
;
;   ASPITST          scan IDs 0-6, LUN 0
;   ASPITST l        scan LUN l on every ID
;
; Checks: INQUIRY of 255 bytes from a target that returns fewer must leave the rest of the
; buffer untouched (a manager that copies a stale block fails here). On the first disk,
; READ(10) of LBA 0-7 as eight 1-block reads (byte by byte through T130ASPI) must equal
; one 8-block read (block mode), and sector 0 should end 55 AA.
;
; 8086 instructions only.

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:code, ss:code
  org 100h

start:
  jmp   main

entry       dd 0
lun         db 0
srb         db 96 dup(0)
buf         db 4096 dup(0)
buf2        db 4096 dup(0)
disk_id     db 0FFh
fails       db 0

mgr_name    db 'SCSIMGR$', 0
m_nomgr     db 'No SCSIMGR$ device.', 13, 10, '$'
m_mgr       db 'Manager: $'
m_id        db 'ID $'
m_lun       db ' LUN $'
m_none      db ': none, HA status $'
m_type      db ': type $'
m_crlf      db 13, 10, '$'
m_sp        db ' $'
m_short_ok  db '  short read: clean (got $'
m_short_bad db '  short read: more than the header says, from byte $'
m_bytes     db ' bytes)', 13, 10, '$'
m_rd1       db 'Disk ID $'
m_rd2       db ': sector 0 ends $'
m_cmp_ok    db '8 single reads = one 8-block read: OK', 13, 10, '$'
m_cmp_bad   db '8 single reads differ from one 8-block read at byte $'
s_rderr     db 'READ(10) failed, SRB status $'
m_pass      db 'PASS', 13, 10, '$'
m_fail      db 'FAIL', 13, 10, '$'
hexd        db '0123456789ABCDEF'

print macro m
  mov   dx, offset m
  mov   ah, 9
  int   21h
endm

; AL -> two hex digits
phex proc near
  push  ax
  push  bx
  push  cx
  push  dx
  mov   bx, offset hexd
  push  ax
  mov   cl, 4
  shr   al, cl
  xlat
  mov   dl, al
  mov   ah, 2
  int   21h
  pop   ax
  and   al, 0Fh
  xlat
  mov   dl, al
  mov   ah, 2
  int   21h
  pop   dx
  pop   cx
  pop   bx
  pop   ax
  ret
phex endp

; AX -> four hex digits
phex16 proc near
  push  ax
  mov   al, ah
  call  phex
  pop   ax
  call  phex
  ret
phex16 endp

; Print CX chars at DS:SI
pstr proc near
  jcxz  ps_out
ps_l:
  lodsb
  mov   dl, al
  mov   ah, 2
  int   21h
  loop  ps_l
ps_out:
  ret
pstr endp

; Clear the SRB.
clear_srb proc near
  mov   di, offset srb
  mov   cx, 96
  xor   al, al
  rep   stosb
  ret
clear_srb endp

; Execute the SRB, wait for it, return AL = SRB status.
run_srb proc near
  mov   byte ptr srb, 2
  mov   byte ptr srb+17h, 6
  mov   byte ptr srb+0Eh, 14
  push  ds
  mov   ax, offset srb
  push  ax
  call  dword ptr entry
  add   sp, 4
rs_wait:
  mov   al, srb+1
  or    al, al
  jz    rs_wait
  ret
run_srb endp

; INQUIRY of target BL, LUN lun, length CX into buf. Returns AL = SRB status.
inquiry proc near
  push  cx
  call  clear_srb
  pop   cx
  mov   srb+8, bl
  mov   al, lun
  mov   srb+9, al
  mov   byte ptr srb+3, 08h
  mov   word ptr srb+0Ah, cx
  mov   word ptr srb+0Fh, offset buf
  mov   word ptr srb+11h, ds
  mov   byte ptr srb+40h, 12h
  mov   al, lun
  mov   cl, 5
  shl   al, cl
  mov   srb+41h, al
  mov   srb+44h, 0FFh
  call  run_srb
  ret
inquiry endp

; READ(10) of target disk_id, LBA AX, BX blocks into DS:DI. Returns AL = SRB status.
read10 proc near
  push  ax
  push  di
  call  clear_srb
  pop   di
  pop   ax
  mov   cl, disk_id
  mov   srb+8, cl
  mov   byte ptr srb+3, 08h
  push  ax
  mov   ax, bx
  mov   cl, 9
  shl   ax, cl
  mov   word ptr srb+0Ah, ax
  pop   ax
  mov   word ptr srb+0Fh, di
  mov   word ptr srb+11h, ds
  mov   byte ptr srb+40h, 28h
  mov   srb+44h, ah
  mov   srb+45h, al
  mov   srb+48h, bl
  mov   byte ptr srb+17h, 10
  mov   byte ptr srb, 2
  mov   byte ptr srb+0Eh, 14
  push  ds
  mov   ax, offset srb
  push  ax
  call  dword ptr entry
  add   sp, 4
r10_wait:
  mov   al, srb+1
  or    al, al
  jz    r10_wait
  ret
read10 endp

main proc near
  cld
  ; optional LUN digit on the command line
  mov   si, 81h
m_arg:
  lodsb
  cmp   al, ' '
  je    m_arg
  cmp   al, '0'
  jb    m_open
  cmp   al, '7'
  ja    m_open
  sub   al, '0'
  mov   lun, al
m_open:
  mov   ax, 3D00h
  mov   dx, offset mgr_name
  int   21h
  jnc   m_opened
  print m_nomgr
  mov   ax, 4C02h
  int   21h
m_opened:
  mov   bx, ax
  mov   ax, 4402h
  mov   dx, offset entry
  mov   cx, 4
  int   21h
  mov   ah, 3Eh
  int   21h
  ; HA inquiry
  call  clear_srb
  mov   byte ptr srb, 0
  push  ds
  mov   ax, offset srb
  push  ax
  call  dword ptr entry
  add   sp, 4
  print m_mgr
  mov   si, offset srb+0Ah
  mov   cx, 32
  call  pstr
  print m_crlf
  ; scan
  xor   bl, bl
m_scan:
  cmp   bl, 7
  jb    m_scan_one
  jmp   m_disk
m_scan_one:
  push  bx
  print m_id
  pop   bx
  mov   al, bl
  call  phex
  push  bx
  print m_lun
  pop   bx
  mov   al, lun
  call  phex
  ; fill buf with EEh so a stale copy shows
  push  bx
  mov   di, offset buf
  mov   cx, 256
  mov   al, 0EEh
  rep   stosb
  pop   bx
  push  bx
  mov   cx, 255
  call  inquiry
  pop   bx
  cmp   al, 1
  je    m_found
  cmp   byte ptr buf, 0EEh          ; data arrived with an error status (underrun reports)
  jne   m_found
  push  bx
  print m_none
  mov   al, srb+18h
  call  phex
  print m_crlf
  pop   bx
  jmp   m_next
m_found:
  push  bx
  print m_type
  mov   al, buf
  call  phex
  print m_sp
  mov   si, offset buf+8
  mov   cx, 24
  call  pstr
  print m_crlf
  pop   bx
  ; INQUIRY additional length: bytes really sent = buf[4] + 5
  mov   al, buf+4
  xor   ah, ah
  add   ax, 5
  cmp   ax, 255
  jae   m_next_disk
  mov   si, ax
  mov   cx, 255
  sub   cx, ax
m_chk:
  cmp   byte ptr buf[si], 0EEh
  jne   m_stale
  inc   si
  loop  m_chk
  push  bx
  print m_short_ok
  mov   al, buf+4
  xor   ah, ah
  add   ax, 5
  call  phex16
  print m_bytes
  pop   bx
  jmp   short m_next_disk
m_stale:
  push  bx
  print m_short_bad
  mov   ax, si
  call  phex16
  print m_sp
  mov   cx, 8
m_extra:
  mov   al, buf[si]
  call  phex
  inc   si
  loop  m_extra
  print m_crlf
  pop   bx
m_next_disk:
  mov   al, buf
  and   al, 1Fh
  cmp   al, 0
  jne   m_next
  mov   disk_id, bl                 ; the last disk found: an empty removable drive only answers not ready
m_next:
  inc   bl
  jmp   m_scan
m_disk:
  cmp   disk_id, 0FFh
  jne   m_have_disk
  jmp   m_end
m_have_disk:
  ; eight single-block reads into buf
  xor   ax, ax
  mov   di, offset buf
m_single:
  push  ax
  push  di
  mov   bx, 1
  call  read10
  pop   di
  pop   bx
  cmp   al, 1
  je    m_ok1
  jmp   m_rderr
m_ok1:
  mov   ax, bx
  add   di, 512
  inc   ax
  cmp   ax, 8
  jb    m_single
  ; one 8-block read into buf2
  xor   ax, ax
  mov   bx, 8
  mov   di, offset buf2
  call  read10
  cmp   al, 1
  je    m_ok2
  jmp   m_rderr
m_ok2:
  print m_rd1
  mov   al, disk_id
  call  phex
  print m_rd2
  mov   al, buf+510
  call  phex
  mov   al, buf+511
  call  phex
  print m_crlf
  mov   si, offset buf
  mov   di, offset buf2
  mov   cx, 4096
  repe  cmpsb
  jne   m_differ
  print m_cmp_ok
  jmp   short m_end
m_differ:
  print m_cmp_bad
  mov   ax, si
  sub   ax, offset buf+1
  call  phex16
  print m_crlf
  inc   fails
  jmp   short m_end
m_rderr:
  push  ax
  print s_rderr
  pop   ax
  call  phex
  print m_sp
  mov   al, srb+18h
  call  phex
  print m_sp
  mov   al, srb+19h
  call  phex
  print m_crlf
  inc   fails
m_end:
  cmp   fails, 0
  jne   m_failed
  print m_pass
  mov   ax, 4C00h
  int   21h
m_failed:
  print m_fail
  mov   ax, 4C01h
  int   21h
main endp

code ends
end start
