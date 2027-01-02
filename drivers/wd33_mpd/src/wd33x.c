/* WD33X.MPD - Windows 95 SCSI miniport for cards with the Western Digital WD33C93 chip:
 * Western Digital WDATXT-FASST, CE-Infosys 3Plus SCSI, Maynard 16-bit SCSI Adapter.
 *
 * The chip runs a whole command by itself (Select-With-ATN-And-Transfer) and stops with a status
 * code when it needs help. The CPU moves the bytes of the WDATXT and the Maynard, through the chip's
 * twelve-byte FIFO. The 3Plus moves them itself, to and from 64 KB of memory on the card.
 *
 * The 3Plus's chip cannot be read while it uses that memory, so its interrupt is needed. The other
 * two use none: a drive that keeps us waiting does not keep Windows waiting, as a timer looks at
 * the chip, 1 to 16 ms apart, until something has happened. The install file sets Polling for them,
 * or SCSIPORT would connect IRQ 0, the timer.
 *
 * Targets may not disconnect, so one command runs at a time.
 *
 * The card's BIOS shares the chip whenever Windows leaves for DOS: the registers it set once are
 * put back after every command. */
#include "port.h"

#define OUR_ID          7

enum { WDATXT, CEI3PLUS, MAYNARD };

/* Chip registers. */
#define R_CONTROL       0x01
#define R_TIMEOUT       0x02
#define R_CDB           0x03
#define R_LUN           0x0F            /* holds the SCSI status after a command */
#define R_PHASE         0x10
#define R_SYNC          0x11            /* bits 4-6: shortest time per byte, also without an offset */
#define R_COUNT         0x12            /* three bytes, high first */
#define R_DEST          0x15
#define R_SOURCE        0x16
#define R_STATUS        0x17
#define R_COMMAND       0x18
#define R_DATA          0x19

/* Auxiliary status. */
#define A_INT           0x80
#define A_BSY           0x20
#define A_CIP           0x10
#define A_DBR           0x01

/* Control register: one interrupt at the end, not two; and who moves the bytes. */
#define CT_CPU          0x08
#define CT_BUFFER       0x48

/* Chip commands. */
#define C_RESET         0x00
#define C_ATN           0x02
#define C_NEG_ACK       0x03
#define C_SEL_ATN       0x06
#define C_SEL_XFER      0x08
#define C_XFER          0x20
#define C_ONE           0x80            /* with C_XFER: one byte */

/* WDATXT jumpers, closed = 1 here. */
#define J_DMA           0x01
#define J_BLIND         0x02

/* 3Plus command register. */
#define CEI_QUIET       0x0008          /* memory pointer at the even byte, no interrupt */
#define CEI_IDLE        0x000A          /* as its BIOS leaves it */
#define CEI_RUN         0x021A          /* the chip has the memory */

/* How a data phase starts, where the value is not a command phase to go on from. */
#define G_FRESH         0x00            /* with the whole command */
#define G_SAVED         0x41            /* after SAVE DATA POINTER */
#define G_MORE          0x45            /* the chip stopped at the data phase */
#define G_INFO          0xFF            /* only this phase */

#define BLOCK           512
#define TYPE_UNKNOWN    0xFF

#define PENDING         0xFE            /* internal: the command goes on */

#define HOLD_DISK_US    20000           /* wait this long for a disk before leaving it: a seek */
#define HOLD_US         2000            /* the same for everything else */
#define TICK_MIN_US     1000
#define TICK_MAX_US     16000

typedef struct {
    USHORT  base, ctl;                  /* chip; the card's own register */
    UCHAR   kind;
    UCHAR   jumpers;
    BOOLEAN pairs;                      /* data and the next status in one 16-bit read */
    volatile USHORT *bios_last;         /* 3Plus: where its BIOS notes the sectors it read last */
    UCHAR   keep[4];                    /* the BIOS's control, timeout, source ID, transfer time */
    UCHAR   type[8][8];                 /* device type per target and LUN, from INQUIRY as it passes */
    UCHAR   slow;                       /* bit per target that paused in a block */
    UCHAR   no_atn;                     /* bit per target that is selected without ATN */

    PSCSI_REQUEST_BLOCK srb;            /* the command in progress */
    PSCSI_REQUEST_BLOCK next;           /* a request that came meanwhile */
    ULONG   len;                        /* its full length: the SRB's is cut to what was moved */
    ULONG   done, saved;                /* bytes moved; the target's saved data pointer */
    UCHAR   cdb[12], cdb_len;           /* what runs: the SRB's command, or REQUEST SENSE for it */
    BOOLEAN sensing;
    UCHAR   was;                        /* the result REQUEST SENSE was sent for */
    UCHAR   status;
    BOOLEAN have_status, complete, identified, cdb_sent, overrun, fast;
    BOOLEAN by_chip;                    /* the chip was to send the command */
    BOOLEAN unsent;                     /* the target never had all of it, so it may be sent again */
    BOOLEAN again;                      /* and this is that second time */
    UCHAR   tries;                      /* left for a disk read that loses bytes */
    UCHAR   reply;                      /* message owed at the next MESSAGE OUT */
    UCHAR   msg;
    int     ext_left;                   /* bytes of an extended message to come, -1 = its length */

    ULONG   n, left;                    /* this data phase: its length, and what the CPU has not moved */
    BOOLEAN in, junk, buffer;           /* direction; thrown away; through the 3Plus's memory */
    BOOLEAN cdb_out;                    /* it is the command, not data */

    BOOLEAN busy;                       /* one of our entry points is running */
    BOOLEAN rang;                       /* an interrupt came meanwhile */
    ULONG   tick;                       /* us to the next look at the chip */
    ULONG   buf[BLOCK / 4];             /* between the card and the SRB */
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

static inline UCHAR inb( USHORT p ) { UCHAR v; __asm__ volatile( "inb %1,%0" : "=a"( v ) : "Nd"( p ) ); return( v ); }
static inline USHORT inw( USHORT p ) { USHORT v; __asm__ volatile( "inw %1,%0" : "=a"( v ) : "Nd"( p ) ); return( v ); }
static inline void outb( USHORT p, UCHAR v ) { __asm__ volatile( "outb %0,%1" : : "a"( v ), "Nd"( p ) ); }
static inline void outw( USHORT p, USHORT v ) { __asm__ volatile( "outw %0,%1" : : "a"( v ), "Nd"( p ) ); }
static inline void insb( USHORT p, void *to, ULONG n )
{
    __asm__ volatile( "cld; rep insb" : "+D"( to ), "+c"( n ) : "d"( p ) : "memory" );
}
static inline void outsb( USHORT p, const void *from, ULONG n )
{
    __asm__ volatile( "cld; rep outsb" : "+S"( from ), "+c"( n ) : "d"( p ) : "memory" );
}
static inline void insw( USHORT p, void *to, ULONG n )
{
    __asm__ volatile( "cld; rep insw" : "+D"( to ), "+c"( n ) : "d"( p ) : "memory" );
}
static inline void outsw( USHORT p, const void *from, ULONG n )
{
    __asm__ volatile( "cld; rep outsw" : "+S"( from ), "+c"( n ) : "d"( p ) : "memory" );
}

static UCHAR rd( DEVEXT *d, UCHAR reg )
{
    outb( d->base, reg );
    return( inb( d->base + 1 ) );
}

static void wr( DEVEXT *d, UCHAR reg, UCHAR v )
{
    outb( d->base, reg );
    outb( d->base + 1, v );
}

/* The card's own register. */
static void ctl( DEVEXT *d, USHORT v )
{
    if( d->kind == CEI3PLUS ) outw( d->ctl, v );
    else outb( d->ctl, (UCHAR)v );
}

/* The chip ignores a command that comes within 7 us of a status read. The data register is left
 * addressed for the bytes that follow. */
static void issue( DEVEXT *d, UCHAR c )
{
    int i;

    ScsiPortStallExecution( 8 );
    for( i = 0; i < 1000 && (inb( d->base ) & A_CIP); ++i ) ;
    wr( d, R_COMMAND, c );
    outb( d->base, R_DATA );
}

/* Wait for a bit of the auxiliary status. FALSE when time runs out. */
static BOOLEAN asr_wait( DEVEXT *d, UCHAR mask, ULONG us, UCHAR *v )
{
    ULONG i;

    for( i = 0; i < us / 10 + 64; ++i ) {
        *v = inb( d->base );
        if( *v & mask ) return( TRUE );
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    return( FALSE );
}

/* Software reset: our ID on the bus, clock below 10 MHz. */
static void chip_init( DEVEXT *d )
{
    UCHAR v;

    if( asr_wait( d, A_INT, 50000, &v ) ) rd( d, R_STATUS );
    wr( d, 0, OUR_ID );
    issue( d, C_RESET );
    asr_wait( d, A_INT, 50000, &v );
    rd( d, R_STATUS );
}

static void chip_give( DEVEXT *d )
{
    wr( d, R_CONTROL, d->keep[0] );
    wr( d, R_TIMEOUT, d->keep[1] );
    wr( d, R_SOURCE, d->keep[2] );
    wr( d, R_SYNC, d->keep[3] );
    if( d->kind == CEI3PLUS ) {
        ctl( d, CEI_IDLE );
        /* The card's memory holds our bytes: its BIOS must not take them for the sectors it read. */
        if( d->bios_last ) *d->bios_last = 0xFFFF;
    }
}

/* Reset the bus, and the chip with it, which may be in the middle of a phase. */
static void bus_reset( DEVEXT *d )
{
    static const USHORT on[] = { 0xA0, 0x100, 0x01 };

    ctl( d, on[d->kind] );
    ScsiPortStallExecution( 100 );      /* reset hold: 25 us minimum */
    ctl( d, d->kind == CEI3PLUS ? CEI_QUIET : 0 );
    ScsiPortStallExecution( 250000 );   /* reset to selection: 250 ms */
    chip_init( d );
    d->n = d->left = 0;
    d->buffer = FALSE;
}

/* Nothing running and no status left unread, then our settings. */
static BOOLEAN chip_take( DEVEXT *d )
{
    ULONG i;
    UCHAR v;

    if( d->kind == CEI3PLUS ) ctl( d, CEI_QUIET );
    for( i = 0; i < 2500; ++i ) {
        v = inb( d->base );
        if( v & A_INT ) rd( d, R_STATUS );
        else if( !(v & (A_BSY | A_CIP)) ) break;
        ScsiPortStallExecution( 100 );
    }
    if( i == 2500 ) return( FALSE );
    wr( d, R_CONTROL, CT_CPU );
    wr( d, R_TIMEOUT, 0x1F );           /* 250 ms at 10 MHz */
    wr( d, R_SOURCE, 0 );               /* no reselection */
    wr( d, R_SYNC, 0x20 );              /* 0.4 us a byte at 10 MHz; a reset leaves 1.6 us */
    return( TRUE );
}

/* An SRB's data may be scattered: DataBuffer is only the first piece's address, and the rest is
 * reached through SCSIPORT's buffer calls, which find the piece from the pointer. They match it
 * against every active request's address range, so a buffer that is not an SRB's data must never
 * be passed as the second argument: the sense buffer is one. */
static void put( DEVEXT *d, ULONG at, ULONG n )
{
    if( d->sensing ) memcpy( (PUCHAR)d->srb->SenseInfoBuffer + at, d->buf, n );
    else ScsiPortReadRegisterBufferUchar( (PUCHAR)d->buf, (PUCHAR)d->srb->DataBuffer + at, n );
}

static void get( DEVEXT *d, ULONG at, ULONG n )
{
    ScsiPortWriteRegisterBufferUchar( (PUCHAR)d->buf, (PUCHAR)d->srb->DataBuffer + at, n );
}

/* The same the other way, as the card's BIOS does it: room for two bytes, then for the rest. */
static ULONG cpu_block_out( DEVEXT *d, const UCHAR *p )
{
    ULONG i;
    int   t;

    for( i = 0; ; ++i ) {
        for( t = 0; t < 1000 && !(inb( d->base ) & A_DBR); ++t ) ;
        if( t == 1000 ) return( i );
        if( i == 2 ) break;
        outb( d->base + 1, p[i] );
    }
    outsb( d->base + 1, p + 2, BLOCK - 2 );
    return( BLOCK );
}

/* Up to n bytes from the chip, for as long as it has some. */
static ULONG cpu_in( DEVEXT *d, UCHAR *p, ULONG n )
{
    const USHORT stat = d->base, data = d->base + 1;
    ULONG  i = 0;
    USHORT v;

    while( i < n ) {
        if( !(inb( stat ) & A_DBR) && !(inb( stat ) & A_DBR) ) break;
        if( !d->pairs ) {
            p[i++] = inb( data );
            continue;
        }
        /* The WDATXT's ports repeat, so a 16-bit read of base+1 is the data and then the status. */
        do {
            v = inw( data );
            p[i++] = (UCHAR)v;
        } while( i < n && (v & (A_DBR << 8)) );
    }
    return( i );
}

static ULONG cpu_out( DEVEXT *d, const UCHAR *p, ULONG n )
{
    const USHORT stat = d->base, data = d->base + 1;
    ULONG i;

    for( i = 0; i < n; ++i ) {
        if( !(inb( stat ) & A_DBR) && !(inb( stat ) & A_DBR) ) break;
        outb( data, p[i] );
    }
    return( i );
}

/* A whole block: wait for its first two bytes, then take the others as they come. */
static ULONG cpu_block( DEVEXT *d, UCHAR *p )
{
    ULONG i;
    int   t;

    for( i = 0; i < 2; ++i ) {
        for( t = 0; t < 1000 && !(inb( d->base ) & A_DBR); ++t ) ;
        if( t == 1000 ) return( i );
        p[i] = inb( d->base + 1 );
    }
    insb( d->base + 1, p + 2, BLOCK - 2 );
    return( BLOCK );
}

#ifdef WD33_LOSE
static ULONG lose;
#endif

/* Move what can be moved now. FALSE when nothing could. */
static BOOLEAN cpu_move( DEVEXT *d )
{
    ULONG n = d->left < BLOCK ? d->left : BLOCK, m, at = d->done + d->n - d->left;

    if( d->cdb_out ) {
        m = cpu_out( d, d->cdb + d->n - d->left, n );
    } else if( !d->in ) {
        get( d, at, n );
        m = d->fast && !(d->left % BLOCK) ? cpu_block_out( d, (UCHAR *)d->buf ) : cpu_out( d, (UCHAR *)d->buf, n );
    } else {
#ifdef WD33_LOSE
        /* Test build: one piece in WD33_LOSE of a disk's data loses its first byte, as a slip would. */
        if( n > 1 && !d->junk && d->type[d->srb->TargetId][d->srb->Lun] == 0 && !(++lose % WD33_LOSE) ) cpu_in( d, (UCHAR *)d->buf, 1 );
#endif
        m = d->fast && !(d->left % BLOCK) ? cpu_block( d, (UCHAR *)d->buf ) : cpu_in( d, (UCHAR *)d->buf, n );
        if( m && !d->junk ) put( d, at, m );
    }
    d->left -= m;
    return( m != 0 );
}

/* 3Plus: point the card's memory at its start, after putting the data there for a write. */
static void buf_fill( DEVEXT *d )
{
    ULONG at, n;

    outw( d->base + 2, 0 );
    if( !d->in ) {
        for( at = 0; at < d->n; at += n ) {
            n = d->n - at < BLOCK ? d->n - at : BLOCK;
            get( d, d->done + at, n );
            outsw( d->base + 6, d->buf, (n + 1) / 2 );
        }
        outw( d->base + 2, 0 );
    }
    ctl( d, CEI_QUIET );
}

static void buf_fetch( DEVEXT *d, ULONG total )
{
    ULONG at, n;

    outw( d->base + 2, 0 );
    for( at = 0; at < total; at += n ) {
        n = total - at < BLOCK ? total - at : BLOCK;
        insw( d->base + 6, d->buf, (n + 1) / 2 );
        put( d, d->done + at, n );
    }
}

static void count( DEVEXT *d, ULONG n )
{
    wr( d, R_COUNT, (UCHAR)(n >> 16) ); /* always all three: the chip keeps what was there */
    outb( d->base + 1, (UCHAR)(n >> 8) );
    outb( d->base + 1, (UCHAR)n );
}

/* Start a data phase, as how says (G_...). */
static void move_start( DEVEXT *d, BOOLEAN in, UCHAR how )
{
    ULONG n = d->junk ? BLOCK : d->len - d->done;

    d->in = in;
    d->cdb_out = FALSE;
    d->buffer = d->kind == CEI3PLUS && n && !d->junk;
    if( d->buffer && n > 0xFE00 ) n = 0xFE00;   /* its memory; the chip then stops for the rest */
    d->n = d->left = n;
    if( d->buffer ) buf_fill( d );
    wr( d, R_CONTROL, d->buffer ? CT_BUFFER : CT_CPU );
    wr( d, R_DEST, (UCHAR)(d->srb->TargetId | (in ? 0x40 : 0)) );
    count( d, n );
    if( how == G_INFO ) {
        issue( d, C_XFER );
    } else {
        wr( d, R_PHASE, how );
        issue( d, (d->no_atn & (1 << d->srb->TargetId)) ? C_SEL_XFER + 1 : C_SEL_XFER );
    }
    if( d->buffer ) ctl( d, CEI_RUN );
}

/* Count what the finished phase moved. Only right after the chip stopped: a one-byte phase changes
 * its counter. */
static void move_end( DEVEXT *d )
{
    ULONG left, n;

    if( !d->n ) return;
    left = (ULONG)rd( d, R_COUNT ) << 16;
    left |= (ULONG)inb( d->base + 1 ) << 8;
    left |= inb( d->base + 1 );
    if( d->in && !d->buffer ) left = d->left;   /* for a read, what reached memory is what counts */
    n = left < d->n ? d->n - left : 0;
    d->n = d->left = 0;
    if( d->cdb_out || d->junk ) return;
    if( d->buffer && d->in ) buf_fetch( d, n );
    d->buffer = FALSE;
    d->done += n;
}

/* One byte in the phase the target is in. FALSE when the chip stopped first. */
static BOOLEAN one( DEVEXT *d, UCHAR *v, BOOLEAN in )
{
    UCHAR s;

    wr( d, R_CONTROL, CT_CPU );
    issue( d, C_XFER | C_ONE );
    if( !asr_wait( d, A_DBR | A_INT, 100000, &s ) || !(s & A_DBR) ) return( FALSE );
    if( in ) *v = inb( d->base + 1 );
    else outb( d->base + 1, *v );
    return( TRUE );
}

/* Length of a command by its group; 0 where the chip does not know it. */
static const UCHAR group_len[8] = { 6, 10, 10, 0, 0, 12, 0, 0 };

/* Blocks without waiting: only when the card is jumpered for it, and for a disk's reads and writes
 * of whole blocks. */
static BOOLEAN may_fast( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->srb;
    UCHAR t = d->type[srb->TargetId][srb->Lun], op = d->cdb[0] & ~0x02;   /* READ and WRITE differ in this bit */

#ifdef WD33_LOSE
    return( FALSE );                    /* only bytes that wait can be lost on purpose */
#endif
    return( d->kind == WDATXT && (d->jumpers & (J_DMA | J_BLIND)) == J_BLIND && !d->sensing
            && !(d->slow & (1 << srb->TargetId)) && (t == 0 || t == 7)
            && d->len && !(d->len % BLOCK) && (op == 0x08 || op == 0x28 || op == 0xA8) );
}

/* Without an IDENTIFY message the target takes the LUN from the command. */
static void lun_in_cdb( DEVEXT *d )
{
    d->cdb[1] = (UCHAR)((d->cdb[1] & 0x1F) | (d->srb->Lun << 5));
}

/* Send the command in cdb to the SRB's target. */
static BOOLEAN begin( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->srb;
    int i;

    d->done = d->saved = 0;
    d->status = 0xFF;
    d->have_status = d->complete = d->identified = d->cdb_sent = d->overrun = d->junk = FALSE;
    d->by_chip = d->unsent = FALSE;
    d->reply = 0;
    d->ext_left = 0;
    if( !chip_take( d ) ) {
        bus_reset( d );                 /* a command that ended badly left it busy */
        if( !chip_take( d ) ) return( FALSE );
    }
    wr( d, R_LUN, srb->Lun );
    if( group_len[d->cdb[0] >> 5] == d->cdb_len ) {
        if( d->no_atn & (1 << srb->TargetId) ) lun_in_cdb( d );
        outb( d->base, R_CDB );
        for( i = 0; i < d->cdb_len; ++i ) outb( d->base + 1, d->cdb[i] );
        d->identified = d->cdb_sent = d->by_chip = TRUE;
        move_start( d, d->sensing || (srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0, G_FRESH );
    } else {
        d->n = d->left = 0;             /* one phase at a time */
        d->buffer = FALSE;
        wr( d, R_DEST, srb->TargetId );
        issue( d, C_SEL_ATN );
    }
    return( TRUE );
}

/* A message byte has come and waits for its ACK. */
static void message( DEVEXT *d )
{
    BOOLEAN reject = FALSE;

    if( d->ext_left ) {
        d->ext_left = d->ext_left < 0 ? d->msg : d->ext_left - 1;
        reject = !d->ext_left;
    } else switch( d->msg ) {
    case 0x00: d->complete = TRUE;      break;
    case 0x01: d->ext_left = -1;        break;
    case 0x02: d->saved = d->done;      break;
    case 0x03: d->done = d->saved;      break;
    case 0x04:                          break;  /* DISCONNECT was not allowed: ends as a bus free */
    default:   reject = TRUE;           break;
    }
    if( reject ) {
        d->reply = 0x07;                /* ATN before the ACK, or the message counts as accepted */
        issue( d, C_ATN );
    }
    issue( d, C_NEG_ACK );
}

/* A disk READ of whole blocks that ended well but brought fewer bytes than its blocks hold, or had some
 * left over. Every byte after the one that slipped is then in the wrong place: the data must not be
 * handed over. Blocks of a disk are 512 bytes or a multiple. */
static BOOLEAN bytes_lost( DEVEXT *d )
{
    UCHAR t = d->type[d->srb->TargetId][d->srb->Lun];
    ULONG want;

    if( t != 0 && t != 7 ) return( FALSE );
    if( d->cdb[0] == 0x28 ) want = ((ULONG)d->cdb[7] << 8 | d->cdb[8]) * 512;
    else if( d->cdb[0] == 0x08 ) want = (d->cdb[4] ? d->cdb[4] : 256) * 512;
    else return( FALSE );
    if( d->overrun ) return( d->len >= want );          /* less was asked for: some left over is right */
    return( d->done < (d->len < want ? d->len : want) );
}

static UCHAR result( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->srb;
    UCHAR t;

    if( d->sensing ) return( d->status == 0 ? SRB_STATUS_SUCCESS : SRB_STATUS_ERROR );
    srb->ScsiStatus = d->status;
    if( d->cdb[0] == 0x12 && !(d->cdb[1] & 1) && d->done ) {
        ScsiPortWriteRegisterBufferUchar( &t, (PUCHAR)srb->DataBuffer, 1 );
        d->type[srb->TargetId][srb->Lun] = (t & 0xE0) ? TYPE_UNKNOWN : (t & 0x1F);
    }
    if( d->status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( d->status != 0x00 ) return( SRB_STATUS_ERROR );
    if( bytes_lost( d ) ) return( SRB_STATUS_PARITY_ERROR );        /* see finish() */
    if( d->done < d->len || d->overrun ) {
        srb->DataTransferLength = d->done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

/* The command failed. The chip counts the command bytes it has sent from 30h on. */
static void note_unsent( DEVEXT *d )
{
    if( d->by_chip && rd( d, R_PHASE ) < 0x30 + d->cdb_len ) d->unsent = TRUE;
}

static UCHAR give_up( DEVEXT *d, UCHAR s )
{
    note_unsent( d );
    bus_reset( d );
    return( s );
}

/* The chip has stopped: see why and set it going again. PENDING, or the end of the command. */
static UCHAR stopped( DEVEXT *d )
{
    UCHAR   s, phase, v;
    BOOLEAN in;

    if( d->buffer ) ctl( d, CEI_QUIET );
    s = rd( d, R_STATUS );
    move_end( d );
    switch( s ) {
    case 0x16:                          /* all done; the status is in the LUN register */
        if( !d->have_status ) d->status = rd( d, R_LUN );
        return( result( d ) );
    case 0x11:                          /* selected: the message phase follows */
        return( PENDING );
    case 0x42:
        return( SRB_STATUS_SELECTION_TIMEOUT );
    case 0x41:
    case 0x85:                          /* the target left the bus */
        if( !d->complete ) {
            d->status = 0xFF;
            note_unsent( d );
        }
        return( result( d ) );
    case 0x21:                          /* SAVE DATA POINTER, taken by the chip */
        d->saved = d->done;
        move_start( d, d->in, G_SAVED );
        return( PENDING );
    case 0x20:
        message( d );
        return( PENDING );
    }
    phase = s & 7;
    s &= 0xF8;
    if( s != 0x18 && s != 0x48 && s != 0x88 ) return( give_up( d, SRB_STATUS_PHASE_SEQUENCE_FAILURE ) );
    switch( phase ) {
    case 0:                             /* DATA OUT and DATA IN */
    case 1:
        in = phase == 1;
        if( d->done >= d->len || in != (d->sensing || (d->srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0) ) {
            d->overrun = TRUE;
            /* Bytes made up here would end on the target's medium. */
            if( !in ) return( give_up( d, SRB_STATUS_DATA_OVERRUN ) );
            d->junk = TRUE;
        }
        move_start( d, in, s == 0x48 ? G_MORE : G_INFO );
        break;
    case 2:                             /* COMMAND */
        if( d->cdb_sent ) {
            v = rd( d, R_PHASE );
            if( !d->by_chip || v > 0x20 ) return( give_up( d, SRB_STATUS_PHASE_SEQUENCE_FAILURE ) );
            /* The chip stopped before the command: a message came between, or the target does not
             * heed ATN. */
            d->by_chip = FALSE;
            if( v <= 0x10 ) {
                d->identified = FALSE;  /* should it ask for the message later */
                d->no_atn |= (UCHAR)(1 << d->srb->TargetId);
                lun_in_cdb( d );
            }
            d->done = d->saved = 0;
        }
        d->cdb_sent = d->cdb_out = TRUE;
        d->in = FALSE;
        d->n = d->left = d->cdb_len;
        wr( d, R_CONTROL, CT_CPU );
        count( d, d->n );
        issue( d, C_XFER );
        break;
    case 3:                             /* STATUS */
        if( one( d, &v, TRUE ) ) {
            d->status = v;
            d->have_status = TRUE;
        }
        break;
    case 6:                             /* MESSAGE OUT */
        v = !d->identified ? (UCHAR)(0x80 | d->srb->Lun) : d->reply ? d->reply : 0x08;
        d->identified = TRUE;
        d->reply = 0;
        one( d, &v, FALSE );
        break;
    case 7:                             /* MESSAGE IN */
        if( one( d, &v, TRUE ) ) d->msg = v;
        break;
    default:
        return( give_up( d, SRB_STATUS_PHASE_SEQUENCE_FAILURE ) );
    }
    return( PENDING );
}

/* Run the command for as long as something happens. */
static UCHAR run( DEVEXT *d )
{
    ULONG hold = (d->type[d->srb->TargetId][d->srb->Lun] == 0 ? HOLD_DISK_US : HOLD_US) / 10 + 64, i = 0;
    UCHAR v, s;

    while( i < hold ) {
        if( d->buffer ) return( PENDING );      /* the interrupt goes on with it */
        v = inb( d->base );
        if( v & A_DBR ) {
            if( d->left ) {
                cpu_move( d );
                d->tick = TICK_MIN_US;
                i = 0;
                continue;
            }
            if( d->n && d->in && !(v & A_INT) ) {
                inb( d->base + 1 );     /* more than was asked for: some were taken too early */
                d->overrun = TRUE;
                continue;
            }
        }
        if( v & A_INT ) {
            s = stopped( d );
            if( s != PENDING ) return( s );
            d->tick = TICK_MIN_US;
            i = 0;
            continue;
        }
        if( ++i > 64 ) ScsiPortStallExecution( 10 );
    }
    return( PENDING );
}

/* The command has ended with s. PENDING when something more has to run first. */
static UCHAR finish( DEVEXT *d, UCHAR s )
{
    PSCSI_REQUEST_BLOCK srb = d->srb;
    UCHAR bit = (UCHAR)(1 << srb->TargetId);

    if( d->again ) {
        d->again = FALSE;
        if( d->unsent ) d->no_atn &= (UCHAR)~bit;       /* no better without ATN */
    } else if( d->unsent && !(d->no_atn & bit) ) {
        d->no_atn |= bit;
        d->again = TRUE;
        if( !d->sensing ) srb->DataTransferLength = d->len;
        return( begin( d ) ? PENDING : SRB_STATUS_TIMEOUT );
    }
    if( d->sensing ) {
        if( s == SRB_STATUS_SUCCESS && d->done ) {
            srb->SenseInfoBufferLength = (UCHAR)d->done;
            return( d->was | SRB_STATUS_AUTOSENSE_VALID );
        }
        return( d->was );
    }
    /* After these Windows gets the error. */
    if( s == SRB_STATUS_PARITY_ERROR && d->tries ) {
        --d->tries;
        d->slow |= bit;
        d->fast = FALSE;
        srb->DataTransferLength = d->len;
        return( begin( d ) ? PENDING : SRB_STATUS_TIMEOUT );
    }
    if( d->fast && (d->overrun || s == SRB_STATUS_DATA_OVERRUN) ) {
        d->slow |= (UCHAR)(1 << srb->TargetId);
        d->fast = FALSE;
        srb->DataTransferLength = d->len;
        return( begin( d ) ? PENDING : SRB_STATUS_TIMEOUT );
    }
    /* REQUEST SENSE after CHECK CONDITION, before another command can clear it. */
    if( s == SRB_STATUS_ERROR && srb->ScsiStatus == 0x02 && srb->SenseInfoBuffer && srb->SenseInfoBufferLength
        && !(srb->SrbFlags & SRB_FLAGS_DISABLE_AUTOSENSE) ) {
        d->was = s;
        d->sensing = TRUE;
        d->fast = FALSE;
        memset( d->cdb, 0, sizeof( d->cdb ) );
        d->cdb[0] = 0x03;
        d->cdb[1] = (UCHAR)(srb->Lun << 5);
        d->cdb[4] = srb->SenseInfoBufferLength;
        d->cdb_len = 6;
        d->len = srb->SenseInfoBufferLength;
        return( begin( d ) ? PENDING : s );
    }
    return( s );
}

static void tick( PVOID ext );
static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb );

/* Take the command as far as it goes now, and arrange for the rest. rang: the 3Plus's chip has
 * stopped, says its interrupt. */
static void drive( DEVEXT *d, BOOLEAN rang )
{
    PSCSI_REQUEST_BLOCK srb = d->srb;
    UCHAR s;

    d->busy = TRUE;
    for( ;; ) {
        if( d->buffer ) {
            if( !rang && !d->rang ) {
                d->busy = FALSE;
                if( !d->rang ) return;
                d->busy = TRUE;         /* it came between the two looks */
            }
            rang = d->rang = FALSE;
            s = stopped( d );
        } else {
            s = run( d );
            if( s == PENDING && !d->buffer ) {
                ScsiPortNotification( RequestTimerCall, d, tick, d->tick );
                if( d->tick < TICK_MAX_US ) d->tick *= 2;
                break;
            }
        }
        if( s != PENDING ) s = finish( d, s );
        if( s == PENDING ) continue;
        chip_give( d );
        d->srb = NULL;
        srb->SrbStatus = s;
        ScsiPortNotification( RequestComplete, d, srb );
        srb = d->next;
        d->next = NULL;
        d->busy = FALSE;
        if( srb ) start_io( d, srb );
        else ScsiPortNotification( NextRequest, d, NULL );
        return;
    }
    d->busy = FALSE;
}

static BOOLEAN interrupt( PVOID ext )
{
    DEVEXT *d = ext;

    if( !d->srb || !d->buffer ) return( FALSE );
    if( d->busy ) d->rang = TRUE;
    else drive( d, TRUE );
    return( TRUE );
}

static void tick( PVOID ext )
{
    DEVEXT *d = ext;

    if( d->srb && !d->busy && !d->buffer ) drive( d, FALSE );
}

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;
    UCHAR   s = SRB_STATUS_SUCCESS;

    if( srb->Function == SRB_FUNCTION_EXECUTE_SCSI ) {
        if( d->srb ) {
            d->next = srb;              /* NextRequest follows when this one has run */
            return( TRUE );
        }
        if( srb->PathId != 0 || srb->TargetId >= OUR_ID || srb->Lun > 7 ) {
            s = SRB_STATUS_SELECTION_TIMEOUT;
        } else if( srb->CdbLength > sizeof( d->cdb ) ) {
            s = SRB_STATUS_INVALID_REQUEST;
        } else {
            d->srb = srb;
            d->len = srb->DataTransferLength;
            memcpy( d->cdb, srb->Cdb, srb->CdbLength );
            d->cdb_len = srb->CdbLength;
            d->sensing = d->again = FALSE;
            d->tries = 3;
            d->rang = FALSE;
            d->tick = TICK_MIN_US;
            d->fast = may_fast( d );
            d->busy = TRUE;
            if( begin( d ) ) {
                drive( d, FALSE );
                return( TRUE );
            }
            d->busy = FALSE;
            d->srb = NULL;
            s = SRB_STATUS_TIMEOUT;
        }
    } else if( srb->Function == SRB_FUNCTION_RESET_BUS ) {
        bus_reset( d );
        if( d->srb ) {
            d->srb->SrbStatus = SRB_STATUS_BUS_RESET;
            ScsiPortNotification( RequestComplete, d, d->srb );
            d->srb = NULL;
        }
    } else {
        s = srb->Function == SRB_FUNCTION_ABORT_COMMAND ? SRB_STATUS_ABORT_FAILED : SRB_STATUS_INVALID_REQUEST;
    }
    srb->SrbStatus = s;
    ScsiPortNotification( RequestComplete, d, srb );
    if( !d->srb ) ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    DEVEXT *d = ext;
    BOOLEAN owed = d->srb != NULL;      /* no request is asked for while one runs */

    /* A fast write that lost a byte ends here, with the drive waiting for it: Windows sends the
     * request again, and it must not go the same way. */
    if( owed && d->fast ) d->slow |= (UCHAR)(1 << d->srb->TargetId);
    bus_reset( d );
    chip_give( d );
    d->srb = d->next = NULL;
    d->busy = FALSE;
    ScsiPortCompleteRequest( ext, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
    if( owed ) ScsiPortNotification( NextRequest, d, NULL );
    return( TRUE );
}

static BOOLEAN initialize( PVOID ext )
{
    /* No bus reset here: it would throw away state the targets hold, such as a network
     * interface the BlueSCSI has enabled. */
    DEVEXT *d = ext;

    d->srb = d->next = NULL;
    d->busy = d->rang = d->buffer = FALSE;
    return( TRUE );
}

/* The command registers hold what is written there, read through the ports at p. */
static BOOLEAN cdb_is( USHORT p, UCHAR v )
{
    int i;

    for( i = 0; i < 12; ++i ) if( inb( p + 1 ) != (UCHAR)(v + i * 7) ) return( FALSE );
    return( TRUE );
}

static BOOLEAN cdb_test( DEVEXT *d, UCHAR v )
{
    int i;

    outb( d->base, R_CDB );
    for( i = 0; i < 12; ++i ) outb( d->base + 1, (UCHAR)(v + i * 7) );
    outb( d->base, R_CDB );
    return( cdb_is( d->base, v ) );
}

/* Is there a card at base? Reads come first: something else gets nothing written unless its first
 * byte could be this chip's idle status, whose bits 2 and 3 are 0. */
static BOOLEAN is_card( DEVEXT *d )
{
    UCHAR v;

    if( (inb( d->base + 4 ) & 0xF0) == 0x90 ) outw( d->base + 4, CEI_QUIET );
    v = inb( d->base );
    if( (v & 0x0C) || inb( d->base ) != v ) return( FALSE );
    if( !cdb_test( d, 0x5A ) || !cdb_test( d, 0xA7 ) ) return( FALSE );
    outb( d->base, R_CDB );
    if( cdb_is( d->base + 2, 0xA7 ) ) { /* the WDATXT's ports repeat */
        d->kind = WDATXT;
        d->ctl = d->base + 8;
    } else if( (inb( d->base + 4 ) & 0xF0) == 0x90 ) {
        d->kind = CEI3PLUS;
        d->ctl = d->base + 4;
    } else if( d->base == 0x360 || d->base == 0x370 ) {
        d->kind = MAYNARD;
        d->ctl = d->base + 2;
    } else {
        return( FALSE );
    }
    return( TRUE );
}

/* Data and status in one 16-bit read are only as far apart as the bus makes them. Allow it when a
 * pair takes well over what a 16-bit PC's bus needs, so the chip has had time to update its status. */
static BOOLEAN pairs_ok( DEVEXT *d )
{
    ULONG  flags;
    USHORT a, b;
    int    i;

    __asm__ volatile( "pushfl; popl %0; cli" : "=r"( flags ) );
    outb( 0x43, 0 );
    a = inb( 0x40 );
    a |= (USHORT)inb( 0x40 ) << 8;
    for( i = 0; i < 256; ++i ) inw( d->ctl );
    outb( 0x43, 0 );
    b = inb( 0x40 );
    b |= (USHORT)inb( 0x40 ) << 8;
    __asm__ volatile( "pushl %0; popfl" : : "r"( flags ) );
    return( (USHORT)(a - b) >= 1000 );
}

/* A word of DOS's memory. In assembly, as gcc takes an address this low for a mistake. */
static inline USHORT low_word( ULONG at )
{
    USHORT v;

    __asm__ volatile( "movw (%1),%0" : "=r"( v ) : "r"( at ) : "memory" );
    return( v );
}

/* The word in which the 3Plus BIOS 3.11 keeps the place of its last read. Its data is where the word
 * at 0:1F2 says, or in the extended BIOS data area. NULL when there is no such BIOS. */
static volatile USHORT *cei_last( DEVEXT *d )
{
    ULONG  a[2];
    USHORT seg = low_word( 0x1F2 ), ebda = low_word( 0x40E );
    int    i;

    a[0] = seg;
    a[1] = seg >= 0xC000 ? 0 : ebda;
    for( i = 1; i >= 0; --i ) {
        if( a[i] < 0x40 ) continue;
        a[i] = (a[i] + 0x28) << 4;
        if( low_word( a[i] + 8 ) == d->base ) return( (volatile USHORT *)(a[i] + 0x29) );
    }
    return( NULL );
}

static const USHORT places[] = { 0x340, 0x320, 0x330, 0x350, 0x360, 0x370 };
static const UCHAR  cei_irq[4] = { 5, 10, 11, 15 };

static ULONG find_adapter( PVOID ext, PVOID context, PVOID bus, PCHAR args,
                           PPORT_CONFIGURATION_INFORMATION ci, PBOOLEAN again )
{
    DEVEXT *d = ext;
    ULONG   where, i, irq = 0;
    UCHAR   v;

    *again = FALSE;
    if( !ci->NumberOfAccessRanges || ci->AccessRanges == NULL ) return( SP_RETURN_ERROR );
    where = (*ci->AccessRanges)[0].RangeStart.LowPart;
    d->base = (USHORT)where;
    if( where ) {
        if( !is_card( d ) ) return( SP_RETURN_NOT_FOUND );
    } else {
        for( i = 0; i < sizeof( places ) / sizeof( places[0] ); ++i ) {
            d->base = places[i];
            if( is_card( d ) ) break;
        }
        if( i == sizeof( places ) / sizeof( places[0] ) ) return( SP_RETURN_NOT_FOUND );
    }
    d->jumpers = 0;
    d->pairs = FALSE;
    d->bios_last = NULL;
    if( d->kind == WDATXT ) {
        d->jumpers = (UCHAR)~inb( d->ctl );
        d->pairs = pairs_ok( d );
        ctl( d, 0 );
    } else if( d->kind == CEI3PLUS ) {
        irq = cei_irq[inb( d->ctl ) & 3];
        /* Without Windows's agreement on the line nothing would ever finish. */
        if( ci->BusInterruptLevel && ci->BusInterruptLevel != irq ) return( SP_RETURN_NOT_FOUND );
        d->bios_last = cei_last( d );
    } else {
        ctl( d, 0 );
    }
    /* Just out of reset, or a card without a BIOS: nothing has given the chip its ID. */
    v = inb( d->base );
    if( d->kind == MAYNARD || ((v & A_INT) && rd( d, R_STATUS ) <= 1) ) chip_init( d );
    d->keep[0] = rd( d, R_CONTROL );
    d->keep[1] = rd( d, R_TIMEOUT );
    d->keep[2] = rd( d, R_SOURCE );
    d->keep[3] = rd( d, R_SYNC );
    memset( d->type, TYPE_UNKNOWN, sizeof( d->type ) );
    d->slow = 0;

    (*ci->AccessRanges)[0].RangeStart.HighPart = 0;
    (*ci->AccessRanges)[0].RangeStart.LowPart = d->base;
    (*ci->AccessRanges)[0].RangeLength = d->kind == WDATXT ? 16 : 8;
    (*ci->AccessRanges)[0].RangeInMemory = FALSE;
    ci->NumberOfBuses = 1;
    ci->InitiatorBusId[0] = OUR_ID;
    ci->MaximumTransferLength = 64 * 1024UL;
    ci->NumberOfPhysicalBreaks = 17;            /* 64 KB that starts part-way into a page */
    ci->BusInterruptLevel = irq;
    ci->BusInterruptVector = irq;
    ci->InterruptMode = Latched;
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
    h.HwInterrupt = interrupt;
    h.HwFindAdapter = find_adapter;
    h.HwResetBus = reset_bus;
    h.DeviceExtensionSize = sizeof( DEVEXT );
    h.NumberOfAccessRanges = 1;
    h.MapBuffers = TRUE;
    h.AutoRequestSense = TRUE;
    return( ScsiPortInitialize( driver, path, &h, NULL ) );
}
