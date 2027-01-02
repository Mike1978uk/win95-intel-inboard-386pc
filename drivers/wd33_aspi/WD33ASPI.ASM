; WD33ASPI.SYS - DOS ASPI driver for SCSI cards with the Western Digital WD33C93 chip:
; Western Digital WDATXT-FASST, CE-Infosys 3Plus SCSI, Maynard 16-bit SCSI Adapter.
;
;   DEVICE=C:\WD33ASPI.SYS [/A:340] [/D:5] [/P] [/N]
;     /A: port of the card, when it is not found
;     /D: DMA channel for the Maynard card, 5 to 7; without it the CPU moves the bytes
;     /P  the CPU moves the bytes on the WDATXT-FASST and the 3Plus too, whatever the jumpers say
;     /N  never raise ATN at selection
;
; Answers DOS ASPI calls (SCSIMGR$), for CD-ROM drives, network adapters and other
; devices the card's BIOS does not handle. Commands run to the end before the call
; returns: the caller may be inside the timer interrupt.
;
; The chip runs a whole command by itself (Select-With-ATN-And-Transfer) and stops with a
; status code when it needs help. The three cards differ in how the bytes reach memory:
;   WDATXT    by the jumpers: DMA, each byte by the CPU, or blocks by the CPU without waiting
;   3Plus     through 64 KB of memory on the card; the chip is out of reach meanwhile
;   Maynard   each byte by the CPU, or 16-bit DMA
;
; Selection does not allow the target to disconnect and no interrupt handler is used. The
; card's own BIOS shares the chip: the registers it sets once are put back after a command.
;
; 8086 instructions, but for the 16-bit cards, which need a 286.
; Build: build.ps1 (Open Watcom wasm + wlink).

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:nothing

; ---------------------------------------------------------------- constants

K_WDATXT        equ 0
K_CEI           equ 1
K_MAYNARD       equ 2

R_CONTROL       equ 01h     ; chip registers
R_TIMEOUT       equ 02h
R_CDB           equ 03h
R_LUN           equ 0Fh     ; holds the SCSI status after a command
R_PHASE         equ 10h
R_SYNC          equ 11h     ; bits 4-6: shortest time per byte, also without an offset
R_COUNT         equ 12h     ; three bytes, high first
R_DEST          equ 15h
R_SOURCE        equ 16h
R_STATUS        equ 17h
R_COMMAND       equ 18h
R_DATA          equ 19h

A_INT           equ 80h     ; auxiliary status
A_BSY           equ 20h
A_CIP           equ 10h
A_DBR           equ 01h

CT_POLLED       equ 08h     ; control register: one interrupt at the end, not two
CT_DMA          equ 88h
CT_BUFFER       equ 48h

C_RESET         equ 00h     ; chip commands
C_ABORT         equ 01h
C_ATN           equ 02h
C_NEG_ACK       equ 03h
C_SEL_ATN       equ 06h
C_SEL_XFER      equ 08h
C_XFER          equ 20h
C_ONE           equ 80h     ; with C_XFER: one byte

J_DMA           equ 01h     ; WDATXT jumpers, closed = 1 here
J_BLIND         equ 02h
J_DMA3          equ 04h

CEI_IDLE        equ 000Ah   ; memory pointer at the even byte, interrupt on
CEI_RUN         equ 021Ah   ; the chip has the memory

M_CPU           equ 0       ; how the current bytes move
M_DMA8          equ 1
M_BUFFER        equ 2
M_DMA16         equ 3

G_FRESH         equ 0       ; how a data phase starts: with the whole command
G_RESUME        equ 45h     ; go on with a command the chip stopped
G_INFO          equ 1       ; only this phase

DMA_MIN         equ 256     ; shorter moves do not repay setting up a DMA channel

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

; What the chip said, for WD33TEST, which reads it here at offset 12h.
diag            db 'WD33', 2        ; mark, layout
fail_stat       db 0                ; last command that failed: why the chip stopped (register 17h)
fail_phase      db 0                ;   and how far it was (register 10h)
saved_stat      db 0                ; the same for the last command that was rescued
saved_phase     db 0
saved_count     db 0
no_atn          db 0                ; bit per target that is selected without ATN

; ---------------------------------------------------------------- resident data

rq_ptr          dd 0
base            dw 0
ctlport         dw 0                ; the card's own register
kind            db 0
jumpers         db 0
dma16           db 0                ; Maynard: channel 5 to 7, 0 = none
word_in         db 0                ; data and the next status in one 16-bit read
cpu186          db 0
pic             dw 20h              ; 3Plus: interrupt controller and bit of the card's line
pic_bit         db 0
pic_was         db 0
bios_seg        dw 0                ; 3Plus: data of the card's BIOS, 0 = no BIOS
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
x_reset         db 0                ; send BUS DEVICE RESET instead of a command
; results
x_done          dw 0
x_saved         dw 0
x_tstat         db 0
x_ha            db 0
x_overrun       db 0

; the bytes on the move
c_mode          db 0
c_dir           db 0
c_junk          db 0                ; they are thrown away
c_len           dw 0                ; 0 = none
c_left          dw 0                ; not yet moved by the CPU
c_off           dw 0
c_seg           dw 0

keep_regs       db 4 dup(0)         ; the BIOS's control, timeout, source ID and transfer time
taken           db 0                ; the 3Plus's interrupt line is masked
was_reset       db 0                ; the chip no longer holds the BIOS's registers
have_stat       db 0
have_msg        db 0                ; COMMAND COMPLETE seen
ext_left        db 0                ; bytes of an extended message still to come, 0FFh = its length
msg_reply       db 0                ; message owed at the next MESSAGE OUT, 0 = none
sent_ident      db 0
sent_cdb        db 0                ; 1 sent, 2 left to the chip to send
x_retry         db 0                ; the drive never had the whole command, so it may be sent again
stat_now        db 0
force_cpu       db 0
x_fast          db 0                ; this command may move blocks without waiting
slow_ids        db 0                ; bit per target that paused inside a block
again_left      db 0                ; runs left for a disk read that loses bytes
ifdef LOSE
lose_cnt        db 0
lose_now        db 0
endif
patience        dw 0                ; seconds without progress before giving up
tw_ms           dw 0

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
  call  sst_check
  les   bx, rq_ptr
  push  es
  push  bx
  les   di, es:[bx+0Eh]
  mov   word ptr es:[di], offset aspi_entry
  mov   word ptr es:[di+2], cs
  pop   bx
  pop   es
  mov   word ptr es:[bx+12h], 4
  cmp   shut, 0
  je    int_done
  mov   word ptr es:[bx+3], 810Ch   ; general failure; who ignores it gets errors from the entry point
  jmp   short int_ret
int_done:
  les   bx, rq_ptr
  mov   word ptr es:[bx+3], 0100h   ; done, no error
int_ret:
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

; SSTBIO.SYS loaded after us has the WDATXT-FASST: say so once and answer nothing but errors.
; The chain is walked again only when a driver has been added to it.
sst_check proc near
  cmp   kind, K_WDATXT
  jne   sk_ret
  les   bx, nul_dev
  mov   ax, es
  or    ax, bx
  jz    sk_ret
  mov   ax, es:[bx]
  mov   dx, es:[bx+2]
  cmp   ax, word ptr newest
  jne   sk_walk
  cmp   dx, word ptr newest+2
  je    sk_ret
sk_walk:
  mov   word ptr newest, ax
  mov   word ptr newest+2, dx
  call  sst_chain
  jnc   sk_ret
  cmp   shut, 0
  jne   sk_ret
  mov   shut, 1
  cld
  mov   si, offset msg_sst
sk_say:
  lodsb
  cmp   al, '$'
  je    sk_ret
  int   29h
  jmp   sk_say
sk_ret:
  ret
sst_check endp

newest          dd 0                ; the device next to it when the chain was last walked
shut            db 0                ; 1 = SSTBIO.SYS has the card

; CF when SSTBIO.SYS is in DOS's chain of device drivers. Newer drivers stand nearer its start.
sst_chain proc near
  push  es
  les   bx, nul_dev
  mov   ax, es
  or    ax, bx
  jz    sc_no
  mov   dx, 100
sc_next:
  les   bx, es:[bx]
  cmp   bx, 0FFFFh
  je    sc_no
  lea   di, [bx+0Ah]
  mov   si, offset sst_name
  mov   cx, 4
  cld
  repe  cmpsw
  je    sc_yes
  dec   dx
  jnz   sc_next
sc_no:
  pop   es
  clc
  ret
sc_yes:
  pop   es
  stc
  ret
sst_chain endp

nul_dev         dd 0                ; DOS's first device, 0 = not found
sst_name        db 'SSTSSTBI'
msg_sst         db '  SSTBIO.SYS is loaded and drives the same card: WD33ASPI not active.', 13, 10
                db '  Use one of the two: take the other out of CONFIG.SYS.', 13, 10, 7, '$'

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
  call  sst_check
  les   bx, [bp+6]
  mov   al, busy
  or    al, shut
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

id_mgr          db 'WD33ASPI        '
id_ha           db 'WD33C93 card    '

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
  mov   x_lun, 0
  mov   x_len, 0
  mov   x_reset, 1
  call  xrun
  mov   x_reset, 0
  pop   bx
  pop   es
  cmp   x_ha, HA_OK
  jne   rd_bad
  mov   byte ptr es:[bx+SRB_STATUS], SS_COMP
  ret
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

; Register AL = AH. Keeps every register but flags.
wr_reg proc near
  push  dx
  mov   dx, base
  out   dx, al
  inc   dx
  xchg  al, ah
  out   dx, al
  xchg  al, ah
  pop   dx
  ret
wr_reg endp

; AL = register AL.
rd_reg proc near
  push  dx
  mov   dx, base
  out   dx, al
  inc   dx
  in    al, dx
  pop   dx
  ret
rd_reg endp

; AL = auxiliary status.
rd_asr proc near
  push  dx
  mov   dx, base
  in    al, dx
  pop   dx
  ret
rd_asr endp

; Chip command AL. The chip ignores a command that comes within 7 us of a status read.
issue proc near
  push  ax
  push  cx
  mov   cx, 8
is_wait:
  in    al, 61h
  loop  is_wait
  mov   cx, 1000
is_cip:
  call  rd_asr
  test  al, A_CIP
  loopnz is_cip
  pop   cx
  pop   ax
  mov   ah, al
  mov   al, R_COMMAND
  call  wr_reg
  mov   al, R_DATA                  ; the address for the bytes that follow
  push  dx
  mov   dx, base
  out   dx, al
  pop   dx
  ret
issue endp

; The card's own register = AX (the 3Plus takes 16 bits, the others AL).
ctl proc near
  push  dx
  mov   dx, ctlport
  cmp   kind, K_CEI
  je    ct_word
  out   dx, al
  pop   dx
  ret
ct_word:
  out   dx, ax
  pop   dx
  ret
ctl endp

; Wait up to tw_ms for (auxiliary status & AH) != 0. AL = status, CF on timeout.
asr_wait proc near
  push  cx
  mov   cx, 200
aw_fast:
  call  rd_asr
  test  al, ah
  jnz   aw_hit
  loop  aw_fast
  mov   cx, tw_ms
aw_slow:
  push  cx
  mov   cx, 1
  call  delay_ms
  pop   cx
  call  rd_asr
  test  al, ah
  jnz   aw_hit
  loop  aw_slow
  stc
  pop   cx
  ret
aw_hit:
  clc
  pop   cx
  ret
asr_wait endp

; Take the chip over: nothing running, no status left unread. CF when it stays busy.
; Then the registers the BIOS set once are saved and ours go in.
chip_take proc near
  cmp   kind, K_CEI
  jne   tk_lines
  cmp   taken, 0
  jne   tk_masked
  mov   dx, pic                     ; the BIOS's handler must not fetch our status codes
  inc   dx
  pushf
  cli
  in    al, dx
  mov   pic_was, al
  or    al, pic_bit
  out   dx, al
  popf
tk_masked:
  mov   ax, CEI_IDLE
  call  ctl
tk_lines:
  mov   taken, 1
  mov   cx, 250
tk_loop:
  call  rd_asr
  test  al, A_INT
  jz    tk_noint
  mov   al, R_STATUS
  call  rd_reg
  jmp   short tk_next
tk_noint:
  test  al, A_BSY or A_CIP
  jz    tk_free
tk_next:
  push  cx
  mov   cx, 1
  call  delay_ms
  pop   cx
  loop  tk_loop
  stc
  ret
tk_free:
  cmp   was_reset, 0
  jne   tk_ours
  call  regs_keep
tk_ours:
  mov   ax, (CT_POLLED shl 8) or R_CONTROL
  call  wr_reg
  mov   ax, (1Fh shl 8) or R_TIMEOUT    ; 250 ms at 10 MHz
  call  wr_reg
  mov   ax, R_SOURCE                ; no reselection
  call  wr_reg
  mov   ax, (20h shl 8) or R_SYNC   ; 0.4 us a byte at 10 MHz; a reset leaves 1.6 us
  call  wr_reg
  clc
  ret
chip_take endp

regs_keep proc near
  mov   al, R_CONTROL
  call  rd_reg
  mov   keep_regs, al
  mov   al, R_TIMEOUT
  call  rd_reg
  mov   keep_regs+1, al
  mov   al, R_SOURCE
  call  rd_reg
  mov   keep_regs+2, al
  mov   al, R_SYNC
  call  rd_reg
  mov   keep_regs+3, al
  ret
regs_keep endp

chip_give proc near
  mov   taken, 0
  mov   was_reset, 0
  mov   al, R_CONTROL
  mov   ah, keep_regs
  call  wr_reg
  mov   al, R_TIMEOUT
  mov   ah, keep_regs+1
  call  wr_reg
  mov   al, R_SOURCE
  mov   ah, keep_regs+2
  call  wr_reg
  mov   al, R_SYNC
  mov   ah, keep_regs+3
  call  wr_reg
  cmp   kind, K_CEI
  jne   gv_out
  mov   dx, pic
  inc   dx
  pushf
  cli
  in    al, dx
  mov   ah, pic_bit
  not   ah
  and   al, ah                      ; only our bit goes back to what it was
  mov   ah, pic_was
  and   ah, pic_bit
  or    al, ah
  out   dx, al
  popf
gv_out:
  ret
chip_give endp

; Software reset: our ID on the bus, clock below 10 MHz.
chip_init proc near
  mov   tw_ms, 50
  mov   ah, A_INT
  call  asr_wait
  jc    ci_reset
  mov   al, R_STATUS
  call  rd_reg
ci_reset:
  mov   ax, OUR_ID shl 8
  call  wr_reg
  mov   al, C_RESET
  call  issue
  mov   ah, A_INT
  call  asr_wait
  mov   al, R_STATUS
  call  rd_reg
  ret
chip_init endp

; Reset the bus, and the chip with it, which may be in the middle of a phase.
bus_reset proc near
  mov   was_reset, 1
  call  move_stop
  mov   al, 0A0h                    ; WDATXT: chip and bus
  mov   ah, 0
  cmp   kind, K_WDATXT
  je    br_on
  mov   ax, 0100h
  cmp   kind, K_CEI
  je    br_on
  mov   al, dma16
  call  may_ctl
  or    al, 1
br_on:
  call  ctl
  mov   cx, 1                       ; reset hold: 25 us minimum
  call  delay_ms
  mov   ax, CEI_IDLE
  cmp   kind, K_CEI
  je    br_off
  mov   al, 0
  cmp   kind, K_WDATXT
  je    br_off
  mov   al, dma16
  call  may_ctl
br_off:
  call  ctl
  mov   cx, 250                     ; reset to selection: 250 ms
  call  delay_ms
  jmp   chip_init
bus_reset endp

; Maynard control register for DMA channel AL (0 = none): bits 6-7 hold the channel less 4,
; bits 3-5 stay 0, which connects no interrupt line.
may_ctl proc near
  push  cx
  and   al, 3
  mov   cl, 6
  shl   al, cl
  pop   cx
  ret
may_ctl endp

; ---------------------------------------------------------------- moving the bytes

; Start a data phase of the direction in BL (1 in, 2 out), as BH says (G_*).
move_start proc near
  mov   c_dir, bl
  mov   c_mode, M_CPU
  cmp   c_junk, 0
  je    ms_real
  mov   c_off, offset junk
  mov   c_seg, cs
  mov   cx, 128
  jmp   ms_go
ms_real:
  mov   ax, x_bufseg
  mov   c_seg, ax
  mov   ax, x_bufoff
  add   ax, x_done
  mov   c_off, ax
  mov   cx, x_len
  sub   cx, x_done
  jz    ms_go
  cmp   kind, K_CEI
  jne   ms_not_cei
  cmp   force_cpu, 0
  jne   ms_go
  mov   c_mode, M_BUFFER
  jmp   short ms_go
ms_not_cei:
  cmp   cx, DMA_MIN
  jb    ms_go
  ; DX:AX = the address on the bus
  mov   ax, c_seg
  xor   dx, dx
  push  cx
  mov   cx, 4
ms_lin:
  shl   ax, 1
  rcl   dx, 1
  loop  ms_lin
  pop   cx
  add   ax, c_off
  adc   dx, 0
  cmp   dx, 0Ah                     ; memory above 640 KB may be mapped by a manager: no DMA
  jae   ms_go
  cmp   kind, K_MAYNARD
  je    ms_dma16
  test  jumpers, J_DMA
  jz    ms_go
  call  page_fit
  mov   c_mode, M_DMA8
  call  dma8_set
  jmp   short ms_go
ms_dma16:
  cmp   dma16, 0
  je    ms_go
  test  al, 1
  jnz   ms_go
  shr   dx, 1                       ; in words: 128 KB pages
  rcr   ax, 1
  push  dx
  shr   cx, 1
  call  page_fit
  pop   dx
  mov   c_mode, M_DMA16
  call  dma16_set
  shl   cx, 1
ms_go:
  mov   c_len, cx
  mov   c_left, cx
  cmp   c_mode, M_BUFFER
  jne   ms_regs
  call  buf_fill
ms_regs:
  mov   al, R_CONTROL
  mov   ah, CT_POLLED
  cmp   c_mode, M_CPU
  je    ms_control
  mov   ah, CT_BUFFER
  cmp   c_mode, M_BUFFER
  je    ms_control
  mov   ah, CT_DMA
ms_control:
  call  wr_reg
  mov   al, x_tgt
  cmp   c_dir, 1
  jne   ms_dest
  or    al, 40h                     ; the data direction the chip is to expect
ms_dest:
  mov   ah, al
  mov   al, R_DEST
  call  wr_reg
  ; all three bytes, always: the chip keeps what an earlier command left
  mov   ax, R_COUNT
  call  wr_reg
  mov   dx, base
  inc   dx
  mov   al, ch
  out   dx, al
  mov   al, cl
  out   dx, al
  mov   al, C_XFER
  cmp   bh, G_INFO
  je    ms_issue
  mov   ax, R_PHASE
  mov   ah, bh
  call  wr_reg
  call  atn_bit
  mov   al, C_SEL_XFER
  jz    ms_issue
  inc   al                          ; the same command without ATN
ms_issue:
  call  issue
  mov   al, c_mode
  cmp   al, M_BUFFER
  jne   ms_not_buf
  mov   ax, CEI_RUN
  jmp   ctl
ms_not_buf:
  cmp   al, M_DMA16
  jne   ms_ret
  mov   dx, base                    ; the Maynard's DMA starts at a port of its own per direction
  add   dx, 5
  cmp   c_dir, 1
  je    ms_kick
  dec   dx
ms_kick:
  mov   al, 0
  out   dx, al
ms_ret:
  ret
move_start endp

; ZF clear when the target is to be selected without ATN. AL = its bit.
atn_bit proc near
  push  cx
  mov   cl, x_tgt
  mov   al, 1
  shl   al, cl
  pop   cx
  test  no_atn, al
  ret
atn_bit endp

; Without an IDENTIFY message the drive takes the LUN from the command.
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

; Note why the chip stopped, and whether the drive had the whole command: it cannot have begun
; one it did not get, so that one may be sent again.
note_fail proc near
  push  ax
  mov   al, stat_now
  mov   fail_stat, al
  mov   al, R_PHASE
  call  rd_reg
  mov   fail_phase, al
  cmp   sent_cdb, 2
  jne   nf_ret
  sub   al, 30h                     ; from 30h on it counts the bytes sent
  jb    nf_unsent
  cmp   al, x_cdblen
  jae   nf_ret
nf_unsent:
  mov   x_retry, 1
nf_ret:
  pop   ax
  ret
note_fail endp

; CX cut to what is left of the 64 K page AX points into.
page_fit proc near
  push  ax
  neg   ax                          ; 0 = the whole page
  jz    pf_ok
  cmp   ax, cx
  jae   pf_ok
  mov   cx, ax
pf_ok:
  pop   ax
  ret
page_fit endp




; The chip has stopped: take the channel or the memory back.
move_stop proc near
  mov   al, c_mode
  cmp   al, M_CPU
  je    mp_ret
  cmp   al, M_BUFFER
  jne   mp_dma
  mov   ax, CEI_IDLE
  jmp   ctl
mp_dma:
  cmp   al, M_DMA8
  jne   mp_16
  mov   al, 7
  test  jumpers, J_DMA3
  jnz   mp_mask
  mov   al, 5
mp_mask:
  out   0Ah, al
  xor   al, al
  jmp   ctl
mp_16:
  mov   al, dma16                   ; 5 to 7 have bit 2 set already: channel less 4, masked
  out   0D4h, al
mp_ret:
  ret
move_stop endp

; Count what the finished phase moved, and fetch it from the 3Plus's memory.
; Only right after the interrupt: a one-byte phase changes the chip's counter.
move_end proc near
  mov   cx, c_len
  jcxz  me_ret
  cmp   c_mode, M_CPU
  jne   me_chip
  cmp   c_dir, 1
  jne   me_chip
  mov   ax, c_left                  ; for a read, what reached memory is what counts
  jmp   short me_left
me_chip:
  mov   al, R_COUNT + 1
  call  rd_reg
  mov   ah, al
  mov   dx, base
  inc   dx
  in    al, dx
me_left:
  sub   cx, ax
  jae   me_sane
  xor   cx, cx
me_sane:
  mov   c_len, 0
  cmp   c_junk, 0
  jne   me_ret
  add   x_done, cx
  cmp   c_mode, M_BUFFER
  jne   me_ret
  cmp   c_dir, 1
  jne   me_ret
  mov   dx, base
  add   dx, 2
  xor   ax, ax
  out   dx, ax
  add   dx, 4
  les   di, dword ptr c_off
  cld
  shr   cx, 1
  .286
  rep   insw
  .8086
  jnc   me_ret
  in    ax, dx
  stosb
me_ret:
  mov   c_len, 0
  mov   c_mode, M_CPU
  ret
move_end endp

; The card's memory holds our bytes now: the 3Plus BIOS must not take them for the sectors
; it read last.
bios_forget proc near
  cmp   bios_seg, 0
  je    fg_ret
  push  es
  mov   es, bios_seg
  mov   word ptr es:[29h], 0FFFFh
  pop   es
fg_ret:
  ret
bios_forget endp

; Move bytes for as long as the chip has some ready. DX = base, data register addressed.
cpu_in proc near
  push  bx
  les   di, dword ptr c_off
  mov   cx, c_left
  mov   bx, dx
  inc   bx                          ; BX the data port, DX the status port
  cld
  cmp   x_fast, 0
  je    pi_first
  jmp   pi_block
pi_first:
ifndef LOSE
  cmp   word_in, 0
  je    pi_loop
  jmp   pi_word
else
; Test build: one piece of data in LOSE loses a byte, as a slip would.
  cmp   x_len, 512
  jb    pi_loop
  inc   lose_cnt
  cmp   lose_cnt, LOSE
  jb    pi_loop
  mov   lose_cnt, 0
  mov   lose_now, 1
endif
pi_loop:
  in    al, dx
  shr   al, 1
  jnc   pi_wait
pi_take:
  inc   dx
  in    al, dx
ifdef LOSE
  cmp   lose_now, 0
  mov   lose_now, 0
  je    pi_keep
  dec   dx
  jmp   pi_loop
pi_keep:
endif
  stosb
  dec   dx
  loop  pi_loop
  jmp   pi_done
pi_wait:
  in    al, dx                      ; the next byte is often a moment away
  shr   al, 1
  jc    pi_take
  in    al, dx
  shr   al, 1
  jc    pi_take
  jmp   pi_done
pi_done:
  mov   c_off, di
  mov   c_left, cx
  pop   bx
  ret
cpu_in endp

cpu_out proc near
  push  ds
  push  si
  mov   cx, c_left
  lds   si, dword ptr c_off
  cld
  cmp   cs:x_fast, 0
  je    po_slow
  jmp   po_block
po_slow:
  add   cx, si                      ; CX = where SI is to end
po_more:
  mov   ax, cx
  sub   ax, si
  jz    po_done
  cmp   ax, 8
  jae   po_8
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  jmp   po_more
po_8:
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  in    al, dx
  shr   al, 1
  jnc   po_dry
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  jmp   po_more
po_dry:
  in    al, dx                      ; room for the next byte is often a moment away
  shr   al, 1
  jc    po_more
  in    al, dx
  shr   al, 1
  jc    po_more
po_done:
  sub   cx, si
  mov   ax, si
  pop   si
  pop   ds
  mov   c_off, ax
  mov   c_left, cx
  ret
cpu_out endp

; Run until the chip stops, moving bytes meanwhile. AL = its status code.
; CF when nothing happened for patience seconds.
wait_stop proc near
  push  bx
  push  bp
ws_fresh:
  mov   bp, patience
  mov   bx, 1000
  mov   dx, base
ws_round:
  mov   cx, 100
ws_loop:
  cmp   c_mode, M_BUFFER
  je    ws_line
  in    al, dx
  test  al, A_DBR
  jnz   ws_data
  test  al, A_INT
  jnz   ws_int
ws_again:
  loop  ws_loop
  mov   cx, 1
  call  delay_ms
  dec   bx
  jnz   ws_round
  mov   bx, 1000
  dec   bp
  jnz   ws_round
  call  move_stop
  stc
  jmp   short ws_out
ws_data:
  mov   ah, al
  cmp   c_mode, M_CPU
  jne   ws_nodata
  cmp   c_left, 0
  je    ws_nodata
  cmp   c_dir, 1
  je    ws_in
  call  cpu_out
  jmp   ws_fresh
ws_in:
  call  cpu_in
  jmp   ws_fresh
ws_nodata:
  test  ah, A_INT
  jnz   ws_int
  cmp   c_len, 0
  je    ws_again
  cmp   c_dir, 1
  jne   ws_again
  cmp   c_mode, M_CPU
  jne   ws_again
  inc   dx                          ; more bytes than were asked for: some were taken too early
  in    al, dx
  dec   dx
  mov   x_overrun, 1
  jmp   ws_again
  ; 3Plus: the chip cannot be read while it has the memory, so its interrupt line is watched
  ; at the interrupt controller, where the line is masked.
ws_line:
  push  dx
  mov   dx, pic
  pushf
  cli
  mov   al, 0Ah
  out   dx, al
  in    al, 61h
  in    al, dx
  popf
  pop   dx
  test  al, pic_bit
  jz    ws_again
ws_int:
  call  move_stop
  mov   al, R_STATUS
  call  rd_reg
  mov   stat_now, al
  clc
ws_out:
  pop   bp
  pop   bx
  ret
wait_stop endp

; One byte out (AH) or in (AL) in the phase the target is in. CF when the chip stopped first.
one_begin proc near
  push  ax
  mov   ax, (CT_POLLED shl 8) or R_CONTROL
  call  wr_reg
  mov   al, C_XFER or C_ONE
  call  issue
  mov   tw_ms, 2000
  mov   ah, A_DBR or A_INT
  call  asr_wait
  jc    ob_ret
  shr   al, 1
  cmc
ob_ret:
  pop   ax
  ret
one_begin endp

one_out proc near
  call  one_begin
  jc    oo_ret
  mov   al, R_DATA
  call  wr_reg
  clc
oo_ret:
  ret
one_out endp

one_in proc near
  call  one_begin
  jc    oi_ret
  mov   al, R_DATA
  call  rd_reg
  clc
oi_ret:
  ret
one_in endp

; Set x_fast when the card is jumpered for blocks without waiting and the command is a disk
; read or write of whole 512-byte blocks.
may_fast proc near
  mov   x_fast, 0
ifdef LOSE
  ret                               ; only bytes that wait can be lost on purpose
endif
  cmp   kind, K_WDATXT
  jne   mf_no
  mov   al, jumpers
  and   al, J_DMA or J_BLIND
  cmp   al, J_BLIND
  jne   mf_no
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
  mov   al, x_cdb
  and   al, not 2                   ; READ and WRITE differ in this bit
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

; Run the command in x_*, a second time if a fast one came out the wrong length.
xexec proc near
  ; normalise the buffer so ES:DI+done never wraps
  mov   ax, x_bufoff
  mov   cl, 4
  shr   ax, cl
  add   x_bufseg, ax
  and   x_bufoff, 0Fh
  call  may_fast
  call  xrun
  cmp   x_retry, 0
  je    xx_first
  call  atn_bit
  jnz   xx_ret                      ; it was without ATN already
  or    no_atn, al
  mov   al, fail_stat
  mov   ah, fail_phase
  push  ax
  call  xrun
  pop   ax
  cmp   x_ha, HA_OK
  je    xx_rescued
  push  ax
  call  atn_bit                     ; no better: back to the usual way, and keep the first answer
  not   al
  and   no_atn, al
  pop   ax
  mov   fail_stat, al
  mov   fail_phase, ah
  ret
xx_rescued:
  call  rescued
  ret
xx_first:
  cmp   x_fast, 0
  je    xx_ret
  cmp   x_ha, HA_TIMEOUT            ; a write short of a byte ends so: the drive waits for it
  je    xx_again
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

; AL = why the chip stopped, AH = how far it was: the command went through all the same.
rescued proc near
  mov   saved_stat, al
  mov   saved_phase, ah
  inc   saved_count
  ret
rescued endp

xrun proc near
  push  bp
  xor   ax, ax
  mov   x_done, ax
  mov   x_saved, ax
  mov   c_len, ax
  mov   c_left, ax
  mov   c_mode, al
  mov   c_junk, al
  mov   x_overrun, al
  mov   have_stat, al
  mov   have_msg, al
  mov   ext_left, al
  mov   msg_reply, al
  mov   sent_ident, al
  mov   sent_cdb, al
  mov   x_retry, al
  mov   stat_now, al
  mov   x_ha, HA_OK
  mov   x_tstat, 0FFh
  ; long commands: a tape that winds, a drive that formats
  mov   patience, 30
  mov   al, x_cdb
  mov   cx, offset slow_ops_end - offset slow_ops
  mov   di, offset slow_ops
  push  cs
  pop   es
  cld
  repne scasb
  jne   xr_quick
  mov   patience, 3600
xr_quick:
  cmp   x_fast, 0
  je    xr_take
  test  x_cdb, 2
  jz    xr_take
  mov   patience, 3                 ; a fast write that stops is done again, so do not wait long
xr_take:
  call  chip_take
  jnc   xr_free
  call  bus_reset                   ; a command that ended badly left it busy
  call  chip_take
  jnc   xr_free
  mov   x_ha, HA_TIMEOUT
  jmp   xe_out
xr_free:
  mov   al, R_LUN
  mov   ah, x_lun
  call  wr_reg
  cmp   x_reset, 0
  jne   xr_steps
  call  atn_bit
  jz    xr_atn
  call  lun_in_cdb
xr_atn:
  ; the chip knows the length of a command by its group; others go one phase at a time
  mov   al, x_cdb
  mov   cl, 5
  shr   al, cl
  mov   bx, offset group_len
  xlat
  cmp   al, x_cdblen
  jne   xr_steps
  mov   al, R_CDB
  mov   dx, base
  out   dx, al
  inc   dx
  mov   si, offset x_cdb
  mov   cl, x_cdblen
  xor   ch, ch
  cld
xr_cdb:
  lodsb
  out   dx, al
  loop  xr_cdb
  mov   sent_ident, 1
  mov   sent_cdb, 2
  mov   bx, (G_FRESH shl 8) or 2
  mov   al, x_dir
  or    al, al
  jz    xr_unknown
  mov   bl, al
  call  move_start
  jmp   short xe_loop
xr_unknown:
  push  x_len                       ; direction not given: the chip stops at the data phase
  mov   x_len, 0                    ; and tells it
  call  move_start
  pop   x_len
  jmp   short xe_loop
xr_steps:
  mov   al, R_DEST
  mov   ah, x_tgt
  call  wr_reg
  mov   al, C_SEL_ATN
  call  issue

xe_loop:
  call  wait_stop
  jnc   xe_stopped
xe_dead:
  call  move_stop
  call  note_fail
  call  bus_reset
  mov   x_ha, HA_TIMEOUT
  jmp   xe_out
xe_stopped:
  push  ax
  call  move_end
  pop   ax
  cmp   al, 16h
  jne   xe_1
  cmp   have_stat, 0
  jne   xe_fin
  mov   al, R_LUN
  call  rd_reg
  mov   x_tstat, al
xe_fin:
  jmp   xe_out
xe_1:
  cmp   al, 11h                     ; selected: the message phase follows
  je    xe_loop
  cmp   al, 42h
  jne   xe_2
  mov   x_ha, HA_SEL_TIMEOUT
  jmp   xe_out
xe_2:
  cmp   al, 85h                     ; the target left the bus
  je    xe_left
  cmp   al, 41h
  jne   xe_3
xe_left:
  cmp   have_msg, 0
  jne   xe_fin
  cmp   x_reset, 0
  je    xe_left_early
  cmp   sent_ident, 0
  jne   xe_fin
xe_left_early:
  call  note_fail
  mov   x_ha, HA_BUS_FREE
  jmp   xe_out
xe_3:
  cmp   al, 21h                     ; SAVE DATA POINTER, taken by the chip
  jne   xe_4
  mov   ax, x_done
  mov   x_saved, ax
  mov   bx, (41h shl 8) or 1
  cmp   c_dir, 2
  jne   xe_go_on
  inc   bl
xe_go_on:
  call  move_start
  jmp   xe_loop
xe_4:
  cmp   al, 20h                     ; a message byte is in and waits for its ACK
  jne   xe_5
  call  message
  jmp   xe_loop
xe_5:
  mov   ah, al
  and   ah, 0F8h
  cmp   ah, 18h
  je    xe_phase
  cmp   ah, 48h
  je    xe_phase
  cmp   ah, 88h
  je    xe_phase
xe_bad:
  call  note_fail
  call  bus_reset
  mov   x_ha, HA_PHASE_ERR
  jmp   xe_out

  ; ---- the target is in phase AL & 7 and the chip leaves it to us; AH = why it stopped
xe_phase:
  and   al, 7
  cmp   al, 1
  jbe   xe_data
  cmp   al, 2
  jne   xe_not_cmd
  cmp   x_reset, 0
  jne   xe_bad                      ; it did not take the message; x_cdb is an old command
  cmp   sent_cdb, 0
  je    xe_cmd
  cmp   sent_cdb, 2
  jne   xe_bad                      ; asks for a longer command than it was given
  mov   al, R_PHASE
  call  rd_reg
  cmp   al, 20h
  ja    xe_bad
  ; the chip stopped before the command: a message came between, or the drive does not heed ATN
  mov   ah, al
  push  ax
  mov   al, stat_now
  call  rescued
  pop   ax
  cmp   al, 10h
  ja    xe_had_ident
  mov   sent_ident, 0               ; should it ask for the message later
  call  lun_in_cdb
  call  atn_bit
  or    no_atn, al
xe_had_ident:
  xor   ax, ax
  mov   x_done, ax
  mov   x_saved, ax
xe_cmd:
  mov   sent_cdb, 1
  mov   c_off, offset x_cdb
  mov   c_seg, cs
  mov   cl, x_cdblen
  xor   ch, ch
  mov   c_junk, 1                   ; not data: not to be counted
  mov   c_dir, 2
  mov   c_mode, M_CPU
  mov   c_len, cx
  mov   c_left, cx
  mov   ax, (CT_POLLED shl 8) or R_CONTROL
  call  wr_reg
  mov   ax, R_COUNT
  call  wr_reg
  mov   dx, base
  inc   dx
  xor   al, al
  out   dx, al
  mov   al, cl
  out   dx, al
  mov   al, C_XFER
  call  issue
  jmp   xe_loop
xe_not_cmd:
  cmp   al, 3
  jne   xe_not_stat
  call  one_in
  jc    xe_next
  mov   x_tstat, al
  mov   have_stat, 1
xe_next:
  jmp   xe_loop
xe_not_stat:
  cmp   al, 6
  jne   xe_not_mout
  mov   ah, 0Ch                     ; BUS DEVICE RESET
  cmp   x_reset, 0
  jne   xe_mo_send
  mov   ah, x_lun                   ; IDENTIFY, no disconnect
  or    ah, 80h
  cmp   sent_ident, 0
  je    xe_mo_send
  mov   ah, msg_reply
  or    ah, ah
  jnz   xe_mo_send
  mov   ah, 08h                     ; NO OPERATION
xe_mo_send:
  mov   sent_ident, 1
  mov   msg_reply, 0
  call  one_out
  jmp   xe_loop
xe_not_mout:
  cmp   al, 7
  jne   xe_bad
  call  one_in
  jc    xe_next
  mov   msg_byte, al
  jmp   xe_loop

xe_data:
  mov   bl, 2
  or    al, al
  jz    xe_d_dir
  mov   bl, 1
xe_d_dir:
  mov   bh, G_INFO
  cmp   ah, 48h
  jne   xe_d_how
  mov   bh, G_RESUME
xe_d_how:
  mov   c_junk, 0
  cmp   x_dir, 0
  je    xe_d_ok
  cmp   x_dir, bl
  jne   xe_d_junk
xe_d_ok:
  mov   ax, x_len
  cmp   ax, x_done
  ja    xe_d_go
xe_d_junk:
  mov   x_overrun, 1
  mov   x_ha, HA_OVERRUN
  mov   c_junk, 1
  cmp   bl, 1
  je    xe_d_go
  ; the target wants more than there is: bytes made up here would end on its medium
  call  bus_reset
  jmp   short xe_out
xe_d_go:
  call  move_start
  jmp   xe_loop

xe_out:
  cmp   bios_seg, 0
  je    xe_give
  call  bios_forget
xe_give:
  call  chip_give
  cmp   x_overrun, 0
  je    xe_ret
  cmp   x_ha, HA_OK
  jne   xe_ret
  mov   x_ha, HA_OVERRUN
xe_ret:
  pop   bp
  ret
xrun endp

; Act on msg_byte, then let the target go on.
message proc near
  mov   al, msg_byte
  mov   ah, ext_left
  or    ah, ah
  jz    mg_first
  cmp   ah, 0FFh
  jne   mg_count
  mov   ah, al                      ; the length byte
  inc   ah
mg_count:
  dec   ah
  mov   ext_left, ah
  jnz   mg_ack
mg_reject:
  mov   msg_reply, 07h              ; ATN before the ACK, or the message counts as accepted
  mov   al, C_ATN
  call  issue
  jmp   short mg_ack
mg_first:
  or    al, al
  jnz   mg_2
  mov   have_msg, 1
  jmp   short mg_ack
mg_2:
  cmp   al, 02h                     ; SAVE DATA POINTER
  jne   mg_3
  mov   ax, x_done
  mov   x_saved, ax
  jmp   short mg_ack
mg_3:
  cmp   al, 03h                     ; RESTORE POINTERS
  jne   mg_4
  mov   ax, x_saved
  mov   x_done, ax
  jmp   short mg_ack
mg_4:
  cmp   al, 04h                     ; DISCONNECT was not allowed: ends as an early bus free
  je    mg_ack
  cmp   al, 01h
  jne   mg_reject
  mov   ext_left, 0FFh
mg_ack:
  mov   al, C_NEG_ACK
  jmp   issue
message endp

msg_byte        db 0
group_len       db 6, 10, 10, 0, 0, 12, 0, 0
slow_ops        db 01h, 04h, 11h, 19h, 1Bh, 1Dh, 0A1h, 0A5h, 0A6h
slow_ops_end    label byte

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

; ---------------------------------------------------------------- one card's code only

; Each part is needed by the card or setting named, so memory is kept only up to the last part
; the card found needs. Nothing before end_common may jump here for another card.

end_common label byte

; 3Plus: point the card's memory at its start, after putting CX bytes there for a write.
buf_fill proc near
  push  cx
  mov   dx, base
  add   dx, 2
  xor   ax, ax
  out   dx, ax
  cmp   c_dir, 2
  jne   bf_ready
  add   dx, 4
  push  ds
  push  si
  lds   si, dword ptr c_off
  inc   cx
  shr   cx, 1
  cld
  .286
  rep   outsw
  .8086
  pop   si
  pop   ds
  sub   dx, 4
  out   dx, ax                      ; AX is still 0
bf_ready:
  mov   ax, CEI_IDLE
  call  ctl
  pop   cx
  ret
buf_fill endp

end_cei label byte

; 16-bit DMA: DX:AX word address, CX words. Keeps BX and CX.
dma16_set proc near
  push  bx
  push  cx
  mov   bx, ax
  mov   ch, dl
  shl   ch, 1                       ; the page register holds A16 up; its bit 0 is not used
  mov   dl, dma16
  sub   dl, 4                       ; 1 to 3
  mov   al, dl
  or    al, 4
  pushf
  cli
  out   0D4h, al
  mov   al, dl
  or    al, 44h
  cmp   c_dir, 1
  je    dw_mode
  add   al, 4
dw_mode:
  out   0D6h, al
  out   0D8h, al
  xor   dh, dh
  shl   dx, 1
  shl   dx, 1
  add   dl, 0C0h
  mov   al, bl
  out   dx, al
  mov   al, bh
  out   dx, al
  pop   ax
  pop   bx
  push  bx
  push  ax
  dec   bx
  inc   dx
  inc   dx
  mov   al, bl
  out   dx, al
  mov   al, bh
  out   dx, al
  mov   dx, 8Bh                     ; pages: 5 at 8Bh, 6 at 89h, 7 at 8Ah
  cmp   dma16, 5
  je    dw_page
  mov   dl, 89h
  cmp   dma16, 6
  je    dw_page
  mov   dl, 8Ah
dw_page:
  mov   al, ch
  out   dx, al
  popf
  mov   al, dma16
  sub   al, 4
  out   0D4h, al
  pop   cx
  pop   bx
  ret
dma16_set endp

end_maynard label byte

  ; The WDATXT's ports repeat, so a 16-bit read of base+1 is the data and then the status.
pi_word:
  in    al, dx
  shr   al, 1
  jnc   pi_done
  xchg  dx, bx
  add   cx, di                      ; CX = where DI is to end
pi_wmore:
  mov   ax, cx
  sub   ax, di
  jz    pi_wend
  cmp   ax, 8
  jae   pi_w8
  in    ax, dx
  stosb
  test  ah, A_DBR
  jnz   pi_wmore
  jmp   short pi_wdry
pi_w8:                              ; eight in a row, as a loop costs an 8088 as much as the byte
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jz    pi_wdry
  in    ax, dx
  stosb
  test  ah, A_DBR
  jnz   pi_wmore
pi_wdry:
  sub   cx, di
  xchg  dx, bx
  jcxz  pi_wnone
  jmp   pi_word
pi_wend:
  sub   cx, di
  xchg  dx, bx
pi_wnone:
  jmp   pi_done

end_word label byte

; 8-bit DMA channel 1 or 3 (by the jumpers): DX:AX address, CX bytes. Keeps BX and CX.
dma8_set proc near
  push  bx
  push  cx
  mov   bx, ax
  mov   ch, dl
  mov   ax, (47h shl 8) or 3        ; to memory, single bytes, channel 3
  test  jumpers, J_DMA3
  jnz   d8_chan
  mov   ax, (45h shl 8) or 1
d8_chan:
  cmp   c_dir, 1
  je    d8_mode
  add   ah, 4                       ; from memory
d8_mode:
  mov   dl, al
  or    al, 4
  pushf
  cli
  out   0Ah, al                     ; mask
  mov   al, ah
  out   0Bh, al
  out   0Ch, al
  xor   dh, dh
  shl   dx, 1                       ; DX = the channel's address port
  mov   al, bl
  out   dx, al
  mov   al, bh
  out   dx, al
  pop   ax                          ; the flags, to reach the count
  pop   bx
  push  bx
  push  ax
  dec   bx
  inc   dx
  mov   al, bl
  out   dx, al
  mov   al, bh
  out   dx, al
  mov   al, ch
  cmp   dl, 7
  mov   dl, 82h                     ; page of channel 3
  je    d8_page
  inc   dx                          ; of channel 1
d8_page:
  out   dx, al
  popf
  mov   ax, (0Ch shl 8) or 3        ; the card's own channel bits
  test  jumpers, J_DMA3
  jnz   d8_card
  mov   ax, (04h shl 8) or 1
d8_card:
  push  ax
  mov   al, ah
  call  ctl
  pop   ax
  out   0Ah, al                     ; unmask
  pop   cx
  pop   bx
  ret
dma8_set endp

end_dma8 label byte

  ; Whole blocks: wait for two bytes, then take 510 as they come.
pi_block:
  jcxz  pi_bnone
  test  cx, 511
  jz    pi_bgo
  jmp   pi_first
pi_bnone:
  jmp   pi_done
pi_bgo:
  mov   ah, 2
pi_bfirst:
  push  cx
  mov   cx, 1000
pi_bwait:
  in    al, dx
  shr   al, 1
  jc    pi_btake
  loop  pi_bwait
  pop   cx
  jmp   pi_done               ; the drive paused: the rest of this block is waited for
pi_btake:
  pop   cx
  xchg  dx, bx
  in    al, dx
  stosb
  xchg  dx, bx
  dec   cx
  dec   ah
  jnz   pi_bfirst
  xchg  dx, bx
  push  cx
  mov   cx, 510
  cmp   cpu186, 0
  je    pi_b86
  .286
  rep   insb
  .8086
  jmp   short pi_bend
pi_b86:
  in    al, dx
  stosb
  loop  pi_b86
pi_bend:
  pop   cx
  xchg  dx, bx
  sub   cx, 510
  jmp   pi_block

  ; Whole blocks, as the card's BIOS sends them: wait for room three times, then give 510 bytes
  ; as fast as the card takes them.
po_block:
  jcxz  po_part
  test  cx, 511
  jz    po_whole
po_part:
  jmp   po_slow
po_whole:
  mov   ah, 3
po_bfirst:
  push  cx
  mov   cx, 1000
po_bwait:
  in    al, dx
  shr   al, 1
  jc    po_broom
  loop  po_bwait
  pop   cx
  jmp   po_slow
po_broom:
  pop   cx
  dec   ah
  jz    po_bgo
  inc   dx
  lodsb
  out   dx, al
  dec   dx
  dec   cx
  jmp   po_bfirst
po_bgo:
  inc   dx
  push  cx
  mov   cx, 510
  cmp   cs:cpu186, 0
  je    po_b86
  .286
  rep   outsb
  .8086
  jmp   short po_bend
po_b86:
  lodsb
  out   dx, al
  loop  po_b86
po_bend:
  pop   cx
  dec   dx
  sub   cx, 510
  jmp   po_block

end_resident label byte

; ---------------------------------------------------------------- init (discarded after load)

msg_hello       db 'WD33ASPI 4: DOS ASPI for WDATXT-FASST, CE-Infosys 3Plus and Maynard 16-bit SCSI', 13, 10, '$'
msg_wdatxt      db '  WDATXT-FASST at $'
msg_cei         db '  3Plus SCSI at $'
msg_maynard     db '  Maynard 16-bit SCSI at $'
msg_dma         db 'h, DMA channel $'
msg_blind       db 'h, fast blocks by the CPU', 13, 10, '$'
msg_cpu         db 'h, bytes by the CPU', 13, 10, '$'
msg_buf         db 'h, through its memory', 13, 10, '$'
msg_crlf        db 13, 10, '$'
msg_bios        db '  this 3Plus BIOS is not known to this driver, not active', 13, 10, '$'
msg_absent      db '  no card found, not active. Its port can be given: /A:340', 13, 10, '$'
hex_digits      db '0123456789ABCDEF'
hex_out         db '000$'
want            dw 0
want_dma        db 0
want_cpu        db 0
ports           dw 340h, 320h, 330h, 350h, 360h, 370h, 0
keep_to         dw offset end_common
cei_name        db '3Plus SCSI'
CEI_NAME_LEN    equ 10

init proc near
  push  es
  push  bx
  lds   si, es:[bx+12h]
in_scan:
  lodsb
in_scan1:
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
  cmp   al, 'P'
  jne   in_not_p
  mov   cs:want_cpu, 1
  mov   cs:force_cpu, 1
  jmp   in_scan
in_not_p:
  cmp   al, 'N'
  jne   in_not_n
  mov   cs:no_atn, 0FFh
  jmp   in_scan
in_not_n:
  mov   ah, al
  lodsb
  cmp   al, ':'
  je    in_value
  cmp   al, '='
  jne   in_scan1
in_value:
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
  dec   si                          ; the character after the number may end the line
  cmp   ah, 'A'
  jne   in_not_a
  mov   cs:want, bx
  jmp   in_scan
in_not_a:
  cmp   ah, 'D'
  jne   in_scan
  mov   cs:want_dma, bl
  jmp   in_scan
in_scanned:
  push  cs
  pop   ds
  mov   dx, offset msg_hello
  call  say
  call  find_sst
  adc   sst_in, 0
  mov   ax, 1                       ; an 80186 and later take the shift count modulo 32
  mov   cl, 33
  shl   ax, cl
  mov   cpu186, al
  mov   ax, want
  or    ax, ax
  jz    in_search
  call  probe
  call  sst_has_it
  jmp   short in_probed
in_search:
  mov   si, offset ports
in_next:
  lodsw
  or    ax, ax
  stc
  jz    in_probed
  push  si
  call  probe
  call  sst_has_it
  pop   si
  jc    in_next
in_probed:
  jnc   in_present
in_absent:
  mov   dx, offset msg_sst
  test  sst_in, 2
  jnz   in_refuse
  mov   dx, offset msg_absent
in_refuse:
  call  say
  ; Character devices cannot be dropped at init on every DOS: rename ours so a program
  ; opening SCSIMGR$ finds another manager, or none.
  mov   byte ptr hdr+10, '_'
  jmp   in_end
in_present:
  cmp   kind, K_CEI
  jne   in_not_cei
  call  cei_bios
  mov   dx, offset msg_bios
  jc    in_refuse
in_not_cei:
  call  setup
  call  report
  call  keep_size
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
in_end:
  pop   bx
  pop   es
  mov   ax, keep_to
  mov   word ptr es:[bx+0Eh], ax
  mov   word ptr es:[bx+10h], cs
  ret
init endp

; After a probe: a WDATXT-FASST that SSTBIO.SYS drives counts as no card. Another card is still ours.
sst_has_it proc near
  jc    sh_ret
  cmp   kind, K_WDATXT
  clc
  jne   sh_ret
  cmp   sst_in, 0
  je    sh_ret                      ; CF clear
  or    sst_in, 2
  stc
sh_ret:
  ret
sst_has_it endp

sst_in          db 0                ; 1 SSTBIO.SYS is loaded, 2 and has the card we found

; CF when SSTBIO.SYS is loaded. It drives the same chip, and the card's control register cannot be
; read, so what SSTBIO.SYS has set there could not be put back after our commands.
find_sst proc near
  push  es
  mov   ah, 52h
  int   21h                         ; ES:BX = DOS's tables; the NUL device, first of all, is in them
  add   bx, 22h
  call  is_nul
  je    fs_walk
  add   bx, 6                       ; DOS 3.0
  call  is_nul
  jne   fs_no
fs_walk:
  mov   word ptr nul_dev, bx
  mov   word ptr nul_dev+2, es
  pop   es
  jmp   sst_chain
fs_no:
  pop   es
  clc
  ret
find_sst endp

is_nul proc near
  cmp   word ptr es:[bx+0Ah], 'UN'
  jne   iu_ret
  cmp   word ptr es:[bx+0Ch], ' L'
iu_ret:
  ret
is_nul endp

; How much of the driver the card found needs.
keep_size proc near
  mov   ax, offset end_cei
  cmp   kind, K_CEI
  je    ks_set
  mov   ax, offset end_maynard
  cmp   kind, K_MAYNARD
  je    ks_set
  mov   ax, offset end_resident
  test  jumpers, J_BLIND
  jnz   ks_set
  mov   ax, offset end_dma8
  test  jumpers, J_DMA
  jnz   ks_set
  mov   ax, offset end_word
ks_set:
  mov   keep_to, ax
  ret
keep_size endp

say proc near
  push  ax
  mov   ah, 9
  int   21h
  pop   ax
  ret
say endp

; Is there a card at port AX? CF clear, with base, ctlport and kind set, when there is.
; Reads come first: something else at the port gets nothing written unless its first byte
; could be this chip's idle status, whose bits 2 and 3 are 0.
probe proc near
  mov   base, ax
  mov   dx, ax
  add   dx, 4                       ; the 3Plus may have been left with its chip out of reach
  in    ax, dx
  and   al, 0F0h
  cmp   al, 90h
  jne   pb_first
  mov   ax, CEI_IDLE
  out   dx, ax
pb_first:
  mov   dx, base
  in    al, dx
  test  al, 0Ch
  jnz   pb_no
  mov   ah, al
  in    al, dx
  cmp   al, ah
  jne   pb_no
  mov   bl, 5Ah
  call  cdb_put
  mov   dx, base
  call  cdb_is
  jne   pb_no
  mov   bl, 0A7h
  call  cdb_put
  mov   dx, base
  call  cdb_is
  jne   pb_no
  ; the WDATXT's ports repeat
  mov   kind, K_WDATXT
  mov   dx, base
  add   dx, 2
  mov   al, R_CDB
  push  dx
  mov   dx, base
  out   dx, al
  pop   dx
  call  cdb_same
  mov   ax, 8
  je    pb_yes
  mov   dx, base
  add   dx, 4
  in    al, dx
  and   al, 0F0h
  mov   kind, K_CEI
  cmp   al, 90h
  mov   ax, 4
  je    pb_yes
  mov   kind, K_MAYNARD
  mov   ax, base
  cmp   ax, 360h
  je    pb_may
  cmp   ax, 370h
  jne   pb_no
pb_may:
  mov   ax, 2
pb_yes:
  add   ax, base
  mov   ctlport, ax
  clc
  ret
pb_no:
  stc
  ret
probe endp

; The twelve command registers = BL, BL+7, ...
cdb_put proc near
  mov   dx, base
  mov   al, R_CDB
  out   dx, al
  inc   dx
  mov   cx, 12
  mov   al, bl
cp_loop:
  out   dx, al
  add   al, 7
  loop  cp_loop
  ret
cdb_put endp

; ZF when they still are. DX = the address port.
cdb_is proc near
  mov   al, R_CDB
  out   dx, al
cdb_same:
  inc   dx
  mov   cx, 12
  mov   ah, bl
ci_loop:
  in    al, dx
  cmp   al, ah
  jne   ci_out
  add   ah, 7
  loop  ci_loop
  cmp   al, al
ci_out:
  ret
cdb_is endp

; 3Plus with its BIOS: find the BIOS's data, to tell it when its memory of the last sectors is
; wrong. CF when there is such a BIOS but the data is not where version 3.11 has it.
cei_bios proc near
  push  es
  mov   ax, 0C000h
cb_rom:
  mov   es, ax
  cmp   word ptr es:[0], 0AA55h
  jne   cb_next
  xor   bx, bx
cb_text:
  mov   si, offset cei_name
  mov   di, bx
  mov   cx, CEI_NAME_LEN
  cld
  repe  cmpsb
  je    cb_found
  inc   bx
  cmp   bx, 800h
  jb    cb_text
cb_next:
  add   ax, 80h
  cmp   ax, 0F000h
  jb    cb_rom
  pop   es
  clc
  ret
cb_found:
  xor   ax, ax
  mov   es, ax
  mov   dx, es:[1F2h]
  cmp   dx, 0C000h
  jae   cb_seg
  mov   ah, 0C1h                    ; else in the extended BIOS data area, if the PC has one
  int   15h
  jc    cb_seg
  mov   dx, es
cb_seg:
  mov   ax, dx
  add   ax, 28h
  mov   es, ax
  mov   bx, base
  cmp   es:[8], bx
  jne   cb_bad
  mov   bios_seg, ax
  pop   es
  clc
  ret
cb_bad:
  pop   es
  stc
  ret
cei_bios endp

; Read the switches, and start the chip if nothing has.
setup proc near
  mov   al, kind
  cmp   al, K_WDATXT
  jne   su_not_wd
  mov   dx, ctlport
  in    al, dx
  not   al
  cmp   want_cpu, 0
  je    su_jumpers
  and   al, not (J_DMA or J_BLIND)
su_jumpers:
  mov   jumpers, al
  call  word_time
  xor   ax, ax
  call  ctl
  jmp   short su_chip
su_not_wd:
  cmp   al, K_CEI
  jne   su_maynard
  mov   dx, ctlport
  in    al, dx
  and   al, 3
  mov   bx, offset cei_lines
  xlat
  mov   pic, 20h
  cmp   al, 8
  jb    su_line
  mov   pic, 0A0h
  sub   al, 8
su_line:
  mov   cl, al
  mov   al, 1
  shl   al, cl
  mov   pic_bit, al
  jmp   short su_chip
su_maynard:
  mov   al, want_dma
  cmp   al, 5
  jb    su_may_ctl
  cmp   al, 7
  ja    su_may_ctl
  mov   dma16, al
su_may_ctl:
  mov   al, dma16
  call  may_ctl
  call  ctl
  jmp   short su_reset              ; no BIOS on this card
su_chip:
  call  rd_asr
  test  al, A_INT
  jz    su_ret
  mov   al, R_STATUS
  call  rd_reg
  cmp   al, 1                       ; 0 or 1: just out of reset, so no BIOS has set its ID
  ja    su_ret
su_reset:
  call  chip_init
su_ret:
  jmp   regs_keep
setup endp

cei_lines       db 5, 10, 11, 15

; Data and status in one 16-bit read are only as far apart as the bus makes them. Allow it when
; a pair of reads takes over 3 us, so the chip has had time to update its status.
word_time proc near
  pushf
  cli
  call  pit_read
  mov   bx, ax
  mov   dx, ctlport
  mov   cx, 256
wt_loop:
  in    ax, dx
  loop  wt_loop
  call  pit_read
  popf
  sub   bx, ax
  cmp   bx, 1833
  jb    wt_ret
  mov   word_in, 1
wt_ret:
  ret
word_time endp

report proc near
  mov   dx, offset msg_wdatxt
  mov   al, kind
  cmp   al, K_WDATXT
  je    rp_name
  mov   dx, offset msg_cei
  cmp   al, K_CEI
  je    rp_name
  mov   dx, offset msg_maynard
rp_name:
  call  say
  mov   dx, base
  mov   cl, 4
  shl   dx, cl
  mov   bx, offset hex_digits
  mov   di, offset hex_out
  mov   ch, 3
rp_hex:
  rol   dx, cl
  mov   al, dl
  and   al, 0Fh
  xlat
  mov   [di], al
  inc   di
  dec   ch
  jnz   rp_hex
  mov   dx, offset hex_out
  call  say
  mov   dx, offset msg_buf
  cmp   kind, K_CEI
  je    rp_last
  mov   al, dma16
  cmp   kind, K_MAYNARD
  je    rp_dma
  mov   al, 3
  test  jumpers, J_DMA3
  jnz   rp_wd
  mov   al, 1
rp_wd:
  test  jumpers, J_DMA
  jnz   rp_dma
  mov   dx, offset msg_blind
  test  jumpers, J_BLIND
  jnz   rp_last
  xor   al, al
rp_dma:
  mov   dx, offset msg_cpu
  or    al, al
  jz    rp_last
  mov   dx, offset msg_dma
  call  say
  mov   dl, al
  add   dl, '0'
  mov   ah, 2
  int   21h
  mov   dx, offset msg_crlf
rp_last:
  jmp   say
report endp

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
