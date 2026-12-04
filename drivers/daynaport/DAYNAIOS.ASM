;******************************************************************************
;
;   DAYNAIOS.VXD - SCSI command layer for the DaynaPORT (#50)
;
;   Sends a CDB to any SCSI device through IOS as an IOR_SCSI_PASS_THROUGH, the
;   path WNASPI32 takes, so it reaches the device through whichever miniport owns
;   the adapter. The NDIS driver sits on top of it; Win32 programs reach it
;   through DeviceIoControl on \\.\DAYNAIOS.
;
;   Lives in SYSTEM\IOSUBSYS: IOS loads it at boot and it registers for the ILB.
;   It inserts into no calldown chain, so it never sees anyone else's requests.
;
;   Each request takes one IOS allocation for the IOP, its SRB, sense and data,
;   freed when it completes: nothing is held while idle.
;
;   DeviceIoControl:
;     1  list SCSI devices: out = 32-byte entries
;          +0 DCB, +4 bus type, +5 target, +6 LUN, +7 device type,
;          +8 vendor (8), +16 product (16)
;     2  execute: in = 32-byte header (+ data for a write)
;          +0 DCB (from code 1), +4 CDB length, +5 direction (0 none, 1 in, 2 out),
;          +8 length, +12 timeout in seconds, +16 CDB (16)
;        out = 32-byte header (+ data for a read)
;          +0 IOR status (word), +2 SRB status, +3 SCSI status,
;          +4 SRB data transfer length after the command, +8 sense (24)
;
;******************************************************************************

        .386p

        .xlist
        include vmm.inc
        include vwin32.inc
        include blockdev.inc
        include dcb.inc
        include sgd.inc
        include srb.inc
        include scsiport.inc
        include ior.inc
        include iop.inc
        include ilb.inc
        include isp.inc
        include drp.inc
        include aep.inc
        include ios.inc
        .list

DN_MAX_DATA     equ     16384           ; keeps the IOP allocation inside a word
DN_SENSE        equ     24
DN_SGDS         equ     17              ; physical SGDs the criteria routine may build
DN_HDR          equ     32

ERROR_NOT_SUPPORTED     equ     50
ERROR_INVALID_PARAMETER equ     87
ERROR_NOT_ENOUGH_MEMORY equ     8

;------------------------------------------------------------------------------

VxD_IDATA_SEG

dn_drp  DRP     <EyeCatcher, DRP_VSD_9, offset32 DN_Aer, offset32 dn_ilb, \
                 'DAYNAIOS        ', 0, 0, 0>

VxD_IDATA_ENDS

VxD_LOCKED_DATA_SEG

dn_ilb  ILB     <>

VxD_LOCKED_DATA_ENDS

;------------------------------------------------------------------------------

VxD_LOCKED_CODE_SEG

Declare_Virtual_Device DAYNAIOS, 1, 0, DN_Control, Undefined_Device_ID, \
        Undefined_Init_Order,,,dn_drp

BeginProc DN_Control
        Control_Dispatch SYS_DYNAMIC_DEVICE_INIT, DN_Init
        Control_Dispatch W32_DEVICEIOCONTROL, DN_Ioctl
        clc
        ret
EndProc DN_Control

; IOS async events: nothing to configure, and success keeps us loaded.
BeginProc DN_Aer
        mov     eax, [esp+4]
        mov     [eax].AEP_result, AEP_SUCCESS
        ret
EndProc DN_Aer

; In: edx = previous DCB or 0.  Out: eax = next physical DCB or 0.
; Keeps ebx, esi, edi, ebp.
BeginProc dn_next_dcb
        sub     esp, size ISP_GET_FRST_NXT_DCB
dnd_again:
        mov     ecx, esp
        mov     [ecx].ISP_func, ISP_GET_FIRST_NEXT_DCB
        mov     [ecx].ISP_result, 0
        mov     [ecx].ISP_gfnd_dcb_offset, edx
        mov     [ecx].ISP_gfnd_dcb_type, 0FFh
        push    ecx
        call    [dn_ilb.ILB_service_rtn]
        add     esp, 4
        mov     ecx, esp
        xor     eax, eax
        cmp     [ecx].ISP_result, ax
        jne     dnd_done
        mov     eax, [ecx].ISP_gfnd_found_dcb
        or      eax, eax
        jz      dnd_done
        mov     edx, eax
        test    [eax].DCB_device_flags, DCB_DEV_LOGICAL
        jnz     dnd_again
dnd_done:
        add     esp, size ISP_GET_FRST_NXT_DCB
        ret
EndProc dn_next_dcb

; In: esi -> DIOCParams.  Out: eax = 0 or a Win32 error.
BeginProc DN_Ioctl
        mov     ecx, [esi].dwIoControlCode
        xor     eax, eax
        cmp     ecx, DIOC_OPEN
        je      dni_ret
        cmp     ecx, DIOC_CLOSEHANDLE
        je      dni_ret
        cmp     ecx, 1
        je      dn_list
        cmp     ecx, 2
        je      dn_exec
        mov     eax, ERROR_NOT_SUPPORTED
dni_ret:
        ret
EndProc DN_Ioctl

BeginProc dn_list
        push    ebx
        push    edi
        push    ebp
        mov     edi, [esi].lpvOutBuffer
        mov     ebp, [esi].cbOutBuffer
        xor     edx, edx
dnl_loop:
        cmp     ebp, DN_HDR
        jb      dnl_done
        call    dn_next_dcb
        or      eax, eax
        jz      dnl_done
        mov     edx, eax
        mov     [edi], eax
        mov     cl, [eax].DCB_bus_type
        mov     [edi+4], cl
        mov     cl, [eax].DCB_scsi_target_id
        mov     [edi+5], cl
        mov     cl, [eax].DCB_scsi_lun
        mov     [edi+6], cl
        mov     cl, [eax].DCB_device_type
        mov     [edi+7], cl
        push    esi
        push    edi
        lea     esi, [eax].DCB_vendor_id
        add     edi, 8
        mov     ecx, 8
        rep     movsb
        lea     esi, [eax].DCB_product_id
        mov     ecx, 16
        rep     movsb
        pop     edi
        pop     esi
        add     edi, DN_HDR
        sub     ebp, DN_HDR
        jmp     dnl_loop
dnl_done:
        mov     eax, edi
        sub     eax, [esi].lpvOutBuffer
        mov     ecx, [esi].lpcbBytesReturned
        jecxz   dnl_nocount
        mov     [ecx], eax
dnl_nocount:
        xor     eax, eax
        pop     ebp
        pop     edi
        pop     ebx
        ret
EndProc dn_list

; Frame of dn_exec, below the saved registers.
DNX_DIOC        equ     0               ; DIOCParams
DNX_BASE        equ     4               ; allocation from ISP_CREATE_IOP
DNX_SRB         equ     8
DNX_SENSE       equ     12
DNX_DATA        equ     16
DNX_LEN         equ     20
DNX_FRAME       equ     24

BeginProc dn_exec
        push    ebx
        push    edi
        push    ebp
        sub     esp, DNX_FRAME
        mov     ebp, esp
        mov     [ebp+DNX_DIOC], esi

        mov     eax, ERROR_INVALID_PARAMETER
        mov     ebx, [esi].lpvInBuffer
        cmp     [esi].cbInBuffer, DN_HDR
        jb      dnx_out
        cmp     [esi].cbOutBuffer, DN_HDR
        jb      dnx_out
        mov     ecx, [ebx+8]
        cmp     ecx, DN_MAX_DATA
        ja      dnx_out
        mov     [ebp+DNX_LEN], ecx
        mov     dl, [ebx+4]
        dec     dl
        cmp     dl, 16
        jae     dnx_out
        add     ecx, DN_HDR
        mov     dl, [ebx+5]
        cmp     dl, 1
        jne     dnx_not_in
        cmp     [esi].cbOutBuffer, ecx
        jb      dnx_out
dnx_not_in:
        cmp     dl, 2
        jne     dnx_not_out
        cmp     [esi].cbInBuffer, ecx
        jb      dnx_out
dnx_not_out:
        cmp     dl, 2
        ja      dnx_out
        or      dl, dl                          ; no direction, no data
        jnz     dnx_dir_ok
        cmp     dword ptr [ebp+DNX_LEN], 0
        jne     dnx_out
dnx_dir_ok:

        ; The DCB must be one IOS gives out: never follow a caller's pointer blind.
        xor     edx, edx
dnx_find:
        call    dn_next_dcb
        or      eax, eax
        jz      dnx_bad_dcb
        mov     edx, eax
        cmp     eax, [ebx]
        jne     dnx_find
        mov     esi, eax                        ; esi = DCB from here on

        ; One allocation: expansion | IOP up to the IOR | IOR | SGDs | PORT_SRB |
        ; miniport SRB extension | sense | data.
        mov     ecx, [esi].DCB_expansion_length
        add     ecx, IOP_ior
        sub     esp, size ISP_IOP_create
        mov     edi, esp
        mov     [edi].ISP_delta_to_ior, ecx
        add     ecx, size IOR + DN_SGDS * size SGD + size PORT_SRB + DN_SENSE
        movzx   eax, [esi].DCB_srb_ext_size
        add     ecx, eax
        add     ecx, [ebp+DNX_LEN]
        mov     [edi].ISP_IOP_size, cx
        mov     [edi].ISP_i_c_flags, 0
        mov     [edi].ISP_func, ISP_CREATE_IOP
        mov     [edi].ISP_result, 0
        push    edi
        call    [dn_ilb.ILB_service_rtn]
        add     esp, 4
        mov     edi, [esp].ISP_IOP_ptr
        add     esp, size ISP_IOP_create
        mov     eax, ERROR_NOT_ENOUGH_MEMORY
        or      edi, edi
        jz      dnx_out
        mov     [ebp+DNX_BASE], edi
        add     edi, [esi].DCB_expansion_length ; edi = IOP

        ; Clear from the IOR to the end; IOS owns the IOP header.
        push    edi
        lea     edi, [edi].IOP_ior
        mov     ecx, size IOR + DN_SGDS * size SGD + size PORT_SRB + DN_SENSE
        movzx   eax, [esi].DCB_srb_ext_size
        add     ecx, eax
        add     ecx, [ebp+DNX_LEN]
        xor     eax, eax
        rep     stosb
        pop     edi

        lea     eax, [edi].IOP_ior + size IOR
        mov     [edi].IOP_ior.IOR_sgd_lin_phys, eax
        add     eax, DN_SGDS * size SGD
        mov     [ebp+DNX_SRB], eax
        mov     ebx, eax                        ; ebx = SRB
        add     eax, size PORT_SRB
        movzx   ecx, [esi].DCB_srb_ext_size
        jecxz   dnx_noext
        mov     [ebx].SrbExtension, eax
dnx_noext:
        add     eax, ecx
        mov     [ebp+DNX_SENSE], eax
        add     eax, DN_SENSE
        mov     [ebp+DNX_DATA], eax

        mov     [edi].IOP_ior.IOR_func, IOR_SCSI_PASS_THROUGH
        mov     [edi].IOP_ior.IOR_flags, IORF_HIGH_PRIORITY OR IORF_SYNC_COMMAND \
                OR IORF_BYPASS_VOLTRK OR IORF_VERSION_002 OR IORF_BYPASS_QUEUE \
                OR IORF_SRB_VALID OR IORF_CHAR_COMMAND
        mov     ecx, [ebp+DNX_LEN]
        mov     [edi].IOP_ior.IOR_xfer_count, ecx
        jecxz   dnx_nobuf
        mov     [edi].IOP_ior.IOR_buffer_ptr, eax
dnx_nobuf:
        mov     al, [esi].DCB_drive_lttr_equiv
        mov     [edi].IOP_ior.IOR_vol_designtr, al
        mov     [edi].IOP_ior.IOR_req_req_handle, edi
        mov     [edi].IOP_original_dcb, esi
        mov     [edi].IOP_srb, ebx

        mov     edx, [ebp+DNX_DIOC]
        mov     edx, [edx].lpvInBuffer          ; edx = request header
        mov     eax, [edx+12]
        cmp     eax, 1
        adc     eax, 0                          ; at least one second
        mov     [ebx].TimeOutValue, eax
        add     eax, eax                        ; IOP timer counts half seconds
        mov     [edi].IOP_timer, ax
        mov     [edi].IOP_timer_orig, ax

        mov     word ptr [ebx], size SCSI_REQUEST_BLOCK     ; SRB length, offset 0
        mov     [ebx].Function, SRB_FUNCTION_EXECUTE_SCSI
        mov     [ebx].SrbStatus, SRB_STATUS_PENDING
        mov     al, [esi].DCB_bus_number
        mov     [ebx].PathId, al
        mov     al, [esi].DCB_scsi_target_id
        mov     [ebx].TargetId, al
        mov     al, [esi].DCB_scsi_lun
        mov     [ebx].Lun, al
        mov     al, [edx+4]
        mov     [ebx].CdbLength, al
        mov     [ebx].SenseInfoBufferLength, DN_SENSE
        mov     eax, [ebp+DNX_SENSE]
        mov     [ebx].SenseInfoBuffer, eax
        mov     ecx, [ebp+DNX_LEN]
        mov     [ebx].DataTransferLength, ecx
        jecxz   dnx_nodata
        mov     eax, [ebp+DNX_DATA]
        mov     [ebx].DataBuffer, eax
        mov     eax, SRB_FLAGS_DATA_IN
        cmp     byte ptr [edx+5], 1
        je      dnx_flags
        mov     eax, SRB_FLAGS_DATA_OUT
dnx_flags:
        mov     [ebx].SrbFlags, eax
dnx_nodata:
        mov     [ebx].SrbIopPointer, edi

        push    esi
        push    edi
        lea     esi, [edx+16]
        lea     edi, [ebx].Cdb
        mov     ecx, 16
        rep     movsb
        pop     edi
        pop     esi

        cmp     byte ptr [edx+5], 2
        jne     dnx_sent_data
        push    esi
        push    edi
        lea     esi, [edx+DN_HDR]
        mov     edi, [ebp+DNX_DATA]
        mov     ecx, [ebp+DNX_LEN]
        rep     movsb
        pop     edi
        pop     esi
dnx_sent_data:

        ; Let IOS check alignment and build physical SGDs where the DCB demands them.
        cmp     dword ptr [ebp+DNX_LEN], 0
        je      dnx_send
        push    edi
        call    [dn_ilb.ILB_int_io_criteria_rtn]
        add     esp, 4
        or      al, al
        jz      dnx_send
        or      [edi].IOP_ior.IOR_flags, IORF_DOUBLE_BUFFER
dnx_send:
        pushad
        mov     ebx, esi
        xor     edx, edx                        ; from the top of the calldown chain
        call    [dn_ilb.ILB_internal_request]   ; synchronous: returns when done
        popad

        mov     edx, [ebp+DNX_DIOC]
        mov     ecx, [edx].lpvOutBuffer
        mov     ax, [edi].IOP_ior.IOR_status
        mov     [ecx], ax
        mov     ebx, [ebp+DNX_SRB]
        mov     al, [ebx].SrbStatus
        mov     [ecx+2], al
        mov     al, [ebx].ScsiStatus
        mov     [ecx+3], al
        mov     eax, [ebx].DataTransferLength
        mov     [ecx+4], eax
        push    esi
        push    edi
        mov     esi, [ebp+DNX_SENSE]
        lea     edi, [ecx+8]
        mov     ecx, DN_SENSE
        rep     movsb
        pop     edi
        pop     esi

        mov     eax, DN_HDR
        mov     ecx, [edx].lpvInBuffer
        cmp     byte ptr [ecx+5], 1
        jne     dnx_count
        push    esi
        push    edi
        mov     esi, [ebp+DNX_DATA]
        mov     edi, [edx].lpvOutBuffer
        add     edi, DN_HDR
        mov     ecx, [ebp+DNX_LEN]
        rep     movsb
        pop     edi
        pop     esi
        add     eax, [ebp+DNX_LEN]
dnx_count:
        mov     ecx, [edx].lpcbBytesReturned
        jecxz   dnx_free
        mov     [ecx], eax
dnx_free:
        sub     esp, size ISP_mem_dealloc
        mov     ecx, esp
        mov     eax, [ebp+DNX_BASE]
        mov     [ecx].ISP_mem_ptr_da, eax
        mov     [ecx].ISP_func, ISP_DEALLOC_MEM
        push    ecx
        call    [dn_ilb.ILB_service_rtn]
        add     esp, 4 + size ISP_mem_dealloc
        xor     eax, eax
        jmp     dnx_out
dnx_bad_dcb:
        mov     eax, ERROR_INVALID_PARAMETER
dnx_out:
        add     esp, DNX_FRAME
        pop     ebp
        pop     edi
        pop     ebx
        ret
EndProc dn_exec

VxD_LOCKED_CODE_ENDS

;------------------------------------------------------------------------------

VxD_ICODE_SEG

; IOS calls AEP_INITIALIZE (and AEP_CONFIG_DCB for each DCB) from inside IOS_Register.
BeginProc DN_Init
        push    offset32 dn_drp
        VxDCall IOS_Register
        add     esp, 4
        cmp     dn_drp.DRP_reg_result, DRP_REMAIN_RESIDENT
        je      dn_init_ok
        cmp     dn_drp.DRP_reg_result, DRP_MINIMIZE
        je      dn_init_ok
        stc
        ret
dn_init_ok:
        clc
        ret
EndProc DN_Init

VxD_ICODE_ENDS

        end
