; T130ASPI.SYS - DOS ASPI driver for the Trantor T130B (NCR 53C400 / 53C80).
;
;   DEVICE=C:\T130ASPI.SYS [/P:340]
;
; Answers DOS ASPI calls (SCSIMGR$) so packet drivers such as Brutman's DP.COM
; and other ASPI programs reach SCSI targets on the T130B. Commands run to the
; end before the call returns: the caller may be inside the timer interrupt.
;
; Transfer rules (as T130X.MPD): the 53C400's 128-byte block mode only where
; the length is known to come in whole blocks (disk-type READ/WRITE, a
; DaynaPORT WRITE(6), a DaynaPORT READ with CDB[5] bit 5); every other data
; phase goes byte by byte, so a target that ends early leaves no stale block.
; Selection carries IDENTIFY without the disconnect bit, so the target never
; disconnects and no interrupt line is used.
;
; Built with MEMIO defined this is N53CASPI.SYS, for cards that show the same chip in a 16 KB
; window of memory: Rancho RT1000B, Longshine LCS-6821N, Corel LS2000.
;
;   DEVICE=C:\N53CASPI.SYS [/S:D800]      the window's segment, when it is not found
;
; 8086 instructions only. Build: build.ps1 (Open Watcom wasm + wlink).

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:nothing

; ---------------------------------------------------------------- constants

ifdef MEMIO
C400_CTL        equ 3980h   ; places in the window
C400_BLK        equ 3981h
C400_BUF        equ 3900h   ; 128 bytes, all of them the buffer's port
R_DATA          equ 3880h
R_ICR           equ 3881h
R_MODE          equ 3882h
R_TCR           equ 3883h
R_BUS           equ 3884h
R_BAS           equ 3885h
R_RPI           equ 3887h
else
C400_CTL        equ 0
C400_BLK        equ 1
C400_BUF        equ 4
R_DATA          equ 8
R_ICR           equ 9
R_MODE          equ 10
R_TCR           equ 11
R_BUS           equ 12      ; read: bus status; write: select enable
R_BAS           equ 13      ; read: bus and status; write: start DMA send
R_RPI           equ 15      ; read: reset parity/IRQ; write: start DMA initiator receive
endif
CSR_RESET       equ 80h     ; write
CSR_53C80_REG   equ 80h     ; read: block transfer stopped, 53C80 usable
CSR_TRANS_DIR   equ 40h     ; 1 = SCSI bus to host
CSR_HOST_BUF_NOT_RDY equ 04h

ICR_RST         equ 80h
ICR_AIP         equ 40h
ICR_LA          equ 20h
ICR_ACK         equ 10h
ICR_BSY         equ 08h
ICR_SEL         equ 04h
ICR_ATN         equ 02h
ICR_DATA        equ 01h

MODE_ARB        equ 01h
MODE_DMA        equ 02h
MODE_EOP_INT    equ 08h

BUS_BSY         equ 40h
BUS_REQ         equ 20h
BUS_SEL         equ 02h
BUS_PHASE       equ 1Ch
BUS_IO          equ 04h

PH_DATA_OUT     equ 00h
PH_DATA_IN      equ 04h
PH_COMMAND      equ 08h
PH_STATUS       equ 0Ch
PH_MSG_OUT      equ 18h
PH_MSG_IN       equ 1Ch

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

; how blocks move: 16 bits at a time until the processor, and on the T130B the card, allow 32
WIDE_NO         equ 0
WIDE_UNTESTED   equ 1               ; a 386 or later; the card has not been asked yet
WIDE_TESTING    equ 2
WIDE_YES        equ 3

HA_OK           equ 00h
HA_TIMEOUT      equ 09h
HA_SEL_TIMEOUT  equ 11h
HA_OVERRUN      equ 12h
HA_BUS_FREE     equ 13h
HA_PHASE_ERR    equ 14h

; Card register at DX from AL, and to AL. DX = where a register is. Every other register is kept.
ifdef MEMIO
wrdx macro
  push  ds
  push  bx
  mov   bx, dx
  mov   ds, base
  mov   [bx], al
  pop   bx
  pop   ds
endm
rddx macro
  push  ds
  push  bx
  mov   bx, dx
  mov   ds, base
  mov   al, [bx]
  pop   bx
  pop   ds
endm
atreg macro reg
  mov   dx, reg
endm
else
wrdx macro
  out   dx, al
endm
rddx macro
  in    al, dx
endm
atreg macro reg
  mov   dx, base
if reg
  add   dx, reg
endif
endm
endif

outr macro reg
ifdef MEMIO
  mov   dx, reg
  push  ds
  mov   ds, base
  mov   ds:[reg], al
  pop   ds
else
  mov   dx, base
  add   dx, reg
  out   dx, al
endif
endm

inr macro reg
ifdef MEMIO
  mov   dx, reg
  push  ds
  mov   ds, base
  mov   al, ds:[reg]
  pop   ds
else
  mov   dx, base
  add   dx, reg
  in    al, dx
endif
endm

  org 0

; ---------------------------------------------------------------- device header

hdr             dd -1
                dw 0C000h           ; character device, IOCTL supported
                dw offset strategy
                dw offset interrupt
                db 'SCSIMGR$'

; ---------------------------------------------------------------- resident data

rq_ptr          dd 0
ifdef MEMIO
base            dw 0                ; segment of the window
else
base            dw 340h
endif
in13            db 0                ; INT 13h calls under way: the card's BIOS may own the bus
old13           dd 0
busy            db 0
; Set while Windows runs: its own T130B driver owns the chip then, and a DOS client left
; resident (a packet driver polling from the timer) would collide with it.
win_up          db 0
old2f           dd 0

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

atn_ident       db 0                ; IDENTIFY still to be sent
msg_reply       db 0                ; message owed at the next MESSAGE OUT, 0 = none
msg_byte        db 0
msg_left        db 0                ; bytes left of an extended message
cur_icr         db 0                ; ATN bit held through a PIO phase
p_drop          db 0                ; drop ATN before ACKing the last byte out
tw_ms           dw 0                ; budget of the current wait, ms

wide            db WIDE_NO
ifndef MEMIO
wide_tries      db 32
wide_sum1       dw 0                ; checksum of a sector: order counts
wide_sum2       dw 0
endif
n_again         dw 0                ; disk reads sent again because bytes were lost
again_left      db 0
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

ifdef MEMIO
id_mgr          db 'N53CASPI        '
else
id_mgr          db 'T130ASPI        '
endif
ifdef MEMIO
id_ha           db '53C400 memory   '
else
id_ha           db 'Trantor T130B   '
endif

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
  inc   n_again
  dec   again_left
  jnz   es_go
  mov   x_ha, HA_OVERRUN
es_moved:
  ; INQUIRY data passing by gives the type for block-mode decisions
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
ifndef MEMIO
  cmp   wide, WIDE_UNTESTED
  jne   es_no_test
  push  es
  push  bx
  call  wide_test
  pop   bx
  pop   es
es_no_test:
endif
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

; CF set when a disk READ that ended with good status brought less than its blocks hold. A byte lost
; in the handshake leaves the last 128-byte block short, and every byte after the loss is one place
; early: the data must not be handed over. Blocks of a disk are 512 bytes or a multiple.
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

ifndef MEMIO
; After a disk READ(10) that worked, so that no unit attention is taken from the program: read its
; first sector again 32 bits at a time, over the copy the caller already has, and keep to that way if
; the checksum is the same. Else read it once more 16 bits at a time, which puts the right data back.
wide_test proc near
  cmp   x_cdb, 28h
  jne   wt_ret
  mov   al, x_ha
  or    al, x_tstat
  or    al, x_cdb+7
  jnz   wt_ret
  mov   bl, x_tgt
  mov   cl, 3
  shl   bl, cl
  add   bl, x_lun
  xor   bh, bh
  cmp   types[bx], 0
  jne   wt_ret
  mov   ah, x_cdb+8
  or    ah, ah
  jz    wt_ret
  xor   al, al
  shl   ax, 1
  jc    wt_ret
  cmp   ax, x_len                   ; 512-byte sectors only
  jne   wt_ret
  cmp   x_done, ax
  jne   wt_ret
  dec   wide_tries
  jnz   wt_try
  mov   wide, WIDE_NO
wt_ret:
  ret
wt_try:
  call  wide_sum
  cmp   cx, 16                      ; too much alike to prove anything: try the next read
  jb    wt_ret
  mov   wide_sum1, ax
  mov   wide_sum2, dx
  push  word ptr x_cdb+8
  push  x_len
  push  x_done
  mov   x_cdb+8, 1
  mov   x_len, 512
  mov   wide, WIDE_TESTING
  call  xexec
  mov   al, x_ha
  or    al, x_tstat
  jnz   wt_bad
  cmp   wide, WIDE_TESTING
  jne   wt_bad
  call  wide_sum
  cmp   ax, wide_sum1
  jne   wt_bad
  cmp   dx, wide_sum2
  jne   wt_bad
  mov   wide, WIDE_YES
  jmp   short wt_done
wt_bad:
  mov   wide, WIDE_NO
  call  xexec                       ; its status goes to the caller if this read fails
wt_done:
  pop   x_done
  pop   x_len
  pop   word ptr x_cdb+8
  ret
wide_test endp

; Checksum the first 512 bytes at x_bufseg:x_bufoff into DX:AX. CX = how many of the 32-bit pieces
; have an upper half unlike the first one's.
wide_sum proc near
  push  bx
  push  si
  push  di
  push  bp
  push  es
  mov   si, x_bufoff
  mov   es, x_bufseg
  xor   ax, ax
  xor   dx, dx
  xor   bp, bp
  mov   di, es:[si+2]
  mov   cx, 128
ws_loop:
  add   ax, es:[si]
  rol   ax, 1
  add   dx, ax
  mov   bx, es:[si+2]
  add   ax, bx
  rol   ax, 1
  add   dx, ax
  cmp   bx, di
  je    ws_same
  inc   bp
ws_same:
  add   si, 4
  loop  ws_loop
  mov   cx, bp
  pop   es
  pop   bp
  pop   di
  pop   si
  pop   bx
  ret
wide_sum endp
endif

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
  mov   tw_ms, 250
  atreg R_BUS
  mov   ah, BUS_REQ
  mov   al, BUS_REQ
  call  twait
  jc    rd_held
  and   al, BUS_PHASE
  cmp   al, PH_MSG_OUT
  jne   rd_held
  mov   msg_byte, 0Ch
  mov   cur_icr, ICR_ATN
  mov   p_drop, 1
  push  cs
  pop   es
  mov   di, offset msg_byte
  mov   cx, 1
  mov   bl, PH_MSG_OUT
  call  pio
  call  wait_free
  jc    rd_held
  call  chip_reset
  pop   bx
  pop   es
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  ret
; The drive holds the bus: it does not know the message. Nothing else would answer until a bus reset.
rd_held:
  call  bus_reset
  jmp   short rd_out
rd_fail:
  call  chip_reset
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

; Wait until (port DX & AH) == AL, for up to tw_ms. Returns AL = last value read, CF on timeout.
; Keeps every register but AX.
twait proc near
  push  bx
  push  cx
  push  si
  push  di
  mov   bx, ax                      ; BH mask, BL want
  mov   cx, 64
tw_fast:
  rddx
  mov   ah, al
  and   al, bh
  cmp   al, bl
  je    tw_hit
  loop  tw_fast
  call  pit_read
  mov   di, ax
  xor   si, si
  mov   cx, tw_ms
tw_slow:
  rddx
  mov   ah, al
  and   al, bh
  cmp   al, bl
  je    tw_hit
  call  pit_read
  push  ax
  xchg  ax, di
  sub   ax, di                      ; elapsed counts since the last read
  add   si, ax
  pop   di
tw_ms_loop:
  cmp   si, TICKS_PER_MS
  jb    tw_slow
  sub   si, TICKS_PER_MS
  loop  tw_ms_loop
  mov   al, ah
  stc
  jmp   short tw_out
tw_hit:
  mov   al, ah
  clc
tw_out:
  pop   di
  pop   si
  pop   cx
  pop   bx
  ret
twait endp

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

; ---------------------------------------------------------------- chip

chip_reset proc near
  mov   al, CSR_RESET
  outr  C400_CTL
  xor   al, al
  wrdx
  outr  R_MODE
  outr  R_ICR
  outr  R_TCR
  outr  R_BUS
  inr   R_RPI
  ret
chip_reset endp

bus_reset proc near
  push  cx
  call  chip_reset
  mov   al, ICR_RST
  outr  R_ICR
  mov   cx, 1
  call  delay_ms                    ; reset hold: 25 us minimum
  xor   al, al
  outr  R_ICR
  inr   R_RPI
  mov   cx, 250                     ; reset to selection: 250 ms
  call  delay_ms
  pop   cx
  ret
bus_reset endp

; Wait up to 250 ms for BSY to drop.
wait_free proc near
  mov   tw_ms, 250
  atreg R_BUS
  mov   ah, BUS_BSY
  xor   al, al
  call  twait
  ret
wait_free endp

; Arbitrate and select x_tgt with ATN. CF on failure.
select proc near
  mov   tw_ms, 250
  atreg R_BUS
  mov   ah, BUS_BSY or BUS_SEL
  xor   al, al
  call  twait
  jc    sel_fail
  mov   al, 1 shl OUR_ID
  outr  R_DATA
  mov   al, MODE_ARB
  outr  R_MODE
  mov   tw_ms, 1
  atreg R_ICR
  mov   ah, ICR_AIP
  mov   al, ICR_AIP
  call  twait
  jc    sel_lost
  rddx                             ; arbitration delay: 2.4 us, at least two bus reads
  rddx
  rddx
  test  al, ICR_LA
  jnz   sel_lost
  mov   al, ICR_SEL
  wrdx
  rddx
  rddx
  mov   cl, x_tgt
  mov   al, 1
  shl   al, cl
  or    al, 1 shl OUR_ID
  outr  R_DATA
  mov   al, ICR_DATA or ICR_ATN or ICR_BSY or ICR_SEL
  outr  R_ICR
  xor   al, al
  outr  R_MODE
  inr   R_ICR
  inr   R_ICR
  mov   al, ICR_DATA or ICR_ATN or ICR_SEL
  outr  R_ICR
  mov   tw_ms, 250
  atreg R_BUS
  mov   ah, BUS_BSY
  mov   al, BUS_BSY
  call  twait
  jc    sel_timeout
  mov   al, ICR_ATN                 ; release SEL and the data bus; ATN asks for MESSAGE OUT
  outr  R_ICR
  clc
  ret
sel_timeout:
  xor   al, al
  outr  R_ICR
  stc
  ret
sel_lost:
  xor   al, al
  outr  R_MODE
sel_fail:
  stc
  ret
select endp

; PIO through the 53C80 for as long as the target stays in phase BL.
; ES:DI buffer, CX bytes, cur_icr = ATN or 0, p_drop = drop ATN before the last byte out.
; Returns AX = bytes moved.
pio proc near
  push  bx
  push  si
  push  bp
  xor   si, si
  mov   al, bl
  shr   al, 1
  shr   al, 1
  outr  R_TCR
  xor   bh, bh                      ; BH = ICR_DATA when sending
  test  bl, BUS_IO
  jnz   pio_dir
  mov   bh, ICR_DATA
  mov   al, cur_icr
  or    al, bh
  outr  R_ICR
pio_dir:
  mov   tw_ms, 2000
pio_loop:
  cmp   si, cx
  jae   pio_done
  atreg R_BUS
  mov   ah, BUS_REQ
  mov   al, BUS_REQ
  call  twait
  jc    pio_done
  and   al, BUS_PHASE
  cmp   al, bl
  jne   pio_done
  cmp   p_drop, 0
  je    pio_keep
  mov   ax, si
  inc   ax
  cmp   ax, cx
  jne   pio_keep
  mov   cur_icr, 0
pio_keep:
  or    bh, bh
  jz    pio_in
  mov   al, es:[di]
  outr  R_DATA
  jmp   short pio_ack
pio_in:
  inr   R_DATA
  mov   es:[di], al
pio_ack:
  mov   al, cur_icr
  or    al, bh
  or    al, ICR_ACK
  outr  R_ICR
  inc   si
  inc   di
  atreg R_BUS
  mov   ah, BUS_REQ
  xor   al, al
  call  twait
  jc    pio_done
  mov   al, cur_icr
  or    al, bh
  outr  R_ICR
  jmp   short pio_loop
pio_done:
  or    bh, bh
  jz    pio_out
  mov   al, cur_icr
  outr  R_ICR
pio_out:
  mov   ax, si
  pop   bp
  pop   si
  pop   bx
  ret
pio endp

; Some 86Box versions report the 53C80 as handed back throughout a block transfer, so that
; flag alone does not say the target stopped. CF clear = the target still drives the phase
; set in R_TCR. Called only with the flag set, when the 53C80 registers may be read.
still_data proc near
  push  ax
  inr   R_TCR
  and   al, 7
  shl   al, 1
  shl   al, 1
  or    al, 40h                     ; BSY
  mov   bl, al
  inr   R_BUS
  and   al, BUS_PHASE or 40h
  cmp   al, bl
  je    sd_out
  stc
sd_out:
  pop   ax
  atreg C400_CTL
  ret
still_data endp

; Wait for the host buffer: CF clear when a block is ready, set when the block transfer
; stopped (the target left the data phase) or 2 s ran out.
block_ready proc near
  push  bx
  push  cx
  push  si
  push  di
  atreg C400_CTL
  mov   cx, 64
br_fast:
  rddx
  test  al, CSR_HOST_BUF_NOT_RDY
  jz    br_yes
  test  al, CSR_53C80_REG
  jz    br_fnext
  call  still_data
  jc    br_no
br_fnext:
  loop  br_fast
  call  pit_read
  mov   di, ax
  xor   si, si
  mov   cx, 2000
br_slow:
  atreg C400_CTL
  rddx
  test  al, CSR_HOST_BUF_NOT_RDY
  jz    br_yes
  test  al, CSR_53C80_REG
  jz    br_snext
  call  still_data
  jc    br_no
br_snext:
  call  pit_read
  push  ax
  xchg  ax, di
  sub   ax, di
  add   si, ax
  pop   di
br_count:
  cmp   si, TICKS_PER_MS
  jb    br_slow
  sub   si, TICKS_PER_MS
  loop  br_count
br_no:
  stc
  jmp   short br_out
br_yes:
  clc
br_out:
  pop   di
  pop   si
  pop   cx
  pop   bx
  ret
block_ready endp

; Block-mode read of CX whole 128-byte blocks to ES:DI. Returns AX = bytes received
; (a block the target leaves part-way never reached the host and is not counted).
blocks_in proc near
  push  bx
  push  cx
  push  di
  mov   bx, cx                      ; BX blocks wanted
  mov   al, PH_DATA_IN shr 2
  outr  R_TCR
  xor   al, al
  outr  R_ICR
  mov   al, CSR_TRANS_DIR
  outr  C400_CTL
  inr   R_RPI
  mov   al, MODE_DMA or MODE_EOP_INT
  outr  R_MODE
  mov   al, 1
  outr  R_RPI                       ; start DMA initiator receive
  mov   al, bl
  outr  C400_BLK
  xor   bp, bp                      ; BP blocks received
  cld
bi_loop:
  cmp   bp, bx
  jae   bi_end
  call  block_ready
  jc    bi_end
  atreg C400_BUF
  mov   cx, 64
ifdef MEMIO
  cmp   wide, WIDE_YES
  push  ds
  push  si
  mov   si, dx
  mov   ds, base
  jne   bi_word
  mov   cx, 32
  db    66h                         ; rep movsd
bi_word:
  rep   movsw
  pop   si
  pop   ds
else
  cmp   wide, WIDE_TESTING
  jb    bi_word
  mov   cx, 32
  db    66h, 0F3h, 6Dh              ; rep insd
  jmp   short bi_got
bi_word:
  in    ax, dx
  stosw
  loop  bi_word
bi_got:
endif
  inc   bp
  jmp   short bi_loop
bi_end:
  cmp   bp, bx
  jae   bi_whole
  mov   al, CSR_RESET
  outr  C400_CTL
  xor   al, al
  wrdx
bi_whole:
  mov   tw_ms, 10
  atreg C400_CTL
  mov   ah, CSR_53C80_REG
  mov   al, CSR_53C80_REG
  call  twait
ifndef MEMIO
  jnc   bi_ended
  cmp   wide, WIDE_TESTING
  jne   bi_ended
  ; The card gave fewer bytes than were read: take the rest, or the target never finishes.
  mov   wide, WIDE_NO
bi_drain:
  call  block_ready
  jc    bi_drained
  atreg C400_BUF
  mov   cx, 64
bi_drop:
  in    ax, dx
  loop  bi_drop
  dec   bx
  jnz   bi_drain
bi_drained:
  mov   tw_ms, 10
  atreg C400_CTL
  mov   ah, CSR_53C80_REG
  mov   al, CSR_53C80_REG
  call  twait
bi_ended:
endif
  xor   al, al
  outr  R_MODE
  inr   R_RPI
  mov   ax, bp
  mov   cl, 7
  shl   ax, cl
  pop   di
  pop   cx
  pop   bx
  ret
blocks_in endp

; Block-mode write of CX whole 128-byte blocks from ES:DI. Returns AX = bytes sent.
blocks_out proc near
  push  bx
  push  cx
  push  di
  mov   bx, cx
  mov   al, PH_DATA_OUT shr 2
  outr  R_TCR
  xor   al, al
  outr  C400_CTL
  inr   R_RPI
  mov   al, MODE_DMA or MODE_EOP_INT
  outr  R_MODE
  mov   al, ICR_DATA
  outr  R_ICR
  mov   al, 1
  outr  R_BAS                       ; start DMA send
  mov   al, bl
  outr  C400_BLK
  xor   bp, bp
bo_loop:
  cmp   bp, bx
  jae   bo_end
  call  block_ready
  jc    bo_end
  atreg C400_BUF
  mov   cx, 64
ifdef MEMIO
  mov   ax, base
  cmp   wide, WIDE_YES
  push  ds
  push  es
  push  si
  mov   si, di
  mov   di, dx
  push  es
  pop   ds
  mov   es, ax
  cld                               ; and the push, pop and mov above keep the comparison
  jne   bo_word
  mov   cx, 32
  db    66h                         ; rep movsd
bo_word:
  rep   movsw
  mov   di, si
  pop   si
  pop   es
  pop   ds
else
  cmp   wide, WIDE_YES
  jne   bo_word
  push  ds
  push  si
  push  es
  pop   ds
  mov   si, di
  mov   cx, 32
  cld
  db    66h, 0F3h, 6Fh              ; rep outsd
  mov   di, si
  pop   si
  pop   ds
  jmp   short bo_put
bo_word:
  mov   ax, es:[di]
  out   dx, ax
  add   di, 2
  loop  bo_word
bo_put:
endif
  inc   bp
  jmp   short bo_loop
bo_end:
  ; The chip holds up to two blocks taken but not sent; only the 53C80 handed back with
  ; the count at 0 says they all went out.
  mov   tw_ms, 2000
  atreg C400_CTL
  mov   ah, CSR_53C80_REG
  mov   al, CSR_53C80_REG
  call  twait
  jc    bo_short
  inr   C400_BLK
  or    al, al
  jz    bo_all
bo_short:
  mov   al, CSR_RESET
  outr  C400_CTL
  xor   al, al
  wrdx
  sub   bp, 2
  jnc   bo_all
  xor   bp, bp
bo_all:
  xor   al, al
  outr  R_MODE
  outr  R_ICR
  inr   R_RPI
  mov   ax, bp
  mov   cl, 7
  shl   ax, cl
  pop   di
  pop   cx
  pop   bx
  ret
blocks_out endp

; Block mode allowed for the current command in direction AL (1 in, 2 out)? CF clear = yes.
block_ok proc near
  push  cx
  push  bx
  push  ax
  mov   bl, x_tgt
  mov   cl, 3
  shl   bl, cl
  add   bl, x_lun
  xor   bh, bh
  mov   ah, types[bx]
  pop   bx                          ; BL = direction
  mov   al, x_cdb
  cmp   ah, 3
  jne   bk_disk
  cmp   bl, 1
  jne   bk_dp_out
  cmp   al, 08h
  jne   bk_no
  test  x_cdb+5, 20h
  jz    bk_no
  jmp   short bk_yes
bk_dp_out:
  cmp   al, 0Ah
  je    bk_yes
  jmp   short bk_no
bk_disk:
  cmp   ah, 0
  je    bk_type_ok
  cmp   ah, 4
  je    bk_type_ok
  cmp   ah, 5
  je    bk_type_ok
  cmp   ah, 7
  jne   bk_no
bk_type_ok:
  cmp   bl, 1
  jne   bk_disk_out
  cmp   al, 08h
  je    bk_yes
  cmp   al, 28h
  je    bk_yes
  cmp   al, 0A8h
  je    bk_yes
  cmp   al, 0BEh
  je    bk_yes
  cmp   al, 0B9h
  je    bk_yes
  jmp   short bk_no
bk_disk_out:
  cmp   al, 0Ah
  je    bk_yes
  cmp   al, 2Ah
  je    bk_yes
  cmp   al, 0AAh
  je    bk_yes
  cmp   al, 2Eh
  je    bk_yes
bk_no:
  stc
  pop   bx
  pop   cx
  ret
bk_yes:
  clc
  pop   bx
  pop   cx
  ret
block_ok endp

; ---------------------------------------------------------------- one command

; Next byte of a message, phase in BL, to msg_byte. ZF set when it came.
msg_more proc near
  push  cs
  pop   es
  mov   di, offset msg_byte
  mov   cx, 1
  call  pio
  cmp   ax, 1
  ret
msg_more endp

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

; Run the command in x_*: select, then every phase until COMMAND COMPLETE.
xexec proc near
  push  bp
  mov   x_done, 0
  mov   x_saved, 0
  mov   x_tstat, 0FFh
  mov   x_ha, HA_OK
  mov   x_overrun, 0
  mov   msg_reply, 0
  ; normalise the buffer so ES:DI+done never wraps
  mov   ax, x_bufoff
  mov   cl, 4
  shr   ax, cl
  add   x_bufseg, ax
  and   x_bufoff, 0Fh
  call  select
  jnc   xe_selected
  call  chip_reset
  mov   x_ha, HA_SEL_TIMEOUT
  pop   bp
  ret
xe_selected:
  mov   atn_ident, 1
xe_phase:
  mov   tw_ms, 2000
  atreg R_BUS
  mov   ah, BUS_REQ or BUS_BSY
  mov   al, BUS_REQ or BUS_BSY
  call  twait
  jnc   xe_have_phase
  inr   R_BUS
  test  al, BUS_BSY
  jz    xe_bus_free
  call  bus_reset
  mov   x_ha, HA_TIMEOUT
  jmp   xe_out
xe_bus_free:
  call  chip_reset
  mov   x_ha, HA_BUS_FREE
  jmp   xe_out
xe_have_phase:
  and   al, BUS_PHASE
  mov   bl, al
  cmp   bl, PH_MSG_OUT
  jne   xe_not_msgout
  ; ---- MESSAGE OUT: IDENTIFY first (no disconnect), else the reply owed, else NO-OP
  mov   al, x_lun
  or    al, 80h
  cmp   atn_ident, 0
  jne   xe_mo_send
  mov   al, msg_reply
  or    al, al
  jnz   xe_mo_send
  mov   al, 08h
xe_mo_send:
  mov   msg_byte, al
  mov   cur_icr, ICR_ATN
  mov   p_drop, 1
  push  cs
  pop   es
  mov   di, offset msg_byte
  mov   cx, 1
  call  pio
  mov   atn_ident, 0
  mov   msg_reply, 0
  jmp   xe_phase
xe_not_msgout:
  mov   p_drop, 0
  mov   cur_icr, 0
  cmp   atn_ident, 0
  je    xe_noatn
  mov   cur_icr, ICR_ATN
xe_noatn:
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
  call  pio
  jmp   xe_phase
xe_not_cmd:
  cmp   bl, PH_STATUS
  jne   xe_not_status
  push  cs
  pop   es
  mov   di, offset x_tstat
  mov   cx, 1
  call  pio
  jmp   xe_phase
xe_not_status:
  cmp   bl, PH_MSG_IN
  jne   xe_not_msgin
  call  msg_more
  je    xe_mi_got
  jmp   xe_phase
xe_mi_got:
  mov   al, msg_byte
  cmp   al, 00h                     ; COMMAND COMPLETE: the target frees the bus next
  jne   xe_mi_2
  xor   al, al
  outr  R_TCR
  call  wait_free
  call  chip_reset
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
  jne   xe_mi_reject
  xor   al, al
  outr  R_TCR
  call  wait_free
  call  chip_reset
  mov   x_ha, HA_BUS_FREE
  jmp   xe_out
xe_mi_reject:
  cmp   al, 01h                     ; extended: its length and bytes belong to it
  jne   xe_mi_answer
  call  msg_more
  jne   xe_mi_answer
  mov   al, msg_byte
  mov   msg_left, al
xe_mi_ext:
  cmp   msg_left, 0
  je    xe_mi_answer
  dec   msg_left
  jnz   xe_mi_next
  mov   cur_icr, ICR_ATN            ; before the last byte's ACK, or the target takes it as accepted
xe_mi_next:
  call  msg_more
  je    xe_mi_ext
xe_mi_answer:
  mov   msg_reply, 07h              ; MESSAGE REJECT at the MESSAGE OUT that ATN brings
  mov   al, ICR_ATN
  outr  R_ICR
  jmp   xe_phase
xe_not_msgin:
  cmp   bl, PH_DATA_IN
  je    xe_data
  cmp   bl, PH_DATA_OUT
  je    xe_data
  call  bus_reset                   ; reserved phase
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
  push  ax                          ; whole blocks: remaining / 128, at most 128
  mov   ax, cx
  mov   cl, 7
  shr   ax, cl
  mov   cx, ax
  pop   ax
  cmp   cx, 128
  jbe   xe_d_blocks
  mov   cx, 128
xe_d_blocks:
  jcxz  xe_d_pio
  push  ax
  call  block_ok
  pop   ax
  jc    xe_d_pio
  cmp   al, 1
  jne   xe_d_bout
  call  blocks_in
  add   x_done, ax
  jmp   xe_phase
xe_d_bout:
  call  blocks_out
  add   x_done, ax
  ; bytes left after the blocks go by PIO: the 53C400 must leave block mode first, or
  ; it keeps feeding the 53C80 from its buffer
  mov   ax, x_done
  ; More whole blocks follow in block mode, and some 86Box versions reset the bus too
  add   ax, 128
  jc    xe_d_bdone
  cmp   ax, x_len
  jbe   xe_d_bdone
  sub   ax, 128
  cmp   ax, x_len
  jae   xe_d_bdone
  mov   al, CSR_RESET
  outr  C400_CTL
  xor   al, al
  wrdx
xe_d_bdone:
  jmp   xe_phase
xe_d_pio:
  mov   cx, x_len
  sub   cx, x_done
  call  pio
  add   x_done, ax
  jmp   xe_phase
xe_d_junk:
  ; more than asked for, or the wrong way
  cmp   bl, PH_DATA_OUT
  jne   xe_d_in
  call  bus_reset                   ; bytes made up here would end on the target's medium
  mov   x_ha, HA_OVERRUN
  jmp   xe_out
xe_d_in:
  ; keep the bus moving and say so
  push  cs
  pop   es
  mov   di, offset junk
  mov   cx, 128
  call  pio
  mov   x_overrun, 1
  mov   x_ha, HA_OVERRUN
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
xexec endp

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

ifdef MEMIO
SWITCH          equ 'S'
msg_hello       db 'N53CASPI 4: DOS ASPI for Rancho RT1000B, Longshine LCS-6821N, Corel LS2000', 13, 10, '  $'
msg_found       db 'h', 13, 10, '$'
msg_absent      db 'no card found, not active. Its address can be given: /S:D800', 13, 10, '$'
name_rancho     db 'Rancho RT1000B at $'
name_long       db 'Longshine LCS-6821N at $'
name_corel      db 'Corel LS2000 at $'
name_none       db '53C400 card, make not known, at $'
places          dw 0D800h, 0C800h, 0CC00h, 0D000h, 0D400h, 0DC00h, 0E000h, 0E400h, 0
else
SWITCH          equ 'P'
msg_hello       db 'T130ASPI 6: DOS ASPI for the Trantor T130B at $'
msg_found       db 'h', 13, 10, '$'
msg_absent      db 'h - no 53C400 there, not active', 13, 10, '$'
endif
hex_digits      db '0123456789ABCDEF'
ifdef MEMIO
hex_out         db '0000$'
else
hex_out         db '000$'
endif

init proc near
  ; command line: "/P:hhh" sets the port, "/S:hhhh" the segment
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
  cmp   al, SWITCH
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
  or    bx, bx
  jz    in_scanned
  mov   cs:base, bx
in_scanned:
  push  cs
  pop   ds
ifdef MEMIO
  mov   dx, offset msg_hello
  mov   ah, 9
  int   21h
  pop   bx
  pop   es
  push  bx
  push  es
  mov   ax, base
  or    ax, ax
  jz    in_search
  call  is_card
  jnc   in_there
  jmp   short in_none
in_search:
  mov   si, offset places
in_place:
  lodsw
  or    ax, ax
  jz    in_none
  mov   base, ax
  call  is_card
  jc    in_place
in_there:
  call  name_card
  mov   ah, 9
  int   21h
  mov   ax, base                    ; its segment, whose last digit is 0 for every setting
  mov   bx, offset hex_digits
  mov   di, offset hex_out
  mov   cx, 4
in_hexout:
  rol   ax, 1
  rol   ax, 1
  rol   ax, 1
  rol   ax, 1
  push  ax
  and   al, 0Fh
  xlat
  mov   [di], al
  inc   di
  pop   ax
  loop  in_hexout
  mov   dx, offset hex_out
  mov   ah, 9
  int   21h
  pop   es
  pop   bx
  jmp   short in_ready
in_none:
  pop   es
  pop   bx
  jmp   in_absent
in_ready:
else
  ; print the port
  mov   dx, offset msg_hello
  mov   ah, 9
  int   21h
  mov   ax, base
  mov   bx, offset hex_digits
  mov   di, offset hex_out
  mov   dx, ax
  mov   al, dh
  and   al, 0Fh
  xlat
  mov   [di], al
  mov   al, dl
  mov   cl, 4
  shr   al, cl
  xlat
  mov   [di+1], al
  mov   al, dl
  and   al, 0Fh
  xlat
  mov   [di+2], al
  mov   dx, offset hex_out
  mov   ah, 9
  int   21h
  pop   bx
  pop   es
  ; Is a 53C400 there: after a reset its 53C80 is usable, and the mode register reads back.
  mov   al, CSR_RESET
  outr  C400_CTL
  xor   al, al
  wrdx
  inr   C400_CTL
  test  al, CSR_53C80_REG
  jz    in_absent
  mov   al, MODE_EOP_INT
  outr  R_MODE
  rddx
  cmp   al, MODE_EOP_INT
  jne   in_absent
  xor   al, al
  wrdx
  rddx
  or    al, al
  jnz   in_absent
endif
  ; no bus reset: targets keep their state (a DaynaPORT the BlueSCSI has enabled)
  call  chip_reset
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
ifdef MEMIO
  mov   wide, WIDE_YES              ; every address of the window is the buffer
else
  mov   wide, WIDE_UNTESTED
endif
in_cpu:
  popf
  push  es
  push  bx
ifndef MEMIO
  call  find_bios
  jc    in_no13
endif
  mov   ax, 3513h
  int   21h
  mov   word ptr old13, bx
  mov   word ptr old13+2, es
  mov   dx, offset int13
  mov   ax, 2513h
  int   21h
in_no13:
  mov   ax, 352Fh
  int   21h
  mov   word ptr old2f, bx
  mov   word ptr old2f+2, es
  mov   dx, offset int2f
  mov   ax, 252Fh
  int   21h
  pop   bx
  pop   es
  mov   dx, offset msg_found
  mov   ah, 9
  int   21h
  mov   word ptr es:[bx+0Eh], offset end_resident
  mov   word ptr es:[bx+10h], cs
  ret
in_absent:
  mov   dx, offset msg_absent
  mov   ah, 9
  int   21h
  ; Character devices cannot be dropped at init on every DOS: rename ours so a program
  ; opening SCSIMGR$ finds another manager, or none.
  mov   byte ptr hdr+10, '_'
  mov   word ptr es:[bx+0Eh], offset end_resident
  mov   word ptr es:[bx+10h], cs
  ret
init endp

ifdef MEMIO
; Is our chip in the window at base? CF clear = yes. Memory that is not ours must come out unchanged,
; so nothing is written before the chip's idle state has been read, and RAM gets its bytes back.
is_card proc near
  push  ds
  push  bx
  mov   ds, base
  mov   al, ds:[C400_CTL]
  cmp   al, 0FFh
  je    ic_no
  test  al, CSR_53C80_REG
  jz    ic_no
  cmp   byte ptr ds:[R_ICR], 0
  jne   ic_no
  mov   bh, ds:[R_MODE]             ; the Rancho's BIOS leaves parity checking on (20h)
  test  bh, MODE_ARB or MODE_DMA
  jnz   ic_no
  mov   al, bh
  xor   al, MODE_EOP_INT            ; the mode register keeps what is written
  mov   ds:[R_MODE], al
  cmp   ds:[R_MODE], al
  mov   ds:[R_MODE], bh
  jne   ic_no
  cmp   ds:[R_MODE], bh
  jne   ic_no
  mov   ah, ds:[R_DATA]             ; data out is not driven, so it does not read back; RAM does
  mov   al, ah
  xor   al, 55h
  mov   ds:[R_DATA], al
  mov   bl, ds:[R_DATA]
  mov   ds:[R_DATA], ah
  cmp   bl, al
  je    ic_no
  clc
  jmp   short ic_out
ic_no:
  stc
ic_out:
  pop   bx
  pop   ds
  ret
is_card endp

; DX = the name for the BIOS in the window.
name_card proc near
  push  ds
  mov   ds, base
  mov   dx, offset name_none
  cmp   word ptr ds:[0], 0AA55h
  jne   nc_out
  mov   dx, offset name_rancho
  cmp   word ptr ds:[5], 'TR'       ; RTBios
  je    nc_out
  mov   dx, offset name_long
  cmp   word ptr ds:[10h], 'CL'     ; LCS6821
  je    nc_out
  mov   dx, offset name_corel
  cmp   word ptr ds:[0BA7h], 'SL'   ; LS2000
  je    nc_out
  mov   dx, offset name_none
nc_out:
  pop   ds
  ret
name_card endp
endif

ifndef MEMIO
; CF clear when a Trantor BIOS is in memory. Without one no INT 13h call uses the card, and a packet
; driver is not refused while another disk works.
find_bios proc near
  push  es
  mov   dx, 0C000h
fb_rom:
  mov   es, dx
  cmp   word ptr es:[0], 0AA55h
  jne   fb_next
  xor   di, di
  mov   cx, 0FDh                    ; the copyright line is in the first 256 bytes
fb_look:
  cmp   word ptr es:[di], 'rT'
  jne   fb_step
  cmp   word ptr es:[di+2], 'na'
  je    fb_out                      ; CF clear
fb_step:
  inc   di
  loop  fb_look
fb_next:
  add   dx, 80h                     ; BIOSes start at every 2 KB
  cmp   dx, 0F000h
  jb    fb_rom
  stc
fb_out:
  pop   es
  ret
find_bios endp
endif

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
