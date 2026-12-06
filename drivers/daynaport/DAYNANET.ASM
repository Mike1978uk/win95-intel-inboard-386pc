;******************************************************************************
;
;   DAYNANET.VXD - NDIS 3.0 Ethernet driver for the DaynaPORT (#50)
;   https://github.com/Mike1978uk/win95-intel-inboard-386pc
;
;   Talks to the DaynaPORT (BlueSCSI, ZuluSCSI, or the 86Box model) through
;   DAYNAIOS.VXD's ring-0 API, so it works behind any Windows 95 SCSI adapter.
;   Uses DaynaPORT+ block-mode READs when the firmware has them; stock
;   firmware gets the plain multi-packet READ.
;
;   The DaynaPORT cannot interrupt the host the normal way: frames wait in its
;   queue until a READ. DaynaPORT+ READs ask for the doorbell (CDB[5] bit 4,
;   our SCSI ID in CDB[2]): an empty queue answers at once marked armed, and
;   the target raises a selection interrupt when a frame arrives. An adapter
;   driver that parks the armed READ until then (T130X) returns it only with
;   a frame, after its timeout, or to let a send through, and the next READ
;   goes at once. Otherwise an empty READ waits, doubling from POLL_MIN to
;   POLL_MAX ms; traffic or a send polls again at once. A READ and a send
;   may be in flight together.
;
;   DAYNAIOS completions can arrive at interrupt time, so they only schedule
;   a VMM global event; all NDIS calls are made from that event or from NDIS.
;
;   Registry (Advanced tab): ScsiTarget, ScsiLun. Absent = the first device
;   whose INQUIRY vendor is "Dayna".
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vmmreg.inc
        include netvxd.inc
        include vwin32.inc
        include ndis.inc
        include blockdev.inc
        include dcb.inc
        .list

DN_GET_API      equ     70000000h + 'DN'        ; DAYNAIOS private Sys_Control

POLL_MIN        equ     4
POLL_MAX        equ     32
RX_SIZE         equ     4096
TX_SIZE         equ     8192            ; five full frames with their headers
MAX_OPENS       equ     4
MAX_MCAST       equ     16
ETH_HDR         equ     14
ETH_MIN         equ     60
ETH_MAX         equ     1514
RX_REC_MAX      equ     ETH_MAX + 4     ; the firmware never sends a longer record

HOST_ID         equ     7       ; ours on the bus: the doorbell selects it
BELL_PARKED_MS  equ     500     ; an armed empty READ slower than this was parked

FILTERS_OK      equ     2Fh     ; directed, multicast, all multicast, broadcast, promiscuous

; DAYNAIOS request block (see DAYNAIOS.ASM)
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

API_NEXT_DCB    equ     4
API_OPEN        equ     8
API_SUBMIT      equ     12

; NDIS 3.0 retail layouts (NDIS_STDCALL)
NB_NEXT         equ     0
NB_VA           equ     4
NB_LENGTH       equ     12
NP_HEAD         equ     8
NP_MAC_NEXT     equ     36      ; MacReserved: our send queue link
NP_MAC_OPEN     equ     40      ; and the binding that sent it
RQ_TYPE         equ     16
RQ_OID          equ     20
RQ_BUF          equ     24
RQ_LEN          equ     28
RQ_DONE         equ     32      ; BytesWritten / BytesRead
RQ_NEEDED       equ     36

OPEN    struc
op_used         dd      ?
op_binding      dd      ?
op_filter       dd      ?
op_got          dd      ?
OPEN    ends

;------------------------------------------------------------------------------

VxD_LOCKED_DATA_SEG

; NDIS_MAC_CHARACTERISTICS. The DDK builds NDIS with /Zp (byte packing): no pad
; after the version bytes, so NDIS takes the name pointer from +32h.
nd_chars        db      3, 0
                dd      0
                dd      offset32 ND_Open
                dd      offset32 ND_Close
                dd      offset32 ND_Send
                dd      offset32 ND_Transfer
                dd      offset32 ND_Reset
                dd      offset32 ND_Request
                dd      offset32 ND_QueryGlobal
                dd      offset32 ND_Unload
                dd      offset32 ND_AddAdapter
                dd      offset32 ND_RemoveAdapter
                dw      9, 9            ; NDIS_STRING_CONST: the length counts the terminator
                dd      offset32 nd_name
nd_chars_len    equ     $ - nd_chars
nd_name         db      'DAYNANET', 0

kw_target       dw      10, 11
                dd      offset32 kw_target_s
kw_target_s     db      'ScsiTarget', 0
kw_lun          dw      7, 8
                dd      offset32 kw_lun_s
kw_lun_s        db      'ScsiLun', 0

nd_inited       db      0
nd_block        db      0       ; DaynaPORT+ block-mode READs
nd_up           db      0
nd_rbusy        db      0
nd_wbusy        db      0
nd_rdone        db      0
nd_wdone        db      0
nd_ev           db      0
nd_poll         db      0
nd_synced       db      0
nd_rwake        db      0       ; a send went while the READ was out
nd_paused       db      0       ; DeviceIoControl 2: no READs, sends fail
nd_renable      db      0       ; 1: ENABLE owed, 2: ENABLE out in place of a READ
nd_padw         db      0       ; firmware takes a WRITE padded to whole blocks
                db      0

nd_status       dd      0
nd_stage        dd      0       ; how far start-up got (DeviceIoControl 1)
nd_reg_status   dd      0
nd_hkey         dd      0
nd_key_s        db      'Software\DaynaPORT+', 0
nd_val_s        db      'Start', 0
                db      0, 0
nd_init_ms      dd      0       ; system time at load: tells a boot load from one by DeviceIoControl
nd_wrapper      dd      0
nd_machandle    dd      0
nd_adapter      dd      0
nd_cfg          dd      0
nd_param        dd      0
nd_api          dd      0
nd_dcb          dd      0
nd_sem          dd      0
nd_sync_th      dd      0
nd_th           dd      0
nd_delay        dd      0
nd_rxbuf        dd      0
nd_txbuf        dd      0
nd_want_t       dd      -1
nd_want_l       dd      -1
nd_txq_head     dd      0
nd_wcount       dd      0       ; packets in the WRITE out
nd_txq_tail     dd      0
nd_cur_frame    dd      0
nd_cur_len      dd      0
nd_req          DNREQ   <>      ; READs, and the start-up commands
nd_wreq         DNREQ   <>      ; sends
nd_rstart       dd      0       ; system time the READ went
nd_reads        dd      0       ; READs sent (DeviceIoControl 1, +24 on)
nd_parked       dd      0       ; empty armed READs held by the adapter driver
nd_quick        dd      0       ; empty armed READs answered at once
nd_wakes        dd      0       ; READs handed back for a send
nd_sdcb         dd      0       ; nd_sync's target
nd_fwd_dcb      dd      0       ; another LU of the same target, for sends forwarded by T130X
nd_opens        OPEN    MAX_OPENS dup (<0, 0, 0, 0>)
nd_mc_count     dd      0
nd_mc           db      MAX_MCAST * 6 dup (0)
nd_info         db      44 dup (0)      ; NDIS_ADAPTER_INFORMATION, all zero

; Values returned by OID queries.  Table: OID, address, size.
nd_mac          db      6 dup (0), 0, 0
nd_xmit_ok      dd      0
nd_rcv_ok       dd      0
nd_xmit_err     dd      0
nd_rcv_err      dd      0
nd_rcv_nobuf    dd      0
nd_zero         dd      0
nd_medium       dd      0               ; NdisMedium802_3
nd_frame        dd      ETH_MAX - ETH_HDR
nd_speed        dd      100000          ; 10 Mbit/s in 100 bit/s units
nd_txspace      dd      ETH_MAX
nd_rxspace      dd      RX_SIZE
nd_total        dd      ETH_MAX
nd_vendor       db      00h, 80h, 19h, 0
nd_version      dw      0300h, 0
nd_mac_opts     dd      0Fh             ; copy lookahead, serialised, transfers not pend, no loopback
nd_mc_max       dd      MAX_MCAST
nd_desc         db      'DaynaPORT+ SCSI/Link - github.com/Mike1978uk/win95-intel-inboard-386pc', 0
nd_desc_len     equ     $ - nd_desc

nd_oid_table    label   dword
        dd      00010102h, offset32 nd_zero, 4          ; GEN_HARDWARE_STATUS: ready
        dd      00010103h, offset32 nd_medium, 4        ; GEN_MEDIA_SUPPORTED
        dd      00010104h, offset32 nd_medium, 4        ; GEN_MEDIA_IN_USE
        dd      00010105h, offset32 nd_frame, 4         ; GEN_MAXIMUM_LOOKAHEAD
        dd      00010106h, offset32 nd_frame, 4         ; GEN_MAXIMUM_FRAME_SIZE
        dd      00010107h, offset32 nd_speed, 4         ; GEN_LINK_SPEED
        dd      00010108h, offset32 nd_txspace, 4       ; GEN_TRANSMIT_BUFFER_SPACE
        dd      00010109h, offset32 nd_rxspace, 4       ; GEN_RECEIVE_BUFFER_SPACE
        dd      0001010Ah, offset32 nd_total, 4         ; GEN_TRANSMIT_BLOCK_SIZE
        dd      0001010Bh, offset32 nd_total, 4         ; GEN_RECEIVE_BLOCK_SIZE
        dd      0001010Ch, offset32 nd_vendor, 4        ; GEN_VENDOR_ID
        dd      0001010Dh, offset32 nd_desc, nd_desc_len ; GEN_VENDOR_DESCRIPTION
        dd      0001010Fh, offset32 nd_frame, 4         ; GEN_CURRENT_LOOKAHEAD
        dd      00010110h, offset32 nd_version, 2       ; GEN_DRIVER_VERSION
        dd      00010111h, offset32 nd_total, 4         ; GEN_MAXIMUM_TOTAL_SIZE
        dd      00010113h, offset32 nd_mac_opts, 4      ; GEN_MAC_OPTIONS
        dd      00020101h, offset32 nd_xmit_ok, 4       ; GEN_XMIT_OK
        dd      00020102h, offset32 nd_rcv_ok, 4        ; GEN_RCV_OK
        dd      00020103h, offset32 nd_xmit_err, 4      ; GEN_XMIT_ERROR
        dd      00020104h, offset32 nd_rcv_err, 4       ; GEN_RCV_ERROR
        dd      00020105h, offset32 nd_rcv_nobuf, 4     ; GEN_RCV_NO_BUFFER
        dd      01010101h, offset32 nd_mac, 6           ; 802_3_PERMANENT_ADDRESS
        dd      01010102h, offset32 nd_mac, 6           ; 802_3_CURRENT_ADDRESS
        dd      01010104h, offset32 nd_mc_max, 4        ; 802_3_MAXIMUM_LIST_SIZE
        dd      01020101h, offset32 nd_zero, 4          ; 802_3_RCV_ERROR_ALIGNMENT
        dd      01020102h, offset32 nd_zero, 4          ; 802_3_XMIT_ONE_COLLISION
        dd      01020103h, offset32 nd_zero, 4          ; 802_3_XMIT_MORE_COLLISIONS
nd_oid_count    equ     ($ - nd_oid_table) / 12
OID_SUPPORTED   equ     00010101h
OID_FILTER      equ     0001010Eh
OID_PROTO_OPTS  equ     00010112h
OID_MC_LIST     equ     01010103h

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device DAYNANET, 3, 10, DAYNANET_Control, Undefined_Device_ID, MAC_Init_Order

Begin_Control_Dispatch DAYNANET
        Control_Dispatch Device_Init, ND_Init
        Control_Dispatch Sys_Dynamic_Device_Init, ND_Init
        Control_Dispatch W32_DEVICEIOCONTROL, ND_Ioctl
        Control_Dispatch Sys_VM_Terminate, ND_Stop
        Control_Dispatch System_Exit, ND_Stop
        Control_Dispatch Sys_Dynamic_Device_Exit, ND_Stop
End_Control_Dispatch DAYNANET

BeginProc ND_Init
        cmp     nd_inited, 0
        jne     ndi_ok
        inc     nd_inited
        mov     nd_stage, 1
        VMMCall Get_System_Time
        mov     nd_init_ms, eax
        VxDCall NdisGetVersion                  ; is NDIS.VXD loaded?
        jc      ndi_fail
        push    0
        push    0
        push    0
        push    offset32 nd_wrapper
        VxDCall NdisInitializeWrapper
        mov     nd_stage, 2
        push    nd_chars_len
        push    offset32 nd_chars
        push    0
        push    nd_wrapper
        push    offset32 nd_machandle
        push    offset32 nd_status
        VxDCall NdisRegisterMac
        mov     eax, nd_status
        mov     nd_reg_status, eax
        cmp     nd_status, NDIS_STATUS_SUCCESS
        jne     ndi_fail
ndi_ok:
        clc
        ret
ndi_fail:
        stc
        ret
EndProc ND_Init

;------------------------------------------------------------------------------
; Adapter

; AddAdapter(MacMacContext, WrapperConfigurationContext, AdapterName), stdcall.
; Leaves the start-up stage in HKLM\Software\DaynaPORT+ "Start" (stage, NDIS status):
; when AddAdapter fails NDIS unloads the driver, and DeviceIoControl cannot ask it.
BeginProc nd_log_stage
        push    offset32 nd_hkey
        push    offset32 nd_key_s
        push    HKEY_LOCAL_MACHINE
        VMMCall _RegCreateKey
        add     esp, 12
        or      eax, eax
        jnz     nls_out
        push    8
        push    offset32 nd_stage
        push    REG_BINARY
        push    0
        push    offset32 nd_val_s
        push    nd_hkey
        VMMCall _RegSetValueEx
        add     esp, 24
        push    nd_hkey
        VMMCall _RegCloseKey
        add     esp, 4
nls_out:
        ret
EndProc nd_log_stage

BeginProc ND_AddAdapter
        push    ebp
        mov     ebp, esp
        push    ebx
        push    esi
        push    edi
        mov     nd_stage, 10
        cmp     nd_dcb, 0                       ; one DaynaPORT per machine
        jne     naa_fail

        ; Find DAYNAIOS and its API.
        xor     eax, eax
        mov     edi, offset32 nd_name           ; 'DAYNANET' -> 'DAYNAIOS'
        mov     dword ptr [edi+4], 'SOIA'
        VMMCall Get_DDB
        mov     dword ptr [edi+4], 'TENA'
        or      ecx, ecx
        jz      naa_fail
        mov     eax, DN_GET_API
        VMMCall Directed_Sys_Control
        cmp     eax, DN_GET_API                 ; untouched: no API
        je      naa_fail
        or      eax, eax
        jz      naa_fail
        mov     nd_api, eax
        mov     nd_stage, 11

        ; Optional SCSI ID and LUN from the registry.
        push    dword ptr [ebp+12]
        push    offset32 nd_cfg
        push    offset32 nd_status
        VxDCall NdisOpenConfiguration
        cmp     nd_status, NDIS_STATUS_SUCCESS
        jne     naa_find
        mov     esi, offset32 kw_target
        call    nd_read_int
        mov     nd_want_t, eax
        mov     esi, offset32 kw_lun
        call    nd_read_int
        mov     nd_want_l, eax
        push    nd_cfg
        VxDCall NdisCloseConfiguration

naa_find:
        xor     edx, edx
naa_next:
        mov     eax, nd_api
        call    dword ptr [eax+API_NEXT_DCB]
        or      eax, eax
        jz      naa_fail
        mov     edx, eax
        mov     ecx, nd_want_t
        cmp     ecx, 7
        ja      naa_by_name
        cmp     [eax].DCB_scsi_target_id, cl
        jne     naa_next
        mov     ecx, nd_want_l
        cmp     ecx, 7
        ja      naa_found                       ; ID given, LUN not: LUN 0 or any
        cmp     [eax].DCB_scsi_lun, cl
        jne     naa_next
        jmp     naa_found
naa_by_name:
        cmp     dword ptr [eax].DCB_vendor_id, 'nyaD'
        jne     naa_next
        cmp     byte ptr [eax].DCB_vendor_id+4, 'a'
        jne     naa_next
naa_found:
        mov     nd_dcb, eax
        mov     nd_sdcb, eax
        mov     nd_stage, 12

        VMMCall _HeapAllocate, <RX_SIZE + TX_SIZE, HEAPZEROINIT>
        or      eax, eax
        jz      naa_nodcb
        mov     nd_rxbuf, eax
        add     eax, RX_SIZE
        mov     nd_txbuf, eax
        xor     ecx, ecx
        VMMCall Create_Semaphore
        jc      naa_nodcb
        mov     nd_sem, eax

        mov     esi, nd_dcb
        mov     ecx, 2
        mov     eax, nd_api
        call    dword ptr [eax+API_OPEN]
        or      eax, eax
        jnz     naa_nodcb
        mov     nd_stage, 13

        ; DaynaPORT+ capability page: byte 8 bit 0 = block-mode READs.
        mov     eax, 0C00112h                   ; INQUIRY EVPD page C0h
        mov     edx, 16                         ; allocation length in byte 4
        mov     ecx, 16
        mov     bl, 1
        call    nd_sync
        jc      naa_mac
        mov     esi, nd_rxbuf
        cmp     byte ptr [esi+1], 0C0h
        jne     naa_mac
        test    byte ptr [esi+8], 1
        jz      naa_mac
        mov     nd_block, 1
naa_mac:
        mov     nd_stage, 14
        mov     eax, 09h                        ; read MAC and statistics
        mov     edx, 18
        mov     ecx, 18
        mov     bl, 1
        call    nd_sync
        jc      naa_nodcb
        mov     esi, nd_rxbuf
        mov     eax, [esi]
        mov     dword ptr nd_mac, eax
        mov     ax, [esi+4]
        mov     word ptr nd_mac+4, ax
        mov     nd_stage, 15
        mov     eax, 0Eh                        ; enable: also empties the queue
        mov     edx, 80h SHL 8
        xor     ecx, ecx
        mov     bl, 0
        call    nd_sync
        jc      naa_nodcb


        ; Firmware without the page: a block-mode READ of an empty queue
        ; returns 128 zero bytes on DaynaPORT+, 6 on stock.
        cmp     nd_block, 0
        jne     naa_register
        mov     eax, 08h
        mov     edx, (0E0h SHL 8) OR (RX_SIZE AND 0FFh)
        mov     ecx, RX_SIZE
        mov     bl, 1
        mov     nd_req.dr_cdb+3, RX_SIZE SHR 8
        call    nd_sync_keep3
        jc      naa_register
        cmp     nd_req.dr_xfer, 128
        jne     naa_register
        mov     esi, nd_rxbuf
        cmp     word ptr [esi], 0
        jne     naa_register
        mov     nd_block, 1

naa_register:
        ; Our firmware's counters (1C 7F) end with feature bits at +54; older
        ; firmware answers 54 bytes, or rejects the command.
        cmp     nd_block, 0
        je      naa_feat_done
        mov     eax, 7F1Ch
        mov     edx, 56
        mov     ecx, 56
        mov     bl, 1
        call    nd_sync
        jc      naa_feat_done
        cmp     nd_req.dr_xfer, 55
        jb      naa_feat_done
        mov     eax, nd_rxbuf
        test    byte ptr [eax+54], 01h
        setnz   nd_padw
naa_feat_done:
        call    nd_find_fwd
        mov     nd_stage, 16
        push    offset32 nd_info
        push    dword ptr [ebp+16]
        push    dword ptr [ebp+12]
        push    offset32 nd_dcb                 ; adapter context: NDIS refuses zero
        push    nd_machandle
        push    offset32 nd_adapter
        VxDCall NdisRegisterAdapter
        mov     nd_reg_status, eax
        or      eax, eax
        jnz     naa_nodcb
        mov     nd_stage, 17
        mov     nd_up, 1
        mov     nd_poll, 1
        call    nd_schedule
        xor     eax, eax
        jmp     naa_out
naa_nodcb:
        mov     nd_dcb, 0
naa_fail:
        mov     eax, NDIS_STATUS_FAILURE
naa_out:
        push    eax
        call    nd_log_stage
        pop     eax
        pop     edi
        pop     esi
        pop     ebx
        pop     ebp
        ret     12
EndProc ND_AddAdapter

; In: esi = keyword.  Out: eax = value, or -1 if absent.
BeginProc nd_read_int
        push    0                               ; NdisParameterInteger
        push    esi
        push    nd_cfg
        push    offset32 nd_param
        push    offset32 nd_status
        VxDCall NdisReadConfiguration
        or      eax, -1
        cmp     nd_status, NDIS_STATUS_SUCCESS
        jne     nri_out
        mov     eax, nd_param
        mov     eax, [eax+4]                    ; ParameterData.IntegerData
nri_out:
        ret
EndProc nd_read_int

; Runs one command and waits for it; only for AddAdapter.
; In: eax = CDB bytes 0-3 (byte 0 = opcode), edx = CDB bytes 4-5 (dl, dh),
;     ecx = length, bl = direction.  Out: carry set if it failed.
BeginProc nd_sync
        mov     dword ptr nd_req.dr_cdb, eax
nd_sync_keep3   label   near                    ; caller set dr_cdb+3 itself
        mov     byte ptr nd_req.dr_cdb, al
        mov     word ptr nd_req.dr_cdb+4, dx
        mov     nd_req.dr_len, ecx
        mov     nd_req.dr_dir, bl
        mov     nd_req.dr_cdblen, 6
        mov     nd_req.dr_timeout, 5
        mov     eax, nd_sdcb
        mov     nd_req.dr_dcb, eax
        mov     eax, nd_rxbuf
        mov     nd_req.dr_buffer, eax
        mov     nd_req.dr_callback, offset32 nd_sync_cb
        mov     nd_synced, 0
        push    esi
        mov     esi, offset32 nd_req
        mov     eax, nd_api
        call    dword ptr [eax+API_SUBMIT]
        pop     esi
        or      eax, eax
        jnz     nds_fail
        push    esi
        mov     eax, 8000                       ; never hang the boot on a lost reply
        xor     edx, edx
        mov     esi, offset32 nd_sync_to
        VMMCall Set_Global_Time_Out
        mov     nd_sync_th, esi
        mov     eax, nd_sem
        mov     ecx, Block_Svc_Ints OR Block_Enable_Ints
        VMMCall Wait_Semaphore
        mov     esi, nd_sync_th
        VMMCall Cancel_Time_Out
        pop     esi
        cmp     nd_synced, 1
        jne     nds_fail
        mov     al, nd_req.dr_srb_status
        cmp     al, 1                           ; SRB_STATUS_SUCCESS
        je      nds_ok
        cmp     al, 12h                         ; short transfer: normal here
        jne     nds_fail
nds_ok:
        clc
        ret
nds_fail:
        stc
        ret
EndProc nd_sync

BeginProc nd_sync_cb
        mov     al, 1
        jmp     nd_sync_wake
EndProc nd_sync_cb

BeginProc nd_sync_to
        mov     al, 2
nd_sync_wake    label   near
        pushfd
        cli
        cmp     nd_synced, 0
        jne     nsw_out
        mov     nd_synced, al
        mov     eax, nd_sem
        VMMCall Signal_Semaphore_No_Switch
nsw_out:
        popfd
        ret
EndProc nd_sync_to

; No READ may reach IOS once Windows starts to shut down, and nothing may reach
; NDIS: a READ parked in T130X still completes up to 2 s later, after the
; protocols are gone.
BeginProc ND_Stop
        mov     nd_up, 0
        mov     nd_paused, 1
        call    nd_untimer
        clc
        ret
EndProc ND_Stop

; RemoveAdapter(MacAdapterContext)
BeginProc ND_RemoveAdapter
        mov     nd_up, 0
        call    nd_untimer
        push    nd_adapter
        VxDCall NdisDeregisterAdapter
        ret     4
EndProc ND_RemoveAdapter

BeginProc ND_Unload
        ret     4
EndProc ND_Unload

BeginProc ND_Reset
        xor     eax, eax
        ret     4
EndProc ND_Reset

;------------------------------------------------------------------------------
; Bindings

; Open(OpenErrorStatus, MacBindingHandle*, SelectedMediumIndex*, MediumArray,
;      MediumArraySize, NdisBindingContext, MacAdapterContext, OpenOptions, AddressingInfo)
BeginProc ND_Open
        push    esi
        push    edi
        mov     esi, [esp+24]                   ; MediumArray
        mov     ecx, [esp+28]
        xor     edx, edx
ndo_medium:
        cmp     edx, ecx
        jae     ndo_nomedium
        cmp     dword ptr [esi+edx*4], 0        ; NdisMedium802_3
        je      ndo_slot
        inc     edx
        jmp     ndo_medium
ndo_slot:
        mov     edi, offset32 nd_opens
        mov     ecx, MAX_OPENS
ndo_find:
        cmp     [edi].op_used, 0
        je      ndo_take
        add     edi, size OPEN
        loop    ndo_find
        mov     eax, NDIS_STATUS_RESOURCES
        jmp     ndo_out
ndo_take:
        mov     eax, [esp+20]
        mov     [eax], edx
        mov     eax, [esp+32]
        mov     [edi].op_binding, eax
        mov     [edi].op_filter, 0
        mov     [edi].op_got, 0
        mov     [edi].op_used, 1
        mov     eax, [esp+16]
        mov     [eax], edi
        xor     eax, eax
        jmp     ndo_out
ndo_nomedium:
        mov     eax, NDIS_STATUS_UNSUPPORTED_MEDIA
ndo_out:
        pop     edi
        pop     esi
        ret     36
EndProc ND_Open

BeginProc ND_Close
        mov     eax, [esp+4]
        mov     [eax].op_filter, 0
        mov     [eax].op_used, 0
        xor     eax, eax
        ret     4
EndProc ND_Close

;------------------------------------------------------------------------------
; Send

; Send(MacBindingHandle, Packet): queued; completed after the WRITE.
BeginProc ND_Send
        mov     eax, [esp+8]
        mov     ecx, [esp+4]
        mov     [eax+NP_MAC_OPEN], ecx
        mov     dword ptr [eax+NP_MAC_NEXT], 0
        pushfd
        cli
        mov     ecx, nd_txq_tail
        jecxz   nss_empty
        mov     [ecx+NP_MAC_NEXT], eax
        jmp     nss_linked
nss_empty:
        mov     nd_txq_head, eax
nss_linked:
        mov     nd_txq_tail, eax
        popfd
        call    nd_schedule
        mov     eax, NDIS_STATUS_PENDING
        ret     8
EndProc ND_Send

; Copies a packet.  In: eax = packet, edi = where.
; Out: ecx = frame length (padded to ETH_MIN), carry set if too long.
BeginProc nd_gather
        push    esi
        push    edi
        push    ebx
        mov     ebx, [eax+NP_HEAD]
        xor     edx, edx                        ; bytes so far
ndg_buf:
        or      ebx, ebx
        jz      ndg_pad
        mov     ecx, [ebx+NB_LENGTH]
        add     edx, ecx
        cmp     edx, ETH_MAX
        ja      ndg_long
        mov     esi, [ebx+NB_VA]
        rep     movsb
        mov     ebx, [ebx+NB_NEXT]
        jmp     ndg_buf
ndg_pad:
        mov     ecx, ETH_MIN
        sub     ecx, edx
        jbe     ndg_done
        xor     eax, eax
        rep     stosb
        mov     edx, ETH_MIN
ndg_done:
        mov     ecx, edx
        clc
        jmp     ndg_out
ndg_long:
        stc
ndg_out:
        pop     ebx
        pop     edi
        pop     esi
        ret
EndProc nd_gather

;------------------------------------------------------------------------------
; The request engine

; Schedules nd_event once.  Any context.  Keeps all registers.
BeginProc nd_schedule
        pushfd
        cli
        cmp     nd_ev, 0
        jne     nsc_out
        mov     nd_ev, 1
        push    esi
        push    edx
        mov     esi, offset32 nd_event
        xor     edx, edx
        VMMCall Schedule_Global_Event
        pop     edx
        pop     esi
nsc_out:
        popfd
        ret
EndProc nd_schedule

; DAYNAIOS completion, cdecl, [esp+4] = DNREQ.  May run at interrupt time.
BeginProc nd_cb
        cmp     dword ptr [esp+4], offset32 nd_wreq
        je      ncb_w
        mov     nd_rdone, 1
        jmp     nd_schedule
ncb_w:
        mov     nd_wdone, 1
        jmp     nd_schedule
EndProc nd_cb

; Poll timer: VMM time-out callback, interrupt time.
BeginProc nd_tick
        mov     nd_th, 0
        mov     nd_poll, 1
        jmp     nd_schedule
EndProc nd_tick

BeginProc nd_untimer
        push    esi
        xor     esi, esi
        xchg    esi, nd_th
        VMMCall Cancel_Time_Out
        pop     esi
        ret
EndProc nd_untimer

BeginProc nd_event
        pushad
        mov     nd_ev, 0
        cmp     nd_up, 0
        je      nev_out
        cmp     nd_wdone, 0
        je      nev_r
        mov     nd_wdone, 0
        call    nd_wcomplete
nev_r:
        cmp     nd_rdone, 0
        je      nev_go
        mov     nd_rdone, 0
        call    nd_rcomplete
nev_go:
        call    nd_go
nev_out:
        popad
        ret
EndProc nd_event

; Sends go through another LU of the same target when T130X forwards them, so
; they do not wait behind a READ parked for the doorbell: SCSIPORT gives an LU
; one request at a time. T130X answers its private CDB C7 'T' with "T10X" at
; +44. Start-up context.
BeginProc nd_find_fwd
        cmp     nd_block, 0
        je      nff_out
        xor     edx, edx
nff_next:
        mov     eax, nd_api
        call    dword ptr [eax+API_NEXT_DCB]
        or      eax, eax
        jz      nff_out
        mov     edx, eax
        cmp     eax, nd_dcb
        je      nff_next
        mov     ecx, nd_dcb
        mov     cl, [ecx].DCB_scsi_target_id
        cmp     [eax].DCB_scsi_target_id, cl
        jne     nff_next
        push    edx
        mov     esi, eax
        mov     ecx, 1
        mov     eax, nd_api
        call    dword ptr [eax+API_OPEN]
        pop     edx
        or      eax, eax
        jnz     nff_next
        mov     nd_sdcb, edx
        push    edx
        mov     eax, 'T' SHL 8 OR 0C7h          ; C7 54 00 00
        mov     edx, 52
        mov     ecx, 52
        mov     bl, 1
        call    nd_sync
        pop     edx
        jc      nff_next
        cmp     nd_req.dr_xfer, 52
        jb      nff_next
        mov     eax, nd_rxbuf
        cmp     dword ptr [eax+44], 58303154h   ; "T10X"
        jne     nff_next
        mov     nd_fwd_dcb, edx
nff_out:
        mov     eax, nd_dcb
        mov     nd_sdcb, eax
        ret
EndProc nd_find_fwd

; Fills the DNREQ at esi for this adapter and submits it.  In: eax = buffer.
; Out: eax = 0, or DAYNAIOS's refusal.
BeginProc nd_submit
        mov     [esi].dr_buffer, eax
        mov     [esi].dr_cdblen, 6
        mov     [esi].dr_timeout, 5
        mov     eax, nd_dcb
        cmp     esi, offset32 nd_wreq
        jne     nsb_dcb
        cmp     nd_fwd_dcb, 0
        je      nsb_dcb
        mov     eax, nd_fwd_dcb
nsb_dcb:
        mov     [esi].dr_dcb, eax
        mov     [esi].dr_callback, offset32 nd_cb
        mov     eax, nd_api
        jmp     dword ptr [eax+API_SUBMIT]
EndProc nd_submit

; Starts a send and a READ, each if none of its kind is in flight.  Event context.
BeginProc nd_go
        cmp     nd_up, 0
        je      ngo_out
        cmp     nd_wbusy, 0
        jne     ngo_read
        mov     eax, nd_txq_head
        or      eax, eax
        jz      ngo_read
        mov     nd_wbusy, 1
        mov     nd_wcount, 1
        cmp     nd_paused, 0
        jne     ngo_wfail
        mov     edi, nd_txbuf
        cmp     nd_block, 0
        jne     ngo_batch
        call    nd_gather
        jc      ngo_wfail
        xor     dl, dl                                  ; CDB[5] 0: one frame
        jmp     ngo_wcdb0

        ; DaynaPORT+: every queued frame in one WRITE, each after a 4-byte
        ; header (length big-endian, 2 zero bytes); a zero header ends it.
ngo_batch:
        xor     ebx, ebx                                ; frames so far
ngb_next:
        mov     edx, nd_txbuf
        add     edx, TX_SIZE - (4 + ETH_MAX + 4)
        cmp     edi, edx
        ja      ngb_end
        push    eax
        add     edi, 4
        call    nd_gather
        pop     eax
        jc      ngb_long
        mov     byte ptr [edi-4], ch
        mov     byte ptr [edi-3], cl
        mov     word ptr [edi-2], 0
        add     edi, ecx
        inc     ebx
        mov     eax, [eax+NP_MAC_NEXT]
        or      eax, eax
        jnz     ngb_next
ngb_end:
        mov     dword ptr [edi], 0
        add     edi, 4
        mov     dl, 80h                                 ; CDB[5] 80: headers follow
        cmp     nd_padw, 0
        je      ngb_len
        ; Zeros to the next 128-byte boundary, so the whole WRITE goes in block
        ; mode; CDB[5] bit 5 tells the firmware to take them.
        mov     dl, 0A0h
        mov     ecx, edi
        sub     ecx, nd_txbuf
        neg     ecx
        and     ecx, 127
        xor     eax, eax
        rep     stosb
ngb_len:
        mov     ecx, edi
        sub     ecx, nd_txbuf
        mov     nd_wcount, ebx
        jmp     ngo_wcdb0
ngb_long:
        sub     edi, 4                                  ; send those before it; it fails next
        or      ebx, ebx
        jnz     ngb_end
        jmp     ngo_wfail

ngo_wcdb0:
        mov     dword ptr nd_wreq.dr_cdb, 0Ah           ; 0A 00 00 LL LL 00
        cmp     nd_fwd_dcb, 0
        je      ngo_wcdb
        mov     eax, nd_dcb                             ; C7 57 LUN LL LL 00
        mov     al, [eax].DCB_scsi_lun
        mov     ah, 0
        shl     eax, 16
        mov     ax, 'W' SHL 8 OR 0C7h
        mov     dword ptr nd_wreq.dr_cdb, eax
ngo_wcdb:
        mov     nd_wreq.dr_cdb+3, ch
        mov     nd_wreq.dr_cdb+4, cl
        mov     nd_wreq.dr_cdb+5, dl
        mov     nd_wreq.dr_len, ecx
        mov     nd_wreq.dr_dir, 2
        mov     al, nd_rbusy
        or      nd_rwake, al
        mov     esi, offset32 nd_wreq
        mov     eax, nd_txbuf
        call    nd_submit
        or      eax, eax
        jz      ngo_read
ngo_wfail:
        mov     nd_wreq.dr_srb_status, 0        ; complete it as a failure
        mov     nd_wreq.dr_xfer, 0
        mov     nd_wdone, 1
        call    nd_schedule

ngo_read:
        cmp     nd_paused, 0
        jne     ngo_out
        cmp     nd_rbusy, 0
        jne     ngo_out
        cmp     nd_poll, 0
        je      ngo_out
        mov     nd_poll, 0
        mov     nd_rbusy, 1
        mov     nd_rwake, 0
        cmp     nd_renable, 0
        je      ngo_rcdb
        ; A restarted target comes back with its receiver off: turn it on again.
        mov     nd_renable, 2
        mov     dword ptr nd_req.dr_cdb, 0Eh            ; 0E 00 00 00 00 80
        mov     word ptr nd_req.dr_cdb+4, 8000h
        mov     nd_req.dr_len, 0
        mov     nd_req.dr_dir, 0
        jmp     ngo_rsub
ngo_rcdb:
        mov     dword ptr nd_req.dr_cdb, 10000008h      ; 08 00 00 10: 4096 bytes
        mov     word ptr nd_req.dr_cdb+4, 0C000h        ; several frames per READ
        cmp     nd_block, 0
        je      ngo_rgo
        or      nd_req.dr_cdb+5, 20h                    ; 128-byte blocks
        ; The doorbell only behind T130X, which parks the READ and takes the
        ; selection interrupt; another adapter would see a stray selection.
        cmp     nd_fwd_dcb, 0
        je      ngo_rgo
        mov     nd_req.dr_cdb+2, 08h OR HOST_ID         ; doorbell to our ID
        or      nd_req.dr_cdb+5, 10h
ngo_rgo:
        mov     nd_req.dr_len, RX_SIZE
        mov     nd_req.dr_dir, 1
        inc     nd_reads
        VMMCall Get_System_Time
        mov     nd_rstart, eax
ngo_rsub:
        mov     esi, offset32 nd_req
        mov     eax, nd_rxbuf
        call    nd_submit
        or      eax, eax
        jz      ngo_out
        mov     nd_req.dr_srb_status, 0
        mov     nd_req.dr_xfer, 0
        mov     nd_rdone, 1
        call    nd_schedule
ngo_out:
        ret
EndProc nd_go

; Out: carry set unless the DNREQ at esi succeeded.
BeginProc nd_failed
        mov     al, [esi].dr_srb_status
        cmp     al, 1
        je      nfd_good
        cmp     al, 12h
        je      nfd_good
        stc
        ret
nfd_good:
        clc
        ret
EndProc nd_failed

; A send finished.  Event context.
BeginProc nd_wcomplete
        mov     nd_wbusy, 0
        mov     esi, offset32 nd_wreq
        call    nd_failed
        setc    bl
        mov     edi, nd_wcount
nwc_one:
        pushfd
        cli
        mov     eax, nd_txq_head
        or      eax, eax
        jz      nwc_empty
        mov     ecx, [eax+NP_MAC_NEXT]
        mov     nd_txq_head, ecx
        or      ecx, ecx
        jnz     nwc_unlinked
        mov     nd_txq_tail, ecx
nwc_unlinked:
        popfd
        mov     ecx, NDIS_STATUS_SUCCESS
        inc     nd_xmit_ok
        or      bl, bl
        jz      nwc_sent
        dec     nd_xmit_ok
        inc     nd_xmit_err
        mov     ecx, NDIS_STATUS_FAILURE
nwc_sent:
        mov     edx, [eax+NP_MAC_OPEN]
        cmp     [edx].op_used, 0
        je      nwc_next
        push    ecx
        push    eax
        push    [edx].op_binding
        VxDCall NdisCompleteSend
nwc_next:
        dec     edi
        jnz     nwc_one
        jmp     nwc_out
nwc_empty:
        popfd
nwc_out:
        mov     nd_poll, 1                      ; a reply is likely
        ret
EndProc nd_wcomplete

; A READ finished.  Event context.
BeginProc nd_rcomplete
        mov     nd_rbusy, 0
        mov     esi, offset32 nd_req
        call    nd_failed
        setc    al
        cmp     nd_renable, 2
        jne     nrc_read
        mov     nd_renable, al                  ; failed: owed again, after a pause
        or      al, al
        jnz     nrc_idle
        jmp     nrc_again
nrc_read:
        or      al, al
        jz      nrc_parse
        ; A failed READ is most often the UNIT ATTENTION of a target that restarted.
        inc     nd_rcv_err
        mov     nd_renable, 1
        jmp     nrc_idle
nrc_parse:
        call    nd_receive                      ; edi = frames indicated
        or      edi, edi
        jnz     nrc_again
        cmp     nd_rwake, 0                     ; parked READ handed back for a send
        jne     nrc_wake
        mov     esi, nd_rxbuf
        test    byte ptr [esi+2], 80h           ; armed: the doorbell will ring
        jz      nrc_idle
        VMMCall Get_System_Time
        sub     eax, nd_rstart
        cmp     eax, BELL_PARKED_MS
        jae     nrc_parked
        inc     nd_quick
        jmp     nrc_idle
nrc_wake:
        inc     nd_wakes
        jmp     nrc_again
nrc_parked:
        inc     nd_parked
nrc_again:
        mov     nd_delay, 0
        mov     nd_poll, 1
        ret
nrc_idle:
        mov     eax, nd_delay
        add     eax, eax
        cmp     eax, POLL_MIN
        jae     nrc_min_ok
        mov     eax, POLL_MIN
nrc_min_ok:
        cmp     eax, POLL_MAX
        jbe     nrc_max_ok
        mov     eax, POLL_MAX
nrc_max_ok:
        mov     nd_delay, eax
        cmp     nd_up, 0                        ; stopped: a late completion must not re-arm
        je      nrc_out
        cmp     nd_th, 0
        jne     nrc_out
        xor     edx, edx
        mov     esi, offset32 nd_tick
        VMMCall Set_Global_Time_Out
        mov     nd_th, esi
nrc_out:
        ret
EndProc nd_rcomplete

;------------------------------------------------------------------------------
; Receive

; Walks the READ data and indicates each frame.  Out: edi = frames.
BeginProc nd_receive
        mov     esi, nd_rxbuf
        mov     ebx, nd_req.dr_xfer
        cmp     ebx, RX_SIZE
        jbe     nrv_sized
        mov     ebx, RX_SIZE
nrv_sized:
        add     ebx, esi                        ; ebx = end of data
        xor     edi, edi
nrv_record:
        lea     eax, [esi+6]
        cmp     eax, ebx
        ja      nrv_done
        movzx   ecx, word ptr [esi]
        xchg    cl, ch                          ; big-endian length, FCS included
        jecxz   nrv_done                        ; zero length: end of the reply
        lea     eax, [ecx-(ETH_HDR+4)]          ; one unsigned compare checks both bounds
        cmp     eax, RX_REC_MAX-(ETH_HDR+4)
        ja      nrv_garbled
        lea     eax, [esi+6+ecx]
        cmp     eax, ebx
        jbe     nrv_good
nrv_garbled:
        inc     nd_rcv_err                      ; nothing after a bad length can be trusted
        jmp     nrv_done
nrv_good:
        push    eax
        push    dword ptr [esi+5]               ; flag byte in the low byte
        push    esi
        add     esi, 6
        sub     ecx, 4                          ; drop the FCS
        call    nd_indicate
        inc     edi
        pop     esi
        pop     edx
        pop     eax
        cmp     nd_block, 0
        je      nrv_next
        sub     eax, nd_rxbuf                   ; next record on a 128-byte boundary
        add     eax, 127
        and     eax, NOT 127
        add     eax, nd_rxbuf
nrv_next:
        test    dl, 10h                         ; another record in this READ
        jz      nrv_done
        mov     esi, eax
        jmp     nrv_record
nrv_done:
        mov     esi, offset32 nd_opens
        mov     ecx, MAX_OPENS
nrv_complete:
        cmp     [esi].op_got, 0
        je      nrv_skip
        mov     [esi].op_got, 0
        push    ecx
        push    [esi].op_binding
        VxDCall NdisIndicateReceiveComplete
        pop     ecx
nrv_skip:
        add     esi, size OPEN
        loop    nrv_complete
        ret
EndProc nd_receive

; In: esi = frame, ecx = length without FCS.  Keeps esi, edi, ebx.
BeginProc nd_indicate
        push    ebx
        push    edi
        inc     nd_rcv_ok
        mov     nd_cur_frame, esi
        mov     nd_cur_len, ecx

        ; Class of the destination: bl = the filter bits that accept it.
        mov     bl, 20h                         ; promiscuous takes everything
        test    byte ptr [esi], 1
        jz      nin_unicast
        cmp     dword ptr [esi], -1
        jne     nin_multi
        cmp     word ptr [esi+4], -1
        jne     nin_multi
        or      bl, 08h                         ; broadcast
        jmp     nin_classed
nin_multi:
        or      bl, 04h                         ; all multicast
        call    nd_in_mc_list
        jnz     nin_classed
        or      bl, 02h                         ; multicast, listed
        jmp     nin_classed
nin_unicast:
        mov     eax, dword ptr nd_mac
        cmp     [esi], eax
        jne     nin_classed
        mov     ax, word ptr nd_mac+4
        cmp     [esi+4], ax
        jne     nin_classed
        or      bl, 01h                         ; directed
nin_classed:
        mov     edi, offset32 nd_opens
        mov     edx, MAX_OPENS
nin_open:
        cmp     [edi].op_used, 0
        je      nin_next
        test    byte ptr [edi].op_filter, bl
        jz      nin_next
        mov     [edi].op_got, 1
        push    edx
        mov     ecx, nd_cur_len
        sub     ecx, ETH_HDR
        push    ecx                             ; PacketSize
        push    ecx                             ; LookaheadBufferSize
        lea     eax, [esi+ETH_HDR]
        push    eax                             ; LookaheadBuffer
        push    ETH_HDR                         ; HeaderBufferSize
        push    esi                             ; HeaderBuffer
        push    esi                             ; MacReceiveContext
        push    [edi].op_binding
        push    offset32 nd_status
        VxDCall NdisIndicateReceive
        pop     edx
nin_next:
        add     edi, size OPEN
        dec     edx
        jnz     nin_open
        pop     edi
        pop     ebx
        ret
EndProc nd_indicate

; In: esi = destination.  Out: zero flag set if it is in the multicast list.
BeginProc nd_in_mc_list
        push    edi
        push    ecx
        mov     edi, offset32 nd_mc
        mov     ecx, nd_mc_count
        jecxz   nim_none
nim_loop:
        mov     eax, [esi]
        cmp     eax, [edi]
        jne     nim_next
        mov     ax, [esi+4]
        cmp     ax, [edi+4]
        je      nim_out
nim_next:
        add     edi, 6
        loop    nim_loop
nim_none:
        or      esp, esp                        ; clear zero flag
nim_out:
        pop     ecx
        pop     edi
        ret
EndProc nd_in_mc_list

; TransferData(MacBindingHandle, MacReceiveContext, BytesOffset, BytesToTransfer,
;              Packet, BytesTransferred*): the frame is still in the READ buffer.
BeginProc ND_Transfer
        push    esi
        push    edi
        push    ebx
        mov     esi, [esp+20]                   ; frame
        add     esi, ETH_HDR
        mov     eax, [esp+24]
        add     esi, eax
        mov     edx, nd_cur_len
        sub     edx, ETH_HDR
        sub     edx, eax
        jae     ntr_avail
        xor     edx, edx
ntr_avail:
        cmp     edx, [esp+28]
        jbe     ntr_sized
        mov     edx, [esp+28]
ntr_sized:
        mov     eax, [esp+32]                   ; packet
        mov     ebx, [eax+NP_HEAD]
        xor     eax, eax                        ; copied
ntr_buf:
        or      ebx, ebx
        jz      ntr_done
        or      edx, edx
        jz      ntr_done
        mov     ecx, [ebx+NB_LENGTH]
        cmp     ecx, edx
        jbe     ntr_copy
        mov     ecx, edx
ntr_copy:
        sub     edx, ecx
        add     eax, ecx
        mov     edi, [ebx+NB_VA]
        rep     movsb
        mov     ebx, [ebx+NB_NEXT]
        jmp     ntr_buf
ntr_done:
        mov     ecx, [esp+36]
        mov     [ecx], eax
        xor     eax, eax
        pop     ebx
        pop     edi
        pop     esi
        ret     24
EndProc ND_Transfer

;------------------------------------------------------------------------------
; Requests: all complete at once.

BeginProc ND_QueryGlobal
        push    dword ptr [esp+8]
        push    0                               ; no binding
        call    ND_Request
        ret     8
EndProc ND_QueryGlobal

; Request(MacBindingHandle, NdisRequest)
BeginProc ND_Request
        push    esi
        push    edi
        push    ebx
        mov     ebx, [esp+20]                   ; request
        mov     edi, [esp+16]                   ; binding, 0 for global
        mov     eax, [ebx+RQ_OID]
        cmp     dword ptr [ebx+RQ_TYPE], 1
        je      nrq_set

        ; Query
        cmp     eax, OID_SUPPORTED
        je      nrq_list
        cmp     eax, OID_FILTER
        je      nrq_filter
        cmp     eax, OID_MC_LIST
        je      nrq_mclist
        mov     esi, offset32 nd_oid_table
        mov     ecx, nd_oid_count
nrq_find:
        cmp     [esi], eax
        je      nrq_found
        add     esi, 12
        loop    nrq_find
        mov     eax, NDIS_STATUS_INVALID_OID
        jmp     nrq_out
nrq_found:
        mov     ecx, [esi+8]
        mov     esi, [esi+4]
        jmp     nrq_copy
nrq_filter:
        mov     esi, offset32 nd_zero
        or      edi, edi
        jz      nrq_4
        lea     esi, [edi].op_filter
nrq_4:
        mov     ecx, 4
        jmp     nrq_copy
nrq_mclist:
        mov     esi, offset32 nd_mc
        mov     ecx, nd_mc_count
        imul    ecx, 6
        jmp     nrq_copy
nrq_list:
        mov     ecx, nd_oid_count + 4
        shl     ecx, 2
        mov     [ebx+RQ_NEEDED], ecx
        cmp     [ebx+RQ_LEN], ecx
        jb      nrq_short
        mov     [ebx+RQ_DONE], ecx
        mov     edi, [ebx+RQ_BUF]
        mov     eax, OID_SUPPORTED
        stosd
        mov     eax, OID_FILTER
        stosd
        mov     eax, OID_PROTO_OPTS
        stosd
        mov     eax, OID_MC_LIST
        stosd
        mov     esi, offset32 nd_oid_table
        mov     ecx, nd_oid_count
nrq_list1:
        movsd
        add     esi, 8
        loop    nrq_list1
        jmp     nrq_ok
nrq_copy:
        mov     [ebx+RQ_NEEDED], ecx
        cmp     [ebx+RQ_LEN], ecx
        jb      nrq_short
        mov     [ebx+RQ_DONE], ecx
        mov     edi, [ebx+RQ_BUF]
        rep     movsb
        jmp     nrq_ok

nrq_set:
        mov     ecx, [ebx+RQ_LEN]
        mov     esi, [ebx+RQ_BUF]
        cmp     eax, OID_FILTER
        je      nrq_setfilter
        cmp     eax, OID_MC_LIST
        je      nrq_setmc
        cmp     eax, OID_PROTO_OPTS
        je      nrq_accept4
        cmp     eax, 0001010Fh                  ; GEN_CURRENT_LOOKAHEAD: we pass whole frames
        je      nrq_accept4
        mov     eax, NDIS_STATUS_INVALID_OID
        jmp     nrq_out
nrq_setfilter:
        mov     dword ptr [ebx+RQ_NEEDED], 4
        cmp     ecx, 4
        jb      nrq_short
        mov     eax, [esi]
        test    eax, NOT FILTERS_OK
        jnz     nrq_unsupported
        or      edi, edi
        jz      nrq_accept4
        mov     [edi].op_filter, eax
nrq_accept4:
        mov     dword ptr [ebx+RQ_NEEDED], 4
        cmp     ecx, 4
        jb      nrq_short
        mov     dword ptr [ebx+RQ_DONE], 4
        jmp     nrq_ok
nrq_setmc:
        mov     eax, ecx
        xor     edx, edx
        push    ecx
        mov     ecx, 6
        div     ecx
        pop     ecx
        or      edx, edx
        jnz     nrq_badlen
        cmp     eax, MAX_MCAST
        ja      nrq_mcfull
        mov     [ebx+RQ_DONE], ecx
        pushfd
        cli
        mov     nd_mc_count, eax
        mov     edi, offset32 nd_mc
        rep     movsb
        popfd
        jmp     nrq_ok
nrq_mcfull:
        mov     eax, NDIS_STATUS_MULTICAST_FULL
        jmp     nrq_out
nrq_unsupported:
        mov     eax, NDIS_STATUS_NOT_SUPPORTED
        jmp     nrq_out
nrq_badlen:
        mov     eax, NDIS_STATUS_INVALID_LENGTH
        jmp     nrq_out
nrq_short:
        mov     dword ptr [ebx+RQ_DONE], 0
        mov     eax, NDIS_STATUS_INVALID_LENGTH
        jmp     nrq_out
nrq_ok:
        xor     eax, eax
nrq_out:
        pop     ebx
        pop     edi
        pop     esi
        ret     8
EndProc ND_Request

; DeviceIoControl 1: start-up state, 16 bytes: stage, NDIS status of the last
; registration, last SRB status (byte), block mode (byte), MAC (6).
BeginProc ND_Ioctl
        mov     ecx, [esi].dwIoControlCode
        xor     eax, eax
        cmp     ecx, DIOC_OPEN
        je      nio_out
        cmp     ecx, DIOC_CLOSEHANDLE
        je      nio_out
        cmp     ecx, 2                          ; pause
        je      nio_pause
        cmp     ecx, 3                          ; resume
        je      nio_resume
        mov     eax, 50
        cmp     ecx, 1
        jne     nio_out
        mov     eax, 87
        cmp     [esi].cbOutBuffer, 16
        jb      nio_out
        push    edi
        mov     edi, [esi].lpvOutBuffer
        mov     eax, nd_stage
        mov     [edi], eax
        mov     eax, nd_reg_status
        mov     [edi+4], eax
        mov     al, nd_req.dr_srb_status
        mov     [edi+8], al
        mov     al, nd_block
        mov     [edi+9], al
        mov     eax, dword ptr nd_mac
        mov     [edi+10], eax
        mov     ax, word ptr nd_mac+4
        mov     [edi+14], ax
        mov     edx, 16
        cmp     [esi].cbOutBuffer, 24
        jb      nio_len
        mov     eax, nd_init_ms
        mov     [edi+16], eax
        VMMCall Get_System_Time
        mov     [edi+20], eax
        mov     edx, 24
        cmp     [esi].cbOutBuffer, 64
        jb      nio_len
        push    esi
        push    edi
        push    ecx
        add     edi, 24
        mov     esi, offset32 nd_reads
        mov     ecx, 4
        rep     movsd                           ; +24 reads, parked, quick, wakes
        mov     eax, nd_xmit_ok
        stosd                                   ; +40
        mov     eax, nd_rcv_ok
        stosd                                   ; +44
        mov     eax, nd_xmit_err
        stosd                                   ; +48
        mov     eax, nd_rcv_err
        stosd                                   ; +52
        mov     al, nd_rbusy
        stosb                                   ; +56
        mov     al, nd_wbusy
        stosb
        mov     al, nd_poll
        stosb
        mov     al, nd_wreq.dr_srb_status
        stosb
        mov     eax, nd_delay
        stosd                                   ; +60
        pop     ecx
        pop     edi
        pop     esi
        mov     edx, 64
        cmp     [esi].cbOutBuffer, 68
        jb      nio_len
        movzx   eax, nd_paused
        mov     [edi+64], eax
        mov     edx, 68
nio_len:
        pop     edi
        mov     eax, [esi].lpcbBytesReturned
        or      eax, eax
        jz      nio_ok
        mov     [eax], edx
nio_ok:
        xor     eax, eax
nio_out:
        ret
; The pending READ, parked or not, finishes by itself and none follows it.
nio_pause:
        mov     nd_paused, 1
        xor     eax, eax
        ret
nio_resume:
        mov     nd_paused, 0
        mov     nd_poll, 1
        mov     nd_delay, 0
        call    nd_schedule
        xor     eax, eax
        ret
EndProc ND_Ioctl

VxD_LOCKED_CODE_ENDS

        end
