;============================================================================
; XTIDEMP.ASM - Windows 95 SCSI miniport for the Lo-tech XT-CF / XT-IDE
;
;   Part of https://github.com/Mike1978uk/win95-intel-inboard-386pc (issue #21).
;
;   This replaces the IOS port driver (`PORT.PDR`) that reached the same disk
;   and then wedged Windows at shutdown. The justification is a measurement,
;   not an argument: Adaptec's T130.MPD - a polling, no-IRQ SCSI miniport -
;   holds a written FAT16 volume through a clean teardown on the same Windows
;   image the wedge reproduces on. So the SCSI stack is sound on this machine
;   and the failing layer is the one this file deletes. Technique 94, and
;   docs/scsi_miniport_costing.md.
;
;   What is new here is ONLY the SRB-to-ATA translation. The transport in
;   XTIDETR.ASM is carried across unchanged; the ~1,500 lines of IOS glue that
;   used to surround it - the calldown insert, the DCB lifecycle, the
;   self-published volume, the completion path - are gone, and every bug in
;   this investigation lived in them.
;
;   Calling convention: stdcall. SRB.INC declares the callbacks `PROTO C`,
;   which is an H2INC artefact - the header was generated without the
;   compiler's -Gz. Settled against a working driver instead of the sample:
;   T130.MPD's .text contains exactly one `ret 18h`, which is HwFindAdapter's
;   six dword arguments being cleaned by the callee. Technique 81.
;============================================================================

	.386
	.MODEL	FLAT, STDCALL
	OPTION	CASEMAP:NONE

	INCLUDE	miniport.inc
	INCLUDE	srb.inc

;----------------------------------------------------------------------------
;  SCSIPORT services. Names taken from BLOCK/LIB/SCSIPORT.LIB's own symbol
;  table, not from a header - the decoration has to match the library exactly
;  and a header cannot prove it does.
;
;  ScsiPortNotification is varargs and therefore cdecl, undecorated. The rest
;  are stdcall.
;----------------------------------------------------------------------------
ScsiPortInitialize	PROTO	STDCALL :DWORD, :DWORD, :DWORD, :DWORD
ScsiPortGetDeviceBase	PROTO	STDCALL :DWORD, :DWORD, :DWORD, :DWORD, :DWORD, :DWORD, :DWORD
ScsiPortNotification	PROTO	C	:DWORD, :VARARG

;----------------------------------------------------------------------------
;  From the transport (XTIDETR.ASM), carried over from the port driver.
;----------------------------------------------------------------------------
EXTERNDEF	XTIDE_Probe		: NEAR
EXTERNDEF	XTIDE_XferRun		: NEAR
EXTERNDEF	XTIDE_SelectUnit	: NEAR
EXTERNDEF	XTIDE_FlushCache	: NEAR
EXTERNDEF	XTIDE_UnitFlush		: DWORD
EXTERNDEF	XTIDE_CommitPoll	: NEAR
EXTERNDEF	XTIDE_CommitPending	: DWORD

EXTERNDEF	XTIDE_BasePort		: WORD
EXTERNDEF	XTIDE_Stride		: DWORD
EXTERNDEF	XTIDE_Transport		: DWORD
EXTERNDEF	XTIDE_MasterPresent	: DWORD
EXTERNDEF	XTIDE_SlavePresent	: DWORD
EXTERNDEF	XTIDE_TotalSec		: DWORD
EXTERNDEF	XTIDE_Cyls		: DWORD
EXTERNDEF	XTIDE_Heads		: DWORD
EXTERNDEF	XTIDE_Spt		: DWORD
EXTERNDEF	XTIDE_ReqLba		: DWORD
EXTERNDEF	XTIDE_ReqCount		: DWORD
EXTERNDEF	XTIDE_ReqBuf		: DWORD
EXTERNDEF	XTIDE_ReqIsWrite	: DWORD
EXTERNDEF	XTIDE_UnitModel		: BYTE
ifdef XT_SPC_SG
EXTERNDEF	XTIDE_SpcBuf		: DWORD
ScsiPortReadRegisterBufferUchar	PROTO	STDCALL :DWORD, :DWORD, :DWORD
endif
ifdef XT_STATS
EXTERNDEF	XS_Stats		: DWORD
endif

;----------------------------------------------------------------------------
;  SCSI opcodes we answer. Kept local rather than pulled from SCSI.INC so the
;  set this driver actually implements is visible in one place.
;----------------------------------------------------------------------------
SCSIOP_TEST_UNIT_READY	equ	000h
SCSIOP_REZERO_UNIT	equ	001h
SCSIOP_READ6		equ	008h
SCSIOP_WRITE6		equ	00Ah
SCSIOP_INQUIRY		equ	012h
SCSIOP_MODE_SELECT6	equ	015h
SCSIOP_MODE_SENSE6	equ	01Ah
SCSIOP_START_STOP_UNIT	equ	01Bh
SCSIOP_MEDIUM_REMOVAL	equ	01Eh
SCSIOP_READ_CAPACITY	equ	025h
SCSIOP_READ		equ	028h
SCSIOP_WRITE		equ	02Ah
SCSIOP_SEEK		equ	02Bh
SCSIOP_VERIFY		equ	02Fh
SCSIOP_SYNCHRONIZE_CACHE equ	035h

;  Our one adapter. The card is a single-channel, single-target 8-bit ATA
;  bridge, so target 0 is the ATA master and target 1 would be the slave.
;  Target 1 answers only when the probe found a slave, and only a -WriteTest
;  build looks for one.
XT_MAX_TARGETS		equ	2
XT_SECTOR_SIZE		equ	512

;  64 KB. XTIDE_XferRun already chunks at 128 sectors per taskfile command, so
;  this is the transfer SCSIPORT may hand us in one SRB, not the ATA limit.
ifndef XT_MAX_XFER
XT_MAX_XFER		equ	65536
endif

;  How many physically discontiguous chunks SCSIPORT may hand us in one SRB.
;  Zero means the buffer must be one physical run, which caps a request at a
;  page and is why XT_MAX_XFER above has never been reachable.
;
;  This adapter never sees a physical address: MapBuffers is TRUE,
;  NeedPhysicalAddresses is FALSE, and the transfer loops walk
;  Srb.DataBuffer as a virtual address with rep insw/outsw. Physical
;  fragmentation is therefore invisible to it, and the zero is a promise we
;  did not need to make. ScatterGather stays FALSE, so SCSIPORT still hands
;  us one mapped buffer rather than a descriptor list.
;
;  Left at 0 by default until a run shows it changes the command count -
;  -PhysBreaks 17 covers 64 KB of 4 KB pages.
ifndef XT_PHYS_BREAKS
XT_PHYS_BREAKS		equ	0
endif

;  Default I/O base if the device node supplies none. MEASURED on the real
;  card 2026-08-31; the INF sets it too, so this is a floor and not a policy.
ifndef XT_DEFAULT_BASE
XT_DEFAULT_BASE		equ	0300h
endif

;  Number of ports the card decodes. Stride 2 puts 16 registers across 32
;  bytes; the silkscreen on the real card agrees - "IO: 300-31Fh".
XT_PORT_COUNT		equ	32

;  Commit wait (XT_YIELD_COMMIT). SCSIPORT turns a RequestTimerCall into a
;  VMM async time-out in whole milliseconds, and VMM serves time-outs on the
;  timer tick, so 1 ms means "the next tick": 13.7 ms at Windows' default
;  rate, up to 55 ms with MinTimeSlice raised. HwTimer is called from inside
;  the timer interrupt, so each wake is one status read and nothing more.
XT_COMMIT_TIMER_US	equ	1000
;  Wakes before a commit is declared failed: 1.4 s at the fastest tick, the
;  same order as the synchronous path's XT_SPIN_SLOW.
XT_COMMIT_WAKES		equ	100

XtTimer		PROTO	STDCALL :DWORD

;----------------------------------------------------------------------------
;  Per-adapter storage. The transport keeps its state in module variables, so
;  this is small on purpose - but SCSIPORT needs a non-zero size and hands the
;  pointer back to every callback, so keep the base here too rather than
;  relying only on the global.
;----------------------------------------------------------------------------
DEVEXT	STRUCT
dxBase		DWORD	?
dxFound		DWORD	?
dxSrb		DWORD	?	; write waiting on its commit, or 0
dxWakes		DWORD	?	; timer wakes spent on it
dxReserved	DWORD	4 DUP (?)
DEVEXT	ENDS

	.DATA

;  Inquiry template. Byte 0 = 00h: direct-access device, connected.
;  Byte 2/3 = 02h: claims SCSI-2 and the matching response format, which is
;  what DiskTSD expects to see before it will take the device.
XtInquiry	LABEL	BYTE
	db	000h			; peripheral qualifier / device type
	db	000h			; RMB clear - not removable
	db	002h			; ANSI version
	db	002h			; response data format
	db	31			; additional length (total 36)
	db	0, 0, 0
	db	'XT-IDE  '		; vendor id, 8
	db	'                '	; product id, 16 - filled from IDENTIFY
	db	'1.0 '			; revision, 4
XT_INQUIRY_LEN	equ	$ - XtInquiry

;  Mode sense (6) reply: a header claiming no block descriptors and no pages.
;  Enough to satisfy a class driver that asks; this card has nothing to report.
XtModeSense	LABEL	BYTE
	db	3			; mode data length (excludes this byte)
	db	0			; medium type
	db	0			; device-specific (bit 7 = write protected)
	db	0			; block descriptor length
XT_MODESENSE_LEN equ	$ - XtModeSense

;  Read capacity (10) reply, big-endian: last LBA then block length.
XtCapacity	db	8 dup (0)

;  The tag we look for in the Settings-tab string. Lower case, because the
;  compare lowercases the input; '=' is unchanged by that OR.
XtPortTag	db	'port='

	.CODE

;============================================================================
; DriverEntry - the PE entry point named on build.ps1's link line.
;
;   Builds HW_INITIALIZATION_DATA and hands it to SCSIPORT. Everything after
;   this is SCSIPORT calling us.
;============================================================================
	PUBLIC	DriverEntry
DriverEntry PROC STDCALL PUBLIC DriverObject:DWORD, Argument2:DWORD

	LOCAL	hwInit	: HW_INITIALIZATION_DATA
	LOCAL	context	: DWORD

	push	ebx
	push	esi
	push	edi

;  Zero it. Every field we do not set has to read as FALSE/NULL, and the
;  sample does this by hand for the same reason - there is no initialiser.
	lea	edi, hwInit
	mov	ecx, SIZEOF HW_INITIALIZATION_DATA
	xor	eax, eax
	cld
	rep	stosb

	mov	hwInit.HwInitializationDataSize, SIZEOF HW_INITIALIZATION_DATA
	mov	hwInit.AdapterInterfaceType, Isa

	mov	hwInit.HwInitialize, OFFSET XtInitialize
	mov	hwInit.HwStartIo, OFFSET XtStartIo
	mov	hwInit.HwFindAdapter, OFFSET XtFindAdapter
	mov	hwInit.HwResetBus, OFFSET XtResetBus

;  HwInterrupt and HwDmaStarted stay NULL, and that is deliberate.
;
;  The XT-CF is jumpered without an interrupt, so this driver polls. Declaring
;  an interrupt handler with BusInterruptLevel = 0 would ask SCSIPORT to
;  connect IRQ 0 - the system timer. That exact mistake, made by a shipping
;  vendor driver, is what killed the keyboard on this machine in issue #22
;  (technique 75). A NULL handler and a zero level say "we poll" without
;  asking for anything.

	mov	hwInit.DeviceExtensionSize, SIZEOF DEVEXT
	mov	hwInit.SpecificLuExtensionSize, 0
	mov	hwInit.SrbExtensionSize, 0
	mov	hwInit.NumberOfAccessRanges, 1

;  MapBuffers TRUE is the single most valuable line in this file.
;
;  It makes SCSIPORT hand us Srb.DataBuffer as a flat, mapped virtual address
;  covering the whole transfer, and do any scatter/gather decomposition itself.
;  The port driver had to walk the descriptor list by hand, and misreading it
;  is what wrote ring-0 heap into the volume's root directory on 2026-09-01
;  (technique 85). That entire bug class is now somebody else's to get right,
;  and they already have.
ifdef XT_SPC_NOMAP
	mov	hwInit.MapBuffers, FALSE
else
	mov	hwInit.MapBuffers, TRUE
endif
	mov	hwInit.NeedPhysicalAddresses, FALSE
	mov	hwInit.TaggedQueuing, FALSE
	mov	hwInit.AutoRequestSense, TRUE
	mov	hwInit.MultipleRequestPerLu, FALSE
	mov	hwInit.ReceiveEvent, FALSE

	mov	context, 0

	lea	eax, context
	push	eax
	lea	eax, hwInit
	push	eax
	push	Argument2
	push	DriverObject
	call	ScsiPortInitialize
;  stdcall - ScsiPortInitialize cleans its own arguments. EAX is the status
;  SCSIPORT wants returned verbatim.

	pop	edi
	pop	esi
	pop	ebx
	ret

DriverEntry ENDP

;============================================================================
; XtFindAdapter - decide whether our card is here, and describe it.
;
;   SCSIPORT calls this once per candidate configuration. We have exactly one
;   card at one base, so the second call reports not-found and `Again` stays
;   FALSE.
;============================================================================
XtFindAdapter PROC STDCALL DeviceExtension:DWORD, Context:DWORD,
			BusInformation:DWORD, ArgumentString:DWORD,
			ConfigInfo:DWORD, Again:DWORD

	push	ebx
	push	esi
	push	edi

	mov	esi, ConfigInfo

;  Only ever one adapter.
	mov	eax, Again
	mov	byte ptr [eax], FALSE

;  The I/O range comes from the device node, through SCSIPORT's own parsed
;  AccessRanges. Reading the node rather than hardcoding is what lets the
;  Settings tab move the card without a rebuild - the port driver learned that
;  from the LS-120's AdapterSettings (technique 77).
ifdef XT_FORCE_BASE
;  -Base pins the I/O base and ignores what the device node was assigned.
;
;  Not a convenience. On 2026-09-05 CONFIGMG assigned this node 0320-033F - the
;  second alternative the INF offered - and the probe correctly found no card
;  there. The INF now offers one range, which is the real fix; this switch
;  tests a base without a reinstall, and gives a way out if a node is ever
;  mis-assigned again on a machine nobody can reach.
	mov	eax, XT_FORCE_BASE
	jmp	xfa_havebase
endif

;  1. What the owner typed on the Settings tab, and it wins.
;
;  The XT-CF's base is set in the XTIDE Universal BIOS, so whoever installs
;  this already knows it. Asking is more reliable than any probe and it costs
;  nothing - and it is what Imation's own miniport does on machines where the
;  address cannot be worked out (technique 75).
;
;  Note what this deliberately does NOT do: it does not touch the device
;  node's resources or force a configuration. CONFIGMG can assign whatever it
;  likes; we simply talk to the port we were told about. Forcing a
;  configuration by hand is what produced the teardown hangs of 2026-09-05.
	mov	esi, ArgumentString
	call	XtParseBase		; eats ESI
	mov	esi, ConfigInfo
	or	eax, eax
	jnz	xfa_havebase

	mov	edi, [esi].PORT_CONFIGURATION_INFORMATION.AccessRanges
	or	edi, edi
	jz	xfa_default
	cmp	[esi].PORT_CONFIGURATION_INFORMATION.NumberOfAccessRanges, 0
	je	xfa_default
	mov	eax, [edi].ACCESS_RANGE.RangeStart.LowPart
	or	eax, eax
	jz	xfa_default
	jmp	xfa_havebase

xfa_default:
	mov	eax, XT_DEFAULT_BASE

xfa_havebase:
	mov	ebx, DeviceExtension
	mov	[ebx].DEVEXT.dxBase, eax

ifdef XT_CLAIM_RANGE
;  Claim the range through SCSIPORT rather than just using the number.
;
;  OFF BY DEFAULT, and that default was bought with a hung shutdown.
;
;  It was added because the working driver does it - T130.MPD imports
;  ScsiPortGetDeviceBase, and a shipping implementation outranks the sample
;  (technique 81). But T130 imports **ScsiPortFreeDeviceBase** as well, and we
;  did not: we took a mapping at init and never gave it back.
;
;  That asymmetry stayed invisible for one run because of an unrelated bug. The
;  node had been mis-assigned 0320-033F while the driver was pinned to 0300, so
;  this call asked for a range the node did not own, SCSIPORT refused it, and
;  the fallback below ran - holding nothing. Fixing the INF gave the node 0300,
;  the claim then SUCCEEDED, and the very next shutdown hung in VMM.
;
;  So the clean shutdown we measured was partly an accident of the resource bug,
;  and correcting that bug is what exposed this one. Re-enable only together
;  with a matching ScsiPortFreeDeviceBase at teardown.
;
;  The transport moves every byte with raw IN and OUT and needs no mapping: on
;  x86 ISA this call hands back the port number it was given.
	push	TRUE			; InIoSpace
	push	XT_PORT_COUNT		; NumberOfBytes
	push	0			; IoAddress.HighPart
	push	eax			; IoAddress.LowPart
	push	[esi].PORT_CONFIGURATION_INFORMATION.SystemIoBusNumber
	push	Isa			; BusType
	push	ebx			; HwDeviceExtension
	call	ScsiPortGetDeviceBase
	or	eax, eax
	jnz	xfa_mapped
	mov	ebx, DeviceExtension
	mov	eax, [ebx].DEVEXT.dxBase
xfa_mapped:
endif
	mov	XTIDE_BasePort, ax

;  Probe. This is the transport's own entry point, unchanged from the port
;  driver: settle the register stride by reading only, settle the data
;  transport, IDENTIFY the master, capture geometry, and read LBA 0 back to
;  prove the path end to end.
	call	XTIDE_Probe
	jc	xfa_notfound

	mov	ebx, DeviceExtension
	mov	[ebx].DEVEXT.dxFound, 1

;  Describe the adapter. Everything not set here was zeroed by SCSIPORT.
	mov	[esi].PORT_CONFIGURATION_INFORMATION.NumberOfBuses, 1
	mov	[esi].PORT_CONFIGURATION_INFORMATION.MaximumTransferLength, XT_MAX_XFER
	mov	[esi].PORT_CONFIGURATION_INFORMATION.NumberOfPhysicalBreaks, XT_PHYS_BREAKS
	mov	[esi].PORT_CONFIGURATION_INFORMATION.MaximumNumberOfTargets, XT_MAX_TARGETS
	mov	[esi].PORT_CONFIGURATION_INFORMATION.AlignmentMask, 0

;  Initiator id 7 is the conventional host id. Nothing on this card cares, but
;  a class driver will not enumerate a target it believes is the initiator, so
;  it must not collide with target 0.
	mov	[esi].PORT_CONFIGURATION_INFORMATION.InitiatorBusId, 7

;  No interrupt, no DMA, no bus mastering. Everything moves through IN and OUT
;  on an 8-bit bus. See the note in DriverEntry about NOT asking for IRQ 0.
	mov	[esi].PORT_CONFIGURATION_INFORMATION.BusInterruptLevel, 0
	mov	[esi].PORT_CONFIGURATION_INFORMATION.BusInterruptVector, 0
	mov	[esi].PORT_CONFIGURATION_INFORMATION.DmaChannel, 0FFFFFFFFh
	mov	[esi].PORT_CONFIGURATION_INFORMATION.Master, FALSE
ifdef XT_SPC_SGF
	mov	[esi].PORT_CONFIGURATION_INFORMATION.ScatterGather, TRUE
else
	mov	[esi].PORT_CONFIGURATION_INFORMATION.ScatterGather, FALSE
endif
	mov	[esi].PORT_CONFIGURATION_INFORMATION.Dma32BitAddresses, FALSE
	mov	[esi].PORT_CONFIGURATION_INFORMATION.DemandMode, FALSE
	mov	[esi].PORT_CONFIGURATION_INFORMATION.CachesData, FALSE

ifdef XT_SPC_NOMAP
	mov	[esi].PORT_CONFIGURATION_INFORMATION.MapBuffers, FALSE
else
	mov	[esi].PORT_CONFIGURATION_INFORMATION.MapBuffers, TRUE
endif
	mov	[esi].PORT_CONFIGURATION_INFORMATION.NeedPhysicalAddresses, FALSE
	mov	[esi].PORT_CONFIGURATION_INFORMATION.TaggedQueuing, FALSE
	mov	[esi].PORT_CONFIGURATION_INFORMATION.AutoRequestSense, TRUE
	mov	[esi].PORT_CONFIGURATION_INFORMATION.MultipleRequestPerLu, FALSE

;  RealModeInitialized - the one genuinely open field.
;
;  Documented as "indicates the real-mode driver has initialized the card;
;  always initialized by ScsiPort". On this machine that is literally true:
;  the XT-IDE Universal BIOS option ROM has already set the card up and INT 13h
;  is serving the boot disk through the real-mode mapper when we are called.
;
;  It is left FALSE anyway, because FALSE is what PC2X and every sample use and
;  it is therefore the only value with evidence behind it. If the miniport
;  loads and the boot volume is NOT taken over from RMM, this is the first
;  thing to flip - it is one rebuild, and -DXT_REAL_MODE_INIT does it.
ifdef XT_REAL_MODE_INIT
	mov	[esi].PORT_CONFIGURATION_INFORMATION.RealModeInitialized, TRUE
else
	mov	[esi].PORT_CONFIGURATION_INFORMATION.RealModeInitialized, FALSE
endif

;  BufferAccessScsiPortControlled says the miniport will NOT touch the data
;  buffers directly. We move every byte ourselves with IN and OUT, so it is
;  FALSE. An earlier session recorded this field as "makes SCSIPORT emulate
;  scatter/gather", which was wrong; that is SCSIPORT_GF_EMUL_SG.
ifdef XT_SPC_BACF
;  Without scatter/gather SCSIPORT sends one 4 KB page per request (DDK
;  FAQ1004 2.5). TRUE makes SCSIPORT emulate scatter/gather for a PIO
;  adapter, so long as the data moves only through its port-buffer calls.
	mov	[esi].PORT_CONFIGURATION_INFORMATION.BufferAccessScsiPortControlled, TRUE
else
	mov	[esi].PORT_CONFIGURATION_INFORMATION.BufferAccessScsiPortControlled, FALSE
endif

;  Fill the INQUIRY product id from the model string IDENTIFY returned, so the
;  device shows up in Device Manager as the drive that is actually fitted
;  rather than as a generic name.
	call	XtFillProductId

	pop	edi
	pop	esi
	pop	ebx
	mov	eax, SP_RETURN_FOUND
	ret

xfa_notfound:
	pop	edi
	pop	esi
	pop	ebx
	mov	eax, SP_RETURN_NOT_FOUND
	ret

XtFindAdapter ENDP

;============================================================================
; XtFillProductId - copy 16 characters of the de-swapped IDENTIFY model string
;                   into the INQUIRY template's product-id field.
;
;   Uses: EAX, ECX, ESI, EDI
;============================================================================
XtFillProductId PROC

	mov	esi, OFFSET XTIDE_UnitModel	; unit 0 = master, 40 bytes
	mov	edi, OFFSET XtInquiry + 16
	mov	ecx, 16
	cld
xfp_loop:
	lodsb
	cmp	al, 20h				; scrub anything unprintable -
	jb	xfp_space			; a garbled byte here would be
	cmp	al, 7Eh				; visible in Device Manager
	jbe	xfp_store
xfp_space:
	mov	al, 20h
xfp_store:
	stosb
	loop	xfp_loop
	ret

XtFillProductId ENDP

;============================================================================
; XtParseBase - read the I/O base the user typed on the Settings tab.
;
;   In:   ESI -> ASCIIZ ArgumentString, or NULL
;   Out:  EAX = base address, or 0 if the string does not carry one
;   Uses: EAX, ECX, EDX, ESI  (EBX, EDI preserved)
;
;   Format `PORT=0x300`, matching the convention Imation's own miniport README
;   documents for exactly this problem (technique 75) - a machine where the
;   driver cannot work the address out for itself and the owner simply knows
;   it. The XT-CF's base is set in the XTIDE Universal BIOS, so the person
;   installing this has already chosen it and can just say so.
;
;   Case-insensitive, `0x` optional, up to four hex digits. Anything
;   unparseable returns 0 and the caller falls through to the device node -
;   a typo must not be able to point the driver at nothing and wedge a boot.
;============================================================================
XtParseBase PROC

	push	ebx
	push	edi
	xor	eax, eax
	or	esi, esi
	jz	xpb_out

xpb_next:
	cmp	byte ptr [esi], 0
	je	xpb_out
;  Match "port=" at ESI, lowercasing the input as we go. '=' already has bit 5
;  set, so the same OR leaves it alone.
	mov	edi, esi
	mov	edx, OFFSET XtPortTag
	mov	ecx, 5
xpb_cmp:
	mov	bl, [edi]
	or	bl, 20h
	cmp	bl, [edx]
	jne	xpb_advance
	inc	edi
	inc	edx
	dec	ecx
	jnz	xpb_cmp
	jmp	xpb_num
xpb_advance:
	inc	esi
	jmp	xpb_next

xpb_num:
	mov	esi, edi
;  Optional 0x / 0X prefix.
	cmp	byte ptr [esi], '0'
	jne	xpb_hex
	mov	bl, [esi+1]
	or	bl, 20h
	cmp	bl, 'x'
	jne	xpb_hex
	add	esi, 2

xpb_hex:
	xor	eax, eax
	xor	ecx, ecx			; digits accepted
xpb_digit:
	mov	bl, [esi]
	cmp	bl, '0'
	jb	xpb_end
	cmp	bl, '9'
	ja	xpb_alpha
	sub	bl, '0'
	jmp	xpb_acc
xpb_alpha:
	or	bl, 20h
	cmp	bl, 'a'
	jb	xpb_end
	cmp	bl, 'f'
	ja	xpb_end
	sub	bl, 'a' - 10
xpb_acc:
	shl	eax, 4
	movzx	edx, bl
	or	eax, edx
	inc	esi
	inc	ecx
	cmp	ecx, 4
	jb	xpb_digit

xpb_end:
;  Nothing after "PORT=", or a base that cannot be an XT-IDE taskfile: below
;  100h it reaches the planar chips (20h is the 8259), above 3E0h a stride-2
;  bank passes 3FFh and aliases at the XT's 10-bit decode.
	or	ecx, ecx
	jz	xpb_bad
	cmp	eax, 100h
	jb	xpb_bad
	cmp	eax, 3E0h
	ja	xpb_bad
	test	al, 7
	jz	xpb_out
xpb_bad:
	xor	eax, eax

xpb_out:
	pop	edi
	pop	ebx
	ret

XtParseBase ENDP

;============================================================================
; XtInitialize - called after FindAdapter succeeded.
;
;   The card needs no initialisation beyond what the probe already did: the
;   option ROM has set it up and the drive has answered IDENTIFY.
;============================================================================
XtInitialize PROC STDCALL DeviceExtension:DWORD

	mov	eax, TRUE
	ret

XtInitialize ENDP

;============================================================================
; XtResetBus - there is no bus to reset.
;
;   Returning FALSE would tell SCSIPORT the adapter is broken. There is
;   nothing to do and nothing wrong, so say so.
;============================================================================
XtResetBus PROC STDCALL DeviceExtension:DWORD, PathId:DWORD

ifdef XT_YIELD_COMMIT
;  A write still waiting on its commit belongs to the bus being reset: stop
;  its timer and hand it back, or SCSIPORT waits for it forever.
	push	ebx
	push	esi
	mov	esi, DeviceExtension
	mov	ebx, [esi].DEVEXT.dxSrb
	or	ebx, ebx
	jz	xrb_out
	mov	[esi].DEVEXT.dxSrb, 0
	mov	XTIDE_CommitPending, 0
	push	0			; timer value 0 cancels
	push	OFFSET XtTimer
	push	esi
	push	RequestTimerCall
	call	ScsiPortNotification
	add	esp, 16
	mov	al, SRB_STATUS_BUS_RESET
	mov	edx, esi
	call	XtFinish
xrb_out:
	pop	esi
	pop	ebx
endif
	mov	eax, TRUE
	ret

XtResetBus ENDP

;============================================================================
; XtStartIo - the SRB dispatch. This is the only genuinely new code in the
;             port; everything below it is the transport we already had.
;
;   The transfer runs inline, as in zikolas/cfu1-win9x's synchronous polled
;   engine: the data phase must not be interrupted (see XTIDE_ReadData), and a
;   synchronous driver tears down cleanly. The one exception is a write's
;   flash commit (XT_YIELD_COMMIT): the data is already on the card, so the
;   request is left open and XtTimer completes it when the drive is idle.
;============================================================================
XtStartIo PROC STDCALL DeviceExtension:DWORD, Srb:DWORD

	push	ebx
	push	esi
	push	edi

	mov	ebx, Srb

;  Everything that is not an EXECUTE_SCSI is either a no-op we can honestly
;  succeed, or something this adapter does not implement. Answering FLUSH and
;  SHUTDOWN honestly matters: a class driver that gets INVALID_REQUEST back
;  from a shutdown flush may not proceed, and shutdown is the path this whole
;  port exists to fix.
	movzx	eax, [ebx].SCSI_REQUEST_BLOCK.Function
	cmp	eax, SRB_FUNCTION_EXECUTE_SCSI
	je	xsi_execute
	cmp	eax, SRB_FUNCTION_FLUSH
	je	xsi_ok
	cmp	eax, SRB_FUNCTION_SHUTDOWN
	je	xsi_flush
	cmp	eax, SRB_FUNCTION_RESET_BUS
	je	xsi_ok
	cmp	eax, SRB_FUNCTION_RESET_DEVICE
	je	xsi_ok
	cmp	eax, SRB_FUNCTION_RELEASE_QUEUE
	je	xsi_ok
	jmp	xsi_badfunc

;----------------------------------------------------------------------------
xsi_execute:
;  Only target 0 (the ATA master) exists unless a slave was found. Report an
;  absent target as a selection timeout, which is what stops the class driver
;  walking the rest of the bus.
	cmp	[ebx].SCSI_REQUEST_BLOCK.Lun, 0
	jne	xsi_noselect
	movzx	eax, [ebx].SCSI_REQUEST_BLOCK.TargetId
	or	eax, eax
	jz	xsi_target_ok
	cmp	eax, 1
	jne	xsi_noselect
	cmp	XTIDE_SlavePresent, 0
	je	xsi_noselect
xsi_target_ok:

;  Select the ATA unit this target maps to BEFORE anything reads geometry.
;
;  XTIDE_SelectUnit swaps the working geometry globals to the chosen unit, so
;  every later read of XTIDE_TotalSec / Cyls / Heads / Spt - the transfer's
;  bounds check and READ CAPACITY both - has to happen after it. Doing it just
;  before XTIDE_XferRun instead left both of those reading whichever unit was
;  selected last. Invisible on this machine, which has one disk; wrong the
;  moment a slave is fitted, and silently so.
	movzx	eax, [ebx].SCSI_REQUEST_BLOCK.TargetId
	call	XTIDE_SelectUnit

	movzx	eax, byte ptr [ebx].SCSI_REQUEST_BLOCK.Cdb

	cmp	al, SCSIOP_READ
	je	xsi_read10
	cmp	al, SCSIOP_WRITE
	je	xsi_write10
	cmp	al, SCSIOP_READ6
	je	xsi_read6
	cmp	al, SCSIOP_WRITE6
	je	xsi_write6
	cmp	al, SCSIOP_INQUIRY
	je	xsi_inquiry
	cmp	al, SCSIOP_READ_CAPACITY
	je	xsi_capacity
	cmp	al, SCSIOP_MODE_SENSE6
	je	xsi_modesense
ifdef XT_STATS
	cmp	al, 0C0h
	je	xsi_stats
endif

;  Commands with nothing to do on a CF card behind a PIO bridge. Each is a
;  deliberate success, not a catch-all: TEST UNIT READY is how a class driver
;  asks whether the medium is there, SYNCHRONIZE CACHE is the shutdown flush,
;  and VERIFY on a device with no write cache has already happened.
	cmp	al, SCSIOP_TEST_UNIT_READY
	je	xsi_ok
	cmp	al, SCSIOP_SYNCHRONIZE_CACHE
	je	xsi_flush
	cmp	al, SCSIOP_VERIFY
	je	xsi_ok
	cmp	al, SCSIOP_START_STOP_UNIT
	je	xsi_ok
	cmp	al, SCSIOP_REZERO_UNIT
	je	xsi_ok
	cmp	al, SCSIOP_SEEK
	je	xsi_ok
	cmp	al, SCSIOP_MEDIUM_REMOVAL
	je	xsi_ok
	cmp	al, SCSIOP_MODE_SELECT6
	je	xsi_ok

	mov	cl, 20h			; invalid command operation code
	jmp	xsi_refuse

;----------------------------------------------------------------------------
;  READ(10) / WRITE(10). CDB is big-endian: LBA at [2..5], block count at
;  [7..8]. Assembled a byte at a time rather than with BSWAP, because BSWAP is
;  486 and up and the target machine is a 386 accelerator card.
;----------------------------------------------------------------------------
xsi_read10:
	mov	XTIDE_ReqIsWrite, 0
	jmp	xsi_rw10
xsi_write10:
	mov	XTIDE_ReqIsWrite, 1
xsi_rw10:
	lea	esi, [ebx].SCSI_REQUEST_BLOCK.Cdb

	movzx	eax, byte ptr [esi+2]
	shl	eax, 8
	mov	al, [esi+3]
	shl	eax, 8
	mov	al, [esi+4]
	shl	eax, 8
	mov	al, [esi+5]
	mov	XTIDE_ReqLba, eax

	movzx	eax, byte ptr [esi+7]
	shl	eax, 8
	mov	al, [esi+8]
	mov	XTIDE_ReqCount, eax
	jmp	xsi_transfer

;----------------------------------------------------------------------------
;  READ(6) / WRITE(6). 21-bit LBA in [1..3] with the top three bits of [1]
;  reserved, and a byte count in [4] where zero means 256 blocks.
;----------------------------------------------------------------------------
xsi_read6:
	mov	XTIDE_ReqIsWrite, 0
	jmp	xsi_rw6
xsi_write6:
	mov	XTIDE_ReqIsWrite, 1
xsi_rw6:
	lea	esi, [ebx].SCSI_REQUEST_BLOCK.Cdb

	movzx	eax, byte ptr [esi+1]
	and	eax, 01Fh
	shl	eax, 8
	mov	al, [esi+2]
	shl	eax, 8
	mov	al, [esi+3]
	mov	XTIDE_ReqLba, eax

	movzx	eax, byte ptr [esi+4]
	or	eax, eax
	jnz	xsi_have6
	mov	eax, 256
xsi_have6:
	mov	XTIDE_ReqCount, eax

;----------------------------------------------------------------------------
xsi_transfer:
;  A zero-length transfer is legal and means "no data" - succeed without
;  touching the card.
	cmp	XTIDE_ReqCount, 0
	je	xsi_ok
ifdef XT_STATS
	mov	eax, XTIDE_ReqCount
	cmp	XTIDE_ReqIsWrite, 0
	je	xst_read
	inc	XS_Stats[40]
	add	XS_Stats[44], eax
	jmp	xst_done
xst_read:
	inc	XS_Stats[0]
	add	XS_Stats[4], eax
	xor	ecx, ecx		; size bucket
	cmp	eax, 1
	je	xst_bucket
	inc	ecx
	cmp	eax, 8
	jb	xst_bucket
	inc	ecx
	cmp	eax, 8
	je	xst_bucket
	inc	ecx
	cmp	eax, 16
	jb	xst_bucket
	inc	ecx
	cmp	eax, 32
	jb	xst_bucket
	inc	ecx
	cmp	eax, 64
	jb	xst_bucket
	inc	ecx
	cmp	eax, 128
	jb	xst_bucket
	inc	ecx
xst_bucket:
	inc	XS_Stats[8+ecx*4]
xst_done:
endif

;  The buffer must hold what the CDB asks for: a short one would let a read
;  write past it in ring 0, or a write send what follows it to the disk.
	mov	eax, XTIDE_ReqCount
	shl	eax, 9
	cmp	eax, [ebx].SCSI_REQUEST_BLOCK.DataTransferLength
	ja	xsi_badreq

;  Refuse anything past the end of the medium rather than letting the taskfile
;  wrap. XTIDE_TotalSec is zero on a CHS-only drive, in which case the
;  transport addresses in CHS and this bound does not apply.
	cmp	XTIDE_TotalSec, 0
	je	xsi_nobound
	mov	eax, XTIDE_ReqLba
	add	eax, XTIDE_ReqCount
	jc	xsi_badreq
	cmp	eax, XTIDE_TotalSec
	ja	xsi_badreq
xsi_nobound:

;  MapBuffers is TRUE, so DataBuffer is a flat mapped address covering the
;  whole transfer and there is no descriptor list to walk. That is the whole
;  reason this driver cannot repeat technique 85.
	mov	eax, [ebx].SCSI_REQUEST_BLOCK.DataBuffer
	or	eax, eax
	jz	xsi_badreq
	mov	XTIDE_ReqBuf, eax

ifdef XT_SPC_SG
	mov	XTIDE_SpcBuf, 1
	call	XTIDE_XferRun
	mov	XTIDE_SpcBuf, 0		; leaves EFLAGS alone: CF is still the result
else
	call	XTIDE_XferRun
endif
	jc	xsi_ioerror
ifdef XT_YIELD_COMMIT
	cmp	XTIDE_CommitPending, 0
	jne	xsi_yield
endif

;  XferRun drains ReqCount to zero on success, so the whole request moved and
;  DataTransferLength stands as SCSIPORT set it.
	jmp	xsi_ok

;----------------------------------------------------------------------------
xsi_inquiry:
	mov	esi, OFFSET XtInquiry
	mov	ecx, XT_INQUIRY_LEN
	jmp	xsi_copyout

xsi_modesense:
	mov	esi, OFFSET XtModeSense
	mov	ecx, XT_MODESENSE_LEN
	jmp	xsi_copyout

ifdef XT_STATS
;  Vendor CDB C0h: byte 1 bit 0 clear returns the counters, set zeroes them.
xsi_stats:
	test	byte ptr [ebx].SCSI_REQUEST_BLOCK.Cdb[1], 1
	jnz	xsi_stats_zero
	mov	esi, OFFSET XS_Stats
	mov	ecx, 128
	jmp	xsi_copyout
xsi_stats_zero:
	mov	edi, OFFSET XS_Stats
	mov	ecx, 31
	xor	eax, eax
	cld
	rep	stosd
	jmp	xsi_ok
endif

xsi_capacity:
;  Big-endian last-LBA then block length. A drive with no LBA28 capacity
;  reports its CHS product instead, so a CHS-only card still gets a size.
	mov	eax, XTIDE_TotalSec
	or	eax, eax
	jnz	xsi_cap_have
	mov	eax, XTIDE_Cyls
	imul	eax, XTIDE_Heads
	imul	eax, XTIDE_Spt
xsi_cap_have:
	or	eax, eax
	jz	xsi_badreq
	dec	eax			; READ CAPACITY reports the LAST LBA

	mov	edi, OFFSET XtCapacity
	mov	ecx, eax
	shr	ecx, 24
	mov	[edi+0], cl
	mov	ecx, eax
	shr	ecx, 16
	mov	[edi+1], cl
	mov	ecx, eax
	shr	ecx, 8
	mov	[edi+2], cl
	mov	[edi+3], al

	mov	byte ptr [edi+4], 0
	mov	byte ptr [edi+5], (XT_SECTOR_SIZE SHR 16) AND 0FFh
	mov	byte ptr [edi+6], (XT_SECTOR_SIZE SHR 8) AND 0FFh
	mov	byte ptr [edi+7], XT_SECTOR_SIZE AND 0FFh

	mov	esi, OFFSET XtCapacity
	mov	ecx, 8

;----------------------------------------------------------------------------
;  Copy ECX bytes from ESI into the SRB's buffer, clamped to what the caller
;  asked for, and report the clamped length. A reply longer than the buffer is
;  a legal short transfer, not an error.
;----------------------------------------------------------------------------
xsi_copyout:
	mov	edi, [ebx].SCSI_REQUEST_BLOCK.DataBuffer
	or	edi, edi
	jz	xsi_badreq
	cmp	ecx, [ebx].SCSI_REQUEST_BLOCK.DataTransferLength
	jbe	xsi_copy_go
	mov	ecx, [ebx].SCSI_REQUEST_BLOCK.DataTransferLength
xsi_copy_go:
	mov	eax, ecx
ifdef XT_SPC_SG
;  Under SCSIPORT's scatter/gather emulation DataBuffer may stand for a
;  descriptor list, so a direct copy would overwrite it. This SCSIPORT copies
;  "register" memory into the SRB's buffer through the same emulation.
	push	eax
	invoke	ScsiPortReadRegisterBufferUchar, esi, edi, ecx
	pop	eax
else
	cld
	rep	movsb
endif
	mov	[ebx].SCSI_REQUEST_BLOCK.DataTransferLength, eax
	jmp	xsi_ok

;----------------------------------------------------------------------------
;  Completion. One exit, four statuses.
;----------------------------------------------------------------------------
;  Shutdown flush. Only a drive that reported FLUSH CACHE in IDENTIFY gets
;  one; a CF card with no write cache does not need it. A failure is still
;  reported as success: refusing the shutdown flush can stop the class driver
;  from shutting down, and the drive has nothing better to offer by then.
xsi_flush:
	movzx	eax, [ebx].SCSI_REQUEST_BLOCK.TargetId
	cmp	eax, 1
	ja	xsi_ok
	cmp	XTIDE_UnitFlush[eax*4], 0
	je	xsi_ok
	call	XTIDE_SelectUnit
	call	XTIDE_FlushCache
xsi_ok:
	mov	al, SRB_STATUS_SUCCESS
	jmp	xsi_complete
xsi_ioerror:
	mov	al, SRB_STATUS_ERROR
	jmp	xsi_complete
xsi_noselect:
	mov	al, SRB_STATUS_SELECTION_TIMEOUT
	jmp	xsi_complete
xsi_badreq:
	mov	cl, 24h			; invalid field in CDB

;  Refuse the way a disk does, CHECK CONDITION with sense (CL = ASC). With
;  SRB_STATUS_INVALID_REQUEST and no sense, a program's ASPI command can stay
;  pending for ever.
xsi_refuse:
	mov	[ebx].SCSI_REQUEST_BLOCK.DataTransferLength, 0
	mov	[ebx].SCSI_REQUEST_BLOCK.ScsiStatus, 2
	mov	al, SRB_STATUS_ERROR
	mov	edi, [ebx].SCSI_REQUEST_BLOCK.SenseInfoBuffer
	or	edi, edi
	jz	xsi_complete
	cmp	[ebx].SCSI_REQUEST_BLOCK.SenseInfoBufferLength, 14
	jb	xsi_complete
	mov	dword ptr [edi], 00050070h	; fixed format, ILLEGAL REQUEST
	mov	dword ptr [edi+4], 06000000h	; six more bytes
	mov	dword ptr [edi+8], 0
	mov	byte ptr [edi+12], cl
	mov	byte ptr [edi+13], 0
	mov	[ebx].SCSI_REQUEST_BLOCK.SenseInfoBufferLength, 14
	mov	al, SRB_STATUS_ERROR OR SRB_STATUS_AUTOSENSE_VALID
	jmp	xsi_complete
xsi_badfunc:
	mov	al, SRB_STATUS_BAD_FUNCTION

xsi_complete:
	mov	edx, DeviceExtension
	call	XtFinish
	jmp	xsi_out

ifdef XT_YIELD_COMMIT
;  No RequestComplete and no NextRequest: SCSIPORT sends nothing else until
;  XtTimer finishes this one, so the transport's globals stay ours.
xsi_yield:
	mov	esi, DeviceExtension
	mov	[esi].DEVEXT.dxSrb, ebx
	mov	[esi].DEVEXT.dxWakes, 0
	push	XT_COMMIT_TIMER_US
	push	OFFSET XtTimer
	push	esi
	push	RequestTimerCall
	call	ScsiPortNotification
	add	esp, 16
endif

xsi_out:
	pop	edi
	pop	esi
	pop	ebx
	mov	eax, TRUE
	ret

XtStartIo ENDP

;============================================================================
; XtFinish - complete an SRB and ask for the next one.
;
;   In:   AL = SRB status, EBX -> SRB, EDX -> device extension
;   Uses: EAX, ECX, EDX
;============================================================================
XtFinish PROC

	mov	[ebx].SCSI_REQUEST_BLOCK.SrbStatus, al

;  ScsiPortNotification is cdecl and varargs, so we clean the stack - and it
;  may clobber EDX, so keep the extension across the first call.
	push	edx
	push	ebx
	push	edx
	push	RequestComplete
	call	ScsiPortNotification
	add	esp, 12
	pop	edx

	push	edx
	push	NextRequest
	call	ScsiPortNotification
	add	esp, 8
	ret

XtFinish ENDP

ifdef XT_YIELD_COMMIT
;============================================================================
; XtTimer - HwTimer for a write left committing by XtStartIo.
;
;   Called by SCSIPORT from the timer interrupt. One status read: busy means
;   ask for the next tick, idle means complete the SRB.
;============================================================================
XtTimer PROC STDCALL DeviceExtension:DWORD

	push	ebx
	push	esi
	mov	esi, DeviceExtension
	mov	ebx, [esi].DEVEXT.dxSrb
	or	ebx, ebx
	jz	xtm_out			; cancelled by a bus reset

	call	XTIDE_CommitPoll
	or	eax, eax
	jnz	xtm_idle

	inc	[esi].DEVEXT.dxWakes
	cmp	[esi].DEVEXT.dxWakes, XT_COMMIT_WAKES
	jae	xtm_timeout
	push	XT_COMMIT_TIMER_US
	push	OFFSET XtTimer
	push	esi
	push	RequestTimerCall
	call	ScsiPortNotification
	add	esp, 16
	jmp	xtm_out

xtm_timeout:
	mov	XTIDE_CommitPending, 0
	mov	al, SRB_STATUS_TIMEOUT
	jmp	xtm_finish
xtm_idle:
	cmp	eax, 1
	mov	al, SRB_STATUS_SUCCESS
	je	xtm_finish
	mov	al, SRB_STATUS_ERROR
xtm_finish:
	mov	[esi].DEVEXT.dxSrb, 0
	mov	edx, esi
	call	XtFinish
xtm_out:
	pop	esi
	pop	ebx
	ret

XtTimer ENDP
endif

	END
