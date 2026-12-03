/* T130X.MPD - Windows 95 SCSI miniport for the Trantor T130B (NCR 53C400 around a 53C80), #61.
 *
 * Stage 1: polled, one request at a time, as T130.MPD is, but every transfer length correct.
 *
 * The 53C400 moves data in whole 128-byte blocks. A block the target leaves part-way is never
 * made ready and its bytes never reach the host; read while not ready, the buffer port hands out
 * the last whole block again (docs/captures/2026-12-03_c400_card/). So block mode is used only
 * where the target is known to send every byte asked for: READ and WRITE to block devices. All
 * else goes by PIO through the 53C80, which handles any length.
 *
 * I/O map (T130B, as T130.MPD and Linux's g_NCR5380 use it):
 *   base+0  53C400 control (w) / status (r)     base+1  block counter
 *   base+4  host buffer, read and written as words
 *   base+8..base+F  the 53C80 registers
 *
 * Interrupts are not used in this stage: HwInterrupt is NULL and BusInterruptLevel is 0, so
 * SCSIPORT connects nothing. A zero level with a handler would connect IRQ 0, the timer. */
#include "port.h"

#define DEFAULT_BASE    0x340
#define OUR_ID          7

/* 53C400 */
#define C400_CTL        0
#define C400_BLK        1
#define C400_BUF        4
#define CSR_RESET       0x80    /* w */
#define CSR_53C80_REG   0x80    /* r: block transfer stopped, 53C80 registers usable */
#define CSR_TRANS_DIR   0x40    /* 1 = from the SCSI bus to the host */
#define CSR_HOST_BUF_NOT_RDY 0x04

/* 53C80 */
#define R_DATA          8       /* r: current SCSI data, w: output data */
#define R_ICR           9
#define R_MODE          10
#define R_TCR           11
#define R_BUS           12      /* r: current bus status, w: select enable */
#define R_BAS           13      /* r: bus and status, w: start DMA send */
#define R_RPI           15      /* r: reset parity/interrupt, w: start DMA initiator receive */

#define ICR_RST         0x80
#define ICR_AIP         0x40
#define ICR_LA          0x20
#define ICR_ACK         0x10
#define ICR_BSY         0x08
#define ICR_SEL         0x04
#define ICR_ATN         0x02
#define ICR_DATA        0x01

#define MODE_DMA        0x02
#define MODE_ARB        0x01
#define MODE_EOP_INT    0x08

#define BUS_RST         0x80
#define BUS_BSY         0x40
#define BUS_REQ         0x20
#define BUS_SEL         0x02
#define BUS_PHASE       0x1C    /* MSG, C/D, I/O */
#define BUS_IO          0x04

#define PH_DATA_OUT     0x00
#define PH_DATA_IN      0x04
#define PH_COMMAND      0x08
#define PH_STATUS       0x0C
#define PH_MSG_OUT      0x18
#define PH_MSG_IN       0x1C

#define TYPE_UNKNOWN    0xFF

typedef struct {
    ULONG base;
    /* Peripheral device type per target and LUN, from INQUIRY data as it passes. Block mode
     * is allowed only for types whose READ and WRITE always move the full length. */
    UCHAR type[8][8];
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

static UCHAR rd( DEVEXT *d, ULONG r )
{
    return( ScsiPortReadPortUchar( (PUCHAR)(d->base + r) ) );
}

static void wr( DEVEXT *d, ULONG r, UCHAR v )
{
    ScsiPortWritePortUchar( (PUCHAR)(d->base + r), v );
}

/* Wait until (register & mask) == want. Bounded in time, not in reads: a read costs 5.5 us on
 * the 5160's bus but far less on a fast one. */
static BOOLEAN wait( DEVEXT *d, ULONG r, UCHAR mask, UCHAR want, ULONG us )
{
    ULONG i;

    for( i = 0; i < 64; ++i ) {
        if( (rd( d, r ) & mask) == want ) return( TRUE );
    }
    for( i = 0; i < us / 10 + 1; ++i ) {
        if( (rd( d, r ) & mask) == want ) return( TRUE );
        ScsiPortStallExecution( 10 );
    }
    return( FALSE );
}

/* Wait for the host buffer: TRUE when a block is ready, FALSE when the block transfer has
 * stopped (the 53C80 is handed back: the target left the data phase) or time ran out. */
static BOOLEAN block_ready( DEVEXT *d, ULONG us )
{
    ULONG i;
    UCHAR s;

    for( i = 0; i < us / 10 + 64; ++i ) {
        s = rd( d, C400_CTL );
        if( !(s & CSR_HOST_BUF_NOT_RDY) ) return( TRUE );
        if( s & CSR_53C80_REG ) return( FALSE );
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    return( FALSE );
}

static void chip_reset( DEVEXT *d )
{
    wr( d, C400_CTL, CSR_RESET );
    wr( d, C400_CTL, 0 );
    wr( d, R_MODE, 0 );
    wr( d, R_ICR, 0 );
    wr( d, R_TCR, 0 );
    wr( d, R_BUS, 0 );          /* select enable: no reselection in this stage */
    rd( d, R_RPI );
}

static void bus_reset( DEVEXT *d )
{
    chip_reset( d );
    wr( d, R_ICR, ICR_RST );
    ScsiPortStallExecution( 100 );      /* reset hold: 25 us minimum */
    wr( d, R_ICR, 0 );
    rd( d, R_RPI );
    ScsiPortStallExecution( 250000 );   /* reset to selection: 250 ms */
}

/* PIO through the 53C80, one REQ/ACK per byte, for as long as the target stays in `phase`.
 * `atn_last`: raise ATN before ACKing the last byte in (to reject a message), or drop it before
 * ACKing the last byte out (end of a message-out). Returns the bytes moved. */
static ULONG pio( DEVEXT *d, UCHAR phase, PUCHAR p, ULONG n, ULONG us, UCHAR atn, BOOLEAN atn_last )
{
    ULONG done = 0;
    UCHAR icr;

    wr( d, R_TCR, (UCHAR)(phase >> 2) );
    while( done < n ) {
        if( !wait( d, R_BUS, BUS_REQ, BUS_REQ, us ) ) break;
        if( (rd( d, R_BUS ) & BUS_PHASE) != phase ) break;
        icr = atn;
        if( atn_last && done + 1 == n ) icr = (phase & BUS_IO) ? ICR_ATN : 0;
        if( phase & BUS_IO ) {
            p[done] = rd( d, R_DATA );
            wr( d, R_ICR, (UCHAR)(icr | ICR_ACK) );
        } else {
            wr( d, R_DATA, p[done] );
            wr( d, R_ICR, (UCHAR)(atn | ICR_DATA) );
            wr( d, R_ICR, (UCHAR)(icr | ICR_DATA | ICR_ACK) );
        }
        ++done;
        if( !wait( d, R_BUS, BUS_REQ, 0, us ) ) break;
        wr( d, R_ICR, icr );
    }
    return( done );
}

/* 53C400 block transfer of `blocks` whole 128-byte blocks. Returns the bytes that really moved:
 * a block the target leaves part-way is not counted, because the host never received it. */
static ULONG blocks_in( DEVEXT *d, PUCHAR p, ULONG blocks, ULONG us )
{
    ULONG got = 0;

    wr( d, R_TCR, PH_DATA_IN >> 2 );
    wr( d, R_ICR, 0 );
    wr( d, C400_CTL, CSR_TRANS_DIR );
    rd( d, R_RPI );
    wr( d, R_MODE, MODE_DMA | MODE_EOP_INT );
    wr( d, R_RPI, 1 );                  /* start DMA initiator receive */
    wr( d, C400_BLK, (UCHAR)blocks );
    while( got < blocks ) {
        if( !block_ready( d, us ) ) break;
        ScsiPortReadPortBufferUshort( (PUSHORT)(d->base + C400_BUF), (PUSHORT)(p + got * 128), 64 );
        ++got;
    }
    if( got < blocks ) {
        wr( d, C400_CTL, CSR_RESET );
        wr( d, C400_CTL, 0 );
    }
    wait( d, C400_CTL, CSR_53C80_REG, CSR_53C80_REG, 10000 );
    wr( d, R_MODE, 0 );
    rd( d, R_RPI );
    return( got * 128 );
}

static ULONG blocks_out( DEVEXT *d, PUCHAR p, ULONG blocks, ULONG us )
{
    ULONG put = 0;

    wr( d, R_TCR, PH_DATA_OUT >> 2 );
    wr( d, C400_CTL, 0 );
    rd( d, R_RPI );
    wr( d, R_MODE, MODE_DMA | MODE_EOP_INT );
    wr( d, R_ICR, ICR_DATA );
    wr( d, R_BAS, 1 );                  /* start DMA send */
    wr( d, C400_BLK, (UCHAR)blocks );
    while( put < blocks ) {
        if( !block_ready( d, us ) ) break;
        ScsiPortWritePortBufferUshort( (PUSHORT)(d->base + C400_BUF), (PUSHORT)(p + put * 128), 64 );
        ++put;
    }
    /* The chip holds up to two blocks it has taken but not yet sent; only the 53C80 becoming
     * accessible with the count at 0 says they all went out. */
    if( !wait( d, C400_CTL, CSR_53C80_REG, CSR_53C80_REG, us ) || rd( d, C400_BLK ) != 0 ) {
        wr( d, C400_CTL, CSR_RESET );
        wr( d, C400_CTL, 0 );
        put = put >= 2 ? put - 2 : 0;
    }
    wr( d, R_MODE, 0 );
    wr( d, R_ICR, 0 );
    rd( d, R_RPI );
    return( put * 128 );
}

/* Block mode only where the length is certain: READ/WRITE to a disk, WORM, CD-ROM or optical. */
static BOOLEAN block_ok( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, BOOLEAN in )
{
    UCHAR t = d->type[srb->TargetId][srb->Lun];
    UCHAR op = srb->Cdb[0];

    if( t != 0 && t != 4 && t != 5 && t != 7 ) return( FALSE );
    if( in ) return( op == 0x08 || op == 0x28 || op == 0xA8 || op == 0xBE || op == 0xB9 );
    return( op == 0x0A || op == 0x2A || op == 0xAA || op == 0x2E );
}

static BOOLEAN select( DEVEXT *d, UCHAR target )
{
    if( !wait( d, R_BUS, BUS_BSY | BUS_SEL, 0, 250000 ) ) return( FALSE );
    wr( d, R_DATA, 1 << OUR_ID );
    wr( d, R_MODE, MODE_ARB );
    if( !wait( d, R_ICR, ICR_AIP, ICR_AIP, 1000 ) ) {
        wr( d, R_MODE, 0 );
        return( FALSE );
    }
    ScsiPortStallExecution( 3 );        /* arbitration delay: 2.4 us */
    if( rd( d, R_ICR ) & ICR_LA ) {
        wr( d, R_MODE, 0 );
        return( FALSE );
    }
    wr( d, R_ICR, ICR_SEL );
    ScsiPortStallExecution( 2 );
    wr( d, R_DATA, (UCHAR)((1 << OUR_ID) | (1 << target)) );
    wr( d, R_ICR, ICR_DATA | ICR_ATN | ICR_BSY | ICR_SEL );
    wr( d, R_MODE, 0 );
    ScsiPortStallExecution( 2 );
    wr( d, R_ICR, ICR_DATA | ICR_ATN | ICR_SEL );
    if( !wait( d, R_BUS, BUS_BSY, BUS_BSY, 250000 ) ) {
        wr( d, R_ICR, 0 );
        return( FALSE );
    }
    wr( d, R_ICR, ICR_ATN );            /* release SEL and the data bus; ATN asks for MESSAGE OUT */
    return( TRUE );
}

static UCHAR execute( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG  us = (srb->TimeOutValue ? srb->TimeOutValue : 10) * 1000000;
    ULONG  len = srb->DataTransferLength;
    PUCHAR buf = (PUCHAR)srb->DataBuffer;
    ULONG  done = 0, n;
    UCHAR  status = 0xFF, msg, phase, junk[128];
    UCHAR  atn = ICR_ATN;               /* IDENTIFY still to send */
    UCHAR  reply = 0;                   /* message-out owed: 0 none, else the byte */
    BOOLEAN in = (srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0;
    BOOLEAN overrun = FALSE;

    if( !select( d, srb->TargetId ) ) {
        chip_reset( d );
        return( SRB_STATUS_SELECTION_TIMEOUT );
    }
    for( ;; ) {
        if( !wait( d, R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, us ) ) {
            if( !(rd( d, R_BUS ) & BUS_BSY) ) break;           /* bus free */
            bus_reset( d );
            return( SRB_STATUS_TIMEOUT );
        }
        phase = rd( d, R_BUS ) & BUS_PHASE;
        switch( phase ) {
        case PH_MSG_OUT:
            /* No disconnect privilege in this stage: reselection is not armed. */
            msg = atn ? (UCHAR)(0x80 | srb->Lun) : (reply ? reply : 0x08);
            pio( d, phase, &msg, 1, us, ICR_ATN, TRUE );
            atn = 0;
            reply = 0;
            break;
        case PH_COMMAND:
            pio( d, phase, srb->Cdb, srb->CdbLength, us, atn, FALSE );
            break;
        case PH_DATA_IN:
        case PH_DATA_OUT:
            if( (phase == PH_DATA_IN) != in || done >= len ) {
                /* More than asked for, or the wrong way: keep the bus moving and say so. */
                memset( junk, 0, sizeof( junk ) );
                pio( d, phase, junk, sizeof( junk ), us, atn, FALSE );
                overrun = TRUE;
                break;
            }
            n = (len - done) / 128;
            if( n > 128 ) n = 128;
            if( n && block_ok( d, srb, in ) ) {
                done += in ? blocks_in( d, buf + done, n, us ) : blocks_out( d, buf + done, n, us );
            } else {
                done += pio( d, phase, buf + done, len - done, us, atn, FALSE );
            }
            break;
        case PH_STATUS:
            pio( d, phase, &status, 1, us, atn, FALSE );
            break;
        case PH_MSG_IN:
            if( pio( d, phase, &msg, 1, us, 0, FALSE ) != 1 ) break;
            if( msg == 0x00 ) {
                /* COMMAND COMPLETE: the target frees the bus next. */
                wr( d, R_TCR, 0 );
                wait( d, R_BUS, BUS_BSY, 0, 250000 );
                goto out;
            }
            /* SAVE/RESTORE DATA POINTERS and LINKED COMPLETE need nothing; anything else is
             * rejected, which means ATN raised before the ACK of the next message byte. */
            if( msg != 0x02 && msg != 0x03 ) {
                reply = 0x07;
                wr( d, R_ICR, ICR_ATN );
            }
            break;
        default:
            bus_reset( d );
            return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
        }
    }
out:
    chip_reset( d );
    srb->ScsiStatus = status;
    if( srb->Cdb[0] == 0x12 && done > 0 && srb->Lun < 8 ) {
        d->type[srb->TargetId][srb->Lun] = (buf[0] & 0xE0) ? TYPE_UNKNOWN : (buf[0] & 0x1F);
    }
    if( status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( status != 0x00 ) return( SRB_STATUS_ERROR );
    if( done < len || overrun ) {
        srb->DataTransferLength = done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;

    switch( srb->Function ) {
    case SRB_FUNCTION_EXECUTE_SCSI:
        if( srb->PathId != 0 || srb->TargetId == OUR_ID || srb->TargetId > 7 || srb->Lun > 7 ) {
            srb->SrbStatus = SRB_STATUS_SELECTION_TIMEOUT;
        } else {
            srb->SrbStatus = execute( d, srb );
        }
        break;
    case SRB_FUNCTION_RESET_BUS:
        bus_reset( d );
        srb->SrbStatus = SRB_STATUS_SUCCESS;
        break;
    case SRB_FUNCTION_ABORT_COMMAND:
        /* Requests run to completion inside StartIo, so none is ever outstanding. */
        srb->SrbStatus = SRB_STATUS_ABORT_FAILED;
        break;
    default:
        srb->SrbStatus = SRB_STATUS_INVALID_REQUEST;
        break;
    }
    ScsiPortNotification( RequestComplete, d, srb );
    ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    DEVEXT *d = ext;

    bus_reset( d );
    ScsiPortCompleteRequest( d, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
    return( TRUE );
}

static BOOLEAN initialize( PVOID ext )
{
    /* No bus reset here: it would throw away state the targets hold, such as a network
     * interface the BlueSCSI has enabled. */
    chip_reset( (DEVEXT *)ext );
    return( TRUE );
}

/* "PORT=0x340" from the Settings tab, if given. */
static ULONG parse_base( PCHAR s )
{
    ULONG v = 0;
    int   digits = 0;

    if( s == NULL ) return( 0 );
    for( ; *s; ++s ) {
        if( (s[0] == 'P' || s[0] == 'p') && (s[1] == 'O' || s[1] == 'o') && (s[2] == 'R' || s[2] == 'r')
            && (s[3] == 'T' || s[3] == 't') && s[4] == '=' ) {
            s += 5;
            if( s[0] == '0' && (s[1] == 'x' || s[1] == 'X') ) s += 2;
            for( ; ; ++s ) {
                if( *s >= '0' && *s <= '9' ) v = v * 16 + (*s - '0');
                else if( *s >= 'a' && *s <= 'f' ) v = v * 16 + (*s - 'a' + 10);
                else if( *s >= 'A' && *s <= 'F' ) v = v * 16 + (*s - 'A' + 10);
                else break;
                ++digits;
            }
            return( digits ? v : 0 );
        }
    }
    return( 0 );
}

static ULONG find_adapter( PVOID ext, PVOID context, PVOID bus, PCHAR args,
                           PPORT_CONFIGURATION_INFORMATION ci, PBOOLEAN again )
{
    DEVEXT *d = ext;
    ULONG   t, l;

    *again = FALSE;
    d->base = parse_base( args );
    if( d->base == 0 && ci->NumberOfAccessRanges && ci->AccessRanges != NULL ) {
        d->base = ScsiPortConvertPhysicalAddressToUlong( (*ci->AccessRanges)[0].RangeStart );
    }
    if( d->base == 0 ) d->base = DEFAULT_BASE;

    /* Is a 53C400 there: after a reset its 53C80 is accessible, and the 53C80's mode register
     * reads back what was written. */
    wr( d, C400_CTL, CSR_RESET );
    wr( d, C400_CTL, 0 );
    if( !(rd( d, C400_CTL ) & CSR_53C80_REG) ) return( SP_RETURN_NOT_FOUND );
    wr( d, R_MODE, MODE_EOP_INT );
    if( rd( d, R_MODE ) != MODE_EOP_INT ) return( SP_RETURN_NOT_FOUND );
    wr( d, R_MODE, 0 );
    if( rd( d, R_MODE ) != 0 ) return( SP_RETURN_NOT_FOUND );
    chip_reset( d );

    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) d->type[t][l] = TYPE_UNKNOWN;

    (*ci->AccessRanges)[0].RangeStart.LowPart = d->base;
    (*ci->AccessRanges)[0].RangeStart.HighPart = 0;
    (*ci->AccessRanges)[0].RangeLength = 16;
    (*ci->AccessRanges)[0].RangeInMemory = FALSE;
    ci->NumberOfBuses = 1;
    ci->InitiatorBusId[0] = OUR_ID;
    ci->MaximumTransferLength = 0x10000;
    ci->NumberOfPhysicalBreaks = 16;
    ci->BusInterruptLevel = 0;
    ci->BusInterruptVector = 0;
    ci->DmaChannel = 0xFFFFFFFF;
    ci->ScatterGather = FALSE;
    ci->Master = FALSE;
    ci->MapBuffers = TRUE;
    ci->NeedPhysicalAddresses = FALSE;
    ci->TaggedQueuing = FALSE;
    ci->AutoRequestSense = FALSE;
    ci->MultipleRequestPerLu = FALSE;
    ci->BufferAccessScsiPortControlled = FALSE;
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
    h.NeedPhysicalAddresses = FALSE;
    h.TaggedQueuing = FALSE;
    h.AutoRequestSense = FALSE;
    h.MultipleRequestPerLu = FALSE;
    return( ScsiPortInitialize( driver, path, &h, NULL ) );
}
