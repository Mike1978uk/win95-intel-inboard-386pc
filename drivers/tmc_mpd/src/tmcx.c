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
 * A drive that keeps us waiting does not keep Windows waiting. It may let go of the bus and
 * reselect us later, or it may hold the bus without asking for a byte; either way the command
 * is left where it is and a timer looks at the card, 1 to 16 ms apart, until the drive is
 * ready. No interrupt is used: HwInterrupt is NULL and the level is 0. The install file sets
 * Polling, or SCSIPORT would connect IRQ 0, the timer. */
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
#define S_MSG           0x02
#define S_IO            0x04
#define S_CD            0x08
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
/* Bytes of a block that wait for REQ. The card maker's sample does so for the first 16 and the last
 * one; four at the end keep the middle in whole dwords. */
#define HEAD            16
#define TAIL            4
#define MIDDLE          (BLOCK - HEAD - TAIL)

#define TYPE_UNKNOWN    0xFF

/* How the card reports MSG and C/D. */
#define WIRED_UNKNOWN   0
#define WIRED_NORMAL    1
#define WIRED_SWAPPED   2

/* Internal results, not SRB statuses. */
#define PARKED          0xFE            /* the target let go of the bus; it will reselect us */
#define HELD            0xFD            /* the target holds the bus and is not ready */

/* What wait_req() returns when there is no byte to move. */
#define NO_REQ          (-1)
#define BUS_FREE        (-2)

#define PHASE_US        10000000        /* the longest wait that cannot be left to the timer */
#define HOLD_DISK_US    20000           /* wait this long for a disk before leaving it: a seek */
#define HOLD_US         2000            /* the same for everything else */
#define TICK_MIN_US     1000
#define TICK_MAX_US     16000

/* One command in progress. */
typedef struct {
    PSCSI_REQUEST_BLOCK srb;
    ULONG   len;                        /* its full length: result() cuts the SRB's */
    ULONG   done, saved;                /* bytes moved; the target's saved data pointer */
    UCHAR   status;
    BOOLEAN identify;                   /* IDENTIFY is still to be sent */
    BOOLEAN fast;                       /* may move blocks without waiting */
    BOOLEAN overrun;                    /* the target had more to move than was asked for */
    UCHAR   tries;                      /* left for a disk read that loses bytes */
    BOOLEAN waiting;                    /* disconnected */
    BOOLEAN flat;                       /* our own REQUEST SENSE: one buffer, not SCSIPORT's */
} NEXUS;

typedef struct {
    volatile UCHAR *ctl;                /* control and status */
    volatile UCHAR *dat;
    UCHAR   type[8][8];                 /* device type per target and LUN, from INQUIRY as it passes */
    UCHAR   slow;                       /* bit per target that slipped */
    UCHAR   wired;                      /* WIRED_... */
    NEXUS   nexus[8][8];
    ULONG   parked;                     /* commands whose target has disconnected */
    NEXUS  *held;                       /* the command whose target holds the bus, if any */
    PSCSI_REQUEST_BLOCK next;           /* a request that came while one was held */
    BOOLEAN may_hold;                   /* a command may be left on the bus: nothing waits for it */
    BOOLEAN busy;                       /* StartIo or the timer owns the card */
    ULONG   tick;                       /* us to the next look at the card */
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

/* The TMC-840, 841, 880 and 881 have the ST01's addresses but report MSG and C/D in each other's
 * place. SCSI has no phase with MSG and without C/D, so the first status that has only one of
 * the two tells the cards apart. It is decided once: a line caught as it changes must not turn a
 * card round later. */
static UCHAR straight( DEVEXT *d, UCHAR v )
{
    UCHAR one = v & (S_MSG | S_CD);

    if( one != S_MSG && one != S_CD ) return( v );
    if( d->wired == WIRED_UNKNOWN ) d->wired = one == S_CD ? WIRED_NORMAL : WIRED_SWAPPED;
    return( d->wired == WIRED_SWAPPED ? (UCHAR)(v ^ (S_MSG | S_CD)) : v );
}

/* Wait for the target to ask for a byte. Returns the status, NO_REQ or BUS_FREE. */
static int wait_req( DEVEXT *d, ULONG us )
{
    ULONG i, gone = 0;
    UCHAR v;

    for( i = 0; i < us / 10 + 64; ++i ) {
        v = *d->ctl;
        if( (v & (S_REQ | S_BSY)) == (S_REQ | S_BSY) && *d->ctl == v ) return( straight( d, v ) );
        if( v & S_BSY ) gone = 0;
        else if( ++gone == 8 ) return( BUS_FREE );
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    return( NO_REQ );
}

static void bus_reset( DEVEXT *d )
{
    *d->ctl = C_RST;
    ScsiPortStallExecution( 100 );      /* reset hold: 25 us minimum */
    *d->ctl = 0;
    ScsiPortStallExecution( 250000 );   /* reset to selection: 250 ms */
}

/* Up to n bytes, each after REQ, for as long as the target stays in the phase. */
static ULONG bytes( DEVEXT *d, UCHAR phase, PUCHAR p, ULONG n )
{
    volatile UCHAR *ctl = d->ctl, *dat = d->dat;
    ULONG done;
    UCHAR look;
    int   v;

    for( done = 0; done < n; ++done ) {
        /* The next byte is usually there already: two equal looks are enough then. */
        look = *ctl;
        if( (look & S_PHASE) != phase || *ctl != look ) {
            v = wait_req( d, PHASE_US );
            if( v < 0 || (v & S_PHASE) != phase ) break;
        }
        if( phase & S_IO ) p[done] = *dat;
        else *dat = p[done];
    }
    return( done );
}

#ifdef TMC_LOSE
static ULONG lose;
#endif

/* The same between the bus and a command's data. */
static ULONG srb_bytes( DEVEXT *d, NEXUS *x, UCHAR phase, ULONG n )
{
    UCHAR buf[128];

    if( x->flat ) return( bytes( d, phase, (PUCHAR)x->srb->DataBuffer + x->done, n ) );
    if( n > sizeof( buf ) ) n = sizeof( buf );
    if( phase == PH_DATA_OUT ) SRB_GET( buf, x->srb, x->done, n );
#ifdef TMC_LOSE
    /* Test build: one piece in TMC_LOSE of a disk's data loses its first byte, as a slip would. */
    if( phase == PH_DATA_IN && d->type[x->srb->TargetId][x->srb->Lun] == 0 && !(++lose % TMC_LOSE) ) bytes( d, phase, buf, 1 );
#endif
    n = bytes( d, phase, buf, n );
    if( phase == PH_DATA_IN && n ) SRB_PUT( x->srb, x->done, buf, n );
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
static void block( DEVEXT *d, NEXUS *x, UCHAR phase )
{
    ULONG n = srb_bytes( d, x, phase, HEAD );
    int   v;

    x->done += n;
    if( n != HEAD ) return;
    v = wait_req( d, PHASE_US );
    if( v < 0 || (v & S_PHASE) != phase ) return;
    if( phase == PH_DATA_IN ) {
        card_in( d->dat, d->mid, MIDDLE / 4 );
        SRB_PUT( x->srb, x->done, d->mid, MIDDLE );
    } else {
        SRB_GET( d->mid, x->srb, x->done, MIDDLE );
        card_out( d->dat, d->mid, MIDDLE / 4 );
    }
    x->done += MIDDLE;
    x->done += srb_bytes( d, x, phase, TAIL );
}

/* Only where the target sends or takes every byte asked for: READ and WRITE of whole blocks to
 * a disk, WORM, CD-ROM or optical drive. Its extra bytes at the end then mean a slip. */
static BOOLEAN may_fast( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    UCHAR t = d->type[srb->TargetId][srb->Lun], op = srb->Cdb[0];

#ifdef TMC_LOSE
    return( FALSE );                    /* only bytes that wait can be lost on purpose */
#endif
    if( (d->slow & (1 << srb->TargetId)) ) return( FALSE );
    if( t != 0 && t != 4 && t != 5 && t != 7 ) return( FALSE );
    if( !srb->DataTransferLength || srb->DataTransferLength % BLOCK ) return( FALSE );
    if( srb->SrbFlags & SRB_FLAGS_DATA_IN ) return( op == 0x08 || op == 0x28 || op == 0xA8 );
    return( op == 0x0A || op == 0x2A || op == 0xAA || op == 0x2E );
}

/* Reads and writes of a disk are too short to be worth a trip through the timer; everything
 * else may let go of the bus. */
static BOOLEAN may_leave( DEVEXT *d, NEXUS *x )
{
    UCHAR t = d->type[x->srb->TargetId][x->srb->Lun], op = x->srb->Cdb[0];

    if( x->flat || (x->srb->SrbFlags & SRB_FLAGS_DISABLE_DISCONNECT) ) return( FALSE );
    if( t != 0 && t != 7 ) return( TRUE );
    return( op != 0x08 && op != 0x0A && op != 0x28 && op != 0x2A && op != 0x2E );
}

static void reconnect( DEVEXT *d );

/* A target reselecting us: SEL and I/O, not BSY. */
static BOOLEAN reselection( DEVEXT *d )
{
    UCHAR v = *d->ctl;

    return( (v & (S_SEL | S_IO | S_BSY)) == (S_SEL | S_IO) && *d->ctl == v );
}

static BOOLEAN select( DEVEXT *d, UCHAR target )
{
    BOOLEAN hold = d->may_hold, won = FALSE;
    ULONG   i;
    UCHAR   v;

    /* A target that reselects while we want the bus is served first, or the bus never frees.
     * It may not be left holding it. */
    d->may_hold = FALSE;
    *d->ctl = 0;
    for( i = 0; i < 25000 && !won; ++i ) {
        if( d->parked && reselection( d ) ) {
            *d->ctl = 0;
            reconnect( d );
            continue;
        }
        v = *d->ctl;
        if( !(v & (S_BSY | S_SEL)) ) {
            *d->dat = 1 << OUR_ID;
            *d->ctl = C_PAR | C_ARB;
            won = wait( d, S_ARB, S_ARB, 100 ) >= 0;
            if( !won ) *d->ctl = 0;
        } else {
            ScsiPortStallExecution( 10 );
        }
    }
    d->may_hold = hold;
    if( won ) {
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

static UCHAR execute( DEVEXT *d, NEXUS *x );

/* REQUEST SENSE after CHECK CONDITION, before another command can clear it. */
static UCHAR sense( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    SCSI_REQUEST_BLOCK r;
    NEXUS   x;
    BOOLEAN hold = d->may_hold;
    UCHAR   s;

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
    memset( &x, 0, sizeof( x ) );
    x.srb = &r;
    x.flat = TRUE;
    d->may_hold = FALSE;
    s = execute( d, &x );
    d->may_hold = hold;
    if( s != SRB_STATUS_SUCCESS && s != SRB_STATUS_DATA_OVERRUN ) return( status );
    srb->SenseInfoBufferLength = (UCHAR)r.DataTransferLength;
    return( status | SRB_STATUS_AUTOSENSE_VALID );
}

static void complete( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    srb->SrbStatus = sense( d, srb, status );
    ScsiPortNotification( RequestComplete, d, srb );
}

static void forget( DEVEXT *d )
{
    memset( d->nexus, 0, sizeof( d->nexus ) );
    d->parked = 0;
    d->held = NULL;
}

/* A bus reset ends every command that is not running at this moment: the targets forget them. */
static void hard_reset( DEVEXT *d )
{
    ULONG  t, l;
    NEXUS *x;
    PSCSI_REQUEST_BLOCK srb;

    bus_reset( d );
    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        x = &d->nexus[t][l];
        srb = x->srb;
        if( !srb || !(x->waiting || x == d->held) ) continue;
        x->srb = NULL;
        x->waiting = FALSE;
        complete( d, srb, SRB_STATUS_BUS_RESET );
    }
    d->parked = 0;
    d->held = NULL;
}

/* A disk READ of whole blocks that ended well but brought fewer bytes than its blocks hold, or had some
 * left over. Every byte after the one that slipped is then in the wrong place: the data must not be
 * handed over. Blocks of a disk are 512 bytes or a multiple. */
static BOOLEAN bytes_lost( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    UCHAR t = d->type[srb->TargetId][srb->Lun];
    ULONG want;

    if( x->flat || (t != 0 && t != 7) ) return( FALSE );
    if( srb->Cdb[0] == 0x28 ) want = ((ULONG)srb->Cdb[7] << 8 | srb->Cdb[8]) * 512;
    else if( srb->Cdb[0] == 0x08 ) want = (srb->Cdb[4] ? srb->Cdb[4] : 256) * 512;
    else return( FALSE );
    if( x->overrun ) return( x->len >= want );          /* less was asked for: some left over is right */
    return( x->done < (x->len < want ? x->len : want) );
}

static UCHAR result( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    UCHAR t;

    srb->ScsiStatus = x->status;
    if( srb->Cdb[0] == 0x12 && !(srb->Cdb[1] & 1) && x->done > 0 && !x->flat ) {
        SRB_GET( &t, srb, 0, 1 );
        d->type[srb->TargetId][srb->Lun] = (t & 0xE0) ? TYPE_UNKNOWN : (t & 0x1F);
    }
    if( x->status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( x->status != 0x00 ) return( SRB_STATUS_ERROR );
    if( bytes_lost( d, x ) ) return( SRB_STATUS_PARITY_ERROR );     /* see settle() */
    if( x->done < srb->DataTransferLength || x->overrun ) {
        srb->DataTransferLength = x->done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

/* A connected command, until it ends, its target lets go of the bus, or it is left waiting. */
static UCHAR run( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    ULONG   left, hold_us;
    UCHAR   phase, msg, len, reply = 0, junk[128];
    BOOLEAN hold;
    int     v;

    hold_us = d->type[srb->TargetId][srb->Lun] == 0 ? HOLD_DISK_US : HOLD_US;
    for( ;; ) {
        hold = d->may_hold && !reply;
        v = wait_req( d, hold ? hold_us : PHASE_US );
        if( v == BUS_FREE ) break;
        if( v == NO_REQ ) {
            if( hold ) return( HELD );
            hard_reset( d );
            return( SRB_STATUS_TIMEOUT );
        }
        phase = (UCHAR)(v & S_PHASE);
        if( phase == PH_MSG_OUT ) {
            msg = x->identify ? (UCHAR)((may_leave( d, x ) ? 0xC0 : 0x80) | srb->Lun) : reply ? reply : 0x08;
            x->identify = FALSE;
            reply = 0;
            *d->ctl = C_DRV | C_PAR;            /* ATN off before the last message byte */
            *d->dat = msg;
            continue;
        }
        *d->ctl = (UCHAR)(C_PAR | ((phase & S_IO) ? 0 : C_DRV) | (reply ? C_ATN : 0));
        switch( phase ) {
        case PH_COMMAND:
            if( bytes( d, phase, srb->Cdb, srb->CdbLength ) != srb->CdbLength ) {
                hard_reset( d );
                return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
            }
            break;
        case PH_DATA_IN:
        case PH_DATA_OUT:
            left = srb->DataTransferLength - x->done;
            if( !left || (phase == PH_DATA_IN) != ((srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0) ) {
                x->overrun = TRUE;
                /* Bytes made up here would end on the medium. */
                if( phase == PH_DATA_OUT ) {
                    hard_reset( d );
                    return( SRB_STATUS_DATA_OVERRUN );
                }
                memset( junk, 0, sizeof( junk ) );
                bytes( d, phase, junk, sizeof( junk ) );
            } else if( x->fast && left >= BLOCK ) {
                block( d, x, phase );
            } else {
                x->done += srb_bytes( d, x, phase, left );
            }
            break;
        case PH_STATUS:
            x->status = *d->dat;
            break;
        case PH_MSG_IN:
            msg = *d->dat;
            switch( msg ) {
            case 0x00:                          /* COMMAND COMPLETE: the bus goes free next */
                wait( d, S_BSY, 0, 250000 );
                *d->ctl = 0;
                return( result( d, x ) );
            case 0x02:                          /* SAVE DATA POINTER */
                x->saved = x->done;
                break;
            case 0x03:                          /* RESTORE POINTERS */
                x->done = x->saved;
                break;
            case 0x04:                          /* DISCONNECT */
                if( x->flat || wait( d, S_BSY, 0, 250000 ) < 0 ) {
                    hard_reset( d );
                    return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
                }
                *d->ctl = 0;
                return( PARKED );
            case 0x01:                          /* extended: its length and bytes belong to it */
                if( bytes( d, PH_MSG_IN, &len, 1 ) == 1 ) {
                    /* ATN goes up before the last byte is taken, or the target sees it as accepted. */
                    for( ; len; --len ) {
                        if( len == 1 ) *d->ctl = C_PAR | C_ATN;
                        if( bytes( d, PH_MSG_IN, &msg, 1 ) != 1 ) break;
                    }
                }
                /* fall through */
            default:                            /* MESSAGE REJECT at the MESSAGE OUT that ATN brings */
                reply = 0x07;
                *d->ctl = C_PAR | C_ATN;
                break;
            }
            break;
        default:
            hard_reset( d );
            return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
        }
    }
    *d->ctl = 0;
    return( result( d, x ) );
}

static UCHAR start( DEVEXT *d, NEXUS *x )
{
    x->done = x->saved = 0;
    x->status = 0xFF;
    x->overrun = FALSE;
    x->identify = TRUE;
    x->srb->DataTransferLength = x->len;
    if( !select( d, x->srb->TargetId ) ) return( SRB_STATUS_SELECTION_TIMEOUT );
    return( run( d, x ) );
}

/* What run() left: note where the command waits, run it again after a slip, or let go of it. */
static UCHAR settle( DEVEXT *d, NEXUS *x, UCHAR s )
{
    /* A target that changed phase in the middle of a block took message bytes for data, or the
     * other way round, and may still hold the command: the reset makes it forget it. */
    if( x->fast && (x->overrun || s == SRB_STATUS_PHASE_SEQUENCE_FAILURE) && s != PARKED && s != HELD ) {
        if( !x->overrun ) hard_reset( d );
        d->slow |= (UCHAR)(1 << x->srb->TargetId);
        x->fast = FALSE;
        s = start( d, x );
        /* A reset leaves the target with a unit attention, which refuses the first command after it. */
        if( s == SRB_STATUS_ERROR && x->status == 0x02 ) s = start( d, x );
    }
    /* After these Windows gets the error. */
    while( s == SRB_STATUS_PARITY_ERROR && x->tries ) {
        --x->tries;
        d->slow |= (UCHAR)(1 << x->srb->TargetId);
        x->fast = FALSE;
        s = start( d, x );
    }
    if( s == PARKED ) {
        x->waiting = TRUE;
        ++d->parked;
        d->tick = TICK_MIN_US;
    } else if( s == HELD ) {
        d->held = x;
        d->tick = TICK_MIN_US;
    } else {
        x->srb = NULL;
    }
    return( s );
}

/* x->srb is set. */
static UCHAR execute( DEVEXT *d, NEXUS *x )
{
    x->len = x->srb->DataTransferLength;
    x->waiting = FALSE;
    x->tries = 3;
    x->fast = !x->flat && may_fast( d, x->srb );
    return( settle( d, x, start( d, x ) ) );
}

/* Answer a reselection on the bus, and take the command it belongs to further. */
static void reconnect( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb;
    NEXUS *x;
    UCHAR  ids, t, msg, s;
    int    v;

    ids = *d->dat;
    if( !(ids & (1 << OUR_ID)) ) return;
    ids &= (UCHAR)~(1 << OUR_ID);
    for( t = 0; t < 8 && ids != (1 << t); ++t ) ;
    if( t == 8 ) return;
    *d->ctl = C_PAR | C_BSY;            /* answer: BSY until the target asks for the message */
    v = wait( d, S_PHASE, PH_MSG_IN, 250000 );
    *d->ctl = C_PAR;
    if( v < 0 ) {
        hard_reset( d );
        return;
    }
    msg = *d->dat;                      /* IDENTIFY */
    x = &d->nexus[t][msg & 7];
    if( !(msg & 0x80) || !x->srb || !x->waiting ) {
        /* Not a command of ours: ABORT. */
        *d->ctl = C_PAR | C_ATN;
        v = wait_req( d, 250000 );
        if( v >= 0 && (v & S_PHASE) == PH_MSG_OUT ) {
            *d->ctl = C_DRV | C_PAR;
            *d->dat = 0x06;
            v = wait( d, S_BSY, 0, 250000 );
        } else {
            v = -1;
        }
        *d->ctl = 0;
        if( v < 0 ) hard_reset( d );
        return;
    }
    x->waiting = FALSE;
    --d->parked;
    x->done = x->saved;                 /* reconnection restores the pointers */
    srb = x->srb;
    s = settle( d, x, run( d, x ) );
    if( s != PARKED && s != HELD ) complete( d, srb, s );
}

static void tick( PVOID ext );

static void tick_later( DEVEXT *d )
{
    if( !d->parked && !d->held ) return;
    ScsiPortNotification( RequestTimerCall, d, tick, d->tick );
    if( d->tick < TICK_MAX_US ) d->tick *= 2;
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb );

/* The bus is not held any more: run the request that came meanwhile, or ask for one. */
static void go_on( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->next;

    d->next = NULL;
    if( srb ) start_io( d, srb );
    else ScsiPortNotification( NextRequest, d, NULL );
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;
    NEXUS  *x = NULL;
    UCHAR   s;

    if( d->held && srb->Function == SRB_FUNCTION_EXECUTE_SCSI ) {
        d->next = srb;                  /* the bus is taken; NextRequest follows when this one runs */
        return( TRUE );
    }
    d->busy = TRUE;
    switch( srb->Function ) {
    case SRB_FUNCTION_EXECUTE_SCSI:
        if( srb->PathId != 0 || srb->TargetId >= OUR_ID || srb->Lun > 7 ) {
            s = SRB_STATUS_SELECTION_TIMEOUT;
            break;
        }
        x = &d->nexus[srb->TargetId][srb->Lun];
        if( x->srb ) {
            s = SRB_STATUS_BUSY;
            break;
        }
        x->srb = srb;
        d->may_hold = TRUE;
        s = execute( d, x );
        d->may_hold = FALSE;
        break;
    case SRB_FUNCTION_RESET_BUS:
        hard_reset( d );
        s = SRB_STATUS_SUCCESS;
        break;
    case SRB_FUNCTION_ABORT_COMMAND:
        s = SRB_STATUS_ABORT_FAILED;    /* SCSIPORT then resets the bus */
        break;
    default:
        s = SRB_STATUS_INVALID_REQUEST;
        break;
    }
    if( s != PARKED && s != HELD ) complete( d, srb, s );
    d->busy = FALSE;
    tick_later( d );
    if( !d->held ) {
        go_on( d );
    }
    return( TRUE );
}

/* Look at the card for a target that has reselected us, or that holds the bus and is ready. */
static void tick( PVOID ext )
{
    DEVEXT *d = ext;
    NEXUS  *x = d->held;
    PSCSI_REQUEST_BLOCK srb;
    UCHAR   s, v;

    if( d->busy ) {
        tick_later( d );
        return;
    }
    d->busy = TRUE;
    d->may_hold = TRUE;
    if( x ) {
        v = *d->ctl;
        if( (v & S_REQ) || !(v & S_BSY) ) {
            srb = x->srb;
            d->held = NULL;
            s = settle( d, x, run( d, x ) );
            if( s != PARKED && s != HELD ) complete( d, srb, s );
        }
    } else if( d->parked && reselection( d ) ) {
        reconnect( d );
    }
    d->may_hold = FALSE;
    d->busy = FALSE;
    tick_later( d );
    if( x && !d->held ) go_on( d );
}

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    DEVEXT *d = ext;
    BOOLEAN owed = d->held != NULL;     /* no request is asked for while the bus is held */

    bus_reset( d );
    forget( d );
    d->next = NULL;
    ScsiPortCompleteRequest( ext, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
    if( owed ) ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN initialize( PVOID ext )
{
    /* No bus reset here: it would throw away state the targets hold, such as a network
     * interface the BlueSCSI has enabled. */
    DEVEXT *d = ext;

    *d->ctl = 0;
    forget( d );
    d->next = NULL;
    d->busy = d->may_hold = FALSE;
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
    d->wired = WIRED_UNKNOWN;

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
