; DOCKDOS.COM - LPT2 and COM2 on the BlueSCSI USB dock's printer and serial ports, for DOS.
;
;   DOCKDOS [/T:n] [/L:n] [/B:baud]   target ID (default 5), DaynaPORT LUN (default 1)
;   DOCKDOS /S [/T:n] [/L:n]          print the dock's status and exit
;
; COM2 (INT 14h, DX=1): /B sets the line speed and keeps it, because INT 14h AH=0 can
; only ask for 110-9600; without /B the line starts at 9600 8N1 and AH=0 sets it.
; Sent bytes collect in a 256-byte buffer, sent as one 1C 42 block when full, when the
; port is idle (as LPT2), or before a receive or status call. A block is sent only when
; the BlueSCSI's serial queue has room for all of it: 1C 42 takes part of a block and
; then refuses the rest. Received bytes come in blocks of up to 510 (1C 43), polled once
; a tick while a caller waits, up to the BIOS COM2 time-out (40:7Dh) in seconds.
;
; INT 17h with DX=1 is served here; other ports go to the BIOS. Bytes collect in a
; 512-byte buffer that goes to the BlueSCSI as one print block (vendor command 1C 46)
; when full, on a form feed, on INT 17h AH=1, or once the port has been idle two timer
; ticks, from INT 28h (DOS idle) or the next INT 21h call (programs that never idle).
; The idle send never waits and never drops: no room, or no answer, leaves the data for
; the next try. A block is sent only when the BlueSCSI's print queue has room
; for all of it (1C 40, free bytes at status offset 42): 1C 46 takes a block whole or
; refuses it.
;
; Needs a DOS ASPI manager (T130ASPI.SYS). Load from a DOS-only boot entry, never on
; the way into Windows: from Windows' start broadcast (INT 2Fh 1605h) until its exit
; (1606h) LPT2 passes to the BIOS and the SCSI card is not touched, because Windows'
; own T130B driver owns the chip then.
;
; The BIOS data area gets 278h for LPT2 and 2F8h for COM2 only if the slot is empty.
; Nothing answers at those addresses: programs that write printer or UART registers
; directly are not served.
;
; 8086 instructions only.

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:code, ss:code
  org 100h

start:
  jmp   init

; Read by a second copy to find this one: keep at offset 103h.
sig         db 'DOCKDOS1'

entry       dd 0
target      db 5
lun         db 1
win_up      db 0
in_svc      db 0
idle        db 0
res         db 0
fl_code     db 0
res_al      db 0
par_ok      db 0
ser_ok      db 0
pin_baud    db 0
count       dw 0
tcount      dw 0
rpos        dw 0
rend        dw 0
baud        dd 9600
line        db 0, 0, 0, 0, 03h, 03h, 0, 0   ; baud (LE), LCR, MCR (DTR, RTS), CTS flow, spare
old14       dd 0
old17       dd 0
old08       dd 0
old28       dd 0
old2f       dd 0
old21       dd 0
save_ss     dw 0
save_sp     dw 0
srb         db 96 dup(0)
stat        db 52 dup(0)
pbuf        db 512 dup(0)
tbuf        db 256 dup(0)
rbuf        db 512 dup(0)       ; 1C 43 reply: count word, then the bytes
stk         db 384 dup(0)
stk_top     label word
m_win       db 13, 10, 'DOCKDOS: Windows is starting; LPT2 and COM2 are off until it exits.', 13, 10, 0

ST_READY    equ 90h             ; not busy, selected
ST_BUSY     equ 10h             ; selected, busy
ST_FAIL     equ 09h             ; I/O error, time-out
ST_PAPER    equ 28h             ; out of paper, I/O error
ST_ERROR    equ 08h             ; I/O error
PBUF_LEN    equ 512
TBUF_LEN    equ 256
SRING_FREE  equ 1023            ; the BlueSCSI's serial send ring holds 1023 bytes

; Onto our own stack: callers of INT 17h and INT 28h may have little. Entered with
; interrupts off and in_svc already set.
svc_enter macro
  mov   cs:save_ss, ss
  mov   cs:save_sp, sp
  push  cs
  pop   ss
  mov   sp, offset stk_top
  sti
  push  ax
  push  bx
  push  cx
  push  dx
  push  si
  push  di
  push  bp
  push  ds
  push  es
  push  cs
  pop   ds
  push  cs
  pop   es
  cld
endm

svc_leave macro
  pop   es
  pop   ds
  pop   bp
  pop   di
  pop   si
  pop   dx
  pop   cx
  pop   bx
  pop   ax
  cli
  mov   ss, cs:save_ss
  mov   sp, cs:save_sp
  mov   cs:in_svc, 0
endm

; ---------------------------------------------------------------- INT 17h

int17 proc far
  cmp   dx, 1
  jne   i17_chain
  cmp   cs:par_ok, 0
  je    i17_chain
  cmp   cs:win_up, 0
  jne   i17_chain
  cmp   ah, 2
  ja    i17_chain
  cmp   cs:in_svc, 0
  je    i17_go
  mov   ah, ST_FAIL             ; re-entered from an interrupt while a block is moving
  iret
i17_chain:
  jmp   dword ptr cs:old17
i17_go:
  mov   cs:in_svc, 1
  svc_enter
  cmp   ah, 0
  je    i17_write
  cmp   ah, 1
  je    i17_init
  ; AH=2 status: ready while the buffer has room; a full buffer is sent first.
  cmp   count, PBUF_LEN
  jb    i17_ready
  call  flush
  jc    i17_fail
  jmp   short i17_ready
i17_init:
  call  flush
  jc    i17_fail
  jmp   short i17_ready
i17_write:
  mov   bx, count
  cmp   bx, PBUF_LEN
  jb    i17_store
  push  ax
  call  flush
  pop   ax
  jc    i17_fail
  xor   bx, bx
i17_store:
  mov   pbuf[bx], al
  inc   bx
  mov   count, bx
  mov   idle, 0
  cmp   al, 0Ch                 ; form feed ends a page: send it now
  jne   i17_ready
  call  flush
  jnc   i17_ready
  cmp   count, 0                ; kept for a retry: take the form feed back, DOS sends it again
  je    i17_fail
  dec   count
  jmp   short i17_fail
i17_ready:
  mov   res, ST_READY
  jmp   short i17_out
i17_fail:
  mov   al, fl_code
  mov   res, al
i17_out:
  svc_leave
  mov   ah, cs:res
  iret
int17 endp

; ---------------------------------------------------------------- INT 14h

; Results: AH=0/3 give AH = line status, AL = modem status; AH=1 gives AH = line status
; with AL kept; AH=2 gives AL = the byte, AH = 0, or 80h on time-out.
int14 proc far
  cmp   dx, 1
  jne   i14_chain
  cmp   cs:ser_ok, 0
  je    i14_chain
  cmp   cs:win_up, 0
  jne   i14_chain
  cmp   ah, 3
  ja    i14_chain
  cmp   cs:in_svc, 0
  je    i14_go
  mov   ah, 80h                 ; re-entered from an interrupt while a block is moving
  iret
i14_chain:
  jmp   dword ptr cs:old14
i14_go:
  mov   cs:in_svc, 1
  mov   cs:res_al, al
  svc_enter
  cmp   ah, 0
  je    i14_init
  cmp   ah, 1
  je    i14_send
  cmp   ah, 2
  je    i14_recv
  call  try_tsend
  call  ser_status
  jmp   short i14_out
i14_init:
  call  tflush
  mov   al, res_al
  mov   bl, al
  and   bl, 1Fh                 ; word length, stop bits and parity map straight onto the LCR
  mov   line+4, bl
  cmp   pin_baud, 0
  jne   i14_line
  mov   cl, 5
  shr   al, cl
  xor   ah, ah
  mov   bx, ax
  shl   bx, 1
  mov   ax, bios_baud[bx]
  mov   word ptr baud, ax
  mov   word ptr baud+2, 0
i14_line:
  call  set_line
  call  ser_status
  jmp   short i14_out
i14_send:
  mov   bx, tcount
  cmp   bx, TBUF_LEN
  jb    i14_store
  call  tflush
  jc    i14_tmo
  xor   bx, bx
i14_store:
  mov   al, res_al
  mov   tbuf[bx], al
  inc   bx
  mov   tcount, bx
  mov   idle, 0
  mov   res, 60h                ; transmit holding register and shift register empty
  jmp   short i14_out
i14_recv:
  call  try_tsend
  call  ser_getc
  jnc   i14_out
i14_tmo:
  mov   res, 80h
i14_out:
  svc_leave
  mov   ah, cs:res
  mov   al, cs:res_al
  iret
int14 endp

bios_baud   dw 9600, 9600, 300, 600, 1200, 2400, 4800, 9600   ; 110 and 150: the dock has neither

; ---------------------------------------------------------------- INT 08h, 28h, 2Fh

; Count idle ticks while data waits; the send itself is never done here.
int08 proc far
  push  ax
  mov   ax, cs:count
  or    ax, cs:tcount
  pop   ax
  jz    i08_chain
  cmp   cs:idle, 255
  je    i08_chain
  inc   cs:idle
i08_chain:
  jmp   dword ptr cs:old08
int08 endp

; A buffer that has waited two ticks is sent when DOS is idle (INT 28h) or at the next
; DOS call (INT 21h). Flags are kept for the chained handler.
idle_send proc near
  pushf
  push  ax
  mov   ax, cs:count
  or    ax, cs:tcount
  pop   ax
  jz    is_out
  cmp   cs:idle, 2
  jb    is_out
  cmp   cs:win_up, 0
  jne   is_out
  cli
  cmp   cs:in_svc, 0
  jne   is_out
  mov   cs:in_svc, 1
  svc_enter
  call  try_send
  call  try_tsend
  mov   idle, 0
  svc_leave
is_out:
  popf
  ret
idle_send endp

int28 proc far
  call  idle_send
  jmp   dword ptr cs:old28
int28 endp

int21 proc far
  call  idle_send
  jmp   dword ptr cs:old21
int21 endp

int2f proc far
  cmp   ax, 1605h
  jne   i2f_exit
  mov   cs:win_up, 1
  mov   cs:count, 0
  mov   cs:tcount, 0
  mov   cs:rpos, 0
  mov   cs:rend, 0
  push  ax
  push  bx
  push  si
  mov   si, offset m_win
i2f_msg:
  mov   al, cs:[si]
  or    al, al
  jz    i2f_msg_done
  mov   ah, 0Eh
  xor   bx, bx
  int   10h
  inc   si
  jmp   short i2f_msg
i2f_msg_done:
  pop   si
  pop   bx
  pop   ax
  jmp   short i2f_chain
i2f_exit:
  cmp   ax, 1606h
  jne   i2f_chain
  mov   cs:win_up, 0
i2f_chain:
  jmp   dword ptr cs:old2f
int2f endp

; ---------------------------------------------------------------- SCSI

; Execute a 6-byte vendor command 1C <AL>. DI = buffer, CX = length, BL = SRB flags
; (08h in, 10h out). CDB bytes 3-4 carry the length. CF set on failure.
dock_cmd proc near
  push  ax
  push  cx
  push  di
  mov   di, offset srb
  mov   cx, 96
  xor   al, al
  rep   stosb
  pop   di
  pop   cx
  pop   ax
  mov   srb+0, 2                ; execute SCSI command
  mov   srb+3, bl
  mov   bl, target
  mov   srb+8, bl
  mov   bl, lun
  mov   srb+9, bl
  mov   word ptr srb+0Ah, cx
  mov   byte ptr srb+0Eh, 14
  mov   word ptr srb+0Fh, di
  mov   word ptr srb+11h, cs
  mov   byte ptr srb+17h, 6
  mov   byte ptr srb+40h, 1Ch
  mov   srb+41h, al
  mov   srb+43h, ch
  mov   srb+44h, cl
  push  cs
  mov   ax, offset srb
  push  ax
  call  dword ptr entry
  add   sp, 4
dc_wait:
  mov   al, srb+1
  or    al, al
  jz    dc_wait
  cmp   al, 1
  jne   dc_bad
  cmp   srb+19h, 0              ; target status GOOD
  jne   dc_bad
  clc
  ret
dc_bad:
  stc
  ret
dock_cmd endp

get_status proc near
  mov   al, 40h
  mov   di, offset stat
  mov   cx, 52
  mov   bl, 08h
  call  dock_cmd
  ret
get_status endp

; Next timer tick, or a bounded spin if ticks are not advancing (called inside a timer
; interrupt before its EOI).
next_tick proc near
  push  ds
  xor   ax, ax
  mov   ds, ax
  mov   bx, ds:[46Ch]
  mov   cx, 0FFFFh
nt_l:
  cmp   bx, ds:[46Ch]
  jne   nt_out
  loop  nt_l
nt_out:
  pop   ds
  ret
next_tick endp

; Send the buffer once the print queue has room for all of it. CF set on failure, with
; fl_code the INT 17h status: out of paper or a printer error keeps the data for a retry; no room after about
; 30 s (546 polls) or no answer drops it.
flush proc near
  cmp   count, 0
  jne   fl_have
  clc
  ret
fl_have:
  mov   fl_code, ST_FAIL
  mov   si, 546
fl_poll:
  call  get_status
  jc    fl_fail
  mov   ax, word ptr stat+42
  cmp   ax, count
  jae   fl_send
  ; Queue full and the printer out of paper or in error (some printers report an empty
  ; sheet only as an error): say so and keep the data for a retry.
  test  stat+44, 60h
  jz    fl_more
  mov   fl_code, ST_PAPER
  test  stat+44, 40h
  jnz   fl_keep
  mov   fl_code, ST_ERROR
fl_keep:
  stc
  ret
fl_more:
  dec   si
  jz    fl_fail
  call  next_tick
  jmp   short fl_poll
fl_send:
  mov   al, 46h
  mov   di, offset pbuf
  mov   cx, count
  mov   bl, 10h
  call  dock_cmd
  jc    fl_fail
  mov   count, 0
  clc
  ret
fl_fail:
  mov   count, 0
  stc
  ret
flush endp

; One status read; send the whole buffer if the queue has room for it. No wait, and the
; data stays on any failure.
try_send proc near
  cmp   count, 0
  je    ts_out
  call  get_status
  jc    ts_out
  mov   ax, word ptr stat+42
  cmp   ax, count
  jb    ts_out
  mov   al, 46h
  mov   di, offset pbuf
  mov   cx, count
  mov   bl, 10h
  call  dock_cmd
  jc    ts_out
  mov   count, 0
ts_out:
  ret
try_send endp

; ---------------------------------------------------------------- serial

; 1C 41 with the current baud and line settings.
set_line proc near
  mov   ax, word ptr baud
  mov   word ptr line, ax
  mov   ax, word ptr baud+2
  mov   word ptr line+2, ax
  mov   al, 41h
  mov   di, offset line
  mov   cx, 8
  mov   bl, 10h
  call  dock_cmd
  ret
set_line endp

; Is the send buffer's whole content room in the BlueSCSI's ring? Needs a fresh status.
; CF clear if it fits.
tx_fits proc near
  mov   ax, SRING_FREE
  sub   ax, word ptr stat+14
  cmp   ax, tcount
  ret
tx_fits endp

send_tbuf proc near
  mov   al, 42h
  mov   di, offset tbuf
  mov   cx, tcount
  mov   bl, 10h
  call  dock_cmd
  jc    sb_out
  mov   tcount, 0
sb_out:
  ret
send_tbuf endp

; Send the buffer, waiting up to about 5 s (91 ticks) for room. CF set on failure, and
; the bytes are dropped, as a UART that cannot send them would.
tflush proc near
  cmp   tcount, 0
  jne   tf_have
  clc
  ret
tf_have:
  mov   si, 91
tf_poll:
  call  get_status
  jc    tf_fail
  call  tx_fits
  jae   tf_send
  dec   si
  jz    tf_fail
  call  next_tick
  jmp   short tf_poll
tf_send:
  call  send_tbuf
  jc    tf_fail
  ret
tf_fail:
  mov   tcount, 0
  stc
  ret
tflush endp

; One status read; send if it fits. No wait, and the bytes stay on any failure.
try_tsend proc near
  cmp   tcount, 0
  je    tt_out
  call  get_status
  jc    tt_out
  call  tx_fits
  jb    tt_out
  call  send_tbuf
tt_out:
  ret
try_tsend endp

; Fetch what the BlueSCSI holds into rbuf. Needs a fresh status. CF set on failure.
rx_fill proc near
  mov   cx, word ptr stat+12
  jcxz  rf_none
  cmp   cx, 510
  jbe   rf_get
  mov   cx, 510
rf_get:
  add   cx, 2                   ; exactly what is waiting: the reply is never short
  mov   al, 43h
  mov   di, offset rbuf
  mov   bl, 08h
  call  dock_cmd
  jc    rf_out
  mov   ax, word ptr rbuf
  add   ax, 2
  mov   rend, ax
  mov   rpos, 2
rf_none:
  clc
rf_out:
  ret
rx_fill endp

; Next received byte into res_al (res = 0), polling once a tick up to the BIOS time-out.
; CF set on time-out or failure.
ser_getc proc near
  push  ds
  xor   ax, ax
  mov   ds, ax
  mov   al, ds:[47Dh]           ; COM2 time-out, seconds here
  pop   ds
  or    al, al
  jnz   sg_t
  inc   al
sg_t:
  mov   ah, 18
  mul   ah
  mov   si, ax
sg_l:
  mov   bx, rpos
  cmp   bx, rend
  jb    sg_have
  call  get_status
  jc    sg_fail
  call  rx_fill
  jc    sg_fail
  mov   bx, rpos
  cmp   bx, rend
  jb    sg_have
  dec   si
  jz    sg_fail
  call  next_tick
  jmp   short sg_l
sg_have:
  mov   al, rbuf[bx]
  mov   res_al, al
  inc   bx
  mov   rpos, bx
  mov   res, 0
  clc
  ret
sg_fail:
  stc
  ret
ser_getc endp

; Line and modem status from the dock, as a 16550 reports them. Data ready if bytes
; wait here or at the BlueSCSI; the send side always shows room (the buffer is local).
ser_status proc near
  call  get_status
  jc    sx_fail
  mov   al, stat+2
  and   al, 1Eh                 ; overrun, parity, framing, break
  or    al, 20h
  cmp   tcount, 0
  jne   sx_dr
  cmp   word ptr stat+14, 0
  jne   sx_dr
  or    al, 40h
sx_dr:
  mov   bx, rpos
  cmp   bx, rend
  jb    sx_ready
  cmp   word ptr stat+12, 0
  je    sx_set
sx_ready:
  or    al, 1
sx_set:
  mov   res, al
  mov   al, stat+1
  mov   res_al, al
  ret
sx_fail:
  mov   res, 80h
  mov   res_al, 0
  ret
ser_status endp

resident_end label byte

; ---------------------------------------------------------------- loader (discarded)

mgr_name    db 'SCSIMGR$', 0
m_hello     db 'DOCKDOS: BlueSCSI dock at ID $'
m_lpt       db 'DOCKDOS: LPT2 -> dock printer port', 13, 10, '$'
m_com       db 'DOCKDOS: COM2 -> dock serial port, $'
m_baud      db ' baud', 13, 10, '$'
m_noline    db 'DOCKDOS: the dock refused the serial line settings (1C 41).', 13, 10, '$'
m_com_bda   db 'DOCKDOS: COM2 set at 2F8h in the BIOS data area.', 13, 10, '$'
m_c1        db 'Dock serial port: $'
m_c2        db ', $'
m_c3        db ' baud, LCR $'
m_c4        db 'h MCR $'
m_c5        db 'h MSR $'
m_c6        db 'h LSR $'
m_c7        db 'h', 13, 10, '  waiting to read $'
m_c8        db ', to send $'
m_c9        db ', received $'
m_c10       db ', sent $'
m_c11       db ', overruns $'
m_lunis     db ' LUN $'
m_crlf      db 13, 10, '$'
m_inwin     db 'DOCKDOS: not under Windows. Load it from a DOS-only boot entry.', 13, 10, '$'
m_again     db 'DOCKDOS: already loaded.', 13, 10, '$'
m_nomgr     db 'DOCKDOS: no ASPI manager (SCSIMGR$). Load T130ASPI.SYS first.', 13, 10, '$'
m_nostat    db 'DOCKDOS: no answer to the dock status command (1C 40). Wrong ID/LUN, or firmware without the dock.', 13, 10, '$'
m_nopar     db 'DOCKDOS: the dock reports neither a printer nor a serial port.', 13, 10, '$'
m_bda       db 'DOCKDOS: LPT2 set at 278h in the BIOS data area.', 13, 10, '$'
m_usage     db 'Usage: DOCKDOS [/S] [/T:n] [/L:n] [/B:baud]', 13, 10, '  /S status only; target ID 0-7 (default 5), LUN 0-7 (default 1);', 13, 10, '  /B COM2 speed, kept (300-115200; default 9600, set by INT 14h AH=0)', 13, 10, '$'
m_s1        db 'Dock printer port: $'
m_up        db 'present$'
m_absent    db 'absent$'
m_s2        db ', queue $'
m_s3        db ' bytes waiting, $'
m_s4        db ' free, state $'
m_s5        db 'h, $'
m_s6        db ' bytes printed', 13, 10, '$'
m_u1        db 'USB control requests: $'
m_u2        db ' queued, in flight $'
m_u3        db 'h (FFh none), $'
m_u4        db ' failed', 13, 10, '$'
m_res       db 'DOCKDOS resident: $'
m_yes       db 'yes, $'
m_no        db 'no', 13, 10, '$'
m_held      db ' bytes held for LPT2', 13, 10, '$'
status_only db 0
ten         dw 10
hexd        db '0123456789ABCDEF'
loaded_seg  dw 0

print macro m
  mov   dx, offset m
  mov   ah, 9
  int   21h
endm

quit macro code
  mov   ax, 4C00h + code
  int   21h
endm

; DX:AX in decimal.
pdec32 proc near
  xor   cx, cx
pd_l:
  push  ax
  mov   ax, dx
  xor   dx, dx
  div   ten
  mov   bx, ax
  pop   ax
  div   ten
  push  dx
  inc   cx
  mov   dx, bx
  mov   bx, ax
  or    bx, dx
  jnz   pd_l
pd_out:
  pop   dx
  add   dl, '0'
  mov   ah, 2
  int   21h
  loop  pd_out
  ret
pdec32 endp

; AL in two hex digits.
phex8 proc near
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
  ret
phex8 endp

show_status proc near
  print m_s1
  test  stat, 2
  jnz   ss_up
  print m_absent
  jmp   short ss_q
ss_up:
  print m_up
ss_q:
  print m_s2
  mov   ax, word ptr stat+40
  xor   dx, dx
  call  pdec32
  print m_s3
  mov   ax, word ptr stat+42
  xor   dx, dx
  call  pdec32
  print m_s4
  mov   al, stat+44
  call  phex8
  print m_s5
  mov   ax, word ptr stat+46
  mov   dx, word ptr stat+48
  call  pdec32
  print m_s6
  print m_u1
  mov   al, stat+6
  xor   ah, ah
  xor   dx, dx
  call  pdec32
  print m_u2
  mov   al, stat+7
  call  phex8
  print m_u3
  mov   ax, word ptr stat+36
  mov   dx, word ptr stat+38
  call  pdec32
  print m_u4
  print m_c1
  test  stat, 1
  jnz   sc_up
  print m_absent
  print m_crlf
  jmp   sc_done
sc_up:
  print m_up
  print m_c2
  mov   ax, word ptr stat+8
  mov   dx, word ptr stat+10
  call  pdec32
  print m_c3
  mov   al, stat+4
  call  phex8
  print m_c4
  mov   al, stat+3
  call  phex8
  print m_c5
  mov   al, stat+1
  call  phex8
  print m_c6
  mov   al, stat+2
  call  phex8
  print m_c7
  mov   ax, word ptr stat+12
  xor   dx, dx
  call  pdec32
  print m_c8
  mov   ax, word ptr stat+14
  xor   dx, dx
  call  pdec32
  print m_c9
  mov   ax, word ptr stat+24
  mov   dx, word ptr stat+26
  call  pdec32
  print m_c10
  mov   ax, word ptr stat+28
  mov   dx, word ptr stat+30
  call  pdec32
  print m_c11
  mov   ax, word ptr stat+32
  mov   dx, word ptr stat+34
  call  pdec32
  print m_crlf
sc_done:
  print m_res
  mov   ax, loaded_seg
  or    ax, ax
  jnz   ss_res
  print m_no
  ret
ss_res:
  print m_yes
  push  es
  mov   es, loaded_seg
  mov   ax, es:count
  pop   es
  xor   dx, dx
  call  pdec32
  print m_held
  ret
show_status endp

init:
  ; Under Windows (enhanced mode) the chip belongs to Windows' driver.
  mov   ax, 1600h
  int   2Fh
  test  al, 7Fh
  jz    in_dos
  print m_inwin
  quit  1
in_dos:
  ; /T:n and /L:n from the command tail.
  mov   si, 81h
  mov   cl, ds:[80h]
  xor   ch, ch
pa_l:
  jcxz  pa_end
  lodsb
  dec   cx
  cmp   al, '/'
  jne   pa_l
  jcxz  pa_bad1
  lodsb
  dec   cx
  and   al, 0DFh
  cmp   al, 'S'
  jne   pa_val
  mov   status_only, 1
  jmp   pa_l
pa_val:
  cmp   al, 'B'
  je    pa_b
  jmp   pa_v2
pa_end:
  jmp   pa_done
pa_b:
  jcxz  pa_bad1
  lodsb
  dec   cx
  cmp   al, ':'
  jne   pa_bad1
  xor   ax, ax
  xor   dx, dx
pa_dig:
  jcxz  pa_bend
  mov   bl, [si]
  sub   bl, '0'
  cmp   bl, 9
  ja    pa_bend
  inc   si
  dec   cx
  push  bx
  push  ax
  mov   ax, dx
  mul   ten
  mov   bx, ax
  pop   ax
  mul   ten
  add   dx, bx
  pop   bx
  xor   bh, bh
  add   ax, bx
  adc   dx, 0
  jmp   short pa_dig
pa_bend:
  mov   word ptr baud, ax
  mov   word ptr baud+2, dx
  or    ax, dx
  jz    pa_bad1
  mov   pin_baud, 1
  jmp   pa_l
pa_bad1:
  jmp   pa_bad
pa_v2:
  mov   ah, al
  cmp   cx, 2
  jb    pa_bad
  lodsb
  cmp   al, ':'
  jne   pa_bad
  lodsb
  sub   cx, 2
  sub   al, '0'
  cmp   al, 7
  ja    pa_bad
  cmp   ah, 'T'
  jne   pa_l2
  mov   target, al
  jmp   pa_l
pa_l2:
  cmp   ah, 'L'
  jne   pa_bad
  mov   lun, al
  jmp   pa_l
pa_bad:
  print m_usage
  quit  2
pa_done:
  ; A second copy finds the first through the INT 17h vector.
  mov   ax, 3517h
  int   21h
  mov   word ptr old17, bx
  mov   word ptr old17+2, es
  mov   di, offset sig
  mov   si, di
  mov   cx, 8
  repe  cmpsb
  mov   ax, es
  push  cs
  pop   es
  jne   not_loaded
  mov   loaded_seg, ax
  cmp   status_only, 0
  jne   not_loaded
  print m_again
  quit  3
not_loaded:
  mov   ax, 3D00h
  mov   dx, offset mgr_name
  int   21h
  jc    no_mgr
  mov   bx, ax
  mov   ax, 4402h
  mov   dx, offset entry
  mov   cx, 4
  int   21h
  pushf
  mov   ah, 3Eh
  int   21h
  popf
  jnc   have_mgr
no_mgr:
  print m_nomgr
  quit  4
have_mgr:
  call  get_status
  jnc   have_stat
  print m_nostat
  quit  5
have_stat:
  cmp   status_only, 0
  je    install
  call  show_status
  quit  0
install:
  test  stat, 3
  jnz   have_port
  print m_nopar
  quit  6
have_port:
  print m_hello
  mov   dl, target
  add   dl, '0'
  mov   ah, 2
  int   21h
  print m_lunis
  mov   dl, lun
  add   dl, '0'
  mov   ah, 2
  int   21h
  print m_crlf
  test  stat, 1
  jz    no_ser
  call  set_line
  jnc   ser_up
  print m_noline
  jmp   short no_ser
ser_up:
  mov   ser_ok, 1
  print m_com
  mov   ax, word ptr baud
  mov   dx, word ptr baud+2
  call  pdec32
  print m_baud
  ; COM2 into the BIOS data area if its slot is free; serial count = slots in use.
  push  ds
  xor   ax, ax
  mov   ds, ax
  cmp   word ptr ds:[402h], 0
  jne   cbda_kept
  mov   word ptr ds:[402h], 2F8h
  xor   bl, bl
  mov   si, 400h
cbda_l:
  cmp   word ptr ds:[si], 0
  je    cbda_n
  inc   bl
cbda_n:
  add   si, 2
  cmp   si, 408h
  jb    cbda_l
  shl   bl, 1
  mov   al, ds:[411h]
  and   al, 0F1h
  or    al, bl
  mov   ds:[411h], al
  pop   ds
  print m_com_bda
  jmp   short no_ser
cbda_kept:
  pop   ds
no_ser:
  test  stat, 2
  jz    bda_done
  mov   par_ok, 1
  print m_lpt

  ; LPT2 into the BIOS data area if its slot is free; printer count = slots in use.
  push  ds
  xor   ax, ax
  mov   ds, ax
  cmp   word ptr ds:[40Ah], 0
  jne   bda_kept
  mov   word ptr ds:[40Ah], 278h
  xor   bl, bl
  cmp   word ptr ds:[408h], 0
  je    bda_1
  inc   bl
bda_1:
  inc   bl
  cmp   word ptr ds:[40Ch], 0
  je    bda_2
  inc   bl
bda_2:
  mov   cl, 6
  shl   bl, cl
  mov   al, ds:[411h]
  and   al, 3Fh
  or    al, bl
  mov   ds:[411h], al
  pop   ds
  print m_bda
  jmp   short bda_done
bda_kept:
  pop   ds
bda_done:

  mov   ax, 3514h
  int   21h
  mov   word ptr old14, bx
  mov   word ptr old14+2, es
  mov   ax, 3508h
  int   21h
  mov   word ptr old08, bx
  mov   word ptr old08+2, es
  mov   ax, 3528h
  int   21h
  mov   word ptr old28, bx
  mov   word ptr old28+2, es
  mov   ax, 352Fh
  int   21h
  mov   word ptr old2f, bx
  mov   word ptr old2f+2, es
  mov   ax, 3521h
  int   21h
  mov   word ptr old21, bx
  mov   word ptr old21+2, es
  push  cs
  pop   es

  mov   ax, 2517h
  mov   dx, offset int17
  int   21h
  mov   ax, 2514h
  mov   dx, offset int14
  int   21h
  mov   ax, 2508h
  mov   dx, offset int08
  int   21h
  mov   ax, 2528h
  mov   dx, offset int28
  int   21h
  mov   ax, 252Fh
  mov   dx, offset int2f
  int   21h
  mov   ax, 2521h
  mov   dx, offset int21
  int   21h

  ; Free the environment, stay resident up to resident_end.
  mov   es, ds:[2Ch]
  mov   ah, 49h
  int   21h
  mov   dx, offset resident_end + 15
  mov   cl, 4
  shr   dx, cl
  mov   ax, 3100h
  int   21h

code ends
end start
