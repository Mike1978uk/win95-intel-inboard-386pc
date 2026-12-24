;******************************************************************************
;
;   DOCKSND.VXD - sound to the BlueSCSI USB dock's sound chip (#50)
;   https://github.com/Mike1978uk/win95-intel-inboard-386pc
;
;   Holds the sound DOCKSND.DRV gives it in an 8 KB ring and moves it to the
;   BlueSCSI through DAYNAIOS's ring-0 API, as DOCKCOM.VXD moves COM2: vendor
;   commands on the DaynaPORT LUN, 1C 48 format (which also empties the
;   BlueSCSI's 16 KB buffer), 1C 40 status (free bytes at 52, frames played at
;   56), 1C 47 sound, taken whole or refused when the buffer is full: up to
;   512 bytes, or 4 KB where status byte 55 bit 1 says so. Fewer, larger
;   commands cost the 5160 less. Sound goes out straight from the ring.
;
;   One command is in flight at a time. A completion only schedules a global
;   event; the next command starts from that event. After a status, blocks go
;   out back to back while the BlueSCSI has room for them; with no room, it is
;   asked again after the time WAIT_BYTES (or one large block) take to play, since
;   each status costs the 5160 a SCSI command. The timer runs only while sound is waiting or
;   the BlueSCSI is still playing, never when idle.
;
;   Loaded by DOCKSND.DRV through VXDLDR, found with INT 2Fh AX=1684h by name.
;   Protected-mode API, none of which waits for the SCSI bus except open:
;     AX=0 version                          -> AX = 1
;     AX=1 open: CX = rate, DL = bits, DH = channels
;                                           -> AX = 0, or 1 no DaynaPORT
;     AX=2 write: ES:BX data, CX bytes      -> AX = bytes taken (ring room)
;     AX=5 outputs, CX=1 ask the BlueSCSI now -> AX count of answers (15 bits),
;          CX 1 dock, 4 headset set up, 8 headset playing, DX 0 no BlueSCSI
;     AX=6 volume, CL left, DL right, 0-255
;     AX=3 status                           -> DX:AX frames played, CX bytes
;                                              not yet at the BlueSCSI
;     AX=4 reset: drop what is waiting, empty the BlueSCSI's buffer
;     AX=8 CX=1 pause, 0 go on
;     AX=7 a sound was declined: have the BlueSCSI call the headset for the next one
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include blockdev.inc
        include dcb.inc
        .list

DN_GET_API      equ     70000000h + 'DN'        ; DAYNAIOS private Sys_Control
API_NEXT_DCB    equ     4
API_OPEN        equ     8
API_SUBMIT      equ     12
API_CLOSE       equ     16

DNREQ   struc
dr_dcb          dd      ?
dr_cdblen       db      ?
dr_dir          db      ?
dr_ior_status   dw      ?
dr_len          dd      ?
dr_timeout      dd      ?
dr_cdb          db      16 dup (?)
dr_buffer       dd      ?
dr_callback     dd      ?
dr_user         dd      ?
dr_srb_status   db      ?
dr_scsi_status  db      ?
                dw      ?
dr_xfer         dd      ?
dr_slot         dd      ?
DNREQ   ends

RING            equ     8192            ; power of two
BLK             equ     512             ; the most every 1C 47 takes
BLK_BIG         equ     4096            ; ... with status byte 55 bit 1; RING is a multiple
WAIT_MS         equ     50              ; refused or failed: ask again after this
WAIT_BYTES      equ     2048            ; BlueSCSI full: ask again once this much has played
DRAIN_MS        equ     200             ; ring empty, BlueSCSI still playing
DRAIN_N         equ     25              ; ... for this many status reads at most

ST_IDLE         equ     0
ST_FORMAT       equ     1
ST_STATUS       equ     2
ST_SEND         equ     3
ST_VOLUME       equ     4
ST_CALL         equ     5
ST_PAUSE        equ     6

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

ds_api          dd      0
ds_dcbp         dd      0
ds_opened       db      0
ds_state        db      ST_IDLE
ds_ev           db      0               ; event scheduled
ds_done         db      0               ; command completed, not yet handled
ds_fmt_due      db      0               ; 1C 48 owed
ds_drain        db      0               ; status reads left once the ring is empty
ds_ask          db      0               ; a status asked for by function 5
ds_call_due     db      0               ; 1C 53 "call the headset" owed
ds_paused       db      0               ; paused by the program
ds_pause_due    db      0               ; 1C 48 with ds_paused owed
ds_vol_due      db      0               ; 1C 48 with the volume owed
ds_out          db      0               ; outputs, last status: 1 dock, 4 headset set up, 8 playing
ds_vol          db      255, 255        ; left, right
ds_full         db      0               ; sound waits for room: no status before the timer
                align   4
ds_seq          dd      0               ; statuses read
ds_th           dd      0               ; time-out handle
ds_head         dd      0               ; free-running byte counts
ds_tail         dd      0
ds_sent_n       dd      0               ; bytes in the 1C 47 out
ds_flush_seq    dd      0               ; counts resets
ds_sent_seq     dd      0               ; ds_flush_seq when the block went out
ds_room         dd      0               ; BlueSCSI free bytes, last status
ds_played       dd      0               ; frames, last status
ds_wait         dd      WAIT_MS         ; ms WAIT_BYTES take at the present format
ds_blk          dd      BLK             ; the most the BlueSCSI takes at once, last status
ds_waiting      dd      0               ; ms from the last status to the next, while ds_full
ds_stat_at      dd      0               ; system time of the last status
ds_shown        dd      0               ; the highest position given out: it never goes back
ds_fmt          db      4 dup (0)
ds_req          DNREQ   <>
ds_buf          db      64 dup (0)              ; a status, or a setting
ds_ring         db      RING dup (0)

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device DOCKSND, 1, 0, DOCKSND_Control, Undefined_Device_ID, \
        Undefined_Init_Order,, DS_PM_API

Begin_Control_Dispatch DOCKSND
        Control_Dispatch Sys_Dynamic_Device_Init, DS_Init
        Control_Dispatch Sys_Dynamic_Device_Exit, DS_Exit
End_Control_Dispatch DOCKSND

BeginProc DS_Init
        clc
        ret
EndProc DS_Init

; A command still out, or its event still due, would come back into freed code:
; refuse the unload then.
BeginProc DS_Exit
        cmp     ds_ev, 0
        jne     dsx_busy
        cmp     ds_state, ST_IDLE
        jne     dsx_busy
        call    ds_untimer
        cmp     ds_opened, 0
        je      dsx_out
        mov     ds_opened, 0
        push    esi
        mov     esi, ds_dcbp
        mov     ecx, 1
        mov     eax, ds_api
        call    dword ptr [eax+API_CLOSE]
        pop     esi
dsx_out:
        clc
        ret
dsx_busy:
        stc
        ret
EndProc DS_Exit

; DAYNAIOS's API and the first LUN whose INQUIRY vendor is "Dayna"; opens it.
; May block: called from the PM API at task time.
BeginProc ds_find_lun
        cmp     ds_opened, 0
        jne     dfl_out
        xor     eax, eax
        mov     edi, offset32 ds_ios_name
        VMMCall Get_DDB
        or      ecx, ecx
        jz      dfl_out
        mov     eax, DN_GET_API
        VMMCall Directed_Sys_Control
        cmp     eax, DN_GET_API                 ; untouched: no API
        je      dfl_out
        or      eax, eax
        jz      dfl_out
        mov     ds_api, eax
        xor     edx, edx
dfl_next:
        mov     eax, ds_api
        call    dword ptr [eax+API_NEXT_DCB]
        or      eax, eax
        jz      dfl_out
        mov     edx, eax
        cmp     dword ptr [eax].DCB_vendor_id, 'nyaD'
        jne     dfl_next
        cmp     byte ptr [eax].DCB_vendor_id+4, 'a'
        jne     dfl_next
        mov     ds_dcbp, eax
        mov     esi, eax
        mov     ecx, 1
        mov     eax, ds_api
        call    dword ptr [eax+API_OPEN]
        or      eax, eax
        jnz     dfl_out
        mov     ds_opened, 1
dfl_out:
        ret
EndProc ds_find_lun

ds_ios_name     db      'DAYNAIOS'

;------------------------------------------------------------------------------
; Protected-mode API.  In: ebp -> client registers.

BeginProc DS_PM_API
        movzx   eax, [ebp].Client_AX
        cmp     eax, 0
        je      dpa_version
        cmp     eax, 1
        je      dpa_open
        cmp     eax, 2
        je      dpa_write
        cmp     eax, 3
        je      dpa_status
        cmp     eax, 4
        je      dpa_reset
        cmp     eax, 5
        je      dpa_outputs
        cmp     eax, 6
        je      dpa_volume
        cmp     eax, 7
        je      dpa_call
        cmp     eax, 8
        je      dpa_pause
        mov     [ebp].Client_AX, -1
        ret
dpa_version:
        mov     [ebp].Client_AX, 2
        ret
dpa_pause:
        mov     al, byte ptr [ebp].Client_CX
        cmp     al, ds_paused
        je      dpa_paused
        mov     ds_paused, al
        mov     ds_pause_due, 1
        call    ds_schedule
dpa_paused:
        ret
dpa_call:
        mov     ds_call_due, 1
        call    ds_schedule
        ret
dpa_outputs:
        cmp     [ebp].Client_CX, 0
        je      dpa_outputs_last
        call    ds_find_lun
        mov     ds_ask, 1
        call    ds_schedule
dpa_outputs_last:
        movzx   eax, ds_out
        mov     [ebp].Client_CX, ax
        movzx   eax, ds_opened
        mov     [ebp].Client_DX, ax
        mov     eax, ds_seq
        and     eax, 7FFFh
        mov     [ebp].Client_AX, ax
        ret
dpa_volume:
        mov     al, byte ptr [ebp].Client_CX
        mov     ds_vol, al
        mov     al, byte ptr [ebp].Client_DX
        mov     ds_vol+1, al
        mov     [ebp].Client_AX, 0
        mov     ds_vol_due, 1
        call    ds_schedule
        ret
dpa_open:
        call    ds_find_lun
        mov     [ebp].Client_AX, 1
        cmp     ds_opened, 0
        je      dpa_out
        mov     ax, [ebp].Client_CX
        mov     word ptr ds_fmt, ax
        mov     ax, [ebp].Client_DX
        mov     word ptr ds_fmt+2, ax
        movzx   ecx, al                         ; bits
        shr     ecx, 3
        movzx   eax, ah                         ; channels
        imul    ecx, eax
        movzx   eax, word ptr ds_fmt
        imul    ecx, eax                        ; bytes a second
        mov     eax, WAIT_BYTES * 1000
        jecxz   dpa_slow
        xor     edx, edx
        div     ecx
        cmp     eax, 250
        jbe     dpa_wait
dpa_slow:
        mov     eax, 250
dpa_wait:
        mov     ds_wait, eax
        mov     [ebp].Client_AX, 0
        jmp     dpa_flush
dpa_reset:
        mov     [ebp].Client_AX, 0
dpa_flush:
        inc     ds_flush_seq                    ; a block in flight is no longer in the ring
        mov     ds_head, 0                      ; from the ring's start, so that blocks do not wrap
        mov     ds_tail, 0
        mov     ds_played, 0
        mov     ds_shown, 0
        mov     ds_full, 0
        mov     ds_paused, 0                    ; the format ends a pause on the BlueSCSI too
        mov     ds_pause_due, 0
        mov     ds_fmt_due, 1
        call    ds_schedule
dpa_out:
        ret
dpa_write:
        mov     [ebp].Client_AX, 0
        cmp     ds_opened, 0
        je      dpa_out
        mov     ax, (Client_ES shl 8) + Client_BX
        VMMCall Map_Flat
        cmp     eax, -1
        je      dpa_out
        mov     esi, eax
        movzx   ecx, [ebp].Client_CX
        mov     edx, RING
        sub     edx, ds_head
        add     edx, ds_tail                    ; room
        cmp     ecx, edx
        jbe     dpa_fits
        mov     ecx, edx
dpa_fits:
        mov     [ebp].Client_AX, cx
        jecxz   dpa_out
        mov     edx, ds_head
dpa_copy:
        mov     edi, edx
        and     edi, RING - 1
        mov     al, [esi]
        mov     ds_ring[edi], al
        inc     esi
        inc     edx
        loop    dpa_copy
        mov     ds_head, edx
        mov     ds_drain, DRAIN_N
        call    ds_schedule
        ret
; Between statuses the position is carried on at the sound's own rate: programs that keep time by it
; ask many times a second.
dpa_status:
        mov     eax, ds_played
        cmp     ds_full, 0
        je      dpa_pos
        cmp     ds_paused, 0
        jne     dpa_pos
        VMMCall Get_System_Time
        sub     eax, ds_stat_at
        cmp     eax, ds_waiting
        jbe     dpa_since
        mov     eax, ds_waiting
dpa_since:
        movzx   edx, word ptr ds_fmt
        mul     edx
        mov     ecx, 1000
        div     ecx
        add     eax, ds_played
dpa_pos:
        cmp     eax, ds_shown
        jae     dpa_shown
        mov     eax, ds_shown
dpa_shown:
        mov     ds_shown, eax
        mov     [ebp].Client_AX, ax
        shr     eax, 16
        mov     [ebp].Client_DX, ax
        mov     eax, ds_head
        sub     eax, ds_tail
        mov     [ebp].Client_CX, ax
        ret
EndProc DS_PM_API

;------------------------------------------------------------------------------
; The engine

; Schedules ds_event once.  Any context.  Keeps all registers.
BeginProc ds_schedule
        pushfd
        cli
        cmp     ds_ev, 0
        jne     dsc_out
        mov     ds_ev, 1
        push    esi
        push    edx
        mov     esi, offset32 ds_event
        xor     edx, edx
        VMMCall Schedule_Global_Event
        pop     edx
        pop     esi
dsc_out:
        popfd
        ret
EndProc ds_schedule

; DAYNAIOS completion, cdecl.  May run at interrupt time.
BeginProc ds_cb
        mov     ds_done, 1
        jmp     ds_schedule
EndProc ds_cb

; In: eax = milliseconds.
BeginProc ds_timer
        cmp     ds_th, 0
        jne     dtm_out
        push    esi
        push    edx
        xor     edx, edx
        mov     esi, offset32 ds_tick
        VMMCall Set_Global_Time_Out
        mov     ds_th, esi
        pop     edx
        pop     esi
dtm_out:
        ret
EndProc ds_timer

BeginProc ds_untimer
        push    esi
        xor     esi, esi
        xchg    esi, ds_th
        VMMCall Cancel_Time_Out
        pop     esi
        ret
EndProc ds_untimer

; Time-out.  Event time.
BeginProc ds_tick
        mov     ds_th, 0
        mov     ds_full, 0
        cmp     ds_paused, 0
        jne     dtk_paused                      ; nothing plays, so no room comes: going on asks
        pushad
        cmp     ds_state, ST_IDLE
        jne     dtk_out
        call    ds_send_status
dtk_out:
        popad
dtk_paused:
        ret
EndProc ds_tick

; Fills ds_req for 1C <al>, ecx bytes, direction bl (1 in, 2 out) and submits it, with its data
; in ds_buf (ds_submit) or at edx (ds_submit_at). CF set if DAYNAIOS refused.
BeginProc ds_submit
        mov     edx, offset32 ds_buf
        jmp     ds_submit_at
EndProc ds_submit

BeginProc ds_submit_at
        push    esi
        push    edi
        mov     edi, offset32 ds_req
        push    eax
        push    ecx
        mov     ecx, SIZE DNREQ
        xor     eax, eax
        rep     stosb
        pop     ecx
        pop     eax
        mov     esi, offset32 ds_req
        mov     [esi].dr_buffer, edx
        mov     edx, ds_dcbp
        mov     [esi].dr_dcb, edx
        mov     [esi].dr_cdblen, 6
        mov     [esi].dr_dir, bl
        mov     [esi].dr_len, ecx
        mov     [esi].dr_timeout, 5
        mov     [esi].dr_cdb, 1Ch
        mov     [esi].dr_cdb+1, al
        mov     [esi].dr_cdb+3, ch
        mov     [esi].dr_cdb+4, cl
        mov     [esi].dr_callback, offset32 ds_cb
        mov     ds_done, 0
        mov     eax, ds_api
        call    dword ptr [eax+API_SUBMIT]
        pop     edi
        pop     esi
        or      eax, eax
        jz      dsu_ok
        mov     ds_state, ST_IDLE
        stc
        ret
dsu_ok:
        clc
        ret
EndProc ds_submit_at

BeginProc ds_send_status
        mov     ds_ask, 0                       ; asked once: a failure is not repeated for it
        mov     ds_state, ST_STATUS
        mov     al, 40h
        mov     ecx, 64
        mov     bl, 1
        call    ds_submit
        jnc     dss_out
        mov     eax, WAIT_MS
        call    ds_timer
dss_out:
        ret
EndProc ds_send_status

; Starts the next command from idle: the format if owed, else a status if
; sound is waiting or the BlueSCSI is still playing.
BeginProc ds_next
        cmp     ds_opened, 0
        je      dnx_out
        cmp     ds_fmt_due, 0
        je      dnx_data
        mov     ds_fmt_due, 0
        mov     eax, dword ptr ds_fmt
        mov     dword ptr ds_buf, eax
        mov     ds_state, ST_FORMAT
        mov     al, 48h
        mov     ecx, 4
        mov     bl, 2
        call    ds_submit
        jnc     dnx_out
        mov     ds_fmt_due, 1
        mov     eax, WAIT_MS
        call    ds_timer
        ret
dnx_data:
        cmp     ds_vol_due, 0
        je      dnx_ask
        mov     ds_vol_due, 0
        mov     ax, word ptr ds_vol
        mov     word ptr ds_buf, ax
        mov     ds_state, ST_VOLUME
        mov     al, 48h
        mov     ecx, 2
        mov     bl, 2
        call    ds_submit                       ; refused: the next change sends it again
        jnc     dnx_out
dnx_ask:
        cmp     ds_pause_due, 0
        je      dnx_pause_ok
        mov     ds_pause_due, 0
        mov     al, ds_paused
        mov     ds_buf, al
        mov     ds_state, ST_PAUSE
        mov     al, 48h
        mov     ecx, 1
        mov     bl, 2
        call    ds_submit
        jnc     dnx_out
dnx_pause_ok:
        cmp     ds_call_due, 0
        je      dnx_asked
        mov     ds_call_due, 0
        mov     dword ptr ds_buf, 6             ; 6, then an address it does not use
        mov     dword ptr ds_buf+4, 0
        mov     ds_state, ST_CALL
        mov     al, 53h
        mov     ecx, 7
        mov     bl, 2
        call    ds_submit                       ; refused: the next declined sound asks again
        jnc     dnx_out
dnx_asked:
        cmp     ds_ask, 0
        jne     ds_send_status
        cmp     ds_paused, 0
        jne     dnx_out
        mov     eax, ds_head
        cmp     eax, ds_tail
        je      dnx_empty
        cmp     ds_full, 0
        je      ds_send_status
        cmp     ds_th, 0
        je      ds_send_status
        ret
dnx_empty:
        cmp     ds_drain, 0
        je      dnx_out
        dec     ds_drain
        mov     eax, DRAIN_MS
        call    ds_timer
dnx_out:
        ret
EndProc ds_next

; Sends the next block if the BlueSCSI has room for it; CF clear if one went.
BeginProc ds_send_block
        mov     ecx, ds_head
        sub     ecx, ds_tail
        jz      dsb_none
        cmp     ecx, ds_blk
        jbe     dsb_len
        mov     ecx, ds_blk
dsb_len:
        mov     edx, ds_tail
        and     edx, RING - 1
        mov     eax, RING
        sub     eax, edx                        ; bytes before the ring wraps
        cmp     ecx, eax
        jbe     dsb_whole
        mov     ecx, eax
dsb_whole:
        cmp     ecx, ds_room
        ja      dsb_none
        mov     ds_sent_n, ecx
        mov     eax, ds_flush_seq
        mov     ds_sent_seq, eax
        ; The bytes stay in the ring until ds_tail passes them. A reset can have the program write
        ; over them, but the format it sends next empties the BlueSCSI's buffer.
        lea     edx, ds_ring[edx]
        mov     ds_state, ST_SEND
        mov     al, 47h
        mov     bl, 2
        call    ds_submit_at
        ret
dsb_none:
        stc
        ret
EndProc ds_send_block

; Global event: completions and new work.  Event time.
BeginProc ds_event
        pushad
        mov     ds_ev, 0
        cmp     ds_state, ST_IDLE
        jne     dev_busy
        call    ds_next
        jmp     dev_out
dev_busy:
        cmp     ds_done, 0
        je      dev_out
        mov     ds_done, 0
        mov     al, ds_state
        mov     ds_state, ST_IDLE
        mov     ah, ds_req.dr_srb_status
        cmp     ah, 1
        je      dev_good
        cmp     ah, 12h
        je      dev_good
        ; Refused (a block with the buffer full) or failed: ask again later
        cmp     al, ST_FORMAT
        jne     dev_later
        mov     ds_fmt_due, 1
dev_later:
        mov     ds_room, 0
        mov     eax, WAIT_MS
        call    ds_timer
        jmp     dev_out
dev_good:
        cmp     ds_req.dr_scsi_status, 0
        jne     dev_later
        cmp     al, ST_STATUS
        je      dev_status
        cmp     al, ST_SEND
        je      dev_sent
        call    ds_next                         ; format set
        jmp     dev_out
dev_sent:
        mov     eax, ds_flush_seq
        cmp     eax, ds_sent_seq
        jne     dev_flushed
        mov     eax, ds_sent_n
        add     ds_tail, eax
        sub     ds_room, eax
        mov     al, ds_pause_due                ; not behind a whole buffer of blocks
        or      al, ds_vol_due
        jnz     dev_flushed
        call    ds_send_block
        jnc     dev_out
        mov     eax, ds_head
        cmp     eax, ds_tail
        jne     dev_wait
dev_flushed:
        call    ds_next
        jmp     dev_out
dev_status:
        mov     al, ds_buf+54
        mov     ds_out, al
        inc     ds_seq
        movzx   eax, word ptr ds_buf+52
        mov     ds_room, eax
        mov     ds_blk, BLK
        test    byte ptr ds_buf+55, 2
        jz      dev_blk
        mov     ds_blk, BLK_BIG
dev_blk:
        cmp     ds_fmt_due, 0
        jne     dev_flushed                     ; it counts the sound before the reset
        mov     eax, dword ptr ds_buf+56
        cmp     eax, ds_played
        jne     dev_playing
        or      eax, eax
        jz      dev_playing                     ; not begun: a headset may still be connecting
        mov     ecx, ds_head
        cmp     ecx, ds_tail
        jne     dev_playing
        mov     ecx, ds_room
        lea     edx, [ecx+1]
        test    edx, ecx                        ; empty: its size, a power of two, less 1
        jnz     dev_playing
        mov     ds_drain, 0                     ; all heard
dev_playing:
        mov     ds_played, eax
        VMMCall Get_System_Time
        mov     ds_stat_at, eax
        mov     al, ds_pause_due
        or      al, ds_vol_due
        jnz     dev_flushed
        call    ds_send_block
        jnc     dev_out
        mov     eax, ds_head
        cmp     eax, ds_tail
        je      dev_empty
dev_wait:
        mov     ds_full, 1                      ; no room yet
        mov     eax, ds_wait
        cmp     ds_blk, BLK
        je      dev_wait_set
        add     eax, eax                        ; the time BLK_BIG takes: twice WAIT_BYTES
dev_wait_set:
        lea     edx, [eax+50]                   ; the timer may be late
        mov     ds_waiting, edx
        call    ds_timer
        jmp     dev_out
dev_empty:
        call    ds_next
dev_out:
        popad
        ret
EndProc ds_event

VxD_LOCKED_CODE_ENDS

        end
