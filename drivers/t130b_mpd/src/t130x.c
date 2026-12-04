/* T130X.MPD - Windows 95 SCSI miniport for the Trantor T130B (NCR 53C400 around a 53C80), #61.
 *
 * The 53C400 moves data in whole 128-byte blocks. A block the target leaves part-way is never
 * made ready and its bytes never reach the host; read while not ready, the buffer port hands out
 * the last whole block again (docs/captures/2026-12-03_c400_card/). So block mode is used only
 * where the target is known to send every byte asked for: READ and WRITE to block devices. All
 * else goes by PIO through the 53C80, which handles any length.
 *
 * Targets may disconnect: a command whose target sends DISCONNECT is parked, StartIo returns,
 * and the target's reselection raises IRQ 3 (53C80 interrupt, passed on by 53C400 control bit 4).
 * One request per LUN, so a DaynaPORT READ held by the BlueSCSI does not block its disk.
 *
 * I/O map (T130B, as T130.MPD and Linux's g_NCR5380 use it):
 *   base+0  53C400 control (w) / status (r)     base+1  block counter
 *   base+4  host buffer, read and written as words
 *   base+8..base+F  the 53C80 registers
 *
 * The interrupt level must never be 0 with a handler: SCSIPORT would connect IRQ 0, the timer. */
#include "port.h"

#define DEFAULT_BASE    0x340
#define DEFAULT_IRQ     3
#define OUR_ID          7

/* 53C400 */
#define C400_CTL        0
#define C400_BLK        1
#define C400_BUF        4
#define CSR_RESET       0x80    /* w */
#define CSR_53C80_REG   0x80    /* r: block transfer stopped, 53C80 registers usable */
#define CSR_TRANS_DIR   0x40    /* 1 = from the SCSI bus to the host */
#define CSR_53C80_INTR  0x10    /* pass the 53C80 interrupt to the IRQ line */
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

#define BAS_IRQ         0x10

#define PH_DATA_OUT     0x00
#define PH_DATA_IN      0x04
#define PH_COMMAND      0x08
#define PH_STATUS       0x0C
#define PH_MSG_OUT      0x18
#define PH_MSG_IN       0x1C

#define TYPE_UNKNOWN    0xFF
#define PARKED          0xFE    /* internal result, not an SRB status: the target disconnected */

/* One command in progress, per target and LUN. */
typedef struct {
    PSCSI_REQUEST_BLOCK srb;
    ULONG   done;                       /* data bytes moved */
    ULONG   saved;                      /* the target's saved data pointer */
    UCHAR   status;
    BOOLEAN overrun;
    BOOLEAN waiting;                    /* disconnected, waiting for reselection */
} NEXUS;

typedef struct {
    ULONG base;
    /* Peripheral device type per target and LUN, from INQUIRY data as it passes. Block mode
     * is allowed only for types whose READ and WRITE always move the full length. */
    UCHAR type[8][8];
    NEXUS nexus[8][8];
    ULONG parked;                       /* nexuses waiting */
    BOOLEAN armed;                      /* select enable and the IRQ gate are on */
    BOOLEAN busy;                       /* StartIo or the handler owns the chip */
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

/* IN and OUT inline rather than through SCSIPORT: this driver runs only on Windows 95, where
 * those services are the same instructions behind a call, and the PIO loop makes several of
 * them per byte. */
static inline UCHAR rd( DEVEXT *d, ULONG r )
{
    UCHAR v;

    __asm__ volatile( "inb %w1, %0" : "=a"( v ) : "Nd"( (USHORT)(d->base + r) ) );
    return( v );
}

static inline void wr( DEVEXT *d, ULONG r, UCHAR v )
{
    __asm__ volatile( "outb %0, %w1" : : "a"( v ), "Nd"( (USHORT)(d->base + r) ) );
}

/* Wait until (register & mask) == want and return the value read, or -1 when time runs out, so
 * the caller needs no second read for the other bits. Bounded in time, not in reads: a read costs
 * 5.5 us on the 5160's bus but far less on a fast one. */
static int waitv( DEVEXT *d, ULONG r, UCHAR mask, UCHAR want, ULONG us )
{
    ULONG i;
    UCHAR v;

    for( i = 0; i < 64; ++i ) {
        if( ((v = rd( d, r )) & mask) == want ) return( v );
    }
    for( i = 0; i < us / 10 + 1; ++i ) {
        if( ((v = rd( d, r )) & mask) == want ) return( v );
        ScsiPortStallExecution( 10 );
    }
    return( -1 );
}

static BOOLEAN wait( DEVEXT *d, ULONG r, UCHAR mask, UCHAR want, ULONG us )
{
    return( waitv( d, r, mask, want, us ) >= 0 );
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
    wr( d, R_BUS, 0 );          /* select enable off: arm() sets it while anything is parked */
    rd( d, R_RPI );
    d->armed = FALSE;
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
    UCHAR icr = atn;
    UCHAR out = (phase & BUS_IO) ? 0 : ICR_DATA;    /* data bus driven for the whole phase out */
    int   b;

    wr( d, R_TCR, (UCHAR)(phase >> 2) );
    if( out ) wr( d, R_ICR, (UCHAR)(atn | out) );
    while( done < n ) {
        b = waitv( d, R_BUS, BUS_REQ, BUS_REQ, us );
        if( b < 0 || (b & BUS_PHASE) != phase ) break;
        if( atn_last && done + 1 == n ) icr = out ? 0 : ICR_ATN;
        if( out ) wr( d, R_DATA, p[done] );
        else p[done] = rd( d, R_DATA );
        wr( d, R_ICR, (UCHAR)(icr | out | ICR_ACK) );
        ++done;
        if( !wait( d, R_BUS, BUS_REQ, 0, us ) ) break;
        wr( d, R_ICR, (UCHAR)(icr | out) );
    }
    if( out ) wr( d, R_ICR, icr );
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

/* Block mode only where every block is whole: READ/WRITE to a disk, WORM, CD-ROM or optical,
 * and a DaynaPORT READ with CDB[5] bit 5, which our BlueSCSI firmware answers in whole
 * 128-byte blocks (cloud/bluescsi/firmware/0004). */
static BOOLEAN block_ok( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, BOOLEAN in )
{
    UCHAR t = d->type[srb->TargetId][srb->Lun];
    UCHAR op = srb->Cdb[0];

    if( t == 3 && in && op == 0x08 && (srb->Cdb[5] & 0x20) ) return( TRUE );
    if( t != 0 && t != 4 && t != 5 && t != 7 ) return( FALSE );
    if( in ) return( op == 0x08 || op == 0x28 || op == 0xA8 || op == 0xBE || op == 0xB9 );
    return( op == 0x0A || op == 0x2A || op == 0xAA || op == 0x2E );
}

static void reconnect( DEVEXT *d );
static void disarm( DEVEXT *d );

/* A target reselecting us: SEL and I/O, not BSY. */
static BOOLEAN reselection( DEVEXT *d )
{
    return( (rd( d, R_BUS ) & (BUS_SEL | BUS_IO | BUS_BSY)) == (BUS_SEL | BUS_IO) );
}

/* Wait for bus free. A parked target may be reselecting while it waits for us: answer it,
 * or it holds SEL and the bus never frees. */
static BOOLEAN bus_free( DEVEXT *d )
{
    ULONG i;
    UCHAR b;

    for( i = 0; i < 25000; ++i ) {
        b = rd( d, R_BUS );
        if( !(b & (BUS_BSY | BUS_SEL)) ) return( TRUE );
        if( d->parked && (b & (BUS_SEL | BUS_IO | BUS_BSY)) == (BUS_SEL | BUS_IO) ) reconnect( d );
        else ScsiPortStallExecution( 10 );
    }
    return( FALSE );
}

static BOOLEAN select( DEVEXT *d, UCHAR target )
{
    if( !bus_free( d ) ) return( FALSE );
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

static void complete( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    srb->SrbStatus = status;
    ScsiPortNotification( RequestComplete, d, srb );
}

/* A bus reset ends every disconnected command: the targets forget them. */
static void hard_reset( DEVEXT *d )
{
    ULONG t, l;
    NEXUS *x;

    bus_reset( d );
    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        x = &d->nexus[t][l];
        if( x->srb && x->waiting ) {
            complete( d, x->srb, SRB_STATUS_BUS_RESET );
            x->srb = NULL;
            x->waiting = FALSE;
        }
    }
    d->parked = 0;
}

static UCHAR result( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    PUCHAR buf = (PUCHAR)srb->DataBuffer;

    srb->ScsiStatus = x->status;
    if( srb->Cdb[0] == 0x12 && x->done > 0 ) {
        d->type[srb->TargetId][srb->Lun] = (buf[0] & 0xE0) ? TYPE_UNKNOWN : (buf[0] & 0x1F);
    }
    if( x->status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( x->status != 0x00 ) return( SRB_STATUS_ERROR );
    if( x->done < srb->DataTransferLength || x->overrun ) {
        srb->DataTransferLength = x->done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

/* The information-transfer phases of a connected command, until it completes or disconnects.
 * `atn`: ICR_ATN while IDENTIFY is still to be sent (straight after our selection). */
static UCHAR run( DEVEXT *d, NEXUS *x, UCHAR atn )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    ULONG  us = (srb->TimeOutValue ? srb->TimeOutValue : 10) * 1000000;
    ULONG  len = srb->DataTransferLength;
    PUCHAR buf = (PUCHAR)srb->DataBuffer;
    ULONG  n;
    UCHAR  msg, phase, junk[128];
    UCHAR  reply = 0;                   /* message-out owed: 0 none, else the byte */
    int    b;
    BOOLEAN in = (srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0;

    for( ;; ) {
        b = waitv( d, R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, us );
        if( b < 0 ) {
            if( !(rd( d, R_BUS ) & BUS_BSY) ) break;           /* bus free */
            hard_reset( d );
            return( SRB_STATUS_TIMEOUT );
        }
        phase = (UCHAR)(b & BUS_PHASE);
        switch( phase ) {
        case PH_MSG_OUT:
            if( atn ) {
                msg = (UCHAR)(0x80 | srb->Lun);
                if( !(srb->SrbFlags & SRB_FLAGS_DISABLE_DISCONNECT) ) msg |= 0x40;
            } else {
                msg = reply ? reply : 0x08;
            }
            pio( d, phase, &msg, 1, us, ICR_ATN, TRUE );
            atn = 0;
            reply = 0;
            break;
        case PH_COMMAND:
            pio( d, phase, srb->Cdb, srb->CdbLength, us, atn, FALSE );
            break;
        case PH_DATA_IN:
        case PH_DATA_OUT:
            if( (phase == PH_DATA_IN) != in || x->done >= len ) {
                /* More than asked for, or the wrong way: keep the bus moving and say so. */
                memset( junk, 0, sizeof( junk ) );
                pio( d, phase, junk, sizeof( junk ), us, atn, FALSE );
                x->overrun = TRUE;
                break;
            }
            /* A target disconnects between blocks of a block transfer, at sector boundaries,
             * so whole-block counts stay equal to its saved data pointer. */
            n = (len - x->done) / 128;
            if( n > 128 ) n = 128;
            if( n && block_ok( d, srb, in ) ) {
                x->done += in ? blocks_in( d, buf + x->done, n, us ) : blocks_out( d, buf + x->done, n, us );
            } else {
                x->done += pio( d, phase, buf + x->done, len - x->done, us, atn, FALSE );
            }
            break;
        case PH_STATUS:
            pio( d, phase, &x->status, 1, us, atn, FALSE );
            break;
        case PH_MSG_IN:
            if( pio( d, phase, &msg, 1, us, 0, FALSE ) != 1 ) break;
            switch( msg ) {
            case 0x00:                  /* COMMAND COMPLETE: the target frees the bus next */
                wr( d, R_TCR, 0 );
                wait( d, R_BUS, BUS_BSY, 0, 250000 );
                return( result( d, x ) );
            case 0x02:                  /* SAVE DATA POINTER */
                x->saved = x->done;
                break;
            case 0x03:                  /* RESTORE POINTERS */
                x->done = x->saved;
                break;
            case 0x04:                  /* DISCONNECT */
                wr( d, R_TCR, 0 );
                if( !wait( d, R_BUS, BUS_BSY, 0, 250000 ) ) {
                    hard_reset( d );
                    return( SRB_STATUS_TIMEOUT );
                }
                chip_reset( d );
                return( PARKED );
            default:
                /* Rejected: ATN raised before the ACK of the next message byte. */
                reply = 0x07;
                wr( d, R_ICR, ICR_ATN );
                break;
            }
            break;
        default:
            hard_reset( d );
            return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
        }
    }
    chip_reset( d );
    return( result( d, x ) );
}

/* After run(): park the nexus, or free it and return the SRB status. */
static UCHAR settle( DEVEXT *d, NEXUS *x, UCHAR s )
{
    if( s == PARKED ) {
        x->waiting = TRUE;
        ++d->parked;
    } else {
        x->srb = NULL;
    }
    return( s );
}

static UCHAR execute( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    NEXUS *x = &d->nexus[srb->TargetId][srb->Lun];

    if( x->srb ) return( SRB_STATUS_BUSY );
    if( !select( d, srb->TargetId ) ) {
        chip_reset( d );
        return( SRB_STATUS_SELECTION_TIMEOUT );
    }
    x->srb = srb;
    x->done = x->saved = 0;
    x->status = 0xFF;
    x->overrun = FALSE;
    x->waiting = FALSE;
    return( settle( d, x, run( d, x, ICR_ATN ) ) );
}

/* ACK the IDENTIFY with ATN raised and send ABORT: a reselection for a nexus we do not hold. */
static void abort_nexus( DEVEXT *d )
{
    UCHAR m;

    pio( d, PH_MSG_IN, &m, 1, 250000, 0, TRUE );
    m = 0x06;
    if( wait( d, R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, 250000 )
        && (rd( d, R_BUS ) & BUS_PHASE) == PH_MSG_OUT ) {
        pio( d, PH_MSG_OUT, &m, 1, 250000, ICR_ATN, TRUE );
    }
    wr( d, R_TCR, 0 );
    if( wait( d, R_BUS, BUS_BSY, 0, 250000 ) ) chip_reset( d );
    else hard_reset( d );
}

/* Answer a reselection on the bus and finish or re-park the command it belongs to. */
static void reconnect( DEVEXT *d )
{
    UCHAR ids, t, msg, s;
    NEXUS *x;
    PSCSI_REQUEST_BLOCK srb;

    ids = rd( d, R_DATA );
    wr( d, R_BUS, 0 );
    wr( d, C400_CTL, 0 );
    d->armed = FALSE;
    if( !(ids & (1 << OUR_ID)) ) return;
    ids &= (UCHAR)~(1 << OUR_ID);
    for( t = 0; t < 8 && ids != (1 << t); ++t ) ;
    if( t == 8 ) return;
    wr( d, R_ICR, ICR_BSY );            /* answer: BSY until the target drops SEL */
    if( !wait( d, R_BUS, BUS_SEL, 0, 250000 ) ) {
        wr( d, R_ICR, 0 );
        return;
    }
    wr( d, R_ICR, 0 );
    rd( d, R_RPI );
    if( !wait( d, R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, 250000 )
        || (rd( d, R_BUS ) & BUS_PHASE) != PH_MSG_IN ) {
        hard_reset( d );
        return;
    }
    msg = rd( d, R_DATA );              /* IDENTIFY, looked at before it is ACKed */
    x = &d->nexus[t][msg & 7];
    if( !(msg & 0x80) || !x->srb || !x->waiting ) {
        abort_nexus( d );
        return;
    }
    pio( d, PH_MSG_IN, &msg, 1, 250000, 0, FALSE );
    x->waiting = FALSE;
    --d->parked;
    x->done = x->saved;                 /* reconnection restores the pointers */
    srb = x->srb;
    s = settle( d, x, run( d, x, 0 ) );
    if( s != PARKED ) complete( d, srb, s );
}

/* Leave the chip listening for reselection while anything is parked. A target already on the
 * bus is answered here; the interrupt is not relied on to catch it. */
static void arm( DEVEXT *d )
{
    int i;

    if( !d->parked && !d->armed ) return;

    for( i = 0; i < 8; ++i ) {
        if( !d->parked ) break;
        rd( d, R_RPI );
        wr( d, R_BUS, 1 << OUR_ID );
        wr( d, C400_CTL, CSR_53C80_INTR );
        d->armed = TRUE;
        if( !reselection( d ) ) return;
        reconnect( d );
    }
    if( d->parked ) {
        rd( d, R_RPI );
        wr( d, R_BUS, 1 << OUR_ID );
        wr( d, C400_CTL, CSR_53C80_INTR );
        d->armed = TRUE;
    } else {
        disarm( d );
    }
}

static void disarm( DEVEXT *d )
{
    if( !d->armed ) return;
    wr( d, C400_CTL, 0 );
    wr( d, R_BUS, 0 );
    d->armed = FALSE;
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;
    UCHAR s;

    d->busy = TRUE;
    disarm( d );
    switch( srb->Function ) {
    case SRB_FUNCTION_EXECUTE_SCSI:
        if( srb->PathId != 0 || srb->TargetId == OUR_ID || srb->TargetId > 7 || srb->Lun > 7 ) {
            s = SRB_STATUS_SELECTION_TIMEOUT;
        } else {
            s = execute( d, srb );
        }
        break;
    case SRB_FUNCTION_RESET_BUS:
        hard_reset( d );
        s = SRB_STATUS_SUCCESS;
        break;
    case SRB_FUNCTION_ABORT_COMMAND:
        /* A parked command can only be reached through its target's reselection; SCSIPORT's
         * timeout then resets the bus. */
        s = SRB_STATUS_ABORT_FAILED;
        break;
    default:
        s = SRB_STATUS_INVALID_REQUEST;
        break;
    }
    if( s != PARKED ) complete( d, srb, s );
    arm( d );
    d->busy = FALSE;
    ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN interrupt( PVOID ext )
{
    DEVEXT *d = ext;

    /* No 53C80 interrupt pending: not ours. While StartIo runs the chip is its alone; a
     * reselection then is answered when StartIo re-arms. */
    if( d->busy || !(rd( d, R_BAS ) & BAS_IRQ) ) return( FALSE );
    d->busy = TRUE;
    disarm( d );
    if( d->parked && reselection( d ) ) reconnect( d );
    else rd( d, R_RPI );
    arm( d );
    d->busy = FALSE;
    return( TRUE );
}

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    DEVEXT *d = ext;
    ULONG t, l;

    bus_reset( d );
    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        d->nexus[t][l].srb = NULL;
        d->nexus[t][l].waiting = FALSE;
    }
    d->parked = 0;
    ScsiPortCompleteRequest( d, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
    return( TRUE );
}

static BOOLEAN initialize( PVOID ext )
{
    /* No bus reset here: it would throw away state the targets hold, such as a network
     * interface the BlueSCSI has enabled. */
    DEVEXT *d = ext;

    chip_reset( d );
    d->parked = 0;
    d->busy = FALSE;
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
    if( ci->BusInterruptLevel == 0 ) ci->BusInterruptLevel = DEFAULT_IRQ;
    ci->BusInterruptVector = ci->BusInterruptLevel;
    ci->InterruptMode = Latched;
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
    h.HwInterrupt = interrupt;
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
