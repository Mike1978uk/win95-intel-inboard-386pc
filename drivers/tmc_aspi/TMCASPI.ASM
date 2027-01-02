; TMCASPI.SYS - DOS ASPI driver for SCSI cards with the Future Domain TMC-950 chip
; (TMC-850 family) and for the Seagate ST01 and ST02.
;
;   DEVICE=C:\TMCASPI.SYS [/S:CA00]      /S: segment of the card, when it is not found
;
; Answers DOS ASPI calls (SCSIMGR$), for CD-ROM drives, network adapters and other
; devices the card's BIOS does not handle. Commands run to the end before the call
; returns: the caller may be inside the timer interrupt.
;
; The cards are a window in memory: control and status in one register, SCSI data in
; another 200h above it. An access to the data register acknowledges the byte by itself.
; The card holds the CPU for a byte that is on its way, but only for about 13 us; after
; that a read returns a byte that was never sent. So every byte waits for REQ, except in
; the middle of each 512-byte block of a disk read. A drive that paused there still has
; bytes to send at the end: the command is then run again, waiting for every byte, and so
; are all later reads from that drive. Writes always wait, as a slip would reach the disk.
;
; Selection carries IDENTIFY without the disconnect bit, so the target never disconnects
; and no interrupt line is used.
;
; 8086 instructions only. Build: build.ps1 (Open Watcom wasm + wlink).

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:nothing

; ---------------------------------------------------------------- constants

DATA_OFF        equ 200h    ; data window, from the control register
REGS_TMC950     equ 1C00h   ; control register, from the start of the card
REGS_ST01       equ 1A00h

C_RST           equ 01h     ; control (write)
C_SEL           equ 02h
C_BSY           equ 04h
C_ATN           equ 08h
C_ARB           equ 10h
C_PAR           equ 20h
C_DRV           equ 80h     ; put our byte on the bus

S_BSY           equ 01h     ; status (read)
S_MSG           equ 02h
S_CD            equ 08h
S_REQ           equ 10h
S_SEL           equ 20h
S_ARB           equ 80h
S_PHASE         equ 3Fh

PH_DATA_OUT     equ 11h     ; status bits of each phase, REQ and BSY included
PH_DATA_IN      equ 15h
PH_COMMAND      equ 19h
PH_MSG_OUT      equ 1Bh
PH_STATUS       equ 1Dh
PH_MSG_IN       equ 1Fh

EDGE            equ 16      ; bytes at each end of a block that wait for REQ

OUR_ID          equ 7
TICKS_PER_MS    equ 2386    ; 8253 channel 0 in mode 3 counts down by 2 at 1.19 MHz

; ASPI SRB fields (DOS ASPI)
SRB_CMD         equ 00h
SRB_STATUS      equ 01h
SRB_HA          equ 02h
SRB_FLAGS       equ 03h
SRB_TARGET      equ 08h
SRB_LUN         equ 09h
SRB_LEN         equ 0Ah
SRB_SENSE_LEN   equ 0Eh
SRB_BUF         equ 0Fh
SRB_CDB_LEN     equ 17h
SRB_HA_STAT     equ 18h
SRB_TGT_STAT    equ 19h
SRB_POST        equ 1Ah
SRB_CDB         equ 40h

SS_COMP         equ 01h
SS_ABORT_FAIL   equ 03h
SS_ERR          equ 04h
SS_INVALID_CMD  equ 80h
SS_INVALID_HA   equ 81h
SS_NO_DEVICE    equ 82h

HA_OK           equ 00h
HA_TIMEOUT      equ 09h
HA_SEL_TIMEOUT  equ 11h
HA_OVERRUN      equ 12h
HA_BUS_FREE     equ 13h
HA_PHASE_ERR    equ 14h

  org 0

; ---------------------------------------------------------------- device header

hdr             dd -1
                dw 0C000h           ; character device, IOCTL supported
                dw offset strategy
                dw offset interrupt
                db 'SCSIMGR$'

; ---------------------------------------------------------------- resident data

rq_ptr          dd 0
card            dw 0                ; segment
regs            dw 0                ; offset of the control register
busy            db 0
; Set while Windows runs: its own driver owns the card then, and a DOS client left
; resident (a packet driver polling from the timer) would collide with it.
win_up          db 0
in13            db 0                ; INT 13h calls under way: the card's BIOS may own the bus
old2f           dd 0
old13           dd 0

; one command, set up by the caller of xexec
x_tgt           db 0
x_lun           db 0
x_dir           db 0                ; 0 either way, 1 in, 2 out
x_cdblen        db 0
x_cdb           db 12 dup(0)
x_bufoff        dw 0
x_bufseg        dw 0
x_len           dw 0
; results
x_done          dw 0
x_saved         dw 0
x_tstat         db 0
x_ha            db 0
x_overrun       db 0

wired           db 0                ; MSG and C/D: 0 not known yet, 1 in their places, 2 swapped
atn_ident       db 0                ; IDENTIFY still to be sent
msg_reply       db 0                ; message owed at the next MESSAGE OUT, 0 = none
msg_byte        db 0
cpu386          db 0                ; 1 = the processor has 32-bit moves
x_fast          db 0                ; this command may move blocks without waiting
slow_ids        db 0                ; bit per target that paused inside a block
again_left      db 0                ; runs left for a disk read that loses bytes
ifdef LOSE
lose_cnt        db 0
lose_now        db 0
endif
tw_ms           dw 0                ; budget of the current wait, ms

types           db 64 dup(0FFh)     ; peripheral type per target*8+LUN, from INQUIRY as it passes
inq_buf         db 8 dup(0)
junk            db 128 dup(0)

; ---------------------------------------------------------------- DOS device entry points

strategy proc far
  mov   word ptr cs:rq_ptr, bx
  mov   word ptr cs:rq_ptr+2, es
  ret
strategy endp

interrupt proc far
  push  ax
  push  bx
  push  cx
  push  dx
  push  si
  push  di
  push  ds
  push  es
  push  cs
  pop   ds
  les   bx, rq_ptr
  mov   al, es:[bx+2]
  cmp   al, 0
  jne   int_not_init
  call  init
  jmp   short int_done
int_not_init:
  cmp   al, 3
  jne   int_done
  ; IOCTL input: hand back the ASPI entry point
  push  es
  push  bx
  les   di, es:[bx+0Eh]
  mov   word ptr es:[di], offset aspi_entry
  mov   word ptr es:[di+2], cs
  pop   bx
  pop   es
  mov   word ptr es:[bx+12h], 4
int_done:
  les   bx, rq_ptr
  mov   word ptr es:[bx+3], 0100h   ; done, no error
  pop   es
  pop   ds
  pop   di
  pop   si
  pop   dx
  pop   cx
  pop   bx
  pop   ax
  ret
interrupt endp

; ---------------------------------------------------------------- ASPI entry: far call, SRB far pointer on the stack

aspi_entry proc far
  push  bp
  mov   bp, sp
  push  ax
  push  bx
  push  cx
  push  dx
  push  si
  push  di
  push  ds
  push  es
  pushf
  push  cs
  pop   ds
  les   bx, [bp+6]
  mov   al, busy
  or    al, win_up
  or    al, in13
  jz    ae_free
  mov   byte ptr es:[bx+SRB_STATUS], SS_ERR
  jmp   ae_out
ae_free:
  mov   busy, 1
  cmp   byte ptr es:[bx+SRB_HA], 0
  je    ae_ha_ok
  mov   byte ptr es:[bx+SRB_STATUS], SS_INVALID_HA
  jmp   short ae_end
ae_ha_ok:
  mov   al, es:[bx+SRB_CMD]
  cmp   al, 0
  jne   ae_1
  call  ha_inquiry
  jmp   short ae_end
ae_1:
  cmp   al, 1
  jne   ae_2
  call  get_type
  jmp   short ae_end
ae_2:
  cmp   al, 2
  jne   ae_3
  call  exec_srb
  jmp   short ae_end
ae_3:
  cmp   al, 3
  jne   ae_4
  mov   byte ptr es:[bx+SRB_STATUS], SS_ABORT_FAIL    ; commands finish before we return
  jmp   short ae_end
ae_4:
  cmp   al, 4
  jne   ae_bad
  call  reset_dev
  jmp   short ae_end
ae_bad:
  mov   byte ptr es:[bx+SRB_STATUS], SS_INVALID_CMD
ae_end:
  mov   busy, 0
  les   bx, [bp+6]
  cmp   byte ptr es:[bx+SRB_CMD], 2
  jne   ae_out
  test  byte ptr es:[bx+SRB_FLAGS], 01h
  jz    ae_out
  mov   ax, word ptr es:[bx+SRB_POST]
  or    ax, word ptr es:[bx+SRB_POST+2]
  jz    ae_out
  push  es
  push  bx
  call  dword ptr es:[bx+SRB_POST]
  add   sp, 4
ae_out:
  popf
  pop   es
  pop   ds
  pop   di
  pop   si
  pop   dx
  pop   cx
  pop   bx
  pop   ax
  pop   bp
  ret
aspi_entry endp

; HA inquiry: one adapter, our ID, names.
ha_inquiry proc near
  mov   byte ptr es:[bx+08h], 1
  mov   byte ptr es:[bx+09h], OUR_ID
  lea   di, [bx+0Ah]
  mov   si, offset id_mgr
  mov   cx, 32
  cld
  rep   movsb
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  ret
ha_inquiry endp

id_mgr          db 'TMCASPI         '
id_ha           db 'TMC-8xx / ST0x  '

; Get device type: INQUIRY now, not from a scan at load.
get_type proc near
  mov   al, es:[bx+SRB_TARGET]
  mov   ah, es:[bx+SRB_LUN]
  cmp   al, 8
  jae   gt_none
  cmp   ah, 8
  jae   gt_none
  cmp   al, OUR_ID
  je    gt_none
  push  es
  push  bx
  mov   x_tgt, al
  mov   x_lun, ah
  call  inquire
  pop   bx
  pop   es
  jc    gt_none
  mov   es:[bx+0Ah], al
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  ret
gt_none:
  mov   byte ptr es:[bx+SRB_STATUS], SS_NO_DEVICE
  ret
get_type endp

; INQUIRY (5 bytes) of x_tgt/x_lun. Returns AL = peripheral type, CF when absent.
inquire proc near
  mov   x_cdb, 12h
  mov   al, x_lun
  mov   cl, 5
  shl   al, cl
  mov   x_cdb+1, al
  mov   x_cdb+2, 0
  mov   x_cdb+3, 0
  mov   x_cdb+4, 5
  mov   x_cdb+5, 0
  mov   x_cdblen, 6
  mov   x_bufoff, offset inq_buf
  mov   x_bufseg, cs
  mov   x_len, 5
  mov   x_dir, 1
  call  xexec
  cmp   x_ha, HA_OK
  jne   inq_none
  cmp   x_tstat, 0
  jne   inq_none
  cmp   x_done, 0
  je    inq_none
  mov   al, inq_buf
  call  note_type
  mov   al, inq_buf
  test  al, 0E0h
  jnz   inq_none
  and   al, 1Fh
  clc
  ret
inq_none:
  stc
  ret
inquire endp

; Record the peripheral type byte AL for x_tgt/x_lun.
note_type proc near
  test  al, 0E0h
  jz    nt_known
  mov   al, 0FFh
  jmp   short nt_put
nt_known:
  and   al, 1Fh
nt_put:
  push  bx
  mov   bl, x_tgt
  mov   cl, 3
  shl   bl, cl
  add   bl, x_lun
  xor   bh, bh
  mov   types[bx], al
  pop   bx
  ret
note_type endp

; Execute SCSI I/O from the SRB at ES:BX.
exec_srb proc near
  mov   al, es:[bx+SRB_TARGET]
  mov   ah, es:[bx+SRB_LUN]
  cmp   al, 8
  jae   es_nodev
  cmp   ah, 8
  jae   es_nodev
  cmp   al, OUR_ID
  jne   es_tgt_ok
es_nodev:
  mov   byte ptr es:[bx+SRB_STATUS], SS_NO_DEVICE
  ret
es_tgt_ok:
  mov   x_tgt, al
  mov   x_lun, ah
  mov   cl, es:[bx+SRB_CDB_LEN]
  cmp   cl, 12
  jbe   es_cdb_ok
  mov   byte ptr es:[bx+SRB_STATUS], SS_INVALID_CMD
  ret
es_cdb_ok:
  mov   x_cdblen, cl
  xor   ch, ch
  push  ds
  push  es
  pop   ds
  push  cs
  pop   es
  lea   si, [bx+SRB_CDB]
  mov   di, offset x_cdb
  cld
  rep   movsb
  push  ds
  pop   es
  pop   ds
  ; length: DOS ASPI moves at most 64 KB less a paragraph here
  cmp   word ptr es:[bx+SRB_LEN+2], 0
  jne   es_toolong
  mov   ax, word ptr es:[bx+SRB_LEN]
  cmp   ax, 0FFF0h
  jbe   es_len_ok
es_toolong:
  mov   byte ptr es:[bx+SRB_STATUS], SS_INVALID_CMD
  ret
es_len_ok:
  mov   x_len, ax
  mov   ax, word ptr es:[bx+SRB_BUF]
  mov   dx, word ptr es:[bx+SRB_BUF+2]
  mov   x_bufoff, ax
  mov   x_bufseg, dx
  mov   al, es:[bx+SRB_FLAGS]
  and   al, 18h
  mov   x_dir, 0
  cmp   al, 08h
  jne   es_not_in
  mov   x_dir, 1
es_not_in:
  cmp   al, 10h
  jne   es_dir_done
  mov   x_dir, 2
es_dir_done:
  mov   again_left, 8
es_go:
  push  es
  push  bx
  call  xexec
  pop   bx
  pop   es
  call  bytes_lost
  jnc   es_moved
  mov   cl, x_tgt                   ; from now on this drive is read waiting for every byte
  mov   al, 1
  shl   al, cl
  or    slow_ids, al
  dec   again_left
  jnz   es_go
  mov   x_ha, HA_OVERRUN
es_moved:
  ; INQUIRY data passing by gives the type, which decides how reads are done
  cmp   x_cdb, 12h
  jne   es_no_inq
  cmp   x_done, 0
  je    es_no_inq
  cmp   x_ha, HA_OK
  jne   es_no_inq
  push  es
  push  bx
  les   bx, es:[bx+SRB_BUF]
  mov   al, es:[bx]
  call  note_type
  pop   bx
  pop   es
es_no_inq:
  ; CHECK CONDITION: fetch the sense into the SRB, after the CDB
  cmp   x_tstat, 02h
  jne   es_status
  mov   al, es:[bx+SRB_SENSE_LEN]
  or    al, al
  jz    es_status
  call  auto_sense
es_status:
  mov   al, x_ha
  mov   es:[bx+SRB_HA_STAT], al
  mov   ah, x_tstat
  mov   es:[bx+SRB_TGT_STAT], ah
  or    al, ah
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  jz    es_ret
  mov   byte ptr es:[bx+SRB_STATUS], SS_ERR
es_ret:
  ret
exec_srb endp

; CF set when a disk READ that ended with good status brought less than its blocks hold. Every
; byte after a lost one is one place early: the data must not be handed over. Blocks of a disk are 512
; bytes or a multiple.
bytes_lost proc near
  push  bx
  mov   al, x_ha
  or    al, x_tstat
  jnz   bl_no
  mov   ah, x_cdb+8                 ; AX = blocks asked for * 256
  mov   al, x_cdb+7
  cmp   x_cdb, 28h
  je    bl_read
  cmp   x_cdb, 08h
  jne   bl_no
  mov   ah, x_cdb+4
  xor   al, al
  or    ah, ah
  jnz   bl_read
  inc   al                          ; READ(6) of 0 is 256 blocks
bl_read:
  mov   bl, x_tgt
  mov   cl, 3
  shl   bl, cl
  add   bl, x_lun
  xor   bh, bh
  test  types[bx], 0F8h
  jnz   bl_no
  cmp   types[bx], 0
  je    bl_disk
  cmp   types[bx], 7
  jne   bl_no
bl_disk:
  mov   bx, x_len
  test  bx, 511
  jnz   bl_count
  test  x_done, 511
  jnz   bl_yes
bl_count:
  or    al, al                      ; 64 KB and more: the length is the limit
  jnz   bl_least
  xor   al, al
  shl   ax, 1
  jc    bl_least
  cmp   ax, bx
  jae   bl_least
  mov   bx, ax
bl_least:
  cmp   x_done, bx
  jb    bl_yes
bl_no:
  clc
  pop   bx
  ret
bl_yes:
  stc
  pop   bx
  ret
bytes_lost endp

; REQUEST SENSE into the SRB's sense area (ES:BX = SRB, AL = sense length).
auto_sense proc near
  push  word ptr x_tstat            ; x_tstat and x_ha together
  mov   x_cdb, 03h
  mov   ah, x_lun
  mov   cl, 5
  shl   ah, cl
  mov   x_cdb+1, ah
  mov   x_cdb+2, 0
  mov   x_cdb+3, 0
  mov   x_cdb+4, al
  mov   x_cdb+5, 0
  mov   x_cdblen, 6
  xor   ah, ah
  mov   x_len, ax
  mov   al, es:[bx+SRB_CDB_LEN]
  xor   ah, ah
  add   ax, bx
  add   ax, SRB_CDB
  mov   x_bufoff, ax
  mov   x_bufseg, es
  mov   x_dir, 1
  push  es
  push  bx
  call  xexec
  pop   bx
  pop   es
  pop   word ptr x_tstat
  ret
auto_sense endp

; Reset device: BUS DEVICE RESET message to the target.
reset_dev proc near
  mov   al, es:[bx+SRB_TARGET]
  cmp   al, 8
  jae   rd_bad
  cmp   al, OUR_ID
  je    rd_bad
  push  es
  push  bx
  mov   x_tgt, al
  call  select
  jc    rd_fail
  call  phase_wait
  jc    rd_held
  cmp   al, PH_MSG_OUT
  jne   rd_held
  mov   ah, 0Ch
  call  msg_out
  call  wait_free
  jc    rd_held
  call  release
  pop   bx
  pop   es
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  ret
; The drive holds the bus: it does not know the message. Nothing else would answer until a bus reset.
rd_held:
  call  bus_reset
  jmp   short rd_out
rd_fail:
  call  release
rd_out:
  pop   bx
  pop   es
rd_bad:
  mov   byte ptr es:[bx+SRB_STATUS], SS_ERR
  ret
reset_dev endp

; ---------------------------------------------------------------- timing

; AX = 8253 channel 0 count (counts down).
pit_read proc near
  pushf
  cli
  xor   al, al
  out   43h, al
  in    al, 61h
  in    al, 40h
  xchg  al, ah
  in    al, 61h
  in    al, 40h
  popf
  xchg  al, ah
  ret
pit_read endp

; Wait until (status & AH) == AL in two reads running, for up to tw_ms: the lines settle one
; after another. Returns AL = last status, CF on timeout. Keeps every register but AX.
swait proc near
  push  bx
  push  cx
  push  si
  push  di
  push  bp
  push  es
  mov   bx, ax                      ; BH mask, BL want
  mov   es, card
  mov   bp, regs
  mov   cx, 64
sw_fast:
  mov   al, es:[bp]
  mov   ah, al
  and   al, bh
  cmp   al, bl
  jne   sw_again
  cmp   ah, es:[bp]
  je    sw_hit
sw_again:
  loop  sw_fast
  call  pit_read
  mov   di, ax
  xor   si, si
  mov   cx, tw_ms
sw_slow:
  mov   al, es:[bp]
  mov   ah, al
  and   al, bh
  cmp   al, bl
  jne   sw_time
  cmp   ah, es:[bp]
  je    sw_hit
sw_time:
  call  pit_read
  push  ax
  xchg  ax, di
  sub   ax, di                      ; elapsed counts since the last read
  add   si, ax
  pop   di
sw_ms_loop:
  cmp   si, TICKS_PER_MS
  jb    sw_slow
  sub   si, TICKS_PER_MS
  loop  sw_ms_loop
  mov   al, es:[bp]
  stc
  jmp   short sw_out
sw_hit:
  mov   al, ah
  clc
sw_out:
  pop   es
  pop   bp
  pop   di
  pop   si
  pop   cx
  pop   bx
  ret
swait endp

; Delay CX ms.
delay_ms proc near
  push  ax
  push  si
  push  di
  call  pit_read
  mov   di, ax
  xor   si, si
dm_loop:
  jcxz  dm_out
  call  pit_read
  push  ax
  xchg  ax, di
  sub   ax, di
  add   si, ax
  pop   di
dm_count:
  cmp   si, TICKS_PER_MS
  jb    dm_loop
  sub   si, TICKS_PER_MS
  dec   cx
  jnz   dm_count
dm_out:
  pop   di
  pop   si
  pop   ax
  ret
delay_ms endp

; ---------------------------------------------------------------- card

; Control register = AL. Keeps every register.
ctl_out proc near
  push  es
  push  bx
  mov   es, card
  mov   bx, regs
  mov   es:[bx], al
  pop   bx
  pop   es
  ret
ctl_out endp

; SCSI data register = AL. Keeps every register.
dat_out proc near
  push  es
  push  bx
  mov   es, card
  mov   bx, regs
  mov   es:[bx+DATA_OFF], al
  pop   bx
  pop   es
  ret
dat_out endp

; AL = SCSI data register, acknowledged.
dat_in proc near
  push  es
  push  bx
  mov   es, card
  mov   bx, regs
  mov   al, es:[bx+DATA_OFF]
  pop   bx
  pop   es
  ret
dat_in endp

; Let go of every bus line.
release proc near
  xor   al, al
  jmp   ctl_out
release endp

bus_reset proc near
  push  cx
  mov   al, C_RST
  call  ctl_out
  mov   cx, 1
  call  delay_ms                    ; reset hold: 25 us minimum
  call  release
  mov   cx, 250                     ; reset to selection: 250 ms
  call  delay_ms
  pop   cx
  ret
bus_reset endp

; Wait up to 250 ms for a free bus.
wait_free proc near
  mov   tw_ms, 250
  mov   ax, (S_BSY or S_SEL) shl 8
  jmp   swait
wait_free endp

; Wait for the target to ask for a byte, for up to 30 s. Returns AL = phase, with REQ and BSY.
; CF: AL = 0 when the target left the bus, else it stopped answering.
phase_wait proc near
  push  cx
  mov   cx, 600
pw_loop:
  mov   tw_ms, 50
  mov   ax, ((S_REQ or S_BSY) shl 8) or S_REQ or S_BSY
  call  swait
  jnc   pw_got
  test  al, S_BSY
  jz    pw_free
  loop  pw_loop
  mov   al, 1
  jmp   short pw_fail
pw_free:
  xor   al, al
pw_fail:
  stc
  pop   cx
  ret
; The TMC-840, 841, 880 and 881 have the ST01's addresses but report MSG and C/D in each other's
; place. SCSI has no phase with MSG and without C/D, so the first status that has only one of
; the two tells the cards apart. Decided once: a line caught as it changes must not turn a card
; round later.
pw_got:
  and   al, S_PHASE
  test  al, S_MSG or S_CD
  jpe   pw_ok                       ; both or neither
  cmp   wired, 0
  jne   pw_wired
  mov   wired, 1
  test  al, S_CD
  jnz   pw_wired
  mov   wired, 2
pw_wired:
  cmp   wired, 2
  jne   pw_ok
  xor   al, S_MSG or S_CD
pw_ok:
  clc
  pop   cx
  ret
phase_wait endp

; Arbitrate and select x_tgt with ATN. CF on failure.
; Nothing is written to the card until the bus is seen free.
select proc near
  call  wait_free
  jc    sel_fail
  call  release
  mov   al, 1 shl OUR_ID
  call  dat_out
  mov   al, C_PAR or C_ARB
  call  ctl_out
  mov   tw_ms, 250
  mov   ax, (S_ARB shl 8) or S_ARB
  call  swait
  jc    sel_drop
  mov   al, C_DRV or C_PAR or C_ATN or C_BSY or C_SEL
  call  ctl_out
  mov   cl, x_tgt
  mov   al, 1
  shl   al, cl
  or    al, 1 shl OUR_ID
  call  dat_out
  mov   al, C_DRV or C_PAR or C_ATN or C_SEL
  call  ctl_out
  mov   tw_ms, 250
  mov   ax, (S_BSY shl 8) or S_BSY
  call  swait
  jc    sel_drop
  mov   al, C_DRV or C_PAR or C_ATN ; ATN asks for MESSAGE OUT
  call  ctl_out
  clc
  ret
sel_drop:
  call  release
sel_fail:
  stc
  ret
select endp

; Send message AH, the last of its phase: ATN goes first.
msg_out proc near
  mov   al, C_DRV or C_PAR
  call  ctl_out
  mov   al, ah
  jmp   dat_out
msg_out endp

; CX bytes from the bus to ES:DI, each after REQ, for as long as the phase is BL.
; Returns AX = bytes moved, DI after them.
pio_in proc near
  push  bx
  push  cx
  push  dx
  push  si
  push  bp
  push  cx
  mov   si, regs
  mov   bp, si
  add   bp, DATA_OFF
  cld
ifdef LOSE
; Test build: one piece of data in LOSE loses a byte, as a slip would.
  cmp   bl, PH_DATA_IN
  jne   pi_no_lose
  cmp   x_len, 512
  jb    pi_no_lose
  inc   lose_cnt
  cmp   lose_cnt, LOSE
  jb    pi_no_lose
  mov   lose_cnt, 0
  mov   lose_now, 1
pi_no_lose:
endif
  mov   ds, card
  assume ds:nothing
pi_loop:
  jcxz  pi_done
  mov   dx, 16                      ; tries here, before the slower wait with a clock
pi_try:
  mov   al, [si]
  mov   ah, al
  and   al, S_PHASE
  cmp   al, bl
  jne   pi_again
  cmp   ah, [si]
  jne   pi_again
pi_take:
  mov   al, ds:[bp]
ifdef LOSE
  cmp   cs:lose_now, 0
  mov   cs:lose_now, 0
  jne   pi_loop
endif
  stosb
  dec   cx
  jmp   pi_loop
pi_again:
  dec   dx
  jnz   pi_try
  push  cs
  pop   ds
  call  phase_wait
  mov   ds, cs:card
  jc    pi_done
  cmp   al, bl
  je    pi_take
pi_done:
  push  cs
  pop   ds
  assume ds:code
  pop   ax
  sub   ax, cx
  pop   bp
  pop   si
  pop   dx
  pop   cx
  pop   bx
  ret
pio_in endp

; CX bytes from ES:DI to the bus, each after REQ, for as long as the phase is BL.
; Returns AX = bytes moved.
pio_out proc near
  push  bx
  push  cx
  push  dx
  push  si
  push  di
  push  bp
  push  cx
  mov   si, regs
  mov   bp, si
  add   bp, DATA_OFF
  mov   ds, card
  assume ds:nothing
po_loop:
  jcxz  po_done
  mov   dx, 16                      ; tries here, before the slower wait with a clock
po_try:
  mov   al, [si]
  mov   ah, al
  and   al, S_PHASE
  cmp   al, bl
  jne   po_again
  cmp   ah, [si]
  jne   po_again
po_give:
  mov   al, es:[di]
  mov   ds:[bp], al
  inc   di
  dec   cx
  jmp   po_loop
po_again:
  dec   dx
  jnz   po_try
  push  cs
  pop   ds
  call  phase_wait
  mov   ds, cs:card
  jc    po_done
  cmp   al, bl
  je    po_give
po_done:
  push  cs
  pop   ds
  assume ds:code
  pop   ax
  sub   ax, cx
  pop   bp
  pop   di
  pop   si
  pop   dx
  pop   cx
  pop   bx
  ret
pio_out endp

; One 512-byte block to ES:DI, waiting only for its first and last bytes.
; Returns AX = bytes moved.
block_in proc near
  push  cx
  push  dx
  push  si
  mov   cx, EDGE
  call  pio_in
  mov   dx, ax
  cmp   ax, EDGE
  jne   bi_out
  call  phase_wait
  jc    bi_out
  cmp   al, PH_DATA_IN
  jne   bi_out
  mov   si, regs
  add   si, DATA_OFF
  mov   cx, (512 - 2 * EDGE) / 2
  cld
  cmp   cpu386, 0
  mov   ds, card
  jne   bi_wide
  rep   movsw
  jmp   short bi_moved
bi_wide:
  ; 32 bits at a time cost fewer bus cycles a byte on an 8-bit slot behind a 386 board
  shr   cx, 1
  db    66h                         ; rep movsd
  rep   movsw
bi_moved:
  push  cs
  pop   ds
  mov   cx, EDGE
  call  pio_in
  add   dx, ax
  add   dx, 512 - 2 * EDGE
bi_out:
  mov   ax, dx
  pop   si
  pop   dx
  pop   cx
  ret
block_in endp

; Set x_fast when the command is a disk read of whole 512-byte blocks.
may_fast proc near
  mov   x_fast, 0
ifdef LOSE
  ret                               ; only bytes that wait can be lost on purpose
endif
  mov   bl, x_tgt
  mov   cl, 3
  shl   bl, cl
  add   bl, x_lun
  xor   bh, bh
  mov   al, types[bx]
  cmp   al, 0
  je    mf_type_ok
  cmp   al, 7
  jne   mf_no
mf_type_ok:
  mov   cl, x_tgt
  mov   al, 1
  shl   al, cl
  test  al, slow_ids
  jnz   mf_no
  cmp   x_dir, 2
  je    mf_no
  mov   al, x_cdb
  cmp   al, 08h
  je    mf_len
  cmp   al, 28h
  je    mf_len
  cmp   al, 0A8h
  jne   mf_no
mf_len:
  mov   ax, x_len
  or    ax, ax
  jz    mf_no
  test  ax, 511
  jnz   mf_no
  mov   x_fast, 1
mf_no:
  ret
may_fast endp

; ---------------------------------------------------------------- one command

; Run the command in x_*, a second time if a fast read came out the wrong length.
xexec proc near
  ; normalise the buffer so ES:DI+done never wraps
  mov   ax, x_bufoff
  mov   cl, 4
  shr   ax, cl
  add   x_bufseg, ax
  and   x_bufoff, 0Fh
  call  may_fast
  call  xrun
  cmp   x_fast, 0
  je    xx_ret
  cmp   x_tstat, 0
  jne   xx_ret
  cmp   x_overrun, 0
  jne   xx_again
  cmp   x_ha, HA_OK
  jne   xx_ret
  mov   ax, x_done
  cmp   ax, x_len
  je    xx_ret
xx_again:
  mov   cl, x_tgt
  mov   al, 1
  shl   al, cl
  or    slow_ids, al
  mov   x_fast, 0
  call  xrun
xx_ret:
  ret
xexec endp

; The drive went on to the command without taking IDENTIFY: it finds the LUN in the command.
lun_in_cdb proc near
  mov   ah, x_lun
  mov   cl, 5
  shl   ah, cl
  mov   al, x_cdb+1
  and   al, 1Fh
  or    al, ah
  mov   x_cdb+1, al
  ret
lun_in_cdb endp

; Select, then every phase until COMMAND COMPLETE.
xrun proc near
  push  bp
  mov   x_done, 0
  mov   x_saved, 0
  mov   x_tstat, 0FFh
  mov   x_ha, HA_OK
  mov   x_overrun, 0
  mov   msg_reply, 0
  call  select
  jnc   xe_selected
  mov   x_ha, HA_SEL_TIMEOUT
  pop   bp
  ret
xe_selected:
  mov   atn_ident, 1
xe_phase:
  call  phase_wait
  jnc   xe_have_phase
  or    al, al
  jz    xe_bus_free
  call  bus_reset
  mov   x_ha, HA_TIMEOUT
  jmp   xe_out
xe_bus_free:
  call  release
  mov   x_ha, HA_BUS_FREE
  jmp   xe_out
xe_have_phase:
  mov   bl, al
  cmp   bl, PH_MSG_OUT
  jne   xe_not_msgout
  ; ---- MESSAGE OUT: IDENTIFY first (no disconnect), else the reply owed, else NO-OP
  mov   ah, x_lun
  or    ah, 80h
  cmp   atn_ident, 0
  jne   xe_mo_send
  mov   ah, msg_reply
  or    ah, ah
  jnz   xe_mo_send
  mov   ah, 08h
xe_mo_send:
  call  msg_out
  mov   atn_ident, 0
  mov   msg_reply, 0
  jmp   xe_phase
xe_not_msgout:
  mov   al, C_PAR                   ; the target drives the bus in phases with I/O set
  test  bl, 04h
  jnz   xe_dir
  mov   al, C_DRV or C_PAR
xe_dir:
  cmp   msg_reply, 0
  je    xe_noatn
  or    al, C_ATN
xe_noatn:
  call  ctl_out
  cmp   bl, PH_COMMAND
  jne   xe_not_cmd
  cmp   atn_ident, 0
  je    xe_cdb
  call  lun_in_cdb
xe_cdb:
  push  cs
  pop   es
  mov   di, offset x_cdb
  mov   cl, x_cdblen
  xor   ch, ch
  call  pio_out
  jmp   xe_phase                    ; the drive knows its commands' lengths and may take fewer bytes
xe_not_cmd:
  cmp   bl, PH_STATUS
  jne   xe_not_status
  call  dat_in
  mov   x_tstat, al
  jmp   xe_phase
xe_not_status:
  cmp   bl, PH_MSG_IN
  jne   xe_not_msgin
  call  dat_in
  cmp   al, 00h                     ; COMMAND COMPLETE: the target frees the bus next
  jne   xe_mi_2
  call  wait_free
  call  release
  jmp   xe_out
xe_mi_2:
  cmp   al, 02h                     ; SAVE DATA POINTER
  jne   xe_mi_3
  mov   ax, x_done
  mov   x_saved, ax
  jmp   xe_phase
xe_mi_3:
  cmp   al, 03h                     ; RESTORE POINTERS
  jne   xe_mi_4
  mov   ax, x_saved
  mov   x_done, ax
  jmp   xe_phase
xe_mi_4:
  cmp   al, 04h                     ; DISCONNECT was not allowed: treat as an early bus free
  jne   xe_mi_5
  call  wait_free
  jmp   xe_bus_free
xe_mi_5:
  cmp   al, 01h                     ; extended: its length, then its bytes, belong to it
  jne   xe_mi_reject
  push  cs
  pop   es
  mov   di, offset msg_byte
  mov   cx, 1
  call  pio_in
  or    ax, ax
  jz    xe_mi_reject
  mov   cl, msg_byte
xe_mi_ext:
  jcxz  xe_mi_reject
  cmp   cx, 1
  jne   xe_mi_next
  mov   al, C_PAR or C_ATN          ; before the last byte is taken, or the target sees it as accepted
  call  ctl_out
xe_mi_next:
  push  cx
  mov   di, offset msg_byte
  mov   cx, 1
  call  pio_in
  pop   cx
  or    ax, ax
  jz    xe_mi_reject
  loop  xe_mi_ext
xe_mi_reject:
  mov   msg_reply, 07h              ; MESSAGE REJECT at the MESSAGE OUT that ATN brings
  mov   al, C_PAR or C_ATN
  call  ctl_out
  jmp   xe_phase
xe_not_msgin:
  cmp   bl, PH_DATA_IN
  je    xe_data
  cmp   bl, PH_DATA_OUT
  je    xe_data
xe_bad_phase:
  call  bus_reset
  mov   x_ha, HA_PHASE_ERR
  jmp   xe_out
xe_data:
  ; ---- DATA: AL = 1 in, 2 out
  mov   al, 2
  cmp   bl, PH_DATA_IN
  jne   xe_d_dir
  mov   al, 1
xe_d_dir:
  cmp   x_dir, 0
  je    xe_d_dir_ok
  cmp   x_dir, al
  jne   xe_d_junk
xe_d_dir_ok:
  mov   cx, x_len
  sub   cx, x_done
  jbe   xe_d_junk
  mov   es, x_bufseg
  mov   di, x_bufoff
  add   di, x_done
  cmp   al, 1
  jne   xe_d_out
  cmp   x_fast, 0
  je    xe_d_in
  cmp   cx, 512
  jb    xe_d_in
  call  block_in
  jmp   short xe_d_done
xe_d_in:
  call  pio_in
  jmp   short xe_d_done
xe_d_out:
  call  pio_out
xe_d_done:
  add   x_done, ax
  jmp   xe_phase
xe_d_junk:
  mov   x_overrun, 1
  mov   x_ha, HA_OVERRUN
  cmp   bl, PH_DATA_IN
  je    xe_d_drain
  ; the target wants more than there is: bytes made up here would end on its medium
  call  bus_reset
  jmp   short xe_out
xe_d_drain:
  push  cs
  pop   es
  mov   di, offset junk
  mov   cx, 128
  call  pio_in
  jmp   xe_phase
xe_out:
  cmp   x_overrun, 0
  je    xe_ret
  cmp   x_ha, HA_OK
  jne   xe_ret
  mov   x_ha, HA_OVERRUN
xe_ret:
  pop   bp
  ret
xrun endp

; INT 2Fh: 1605h is broadcast as Windows starts, 1606h as it exits.
int2f proc far
  cmp   ax, 1605h
  jne   i2_exit
  mov   cs:win_up, 1
  jmp   short i2_chain
i2_exit:
  cmp   ax, 1606h
  jne   i2_chain
  mov   cs:win_up, 0
i2_chain:
  jmp   dword ptr cs:old2f
int2f endp

; INT 13h: the card's BIOS may be in the middle of a command when a timer program calls ASPI.
int13 proc far
  inc   cs:in13
  push  ax                          ; becomes the caller's flags: a BIOS that ends with IRET takes
  push  bp                          ; them from here, and ours have interrupts off
  mov   bp, sp
  mov   ax, [bp+8]
  xchg  ax, [bp+2]
  pop   bp
  call  dword ptr cs:old13
  pushf
  dec   cs:in13
  popf
  ret   2
int13 endp

end_resident label byte

; ---------------------------------------------------------------- init (discarded after load)

msg_hello       db 'TMCASPI 7: DOS ASPI for Future Domain TMC-840/850/880 and Seagate ST01/ST02', 13, 10, '$'
msg_950         db '  TMC-850 family card at $'
msg_st01        db '  Seagate ST01/ST02 or TMC-840/880 card at $'
msg_found       db 'h', 13, 10, '$'
msg_absent      db '  no card found, not active. Its address can be given: /S:CA00', 13, 10, '$'
hex_digits      db '0123456789ABCDEF'
hex_out         db '0000$'
want_seg        dw 0
segs            dw 0C800h, 0CA00h, 0CC00h, 0CE00h, 0DC00h, 0DE00h, 0E800h, 0EA00h, 0

init proc near
  ; An 8086 always has flag bits 12-15 set, a 286 in real mode always has 12-14 clear.
  pushf
  pushf
  pop   ax
  and   ah, 0Fh
  push  ax
  popf
  pushf
  pop   ax
  and   ah, 0F0h
  cmp   ah, 0F0h
  je    in_cpu
  or    ah, 70h
  push  ax
  popf
  pushf
  pop   ax
  test  ah, 70h
  jz    in_cpu
  mov   cs:cpu386, 1
in_cpu:
  popf
  ; command line: "/S:hhhh" sets the segment
  push  es
  push  bx
  lds   si, es:[bx+12h]
in_scan:
  lodsb
  cmp   al, 13
  je    in_scanned
  cmp   al, 10
  je    in_scanned
  or    al, al
  jz    in_scanned
  cmp   al, '/'
  jne   in_scan
  lodsb
  and   al, 0DFh
  cmp   al, 'S'
  jne   in_scan
  lodsb
  cmp   al, ':'
  je    in_hex
  cmp   al, '='
  jne   in_scan
in_hex:
  xor   bx, bx
in_digit:
  lodsb
  call  hexval
  jc    in_got
  mov   cl, 4
  shl   bx, cl
  or    bl, al
  jmp   short in_digit
in_got:
  mov   cs:want_seg, bx
in_scanned:
  push  cs
  pop   ds
  mov   dx, offset msg_hello
  mov   ah, 9
  int   21h
  mov   ax, want_seg
  or    ax, ax
  jz    in_search
  call  probe
  jmp   short in_probed
in_search:
  mov   si, offset segs
in_next:
  lodsw
  or    ax, ax
  stc
  jz    in_probed
  call  probe
  jc    in_next
in_probed:
  jc    in_absent
  mov   dx, offset msg_950
  cmp   regs, REGS_TMC950
  je    in_name
  mov   dx, offset msg_st01
in_name:
  mov   ah, 9
  int   21h
  ; print the segment
  mov   dx, card
  mov   bx, offset hex_digits
  mov   di, offset hex_out
  mov   ch, 4
in_hexout:
  mov   cl, 4
  rol   dx, cl
  mov   al, dl
  and   al, 0Fh
  xlat
  mov   [di], al
  inc   di
  dec   ch
  jnz   in_hexout
  mov   dx, offset hex_out
  mov   ah, 9
  int   21h
  mov   dx, offset msg_found
  mov   ah, 9
  int   21h
  ; no bus reset: targets keep their state (a DaynaPORT the BlueSCSI has enabled)
  mov   ax, 352Fh
  int   21h
  mov   word ptr old2f, bx
  mov   word ptr old2f+2, es
  mov   dx, offset int2f
  mov   ax, 252Fh
  int   21h
  mov   ax, 3513h
  int   21h
  mov   word ptr old13, bx
  mov   word ptr old13+2, es
  mov   dx, offset int13
  mov   ax, 2513h
  int   21h
  jmp   short in_end
in_absent:
  mov   dx, offset msg_absent
  mov   ah, 9
  int   21h
  ; Character devices cannot be dropped at init on every DOS: rename ours so a program
  ; opening SCSIMGR$ finds another manager, or none.
  mov   byte ptr hdr+10, '_'
in_end:
  pop   bx
  pop   es
  mov   word ptr es:[bx+0Eh], offset end_resident
  mov   word ptr es:[bx+10h], cs
  ret
init endp

; Is a card at segment AX? CF clear, with card and regs set, when there is.
; The TMC-950's place first: on that card the ST01's data window is the control register.
probe proc near
  mov   card, ax
  mov   regs, REGS_TMC950
  call  is_card
  jnc   pr_ret
  mov   regs, REGS_ST01
  call  is_card
pr_ret:
  ret
probe endp

; Every byte of a data window is the same register. Memory that is something else gets its
; two changed bytes back, with interrupts off so its owner cannot see them.
is_card proc near
  push  si
  pushf
  cli
  mov   es, card
  mov   si, regs
  lea   di, [si+DATA_OFF]
  mov   bl, es:[di]                 ; BL data, BH status, as found
  mov   bh, es:[si]
  mov   al, bl
  call  window_is
  jne   ic_no
  cmp   bh, es:[si+1]
  jne   ic_no
  test  bh, S_BSY or S_SEL
  jnz   ic_no
  mov   byte ptr es:[si], C_DRV or C_PAR
  mov   al, bl
  add   al, 5Ah
  mov   es:[di], al
  call  window_is
  jne   ic_restore
  mov   byte ptr es:[si], 0
  popf
  clc
  pop   si
  ret
ic_restore:
  mov   es:[si], bh
  mov   es:[di], bl
ic_no:
  popf
  stc
  pop   si
  ret
is_card endp

; ZF when all 512 bytes at ES:DI are AL.
window_is proc near
  push  cx
  push  di
  cld
  mov   cx, 512
  repe  scasb
  pop   di
  pop   cx
  ret
window_is endp

; AL = ASCII hex digit -> AL = value, CF if not a digit.
hexval proc near
  cmp   al, '0'
  jb    hv_no
  cmp   al, '9'
  jbe   hv_num
  and   al, 0DFh
  cmp   al, 'A'
  jb    hv_no
  cmp   al, 'F'
  ja    hv_no
  sub   al, 'A' - 10
  clc
  ret
hv_num:
  sub   al, '0'
  clc
  ret
hv_no:
  stc
  ret
hexval endp

code ends
end
