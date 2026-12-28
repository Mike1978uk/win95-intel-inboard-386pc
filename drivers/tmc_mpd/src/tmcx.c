/* TMCX.MPD - Windows 95 SCSI miniport for cards with the Future Domain TMC-950 chip (TMC-850
 * family) and for the Seagate ST01 and ST02.
 *
 * The card is a window in memory: control and status in one register, SCSI data in another 200h
 * above it. An access to the data register acknowledges the byte by itself. The card holds the
 * CPU for a byte that is on its way, but only for about 13 us; after that a read returns a byte
 * that was never sent and a write is lost. Either way the target still has bytes to move when
 * the host has counted them all. That is how a slip is noticed: the command then runs again,
 * waiting for every byte, and so does all later disk work on that target.
 *
 * Commands run to the end inside StartIo. IDENTIFY goes out without the disconnect bit, so no
 * target ever reselects and no interrupt is used. HwInterrupt is NULL and the level is 0: the
 * install file sets Polling, or SCSIPORT would connect IRQ 0, the timer. */
#include "port.h"

#define OUR_ID          7
#define CARD_SIZE       0x2000
#define DATA_OFF        0x200           /* data register, from the control register */
#define REGS_TMC950     0x1C00
#define REGS_ST01       0x1A00

/* Control register, written. */
#define C_RST           0x01
#define C_SEL           0x02
#define C_BSY           0x04
#define C_ATN           0x08
#define C_ARB           0x10
#define C_PAR           0x20
#define C_DRV           0x80            /* put our byte on the bus */

/* Status register, read. */
#define S_BSY           0x01
#define S_IO            0x04
#define S_REQ           0x10
#define S_SEL           0x20
#define S_ARB           0x80
#define S_PHASE         0x3F

/* Status bits of each phase, REQ and BSY included. */
#define PH_DATA_OUT     0x11
#define PH_DATA_IN      0x15
#define PH_COMMAND      0x19
#define PH_MSG_OUT      0x1B
#define PH_STATUS       0x1D
#define PH_MSG_IN       0x1F

#define BLOCK           512
#define EDGE            16              /* bytes at each end of a block that wait for REQ */
#define MIDDLE          (BLOCK - 2 * EDGE)

#define TYPE_UNKNOWN    0xFF

typedef struct {
    volatile UCHAR *ctl;                /* control and status */
    volatile UCHAR *dat;
    UCHAR   type[8][8];                 /* device type per target and LUN, from INQUIRY as it passes */
    UCHAR   slow;                       /* bit per target that slipped */
    PSCSI_REQUEST_BLOCK own;            /* our REQUEST SENSE while it runs; its buffer is flat */
    ULONG   done, saved;                /* bytes moved; the target's saved data pointer */
    UCHAR   status;
    BOOLEAN fast;                       /* this command may move blocks without waiting */
    BOOLEAN overrun;                    /* the target had more to move than was asked for */
    ULONG   mid[MIDDLE / 4];            /* the middle of a block, between the card and the SRB */
} DEVEXT;

/* -nostdlib: gcc may still emit calls to these for struct copies and clears. */
void *memset( void *d, int c, unsigned n )
{
    UCHAR *p = d;
    while( n-- ) *p++ = (UCHAR)c;
    return( d );
}

void *memcpy( void *d, const void *s, unsigned n )
{
    UCHAR *p = d;
    const UCHAR *q = s;
    while( n-- ) *p++ = *q++;
    return( d );
}

/* An SRB's data may be scattered: DataBuffer is only the first piece's address, and the rest is
 * reached through SCSIPORT's buffer calls, which find the piece from the pointer. They match it
 * against every active request's address range, so a buffer that is not an SRB's data must never
 * be passed as the second argument. */
#define SRB_PUT( srb, at, from, n ) \
    ScsiPortReadRegisterBufferUchar( (PUCHAR)(from), (PUCHAR)(srb)->DataBuffer + (at), n )
#define SRB_GET( to, srb, at, n ) \
    ScsiPortWriteRegisterBufferUchar( (PUCHAR)(to), (PUCHAR)(srb)->DataBuffer + (at), n )

/* Wait until (status & mask) == want in two reads running, as the lines settle one after
 * another. Returns the status, or -1 when time runs out. */
static int wait( DEVEXT *d, UCHAR mask, UCHAR want, ULONG us )
{
    ULONG i;
    UCHAR v;

    for( i = 0; i < us / 10 + 64; ++i ) {
        v = *d->ctl;
        if( (v & mask) == want && *d->ctl == v ) return( v );
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    return( -1 );
}

static void bus_reset( DEVEXT *d )
{
    *d->ctl = C_RST;
    ScsiPortStallExecution( 100 );      /* reset hold: 25 us minimum */
    *d->ctl = 0;
    ScsiPortStallExecution( 250000 );   /* reset to selection: 250 ms */
}

/* Up to n bytes, each after REQ, for as long as the target stays in the phase. */
static ULONG bytes( DEVEXT *d, UCHAR phase, PUCHAR p, ULONG n, ULONG us )
{
    ULONG done;
    int   v;

    for( done = 0; done < n; ++done ) {
        v = wait( d, S_REQ, S_REQ, us );
        if( v < 0 || (v & S_PHASE) != phase ) break;
        if( phase & S_IO ) p[done] = *d->dat;
        else *d->dat = p[done];
    }
    return( done );
}

/* The same between the bus and an SRB's data. */
static ULONG srb_bytes( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR phase, ULONG n, ULONG us )
{
    UCHAR buf[128];

    if( srb == d->own ) return( bytes( d, phase, (PUCHAR)srb->DataBuffer + d->done, n, us ) );
    if( n > sizeof( buf ) ) n = sizeof( buf );
    if( phase == PH_DATA_OUT ) SRB_GET( buf, srb, d->done, n );
    n = bytes( d, phase, buf, n, us );
    if( phase == PH_DATA_IN && n ) SRB_PUT( srb, d->done, buf, n );
    return( n );
}

/* n dwords between the data register and memory, at the card's own pace. The register answers
 * over 512 bytes, so the address may move as it does in memory. */
static inline void card_in( volatile UCHAR *dat, PULONG to, ULONG n )
{
    __asm__ volatile( "cld; rep movsl" : "+S"( dat ), "+D"( to ), "+c"( n ) : : "memory" );
}

static inline void card_out( volatile UCHAR *dat, const ULONG *from, ULONG n )
{
    __asm__ volatile( "cld; rep movsl" : "+D"( dat ), "+S"( from ), "+c"( n ) : : "memory" );
}

/* One whole block: its ends wait for the target, which pauses between blocks; the middle does
 * not. It goes through memory of ours because Windows 95 has no 32-bit call for SRB data, and
 * the ISA bus, not memory, is what takes the time. */
static void block( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR phase, ULONG us )
{
    ULONG n = srb_bytes( d, srb, phase, EDGE, us );

    d->done += n;
    if( n != EDGE ) return;
    if( wait( d, S_REQ, S_REQ, us ) < 0 || (*d->ctl & S_PHASE & ~S_REQ) != (phase & ~S_REQ) ) return;
    if( phase == PH_DATA_IN ) {
        card_in( d->dat, d->mid, MIDDLE / 4 );
        SRB_PUT( srb, d->done, d->mid, MIDDLE );
    } else {
        SRB_GET( d->mid, srb, d->done, MIDDLE );
        card_out( d->dat, d->mid, MIDDLE / 4 );
    }
    d->done += MIDDLE;
    d->done += srb_bytes( d, srb, phase, EDGE, us );
}

/* Only where the target sends or takes every byte asked for: READ and WRITE of whole blocks to
 * a disk, WORM, CD-ROM or optical drive. Its extra bytes at the end then mean a slip. */
static BOOLEAN may_fast( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    UCHAR t = d->type[srb->TargetId][srb->Lun], op = srb->Cdb[0];

    if( srb == d->own || (d->slow & (1 << srb->TargetId)) ) return( FALSE );
    if( t != 0 && t != 4 && t != 5 && t != 7 ) return( FALSE );
    if( !srb->DataTransferLength || srb->DataTransferLength % BLOCK ) return( FALSE );
    if( srb->SrbFlags & SRB_FLAGS_DATA_IN ) return( op == 0x08 || op == 0x28 || op == 0xA8 );
    return( op == 0x0A || op == 0x2A || op == 0xAA || op == 0x2E );
}

static BOOLEAN select( DEVEXT *d, UCHAR target )
{
    if( wait( d, S_BSY | S_SEL, 0, 250000 ) < 0 ) return( FALSE );
    *d->ctl = 0;
    *d->dat = 1 << OUR_ID;
    *d->ctl = C_PAR | C_ARB;
    if( wait( d, S_ARB, S_ARB, 250000 ) >= 0 ) {
        *d->ctl = C_DRV | C_PAR | C_ATN | C_BSY | C_SEL;
        *d->dat = (UCHAR)((1 << OUR_ID) | (1 << target));
        *d->ctl = C_DRV | C_PAR | C_ATN | C_SEL;
        if( wait( d, S_BSY, S_BSY, 250000 ) >= 0 ) {
            *d->ctl = C_DRV | C_PAR | C_ATN;    /* ATN asks for MESSAGE OUT */
            return( TRUE );
        }
    }
    *d->ctl = 0;
    return( FALSE );
}

static UCHAR result( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    UCHAR t;

    srb->ScsiStatus = d->status;
    if( srb->Cdb[0] == 0x12 && !(srb->Cdb[1] & 1) && d->done > 0 && srb != d->own ) {
        SRB_GET( &t, srb, 0, 1 );
        d->type[srb->TargetId][srb->Lun] = (t & 0xE0) ? TYPE_UNKNOWN : (t & 0x1F);
    }
    if( d->status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( d->status != 0x00 ) return( SRB_STATUS_ERROR );
    if( d->done < srb->DataTransferLength || d->overrun ) {
        srb->DataTransferLength = d->done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

/* One command, from selection to the bus going free. */
static UCHAR run( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG   us = (srb->TimeOutValue && srb->TimeOutValue < 10 ? srb->TimeOutValue : 10) * 1000000;
    ULONG   left;
    UCHAR   phase, msg, len, reply, junk[128];
    BOOLEAN identify = TRUE;
    int     v;

    d->done = d->saved = 0;
    d->status = 0xFF;
    d->overrun = FALSE;
    reply = 0;
    if( !select( d, srb->TargetId ) ) return( SRB_STATUS_SELECTION_TIMEOUT );
    for( ;; ) {
        v = wait( d, S_REQ | S_BSY, S_REQ | S_BSY, us );
        if( v < 0 ) {
            if( !(*d->ctl & S_BSY) ) break;     /* the target let go of the bus */
            bus_reset( d );
            return( SRB_STATUS_TIMEOUT );
        }
        phase = (UCHAR)(v & S_PHASE);
        if( phase == PH_MSG_OUT ) {
            msg = identify ? (UCHAR)(0x80 | srb->Lun) : reply ? reply : 0x08;
            identify = FALSE;
            reply = 0;
            *d->ctl = C_DRV | C_PAR;            /* ATN off before the last message byte */
            *d->dat = msg;
            continue;
        }
        *d->ctl = (UCHAR)(C_PAR | ((phase & S_IO) ? 0 : C_DRV) | (reply ? C_ATN : 0));
        switch( phase ) {
        case PH_COMMAND:
            if( bytes( d, phase, srb->Cdb, srb->CdbLength, us ) != srb->CdbLength ) {
                bus_reset( d );
                return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
            }
            break;
        case PH_DATA_IN:
        case PH_DATA_OUT:
            left = srb->DataTransferLength - d->done;
            if( !left || (phase == PH_DATA_IN) != ((srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0) ) {
                d->overrun = TRUE;
                /* After a slip the command runs again and puts right what these zeros write;
                 * otherwise they would stay on the medium. */
                if( phase == PH_DATA_OUT && !d->fast ) {
                    bus_reset( d );
                    return( SRB_STATUS_DATA_OVERRUN );
                }
                memset( junk, 0, sizeof( junk ) );
                bytes( d, phase, junk, sizeof( junk ), us );
            } else if( d->fast && left >= BLOCK ) {
                block( d, srb, phase, us );
            } else {
                d->done += srb_bytes( d, srb, phase, left, us );
            }
            break;
        case PH_STATUS:
            d->status = *d->dat;
            break;
        case PH_MSG_IN:
            msg = *d->dat;
            switch( msg ) {
            case 0x00:                          /* COMMAND COMPLETE: the bus goes free next */
                wait( d, S_BSY, 0, 250000 );
                *d->ctl = 0;
                return( result( d, srb ) );
            case 0x02:                          /* SAVE DATA POINTER */
                d->saved = d->done;
                break;
            case 0x03:                          /* RESTORE POINTERS */
                d->done = d->saved;
                break;
            case 0x01:                          /* extended: its length and bytes belong to it */
                if( bytes( d, PH_MSG_IN, &len, 1, us ) == 1 ) {
                    while( len-- && bytes( d, PH_MSG_IN, &msg, 1, us ) == 1 ) ;
                }
                /* fall through */
            default:                            /* MESSAGE REJECT at the MESSAGE OUT that ATN brings */
                reply = 0x07;
                *d->ctl = C_PAR | C_ATN;
                break;
            }
            break;
        default:
            bus_reset( d );
            return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
        }
    }
    *d->ctl = 0;
    return( result( d, srb ) );
}

static UCHAR execute( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG len = srb->DataTransferLength;
    UCHAR s;

    d->fast = may_fast( d, srb );
    s = run( d, srb );
    if( d->fast && d->overrun ) {
        d->slow |= (UCHAR)(1 << srb->TargetId);
        d->fast = FALSE;
        srb->DataTransferLength = len;
        s = run( d, srb );
    }
    return( s );
}

/* REQUEST SENSE after CHECK CONDITION, before another command can clear it. */
static UCHAR sense( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    SCSI_REQUEST_BLOCK r;
    UCHAR s;

    if( status != SRB_STATUS_ERROR || srb->ScsiStatus != 0x02 || !srb->SenseInfoBuffer
        || !srb->SenseInfoBufferLength || (srb->SrbFlags & SRB_FLAGS_DISABLE_AUTOSENSE) ) return( status );
    memset( &r, 0, sizeof( r ) );
    r.Length = sizeof( r );
    r.Function = SRB_FUNCTION_EXECUTE_SCSI;
    r.TargetId = srb->TargetId;
    r.Lun = srb->Lun;
    r.CdbLength = 6;
    r.Cdb[0] = 0x03;
    r.Cdb[1] = (UCHAR)(srb->Lun << 5);
    r.Cdb[4] = srb->SenseInfoBufferLength;
    r.DataBuffer = srb->SenseInfoBuffer;
    r.DataTransferLength = srb->SenseInfoBufferLength;
    r.SrbFlags = SRB_FLAGS_DATA_IN;
    r.TimeOutValue = 2;
    d->own = &r;
    s = execute( d, &r );
    d->own = NULL;
    if( s != SRB_STATUS_SUCCESS && s != SRB_STATUS_DATA_OVERRUN ) return( status );
    srb->SenseInfoBufferLength = (UCHAR)r.DataTransferLength;
    return( status | SRB_STATUS_AUTOSENSE_VALID );
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;
    UCHAR s;

    switch( srb->Function ) {
    case SRB_FUNCTION_EXECUTE_SCSI:
        if( srb->PathId != 0 || srb->TargetId >= OUR_ID || srb->Lun > 7 ) s = SRB_STATUS_SELECTION_TIMEOUT;
        else s = sense( d, srb, execute( d, srb ) );
        break;
    case SRB_FUNCTION_RESET_BUS:
        bus_reset( d );
        s = SRB_STATUS_SUCCESS;
        break;
    case SRB_FUNCTION_ABORT_COMMAND:
        s = SRB_STATUS_ABORT_FAILED;            /* every command has ended before StartIo returns */
        break;
    default:
        s = SRB_STATUS_INVALID_REQUEST;
        break;
    }
    srb->SrbStatus = s;
    ScsiPortNotification( RequestComplete, d, srb );
    ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    bus_reset( ext );
    ScsiPortCompleteRequest( ext, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
    return( TRUE );
}

static BOOLEAN initialize( PVOID ext )
{
    /* No bus reset here: it would throw away state the targets hold, such as a network
     * interface the BlueSCSI has enabled. */
    *((DEVEXT *)ext)->ctl = 0;
    return( TRUE );
}

static BOOLEAN window_is( volatile UCHAR *p, UCHAR v )
{
    int i;

    for( i = 0; i < 255; ++i ) if( p[i] != v ) return( FALSE );
    return( TRUE );
}

/* The data window is one register: it reads the same throughout, and follows what is written
 * while the bus is idle. What was there is put back when it is not our card. */
static BOOLEAN is_card( DEVEXT *d, PUCHAR base, ULONG regs )
{
    volatile UCHAR *ctl = base + regs, *dat = ctl + DATA_OFF;
    UCHAR data = *dat, status = *ctl;

    if( !window_is( dat, data ) || ctl[1] != status || (status & (S_BSY | S_SEL)) ) return( FALSE );
    *ctl = C_DRV | C_PAR;
    *dat = (UCHAR)(data + 0x5A);
    if( !window_is( dat, (UCHAR)(data + 0x5A) ) ) {
        *ctl = status;
        *dat = data;
        return( FALSE );
    }
    *ctl = 0;
    d->ctl = ctl;
    d->dat = dat;
    return( TRUE );
}

/* The addresses the jumpers of these cards can give; TMCASPI.SYS looks at the same ones. */
static const ULONG places[] = { 0xC8000, 0xCA000, 0xCC000, 0xCE000, 0xDC000, 0xDE000, 0xE8000, 0xEA000 };

static BOOLEAN card_at( DEVEXT *d, PPORT_CONFIGURATION_INFORMATION ci, ULONG where )
{
    SCSI_PHYSICAL_ADDRESS a;
    PUCHAR base;

    a.HighPart = 0;
    a.LowPart = where;
    base = ScsiPortGetDeviceBase( d, ci->AdapterInterfaceType, ci->SystemIoBusNumber, a, CARD_SIZE, FALSE );
    if( base == NULL ) return( FALSE );
    /* The order matters: the ST01's data register covers the place the TMC-950 has its control
     * register, so the first test cannot take an ST01 for the other card. */
    return( is_card( d, base, REGS_TMC950 ) || is_card( d, base, REGS_ST01 ) );
}

static ULONG find_adapter( PVOID ext, PVOID context, PVOID bus, PCHAR args,
                           PPORT_CONFIGURATION_INFORMATION ci, PBOOLEAN again )
{
    DEVEXT *d = ext;
    ULONG   where, i;

    *again = FALSE;
    if( !ci->NumberOfAccessRanges || ci->AccessRanges == NULL ) return( SP_RETURN_ERROR );
    /* SCSIPORT passes a memory range on only if it is marked as RAM, and one from an install file
     * or from Device Manager is not: the address is then 0 and the card has to be looked for. */
    where = (*ci->AccessRanges)[0].RangeStart.LowPart;
    if( where ) {
        if( !card_at( d, ci, where ) ) return( SP_RETURN_NOT_FOUND );
    } else {
        for( i = 0; i < sizeof( places ) / sizeof( places[0] ) && !card_at( d, ci, places[i] ); ++i );
        if( i == sizeof( places ) / sizeof( places[0] ) ) return( SP_RETURN_NOT_FOUND );
        where = places[i];
    }
    memset( d->type, TYPE_UNKNOWN, sizeof( d->type ) );
    d->slow = 0;
    d->own = NULL;

    (*ci->AccessRanges)[0].RangeStart.HighPart = 0;
    (*ci->AccessRanges)[0].RangeStart.LowPart = where;
    (*ci->AccessRanges)[0].RangeLength = CARD_SIZE;
    (*ci->AccessRanges)[0].RangeInMemory = TRUE;
    ci->NumberOfBuses = 1;
    ci->InitiatorBusId[0] = OUR_ID;
    ci->MaximumTransferLength = 64 * 1024UL;
    ci->NumberOfPhysicalBreaks = 17;            /* 64 KB that starts part-way into a page */
    ci->BusInterruptLevel = 0;
    ci->BusInterruptVector = 0;
    ci->DmaChannel = 0xFFFFFFFF;
    /* Both are needed, or SCSIPORT sends disk reads one 4 KB page at a time (DDK FAQ1004 2.5):
     * scattered requests are accepted because all SRB data moves through SCSIPORT's calls. */
    ci->ScatterGather = TRUE;
    ci->BufferAccessScsiPortControlled = TRUE;
    ci->Master = FALSE;
    ci->MapBuffers = TRUE;
    ci->NeedPhysicalAddresses = FALSE;
    ci->TaggedQueuing = FALSE;
    ci->AutoRequestSense = TRUE;
    ci->MultipleRequestPerLu = FALSE;
    return( SP_RETURN_FOUND );
}

ULONG DriverEntry( PVOID driver, PVOID path ) __asm__( "_DriverEntry@8" );

ULONG DriverEntry( PVOID driver, PVOID path )
{
    HW_INITIALIZATION_DATA h;

    memset( &h, 0, sizeof( h ) );
    h.HwInitializationDataSize = sizeof( h );
    h.AdapterInterfaceType = Isa;
    h.HwInitialize = initialize;
    h.HwStartIo = start_io;
    h.HwFindAdapter = find_adapter;
    h.HwResetBus = reset_bus;
    h.DeviceExtensionSize = sizeof( DEVEXT );
    h.NumberOfAccessRanges = 1;
    h.MapBuffers = TRUE;
    h.AutoRequestSense = TRUE;
    return( ScsiPortInitialize( driver, path, &h, NULL ) );
}
