; DOCKWAV.COM - play a PCM WAV file through the BlueSCSI USB dock's sound chip, from DOS.
;
;   DOCKWAV file.wav
;
; Sends the format (vendor command 1C 48: rate, bits, channels) and then the sound in
; 512-byte blocks (1C 47) to the DaynaPORT LUN, target 5 LUN 1. The BlueSCSI takes a block
; whole or refuses it when its 16 KB buffer is full; a refused block is sent again after a
; timer tick, so nothing is skipped. Esc stops. Ends with the BlueSCSI's sound counters
; (1C 40 status, bytes 56-63). Needs bluescsi.ini DockSound = 1 and a DOS ASPI manager
; (T130ASPI.SYS), so it runs from a DOS-only boot entry; under Windows it refuses to run.
;
; 8086 instructions only.

.8086

code segment word public 'CODE'
  assume cs:code, ds:code, es:code, ss:code
  org 100h

start:
  jmp   main

entry       dd 0
target      db 5
lun         db 1
handle      dw 0
got         dw 0
at_         dw 0
data_off    dw 0
left_lo     dw 0
left_hi     dw 0
tag         dw 0
chans       dw 0
rate        dw 0
bits        dw 0
retries     dw 0
fmt         db 4 dup(0)
srb         db 96 dup(0)
buf         db 512 dup(0)
ten         dw 10

mgr_name    db 'SCSIMGR$', 0
m_usage     db 'Usage: DOCKWAV file.wav  (PCM, 8/16-bit, mono/stereo, 4000-48000 Hz)', 13, 10, '$'
m_inwin     db 'DOCKWAV: not under Windows. Run it from a DOS-only boot entry.', 13, 10, '$'
m_nomgr     db 'DOCKWAV: no ASPI manager (SCSIMGR$). Load T130ASPI.SYS first.', 13, 10, '$'
m_nofile    db 'DOCKWAV: cannot open the file.', 13, 10, '$'
m_notwav    db 'DOCKWAV: not a PCM WAV file this can play.', 13, 10, '$'
m_nofmt     db 'DOCKWAV: format refused (DockSound = 1 in bluescsi.ini? dock attached?)', 13, 10, '$'
m_full      db 'DOCKWAV: the BlueSCSI stopped taking sound.', 13, 10, '$'
m_esc       db 'DOCKWAV: stopped.', 13, 10, '$'
m_play      db 'DOCKWAV: playing $'
m_hz        db ' Hz, $'
m_bit       db '-bit, $'
m_ch        db ' channel(s)', 13, 10, '$'
m_sent      db 'DOCKWAV: sent, $'
m_resend    db ' resends while full', 13, 10, '$'
m_played    db 'Sound: $'
m_frames    db ' frames played, $'
m_short     db ' packets ran short (1 = the end of the sound)', 13, 10, '$'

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
  or    bx, ax
  jnz   pd_l
pd_out:
  pop   dx
  add   dl, '0'
  mov   ah, 2
  int   21h
  loop  pd_out
  ret
pdec32 endp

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

; Wait for the next BIOS timer tick (about 55 ms).
tick proc near
  push  ds
  mov   ax, 40h
  mov   ds, ax
  mov   ax, ds:[6Ch]
tk_l:
  cmp   ax, ds:[6Ch]
  je    tk_l
  pop   ds
  ret
tick endp

main:
  ; Under Windows (enhanced mode) the chip belongs to Windows' driver.
  mov   ax, 1600h
  int   2Fh
  test  al, 7Fh
  jz    in_dos
  print m_inwin
  quit  6
in_dos:
  ; file name from the command tail, NUL-terminated in place
  mov   si, 81h
skip_sp:
  lodsb
  cmp   al, ' '
  je    skip_sp
  cmp   al, 13
  jne   have_name
  print m_usage
  quit  1
have_name:
  lea   dx, [si-1]
name_l:
  lodsb
  cmp   al, ' '
  je    name_end
  cmp   al, 13
  jne   name_l
name_end:
  mov   byte ptr [si-1], 0
  push  dx

  mov   ax, 3D00h               ; ASPI entry point from SCSIMGR$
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
  pop   dx
  mov   ax, 3D00h
  int   21h
  jnc   opened
  print m_nofile
  quit  2
opened:
  mov   handle, ax
  mov   bx, ax
  mov   ah, 3Fh
  mov   cx, 512
  mov   dx, offset buf
  int   21h
  jc    not_wav
  mov   got, ax
  cmp   ax, 44
  jb    not_wav
  cmp   word ptr buf, 'IR'      ; "RIFF"
  jne   not_wav
  cmp   word ptr buf+8, 'AW'    ; "WAVE"
  jne   not_wav

  mov   at_, 12                 ; chunks: "fmt " then "data", within the first 512 bytes
chunk:
  mov   bx, at_
  mov   ax, bx
  add   ax, 8
  cmp   ax, got
  ja    not_wav
  cmp   word ptr buf[bx], 'mf'  ; "fmt "
  jne   not_fmt
  cmp   word ptr buf[bx+2], ' t'
  jne   not_fmt
  mov   ax, word ptr buf[bx+8]
  mov   tag, ax
  mov   ax, word ptr buf[bx+10]
  mov   chans, ax
  cmp   word ptr buf[bx+14], 0  ; rate above 65535
  jne   not_wav
  mov   ax, word ptr buf[bx+12]
  mov   rate, ax
  mov   ax, word ptr buf[bx+22]
  mov   bits, ax
  jmp   next_chunk
not_fmt:
  cmp   word ptr buf[bx], 'ad'  ; "data"
  jne   next_chunk
  cmp   word ptr buf[bx+2], 'at'
  jne   next_chunk
  mov   ax, word ptr buf[bx+4]
  mov   left_lo, ax
  mov   ax, word ptr buf[bx+6]
  mov   left_hi, ax
  lea   ax, [bx+8]
  mov   data_off, ax
  jmp   chunks_done
next_chunk:
  mov   ax, word ptr buf[bx+4]  ; chunk length, padded to even
  inc   ax
  and   ax, 0FFFEh
  add   ax, 8
  add   at_, ax
  jmp   chunk
chunks_done:
  cmp   tag, 1
  jne   not_wav
  cmp   bits, 8
  je    bits_ok
  cmp   bits, 16
  jne   not_wav
bits_ok:
  cmp   chans, 1
  je    ch_ok
  cmp   chans, 2
  jne   not_wav
ch_ok:
  cmp   rate, 4000
  jb    not_wav
  cmp   rate, 48000
  jbe   wav_ok
not_wav:
  print m_notwav
  quit  3

wav_ok:
  print m_play
  mov   ax, rate
  xor   dx, dx
  call  pdec32
  print m_hz
  mov   ax, bits
  xor   dx, dx
  call  pdec32
  print m_bit
  mov   ax, chans
  xor   dx, dx
  call  pdec32
  print m_ch

  mov   ax, rate
  mov   word ptr fmt, ax
  mov   al, byte ptr bits
  mov   fmt+2, al
  mov   al, byte ptr chans
  mov   fmt+3, al
  mov   al, 48h
  mov   di, offset fmt
  mov   cx, 4
  mov   bl, 10h
  call  dock_cmd
  jnc   fmt_ok
  print m_nofmt
  quit  5
fmt_ok:
  mov   ax, 4200h               ; to the start of the sound data
  mov   bx, handle
  xor   cx, cx
  mov   dx, data_off
  int   21h

play:
  mov   ax, left_lo
  or    ax, left_hi
  jz    played
  mov   ah, 1                   ; Esc stops
  int   16h
  jz    no_key
  xor   ah, ah
  int   16h
  cmp   al, 27
  jne   no_key
  print m_esc
  jmp   status
no_key:
  mov   cx, 512
  cmp   left_hi, 0
  jne   rd
  cmp   left_lo, cx
  jae   rd
  mov   cx, left_lo
rd:
  mov   ah, 3Fh
  mov   bx, handle
  mov   dx, offset buf
  int   21h
  jc    played
  or    ax, ax
  jz    played
  mov   got, ax
  mov   si, 0                   ; consecutive refusals of this block
send:
  mov   al, 47h
  mov   di, offset buf
  mov   cx, got
  mov   bl, 10h
  call  dock_cmd
  jnc   sent
  inc   retries
  inc   si
  cmp   si, 200                 ; about 11 s without room
  jb    wait_room
  print m_full
  jmp   status
wait_room:
  call  tick
  jmp   send
sent:
  mov   ax, got
  sub   left_lo, ax
  sbb   left_hi, 0
  jmp   play

played:
  print m_sent
  mov   ax, retries
  xor   dx, dx
  call  pdec32
  print m_resend
  mov   cx, 18 * 3              ; let the buffer play out, up to 3 s
drain:
  push  cx
  call  tick
  pop   cx
  loop  drain

status:
  mov   al, 40h
  mov   di, offset buf
  mov   cx, 64
  mov   bl, 08h
  call  dock_cmd
  jc    done
  print m_played
  mov   ax, word ptr buf+56
  mov   dx, word ptr buf+58
  call  pdec32
  print m_frames
  mov   ax, word ptr buf+60
  mov   dx, word ptr buf+62
  call  pdec32
  print m_short
done:
  mov   bx, handle
  mov   ah, 3Eh
  int   21h
  quit  0

code ends
end start
