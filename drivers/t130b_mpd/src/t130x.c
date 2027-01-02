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
 *   base+4  host buffer, 16 or 32 bits at a time
 *   base+8..base+F  the 53C80 registers
 *
 * T130_MEM builds N53CX.MPD instead, for the cards that put the same chip in a 16 KB memory window
 * (Rancho RT1000B, Longshine LCS-6821N, Corel LS2000). Those cards need not have an interrupt
 * fitted, so it uses none: while a command is parked a timer looks at the 53C80's interrupt latch.
 *
 * The interrupt level must never be 0 with a handler: SCSIPORT would connect IRQ 0, the timer. */
#include "port.h"

/* The longest disk request, in KB, a multiple of 4: longer is faster alone and slower for everyone else. */
#ifndef T130_MAX_KB
#define T130_MAX_KB 64
#endif

/* T130_CUT: KB per piece when a long disk request shares the bus with the network. */
#ifdef T130_CUT
#define CUT_BYTES       (T130_CUT * 1024UL)
#define CUT_TICK_US     2000    /* pause between pieces when nothing else is sent */
#define CUT_PASSES      3       /* other commands let in before the next piece */
#define XFER_END( x )   ( (x)->end )
#define CUT_PENDING( d ) ( (d)->cut != NULL )
#else
#define XFER_END( x )   ( (x)->srb->DataTransferLength )
#define CUT_PENDING( d ) ( FALSE )
#endif

#define DEFAULT_BASE    0x340
#define DEFAULT_IRQ     3
#define OUR_ID          7

/* 53C400 */
#ifdef T130_MEM
#define CARD_SIZE       0x4000
#define REGS            0x3880
#define C400_CTL        0x3980
#define C400_BLK        0x3981
#define C400_BUF        0x3900          /* 128 bytes, any of which is the buffer port */
#else
#define REGS            8
#define C400_CTL        0
#define C400_BLK        1
#define C400_BUF        4
#endif
#define CSR_RESET       0x80    /* w */
#define CSR_53C80_REG   0x80    /* r: block transfer stopped, 53C80 registers usable */
#define CSR_TRANS_DIR   0x40    /* 1 = from the SCSI bus to the host */
#define CSR_53C80_INTR  0x10    /* pass the 53C80 interrupt to the IRQ line */
#define CSR_HOST_BUF_NOT_RDY 0x04

/* 53C80 */
#define R_DATA          REGS       /* r: current SCSI data, w: output data */
#define R_ICR           (REGS + 1)
#define R_MODE          (REGS + 2)
#define R_TCR           (REGS + 3)
#define R_BUS           (REGS + 4)      /* r: current bus status, w: select enable */
#define R_BAS           (REGS + 5)      /* r: bus and status, w: start DMA send */
#define R_RPI           (REGS + 7)      /* r: reset parity/interrupt, w: start DMA initiator receive */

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
#define HELD            0xFD    /* internal: the target holds the bus; IRQ 3 resumes the command */
#define CUTTING         0xFC    /* internal: a piece of a long disk request is done, more to come */

/* One command in progress, per target and LUN. */
typedef struct {
    PSCSI_REQUEST_BLOCK srb;
    ULONG   done;                       /* data bytes moved */
    ULONG   saved;                      /* the target's saved data pointer */
#ifdef T130_CUT
    ULONG   end;                        /* where this command's data stops in the buffer */
#endif
    UCHAR   status;
    BOOLEAN overrun;
    BOOLEAN waiting;                    /* disconnected, waiting for reselection */
    UCHAR   tries;                      /* how often again() may still send it */
    BOOLEAN bell;                       /* parked doorbell READ: waiting for the target's doorbell */
    ULONG   len;                        /* its full length: result() cut it to the empty reply */
} NEXUS;

typedef struct {
    ULONG base;
    /* Peripheral device type per target and LUN, from INQUIRY data as it passes. Block mode
     * is allowed only for types whose READ and WRITE always move the full length. */
    UCHAR type[8][8];
    NEXUS nexus[8][8];
    ULONG parked;                       /* nexuses waiting */
#ifdef T130_MEM
    ULONG tick, waited;                 /* timer period and time since the last doorbell READ was parked, us */
#endif
    BOOLEAN armed;                      /* select enable and the IRQ gate are on */
    BOOLEAN busy;                       /* StartIo or the handler owns the chip */
    ULONG irq;                          /* the level SCSIPORT was given */
    /* Counters, read with the private CDB C7 54 ('T'); see stats(). */
    ULONG n_isr, n_ours, n_rings, n_parks, n_timer, n_timeouts, n_gave_way, n_resel, n_forwards;
    ULONG n_again;                      /* disk reads sent again because bytes were lost */
    ULONG n_latched;                    /* timer found a ring the interrupt never delivered */
    ULONG dp_bytes[2][2];               /* DaynaPORT data bytes: [out, in][block, PIO] */
#ifdef T130_MEM
    ULONG   mid[32];                    /* one block on its way between the card and a request */
#else
    UCHAR   wide;                       /* WIDE_*: whether blocks move by 32-bit port accesses */
    UCHAR   wide_tries;
    BOOLEAN raw;                        /* wide_test()'s own reads, into its flat buffers */
    BOOLEAN stuck;                      /* a block transfer did not end with its last block */
    SCSI_REQUEST_BLOCK wide_srb;
    ULONG   wide_a[128], wide_b[128];
#endif
    ULONG n_cmds, n_blocks, n_polls;    /* commands run, 128-byte blocks moved, status reads waiting for them */
    UCHAR stray[4];                     /* BAS, bus, 53C400 at the last call that was not ours */
    UCHAR idle[4];                      /* data, ICR, mode, TCR at the last doorbell timeout */
    ULONG n_held;                       /* timeouts that found a data line or BSY/SEL held */
    UCHAR log[32];                      /* last events, one letter each, oldest first from log_at */
    ULONG log_at;
#if defined( T130_SPC_SG ) || !defined( T130_MEM )
    PSCSI_REQUEST_BLOCK own;            /* our REQUEST SENSE while it runs; its buffer is flat */
#endif
#ifdef T130_WAITS
    /* Time spent polling, per site, for DaynaPORT traffic [1] and all else [0]: read with C7 54
     * and CDB[2] 1 (2 also clears). Decides which waits are worth IRQ 3. */
    struct { ULONG calls, reads, stalls, max_us; } ws[2][11];
    UCHAR site, cls;
#endif
#ifdef T130_PROBE
    /* Phase-mismatch latch on target T130_PROBE: armed, target already asking, latched,
     * REQ seen with nothing latched, status reads until the latch. */
    ULONG pm[5];
#endif
#ifdef T130_HOLD
    /* A command on target T130_HOLD whose target is slow to ask for data after the CDB is left
     * holding the bus, and the 53C80's phase-mismatch interrupt resumes it: the CPU goes back to
     * Windows meanwhile. Only one can exist, and no other request starts while it does. */
    NEXUS  *held;
    BOOLEAN may_hold;                   /* set only around StartIo's execute() */
    ULONG   hc[5];                      /* holds, REQ within the poll, resumed inline, by IRQ, by timer */
#endif
#ifdef T130_CUT
    /* A long disk request sent as several commands, the bus free in between. DataTransferLength
     * stays whole throughout: SCSIPORT finds scattered pieces by the request's address range. */
    PSCSI_REQUEST_BLOCK cut;
    PSCSI_REQUEST_BLOCK cut_next;       /* the same LU's next request, started when the cut one ends */
    ULONG   cut_at, cut_to;             /* bytes done, end of the current piece */
    ULONG   cut_lba, cut_bs;
    UCHAR   cut_cdb[4];                 /* CDB bytes 2-5 as they came */
    UCHAR   cut_cnt[2];                 /* CDB bytes 7-8 */
    UCHAR   cut_passes;
    BOOLEAN reopen;                     /* a request that waited has started: SCSIPORT must be told
                                         * that its LU can take another */
    UCHAR   open_path, open_id, open_lun;
    BOOLEAN net_seen;                   /* a network command ran since the last long disk request */
#endif
} DEVEXT;

#ifdef T130_WAITS
enum { W_FREE, W_SEL, W_CMD, W_DATA, W_OTHER, W_PIO, W_BLK1, W_BLKN, W_END, W_FLUSH, W_RESEL };

/* A read is ~2.75 us on the 5160's bus; a stall is 10 us plus its read. */
static void wnote_at( DEVEXT *d, UCHAR site, ULONG reads, ULONG stalls )
{
    ULONG us = (reads * 11 + stalls * 51) / 4;

    ++d->ws[d->cls][site].calls;
    d->ws[d->cls][site].reads += reads;
    d->ws[d->cls][site].stalls += stalls;
    if( us > d->ws[d->cls][site].max_us ) d->ws[d->cls][site].max_us = us;
}
#define SITE( v )           ( d->site = (v) )
#define CLS( srb )          ( d->cls = d->type[(srb)->TargetId][(srb)->Lun] == 3 )
#define WNOTE( r, s )       wnote_at( d, d->site, (r), (s) )
#define WNOTE_AT( w, r, s ) wnote_at( d, (w), (r), (s) )
#else
#define SITE( v )           ((void)0)
#define CLS( srb )          ((void)0)
#define WNOTE( r, s )       ((void)0)
#define WNOTE_AT( w, r, s ) ((void)0)
#endif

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

#ifdef T130_MEM
    v = *(volatile UCHAR *)(d->base + r);
#else
    __asm__ volatile( "inb %w1, %0" : "=a"( v ) : "Nd"( (USHORT)(d->base + r) ) );
#endif
    return( v );
}

static inline void wr( DEVEXT *d, ULONG r, UCHAR v )
{
#ifdef T130_MEM
    *(volatile UCHAR *)(d->base + r) = v;
#else
    __asm__ volatile( "outb %0, %w1" : : "a"( v ), "Nd"( (USHORT)(d->base + r) ) );
#endif
}

/* One 128-byte block between the 53C400's buffer and a request's data. */
#ifdef T130_MEM
/* By way of memory of ours: Windows 95 has only a bytewise call between a window and an SRB's
 * data, and bytes cost the bus nearly twice what 32-bit accesses do. The second copy does not
 * touch the bus. */
static void block_in( DEVEXT *d, PUCHAR p )
{
    const void *from = (const void *)(d->base + C400_BUF);
    void *to = d->mid;
    ULONG n = 32;

    __asm__ volatile( "cld; rep movsl" : "+S"( from ), "+D"( to ), "+c"( n ) : : "memory" );
    ScsiPortReadRegisterBufferUchar( (PUCHAR)d->mid, p, 128 );
}

static void block_out( DEVEXT *d, PUCHAR p )
{
    const void *from = d->mid;
    void *to = (void *)(d->base + C400_BUF);
    ULONG n = 32;

    ScsiPortWriteRegisterBufferUchar( (PUCHAR)d->mid, p, 128 );
    __asm__ volatile( "cld; rep movsl" : "+S"( from ), "+D"( to ), "+c"( n ) : : "memory" );
}
#define BLOCK_IN( d, p )    block_in( d, p )
#define BLOCK_OUT( d, p )   block_out( d, p )
#else
enum { WIDE_UNTESTED, WIDE_NO, WIDE_TESTING, WIDE_YES };

/* The bus splits a 32-bit access into byte cycles at base+4 to base+7. All four are the buffer on
 * the T130B, but 86Box answers at the first two only, so wide_test() asks the card. */
static void block_in( DEVEXT *d, PUCHAR p )
{
    ULONG n;

    if( d->raw ) {
        /* Not an SRB's data: SCSIPORT's buffer calls must not see it. */
        if( d->wide == WIDE_TESTING ) {
            n = 32;
            __asm__ volatile( "cld; rep insl" : "+D"( p ), "+c"( n ) : "d"( d->base + C400_BUF ) : "memory" );
        } else {
            n = 64;
            __asm__ volatile( "cld; rep insw" : "+D"( p ), "+c"( n ) : "d"( d->base + C400_BUF ) : "memory" );
        }
    } else if( d->wide == WIDE_YES ) {
        ScsiPortReadPortBufferUlong( (PULONG)(d->base + C400_BUF), (PULONG)p, 32 );
    } else {
        ScsiPortReadPortBufferUshort( (PUSHORT)(d->base + C400_BUF), (PUSHORT)p, 64 );
    }
}

static void block_out( DEVEXT *d, PUCHAR p )
{
    if( d->wide == WIDE_YES ) ScsiPortWritePortBufferUlong( (PULONG)(d->base + C400_BUF), (PULONG)p, 32 );
    else ScsiPortWritePortBufferUshort( (PUSHORT)(d->base + C400_BUF), (PUSHORT)p, 64 );
}
#define BLOCK_IN( d, p )    block_in( d, p )
#define BLOCK_OUT( d, p )   block_out( d, p )
#endif

/* Wait until (register & mask) == want and return the value read, or -1 when time runs out, so
 * the caller needs no second read for the other bits. Bounded in time, not in reads: a read costs
 * 2.75 us on the 5160's bus but far less on a fast one. */
static int waitv( DEVEXT *d, ULONG r, UCHAR mask, UCHAR want, ULONG us )
{
    ULONG i;
    UCHAR v;

    for( i = 0; i < 64; ++i ) {
        if( ((v = rd( d, r )) & mask) == want ) { WNOTE( i + 1, 0 ); return( v ); }
    }
    for( i = 0; i < us / 10 + 1; ++i ) {
        if( ((v = rd( d, r )) & mask) == want ) { WNOTE( 65 + i, i ); return( v ); }
        ScsiPortStallExecution( 10 );
    }
    WNOTE( 64 + i, i );
    return( -1 );
}

static BOOLEAN wait( DEVEXT *d, ULONG r, UCHAR mask, UCHAR want, ULONG us )
{
    return( waitv( d, r, mask, want, us ) >= 0 );
}

/* Some 86Box versions report the 53C80 as handed back throughout a block transfer, so that flag
 * alone does not say the target stopped: it has only when it leaves the phase set in R_TCR.
 * Called only with the flag set, when the 53C80 registers may be read. */
static BOOLEAN still_data( DEVEXT *d )
{
    return( (rd( d, R_BUS ) & 0x5C) == (0x40 | (rd( d, R_TCR ) & 7) << 2) );
}

/* Wait for the host buffer: TRUE when a block is ready, FALSE when the block transfer has
 * stopped (the 53C80 is handed back: the target left the data phase) or time ran out. */
static BOOLEAN block_ready( DEVEXT *d, ULONG us )
{
    ULONG i;
    UCHAR s;

    for( i = 0; i < us / 10 + 64; ++i ) {
        s = rd( d, C400_CTL );
        ++d->n_polls;
        if( !(s & CSR_HOST_BUF_NOT_RDY) ) { ++d->n_blocks; WNOTE( i + 1, i > 64 ? i - 64 : 0 ); return( TRUE ); }
        if( (s & CSR_53C80_REG) && !still_data( d ) ) { WNOTE( i + 1, i > 64 ? i - 64 : 0 ); return( FALSE ); }
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    WNOTE( i, i > 64 ? i - 64 : 0 );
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

/* Copies between our memory and an SRB's data. With T130_SPC_SG a request may be scattered: its
 * DataBuffer is then only the first piece's address, and the rest is reached through SCSIPORT's
 * buffer calls, which find the piece from the pointer. They match a pointer against every active
 * request's address range, so a buffer that is not an SRB's data must never be passed to them. */
#ifdef T130_SPC_SG
#define SRB_PUT( srb, at, from, n ) \
    ScsiPortReadRegisterBufferUchar( (PUCHAR)(from), (PUCHAR)(srb)->DataBuffer + (at), n )
#define SRB_GET( to, srb, at, n ) \
    ScsiPortWriteRegisterBufferUchar( (PUCHAR)(to), (PUCHAR)(srb)->DataBuffer + (at), n )
#else
#define SRB_PUT( srb, at, from, n ) memcpy( (PUCHAR)(srb)->DataBuffer + (at), from, n )
#endif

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

    SITE( W_PIO );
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
        SITE( got ? W_BLKN : W_BLK1 );
        if( !block_ready( d, us ) ) break;
        BLOCK_IN( d, p + got * 128 );
        ++got;
    }
    if( got < blocks ) {
        wr( d, C400_CTL, CSR_RESET );
        wr( d, C400_CTL, 0 );
    }
    SITE( W_END );
#ifdef T130_MEM
    wait( d, C400_CTL, CSR_53C80_REG, CSR_53C80_REG, 10000 );
#else
    if( !wait( d, C400_CTL, CSR_53C80_REG, CSR_53C80_REG, 10000 ) && d->raw && d->wide == WIDE_TESTING ) {
        /* The card gave fewer bytes than were read: take the rest, or the target never finishes. */
        UCHAR junk[128];
        ULONG i;

        d->stuck = TRUE;
        d->wide = WIDE_NO;
        for( i = 0; i < blocks && block_ready( d, 10000 ); ++i ) BLOCK_IN( d, junk );
        wait( d, C400_CTL, CSR_53C80_REG, CSR_53C80_REG, 10000 );
    }
#endif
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
        SITE( put ? W_BLKN : W_BLK1 );
        if( !block_ready( d, us ) ) break;
        BLOCK_OUT( d, p + put * 128 );
        ++put;
    }
    /* The chip holds up to two blocks it has taken but not yet sent; only the 53C80 becoming
     * accessible with the count at 0 says they all went out. */
    SITE( W_FLUSH );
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
 * a DaynaPORT READ with CDB[5] bit 5, which our BlueSCSI firmware answers in whole
 * 128-byte blocks (bluescsi/firmware/0004), and a DaynaPORT WRITE(6), dock printer data
 * (1C 46) or dock sound (1C 47), whose target takes every byte the CDB names: its whole
 * blocks go in block mode, the tail by PIO. The same for the BlueSCSI Toolbox's SEND FILE
 * (D4) on its disk; the opcode is a vendor one, so its byte count must match the request.
 * Not the Toolbox's GET FILE (D1): its last reply is shorter than asked. */
static BOOLEAN block_ok( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, BOOLEAN in )
{
    UCHAR t = d->type[srb->TargetId][srb->Lun];
    UCHAR op = srb->Cdb[0];

    if( t == 3 && in && op == 0x08 && (srb->Cdb[5] & 0x20) ) return( TRUE );
    if( t == 3 && !in && op == 0x0A ) return( TRUE );
    if( t == 3 && !in && op == 0x1C && (srb->Cdb[1] == 0x46 || srb->Cdb[1] == 0x47) ) return( TRUE );
    if( t != 0 && t != 4 && t != 5 && t != 7 ) return( FALSE );
    if( in ) return( op == 0x08 || op == 0x28 || op == 0xA8 || op == 0xBE || op == 0xB9 );
    if( t == 0 && op == 0xD4 ) {
        return( srb->Cdb[6] == 0
                && ((ULONG)srb->Cdb[1] << 8 | srb->Cdb[2]) == srb->DataTransferLength );
    }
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
        if( !(b & (BUS_BSY | BUS_SEL)) ) { WNOTE_AT( W_FREE, i + 1, i ); return( TRUE ); }
        if( d->parked && (b & (BUS_SEL | BUS_IO | BUS_BSY)) == (BUS_SEL | BUS_IO) ) reconnect( d );
        else ScsiPortStallExecution( 10 );
    }
    return( FALSE );
}

static BOOLEAN select( DEVEXT *d, UCHAR target )
{
    if( !bus_free( d ) ) return( FALSE );
    SITE( W_SEL );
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

static UCHAR execute( DEVEXT *d, PSCSI_REQUEST_BLOCK srb );

/* REQUEST SENSE after CHECK CONDITION. Done here, not by SCSIPORT, because more than one
 * request per LU (for the parked doorbell READ) requires auto request sense. */
static UCHAR sense( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    SCSI_REQUEST_BLOCK r;
    UCHAR s;

    if( status != SRB_STATUS_ERROR || srb->ScsiStatus != 0x02 || srb->Function != SRB_FUNCTION_EXECUTE_SCSI
        || !srb->SenseInfoBuffer || !srb->SenseInfoBufferLength
        || (srb->SrbFlags & SRB_FLAGS_DISABLE_AUTOSENSE) ) return( status );
    memset( &r, 0, sizeof( r ) );
    r.Length = sizeof( r );
    r.Function = SRB_FUNCTION_EXECUTE_SCSI;
    r.PathId = srb->PathId;
    r.TargetId = srb->TargetId;
    r.Lun = srb->Lun;
    r.CdbLength = 6;
    r.Cdb[0] = 0x03;
    r.Cdb[1] = (UCHAR)(srb->Lun << 5);
    r.Cdb[4] = srb->SenseInfoBufferLength;
    r.DataBuffer = srb->SenseInfoBuffer;
    r.DataTransferLength = srb->SenseInfoBufferLength;
    r.SrbFlags = SRB_FLAGS_DATA_IN | SRB_FLAGS_DISABLE_DISCONNECT;
    r.TimeOutValue = 2;
#ifdef T130_SPC_SG
    {
        /* execute() may finish another command that needs sense of its own. */
        PSCSI_REQUEST_BLOCK outer = d->own;

        d->own = &r;
        s = execute( d, &r );
        d->own = outer;
    }
#else
    s = execute( d, &r );
#endif
    if( s != SRB_STATUS_SUCCESS && s != SRB_STATUS_DATA_OVERRUN ) return( status );
    srb->SenseInfoBufferLength = (UCHAR)r.DataTransferLength;
    return( status | SRB_STATUS_AUTOSENSE_VALID );
}

static void complete( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR status )
{
    srb->SrbStatus = sense( d, srb, status );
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
            x->waiting = x->bell = FALSE;
        }
    }
    d->parked = 0;
}

/* A disk READ that ended with good status but brought less than its blocks hold. A byte lost in the
 * handshake leaves the last 128-byte block short, and every byte after the loss is one place early:
 * the data must not be handed over. Blocks of a disk are 512 bytes or a multiple. */
static BOOLEAN bytes_lost( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    UCHAR type = d->type[srb->TargetId][srb->Lun];
    ULONG from = 0, want, blocks;

    if( type != 0 && type != 7 ) return( FALSE );
    if( srb->Cdb[0] == 0x28 ) blocks = (ULONG)srb->Cdb[7] << 8 | srb->Cdb[8];
    else if( srb->Cdb[0] == 0x08 ) blocks = srb->Cdb[4] ? srb->Cdb[4] : 256;
    else return( FALSE );
#ifdef T130_CUT
    if( srb == d->cut ) from = d->cut_at;
#endif
    want = XFER_END( x ) - from;
    if( !(want & 511) && (x->done & 511) ) return( TRUE );
    if( want > blocks * 512 ) want = blocks * 512;
    return( x->done - from < want );
}

static UCHAR result( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
#ifdef T130_SPC_SG
    UCHAR buf[1];
#else
    PUCHAR buf = (PUCHAR)srb->DataBuffer;
#endif

    srb->ScsiStatus = x->status;
    if( srb->Cdb[0] == 0x12 && x->done > 0 ) {
#ifdef T130_SPC_SG
        SRB_GET( buf, srb, 0, 1 );
#endif
        d->type[srb->TargetId][srb->Lun] = (buf[0] & 0xE0) ? TYPE_UNKNOWN : (buf[0] & 0x1F);
    }
    if( x->status == 0xFF ) return( SRB_STATUS_PHASE_SEQUENCE_FAILURE );
    if( x->status != 0x00 ) return( SRB_STATUS_ERROR );
    if( !x->overrun && bytes_lost( d, x ) ) return( SRB_STATUS_PARITY_ERROR );   /* see again() */
    if( x->done < XFER_END( x ) || x->overrun ) {
        srb->DataTransferLength = x->done;
        return( SRB_STATUS_DATA_OVERRUN );
    }
    return( SRB_STATUS_SUCCESS );
}

#ifdef T130_PROBE
/* After the CDB: DMA mode, start initiator receive, expected phase COMMAND. The target's next
 * REQ is then a phase mismatch, which the 53C80 should latch (BAS bit 4) without a port read
 * having to see REQ first. Only the latch is watched here: the 53C400 gate to IRQ 3 stays shut. */
static void probe_mismatch( DEVEXT *d, ULONG us )
{
    ULONG i;
    UCHAR bas;

    ++d->pm[0];
    if( rd( d, R_BUS ) & BUS_REQ ) { ++d->pm[1]; return; }
    wr( d, R_TCR, PH_COMMAND >> 2 );
    wr( d, R_MODE, MODE_DMA );
    wr( d, R_RPI, 0 );
    for( i = 0; i < us / 10 + 64; ++i ) {
        bas = rd( d, R_BAS );
        if( bas & BAS_IRQ ) { ++d->pm[2]; d->pm[4] += i + 1; break; }
        if( rd( d, R_BUS ) & BUS_REQ ) {
            if( rd( d, R_BAS ) & BAS_IRQ ) { ++d->pm[2]; d->pm[4] += i + 1; }
            else ++d->pm[3];
            break;
        }
        if( i >= 64 ) ScsiPortStallExecution( 10 );
    }
    wr( d, R_MODE, 0 );
    rd( d, R_RPI );
}
#endif

#ifdef T130_HOLD
#define HOLD_TICK_US    20000           /* timer check on a held command, in case an edge is lost */

/* After the CDB: if the target has not asked within ~64 reads (~180 us on the 5160's bus), set
 * the expected phase to COMMAND with DMA mode and start-receive, so its next REQ is a phase
 * mismatch the 53C80 latches, and open the 53C400 gate to IRQ 3. Start-receive is required: DMA
 * mode alone latched nothing on the card. TRUE: the command is held. */
static BOOLEAN hold( DEVEXT *d, NEXUS *x )
{
    int i;

    for( i = 0; i < 64; ++i ) {
        if( rd( d, R_BUS ) & BUS_REQ ) { ++d->hc[1]; return( FALSE ); }
    }
    wr( d, R_TCR, PH_COMMAND >> 2 );
    wr( d, R_MODE, MODE_DMA );
    wr( d, R_RPI, 0 );
    /* REQ may have risen before DMA mode was on: then there is no edge left to latch. */
    if( !(rd( d, R_BAS ) & BAS_IRQ) && !(rd( d, R_BUS ) & BUS_REQ) ) {
        wr( d, C400_CTL, CSR_53C80_INTR );
        if( !(rd( d, R_BAS ) & BAS_IRQ) ) {
            d->held = x;
            ++d->hc[0];
            return( TRUE );
        }
        wr( d, C400_CTL, 0 );
    }
    wr( d, R_MODE, 0 );
    rd( d, R_RPI );
    ++d->hc[2];
    return( FALSE );
}
#endif

/* The information-transfer phases of a connected command, until it completes or disconnects.
 * `atn`: ICR_ATN while IDENTIFY is still to be sent (straight after our selection). */
static UCHAR run( DEVEXT *d, NEXUS *x, UCHAR atn )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;
    /* A doorbell READ waits in SCSIPORT's queue for an hour, but a phase on the bus never
     * takes more than seconds. */
    ULONG  us = (srb->TimeOutValue && srb->TimeOutValue < 10 ? srb->TimeOutValue : 10) * 1000000;
    ULONG  len = XFER_END( x );
    PUCHAR buf = (PUCHAR)srb->DataBuffer;
    ULONG  n;
    UCHAR  msg, phase, junk[128];
    UCHAR  reply = 0;                   /* message-out owed: 0 none, else the byte */
    int    b;
    BOOLEAN in = (srb->SrbFlags & SRB_FLAGS_DATA_IN) != 0;
#ifdef T130_WAITS
    UCHAR last = 0xFF;
#endif

    for( ;; ) {
#ifdef T130_WAITS
        SITE( last == PH_COMMAND ? W_CMD : (last == PH_DATA_IN || last == PH_DATA_OUT) ? W_DATA : W_OTHER );
#endif
        b = waitv( d, R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, us );
        if( b < 0 ) {
            if( !(rd( d, R_BUS ) & BUS_BSY) ) break;           /* bus free */
            hard_reset( d );
            return( SRB_STATUS_TIMEOUT );
        }
        phase = (UCHAR)(b & BUS_PHASE);
#ifdef T130_WAITS
        last = phase;
#endif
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
#ifdef T130_PROBE
            if( srb->TargetId == T130_PROBE ) probe_mismatch( d, us );
#endif
#ifdef T130_HOLD
            if( d->may_hold && srb->TargetId == T130_HOLD && hold( d, x ) ) return( HELD );
#endif
            break;
        case PH_DATA_IN:
        case PH_DATA_OUT:
            if( (phase == PH_DATA_IN) != in || x->done >= len ) {
                /* More than asked for, or the wrong way: keep the bus moving and say so. */
                if( phase == PH_DATA_OUT && d->type[srb->TargetId][srb->Lun] != 3 ) {
                    /* Bytes made up here would end on a disk. A processor (3) has no medium, and a
                     * reset would end its network READ. */
                    hard_reset( d );
                    srb->DataTransferLength = x->done;
                    return( SRB_STATUS_DATA_OVERRUN );
                }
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
                n = in ? blocks_in( d, buf + x->done, n, us ) : blocks_out( d, buf + x->done, n, us );
                x->done += n;
                if( d->type[srb->TargetId][srb->Lun] == 3 ) d->dp_bytes[in ? 1 : 0][0] += n;
                /* Bytes left after the blocks go by PIO: the 53C400 must leave block mode first, or
                 * it keeps feeding the 53C80 from its buffer (T130.MPD's repeated tail bytes). */
                /* Whole blocks that follow stay in block mode; some 86Box versions reset the bus too. */
                if( !in && x->done < len && len - x->done < 128 ) {
                    wr( d, C400_CTL, CSR_RESET );
                    wr( d, C400_CTL, 0 );
                }
            } else {
#ifdef T130_SPC_SG
                n = len - x->done;
                if( srb == d->own ) {
                    n = pio( d, phase, buf + x->done, n, us, atn, FALSE );
                } else {
                    /* PIO touches each byte itself, so scattered data goes through junk; what is
                     * left goes on the next pass, while the target stays in this phase. */
                    if( n > sizeof( junk ) ) n = sizeof( junk );
                    if( !in ) SRB_GET( junk, srb, x->done, n );
                    n = pio( d, phase, junk, n, us, atn, FALSE );
                    if( in && n ) SRB_PUT( srb, x->done, junk, n );
                }
#else
                n = pio( d, phase, buf + x->done, len - x->done, us, atn, FALSE );
#endif
                x->done += n;
                if( d->type[srb->TargetId][srb->Lun] == 3 ) d->dp_bytes[in ? 1 : 0][1] += n;
            }
            break;
        case PH_STATUS:
            pio( d, phase, &x->status, 1, us, atn, FALSE );
            break;
        case PH_MSG_IN:
            if( pio( d, phase, &msg, 1, us, 0, FALSE ) != 1 ) break;
            switch( msg ) {
            case 0x00:                  /* COMMAND COMPLETE: the target frees the bus next */
                SITE( W_END );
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
                SITE( W_END );
                wr( d, R_TCR, 0 );
                if( !wait( d, R_BUS, BUS_BSY, 0, 250000 ) ) {
                    hard_reset( d );
                    return( SRB_STATUS_TIMEOUT );
                }
                chip_reset( d );
                return( PARKED );
            case 0x01:                  /* extended: its length and bytes belong to it */
                if( pio( d, phase, junk, 1, us, 0, FALSE ) == 1 ) {
                    /* ATN goes up before the last byte's ACK, or the target takes it as accepted. */
                    for( n = junk[0]; n; --n ) {
                        if( pio( d, phase, &msg, 1, us, 0, n == 1 ) != 1 ) break;
                    }
                }
                /* fall through */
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
#ifdef T130_HOLD
    } else if( s == HELD ) {
        /* still connected: the nexus stays as it is */
#endif
    } else {
        x->srb = NULL;
    }
    return( s );
}

/* DaynaPORT+ doorbell READ (CDB[5] bit 4, bluescsi/firmware): when the target has no
 * frame it replies at once with an empty record marked armed (header byte 2 bit 7), then
 * raises our selection interrupt when a frame arrives. The READ is parked here meanwhile, so
 * no one polls and the bus stays free for other targets. */
#define BELL_TIMEOUT_US 2000000         /* complete a parked doorbell READ empty after this */

#ifdef T130_MEM
/* A drive that disconnects is mostly back within a few ms; after that the bus is left alone more. */
#define POLL_FIRST_US   1000
#define POLL_LAST_US    16000
#endif

static BOOLEAN bell_read( PSCSI_REQUEST_BLOCK srb )
{
    return( srb->Cdb[0] == 0x08 && (srb->Cdb[5] & 0x10) && (srb->SrbFlags & SRB_FLAGS_DATA_IN) );
}

static BOOLEAN bell_armed( NEXUS *x )
{
#ifdef T130_SPC_SG
    UCHAR b[3];

    if( x->status != 0x00 || x->done < 6 ) return( FALSE );
    SRB_GET( b, x->srb, 0, 3 );
#else
    PUCHAR b = (PUCHAR)x->srb->DataBuffer;
#endif

    return( x->status == 0x00 && x->done >= 6 && b[0] == 0 && b[1] == 0 && (b[2] & 0x80) );
}

static void bell_timer( PVOID ext );

/* SCSIPORT keeps one timer per adapter and ignores a request while one is pending: a sooner
 * call needs the pending one cancelled, which a time of 0 does. */
static void tick_soon( DEVEXT *d, ULONG us )
{
    ScsiPortNotification( RequestTimerCall, d, bell_timer, 0 );
    ScsiPortNotification( RequestTimerCall, d, bell_timer, us );
}

static void bell_tick( DEVEXT *d )
{
#ifdef T130_CUT
    if( d->cut ) {
        tick_soon( d, CUT_TICK_US );
        return;
    }
#endif
#ifdef T130_MEM
    d->tick = POLL_FIRST_US;
    tick_soon( d, d->tick );
#else
    ScsiPortNotification( RequestTimerCall, d, bell_timer, BELL_TIMEOUT_US );
#endif
}

static void note( DEVEXT *d, UCHAR c )
{
    d->log[d->log_at++ & 31] = c;
}

static UCHAR execute( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    NEXUS *x = &d->nexus[srb->TargetId][srb->Lun];
    UCHAR  s;
    ULONG  len = srb->DataTransferLength;

    if( x->srb ) return( SRB_STATUS_BUSY );
    ++d->n_cmds;
    CLS( srb );
    if( !select( d, srb->TargetId ) ) {
        chip_reset( d );
        return( SRB_STATUS_SELECTION_TIMEOUT );
    }
    x->srb = srb;
    x->done = x->saved = 0;
#ifdef T130_CUT
    x->end = srb->DataTransferLength;
    if( srb == d->cut ) {
        x->done = x->saved = d->cut_at;
        x->end = d->cut_to;
    }
    if( d->type[srb->TargetId][srb->Lun] == 3 ) d->net_seen = TRUE;
#endif
    x->status = 0xFF;
    x->overrun = FALSE;
    x->waiting = FALSE;
    x->bell = FALSE;
    s = run( d, x, ICR_ATN );
    if( (s == SRB_STATUS_SUCCESS || s == SRB_STATUS_DATA_OVERRUN) && bell_read( srb ) && bell_armed( x ) ) {
        x->bell = TRUE;
        x->len = len;
        ++d->n_parks;
        note( d, 'P' );
#ifdef T130_MEM
        d->waited = 0;
#endif
        x->status = s;                  /* what to complete it with if no frame comes */
        s = PARKED;
        bell_tick( d );
    }
    return( settle( d, x, s ) );
}

/* Send a disk READ that lost bytes again. After three times Windows gets the error. */
static UCHAR again( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, UCHAR s )
{
    NEXUS *x = &d->nexus[srb->TargetId][srb->Lun];

    while( s == SRB_STATUS_PARITY_ERROR ) {
        ++d->n_again;
        if( !x->tries ) break;
        --x->tries;
        s = execute( d, srb );
    }
    return( s );
}

static UCHAR execute_sure( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    d->nexus[srb->TargetId][srb->Lun].tries = 3;
    return( again( d, srb, execute( d, srb ) ) );
}

/* Complete a parked doorbell READ with the empty reply it already holds. */
static void bell_release( DEVEXT *d, NEXUS *x )
{
    PSCSI_REQUEST_BLOCK srb = x->srb;

    x->srb = NULL;
    x->waiting = x->bell = FALSE;
    --d->parked;
    complete( d, srb, x->status );
}

/* The doorbell rang (or the timer ran out): send each parked doorbell READ again. A frame is
 * waiting, so the target answers with it; if it raced and is empty again, it parks again. */
static void bell_ring( DEVEXT *d )
{
    ULONG t, l;
    NEXUS *x;
    PSCSI_REQUEST_BLOCK srb;
    UCHAR s;

    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        x = &d->nexus[t][l];
        if( !x->srb || !x->bell ) continue;
        srb = x->srb;
        srb->DataTransferLength = x->len;
        x->srb = NULL;
        x->waiting = x->bell = FALSE;
        --d->parked;
        s = execute( d, srb );
        if( s != PARKED ) {
            note( d, srb->DataTransferLength > 128 ? 'D' : 'e' );
            complete( d, srb, s );
        }
    }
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
    SITE( W_RESEL );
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
    CLS( x->srb );
    pio( d, PH_MSG_IN, &msg, 1, 250000, 0, FALSE );
    x->waiting = FALSE;
    --d->parked;
    x->done = x->saved;                 /* reconnection restores the pointers */
    srb = x->srb;
    s = again( d, srb, settle( d, x, run( d, x, 0 ) ) );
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

#ifdef T130_CUT
/* A piece may not disconnect, so cutting a drive that otherwise would keeps the bus through its
 * seeks. Only the target that also carries the network adapter is cut: it never disconnects. */
static BOOLEAN shares_net( DEVEXT *d, UCHAR id )
{
    int l;

#ifdef T130_CUT_ANY
    return( TRUE );
#endif
    for( l = 0; l < 8; ++l ) if( d->type[id][l] == 3 ) return( TRUE );
    return( FALSE );
}

/* A READ(10) or WRITE(10) longer than one piece, to a disk, while the network is in use. */
static BOOLEAN cut_wanted( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG blocks = (ULONG)srb->Cdb[7] << 8 | srb->Cdb[8];
    ULONG len = srb->DataTransferLength;
    BOOLEAN net;

    if( d->cut || (srb->Cdb[0] != 0x28 && srb->Cdb[0] != 0x2A) || len <= CUT_BYTES || !blocks
        || d->type[srb->TargetId][srb->Lun] != 0 || !shares_net( d, srb->TargetId ) || d->nexus[srb->TargetId][srb->Lun].srb ) return( FALSE );
    if( len % blocks || !(len / blocks) || CUT_BYTES % (len / blocks) ) return( FALSE );
#ifdef T130_CUT_ALWAYS
    d->net_seen = TRUE;
#endif
    net = d->net_seen;
    d->net_seen = FALSE;
    return( net );
}

static void cut_begin( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    int i;

    for( i = 0; i < 4; ++i ) d->cut_cdb[i] = srb->Cdb[2 + i];
    d->cut_cnt[0] = srb->Cdb[7];
    d->cut_cnt[1] = srb->Cdb[8];
    d->cut_bs = srb->DataTransferLength / ((ULONG)srb->Cdb[7] << 8 | srb->Cdb[8]);
    d->cut_lba = (ULONG)srb->Cdb[2] << 24 | (ULONG)srb->Cdb[3] << 16 | (ULONG)srb->Cdb[4] << 8 | srb->Cdb[5];
    d->cut_at = 0;
    d->cut = srb;
}

/* Send one piece. CUTTING while more are to come, else the whole request's status; the CDB is
 * put back each time, because SCSIPORT may send the request again. */
static UCHAR cut_step( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->cut;
    ULONG flags = srb->SrbFlags, n = srb->DataTransferLength - d->cut_at, lba, blocks;
    UCHAR s;
    int   i;

    if( n > CUT_BYTES ) n = CUT_BYTES;
    d->cut_to = d->cut_at + n;
    lba = d->cut_lba + d->cut_at / d->cut_bs;
    blocks = n / d->cut_bs;
    for( i = 0; i < 4; ++i ) srb->Cdb[2 + i] = (UCHAR)(lba >> (24 - 8 * i));
    srb->Cdb[7] = (UCHAR)(blocks >> 8);
    srb->Cdb[8] = (UCHAR)blocks;
    /* A disconnected piece would be finished by reconnect(), which completes whole requests. */
    srb->SrbFlags |= SRB_FLAGS_DISABLE_DISCONNECT;
    d->cut_passes = 0;
    s = execute_sure( d, srb );
    srb->SrbFlags = flags;
    for( i = 0; i < 4; ++i ) srb->Cdb[2 + i] = d->cut_cdb[i];
    srb->Cdb[7] = d->cut_cnt[0];
    srb->Cdb[8] = d->cut_cnt[1];
    d->cut_at = d->cut_to;
    if( s == SRB_STATUS_SUCCESS && d->cut_at < srb->DataTransferLength ) return( CUTTING );
    d->cut = NULL;
    return( s );
}

/* The next piece; at the end, the LU's request that waited for it. The caller owns the chip. */
static void cut_go( DEVEXT *d )
{
    PSCSI_REQUEST_BLOCK srb = d->cut;
    UCHAR s = cut_step( d );

    while( s != CUTTING ) {
        if( s != PARKED ) complete( d, srb, s );
        srb = d->cut_next;
        if( !srb ) return;
        d->cut_next = NULL;
        d->reopen = TRUE;
        d->open_path = srb->PathId;
        d->open_id = srb->TargetId;
        d->open_lun = srb->Lun;
        if( cut_wanted( d, srb ) ) {
            cut_begin( d, srb );
            s = cut_step( d );
        } else {
            s = execute_sure( d, srb );
            /* Disconnected: the LU stays closed until reconnect() ends the request, or the next
             * one would take over its nexus. */
            if( s == PARKED ) d->reopen = FALSE;
        }
    }
}

/* After cut_go(), once the chip is free: SCSIPORT may call start_io() from here. */
static void cut_reopen( DEVEXT *d )
{
    if( !d->reopen ) return;
    d->reopen = FALSE;
    ScsiPortNotification( NextLuRequest, d, d->open_path, d->open_id, d->open_lun );
}

/* Another command ran between two pieces: after a few, the disk has its turn. */
static void cut_pass( DEVEXT *d )
{
    if( d->cut && ++d->cut_passes >= CUT_PASSES ) {
        disarm( d );
        cut_go( d );
    }
}
#endif

#ifdef T130_HOLD
/* The held target has asked (the latch is set): close the gate, leave DMA mode and finish the
 * command where it stopped. Other requests may start again afterwards. */
static void resume_held( DEVEXT *d )
{
    NEXUS *x = d->held;
    PSCSI_REQUEST_BLOCK srb = x->srb;
    UCHAR s;

    d->held = NULL;
    wr( d, C400_CTL, 0 );
    wr( d, R_MODE, 0 );
    rd( d, R_RPI );
    s = again( d, srb, settle( d, x, run( d, x, 0 ) ) );
    if( s != PARKED && s != HELD ) complete( d, srb, s );
    arm( d );
    if( d->parked || CUT_PENDING( d ) ) bell_tick( d );
    ScsiPortNotification( NextRequest, d, NULL );
    ScsiPortNotification( NextLuRequest, d, srb->PathId, srb->TargetId, srb->Lun );
}
#endif

/* No doorbell in BELL_TIMEOUT_US: hand the empty reply back, so a lost interrupt costs one
 * READ every two seconds rather than a hang. */
static void bell_timer( PVOID ext )
{
    DEVEXT *d = ext;
    ULONG t, l;

    if( d->busy ) {
        bell_tick( d );
        return;
    }
#ifdef T130_HOLD
    /* One timer per adapter: while a command is held it watches the latch instead. */
    if( d->held ) {
        if( rd( d, R_BAS ) & BAS_IRQ ) {
            d->busy = TRUE;
            ++d->hc[4];
            resume_held( d );
            d->busy = FALSE;
        } else {
            tick_soon( d, HOLD_TICK_US );
        }
        return;
    }
#endif
#ifdef T130_CUT
    if( d->cut ) {
        d->busy = TRUE;
        disarm( d );
        cut_go( d );
        arm( d );
        d->busy = FALSE;
        if( d->cut || d->parked ) bell_tick( d );
        ScsiPortNotification( NextRequest, d, NULL );
        cut_reopen( d );
        return;
    }
#endif
#ifdef T130_MEM
    if( !d->parked ) return;
    d->waited += d->tick;
    if( !(rd( d, R_BAS ) & BAS_IRQ) && d->waited < BELL_TIMEOUT_US ) {
        if( d->tick < POLL_LAST_US ) d->tick *= 2;
        ScsiPortNotification( RequestTimerCall, d, bell_timer, d->tick );
        return;
    }
    if( reselection( d ) ) {
        d->busy = TRUE;
        disarm( d );
        ++d->n_resel;
        reconnect( d );
        arm( d );
        d->busy = FALSE;
        if( d->parked ) bell_tick( d );
        return;
    }
#endif
    d->busy = TRUE;
    ++d->n_timer;
    if( d->armed && (rd( d, R_BAS ) & BAS_IRQ) ) {
        /* Latched, but the edge never reached the PIC: answer it as the interrupt would. */
        ++d->n_latched;
        disarm( d );
        rd( d, R_RPI );
        bell_ring( d );
        arm( d );
        d->busy = FALSE;
        if( d->parked ) bell_tick( d );
        return;
    }
    /* The target cannot ring while any data line or BSY/SEL is held. */
    d->idle[0] = rd( d, R_DATA );
    d->idle[1] = rd( d, R_ICR );
    d->idle[2] = rd( d, R_MODE );
    d->idle[3] = rd( d, R_TCR );
    if( d->idle[0] || (rd( d, R_BUS ) & (BUS_BSY | BUS_SEL)) ) ++d->n_held;
    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        if( d->nexus[t][l].srb && d->nexus[t][l].bell ) {
            ++d->n_timeouts;
            note( d, 'T' );
            bell_release( d, &d->nexus[t][l] );
        }
    }
    arm( d );
    d->busy = FALSE;
#ifdef T130_MEM
    d->waited = 0;
    if( d->parked ) bell_tick( d );
#endif
}

/* Private CDB C7 57 ('W') LUN LL LL FF, sent through another LU's queue of the same target: WRITE(6)
 * of LL LL bytes to the DaynaPORT on LUN, with FF its byte 5 (80: several frames, each with a header). SCSIPORT gives an LU one request at a time, so a send to
 * an LU whose doorbell READ is parked would wait for the READ; this way it runs now and the READ
 * stays parked. A target reached without T130X rejects opcode C7, so the send fails safe. */
static UCHAR forward_write( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    UCHAR  lun = srb->Cdb[2] & 7, own = srb->Lun, cdb[6], s;
    NEXUS *x = &d->nexus[srb->TargetId][lun], keep;
    ULONG  flags = srb->SrbFlags;
    int    i;

    if( x->srb && !x->bell ) return( SRB_STATUS_BUSY );
    keep = *x;                          /* a parked doorbell READ is not on the bus */
    x->srb = NULL;
    for( i = 0; i < 6; ++i ) cdb[i] = srb->Cdb[i];
    srb->Cdb[0] = 0x0A;
    srb->Cdb[1] = srb->Cdb[2] = 0;
    srb->Lun = lun;
    srb->SrbFlags |= SRB_FLAGS_DISABLE_DISCONNECT;
    ++d->n_forwards;
    note( d, keep.srb ? 'f' : 'F' );     /* f: a doorbell READ stays parked */
    s = execute( d, srb );
    srb->Lun = own;
    srb->SrbFlags = flags;
    for( i = 0; i < 6; ++i ) srb->Cdb[i] = cdb[i];
    *x = keep;
    /* While sends stream the bus is rarely free, so the target's doorbell seldom gets a
     * chance and replies (TCP's ACKs) wait. We hold the target's attention anyway: ask
     * again now. An empty queue re-parks the READ. */
    if( keep.srb && keep.bell ) bell_ring( d );
    return( s );
}

/* Private CDB C7 54: the counters and the chip's state, to any target, never sent on the bus. */
static UCHAR stats( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG w[34];
    PUCHAR b = (PUCHAR)w;
    int i;

    if( !(srb->SrbFlags & SRB_FLAGS_DATA_IN) || srb->DataTransferLength < 48 ) return( SRB_STATUS_INVALID_REQUEST );
#ifdef T130_WAITS
    if( srb->Cdb[2] == 1 || srb->Cdb[2] == 2 ) {
        /* "T1XW", then ws[2][11] as calls, reads, stalls, longest wait in us. */
        ULONG n = 4 + sizeof( d->ws );
#if defined( T130_PROBE )
        ULONG m = sizeof( d->pm );
#elif defined( T130_HOLD )
        ULONG m = sizeof( d->hc );
#else
        ULONG m = 0;
#endif

        if( srb->DataTransferLength < n ) return( SRB_STATUS_INVALID_REQUEST );
        if( srb->DataTransferLength < n + m ) m = 0;
        w[0] = 0x57583154;
        SRB_PUT( srb, 0, w, 4 );
        SRB_PUT( srb, 4, d->ws, sizeof( d->ws ) );
#if defined( T130_PROBE )
        if( m ) SRB_PUT( srb, n, d->pm, m );
        if( srb->Cdb[2] == 2 ) memset( d->pm, 0, sizeof( d->pm ) );
#elif defined( T130_HOLD )
        if( m ) SRB_PUT( srb, n, d->hc, m );
        if( srb->Cdb[2] == 2 ) memset( d->hc, 0, sizeof( d->hc ) );
#endif
        if( srb->Cdb[2] == 2 ) memset( d->ws, 0, sizeof( d->ws ) );
        srb->DataTransferLength = n + m;
        srb->ScsiStatus = 0;
        return( SRB_STATUS_SUCCESS );
    }
#endif
    w[0] = d->irq;
    w[1] = d->n_isr;
    w[2] = d->n_ours;
    w[3] = d->n_rings;
    w[4] = d->n_parks;
    w[5] = d->n_timer;
    w[6] = d->n_timeouts;
    w[7] = d->n_gave_way;
    w[8] = d->n_resel;
    w[9] = d->parked;
    b[40] = rd( d, R_BAS );
    b[41] = rd( d, R_BUS );
    b[42] = rd( d, C400_CTL );
    b[43] = (UCHAR)d->armed;
    w[11] = 0x58303154;                 /* "T10X" */
    w[12] = d->n_forwards;
    w[13] = d->n_latched;
    b[56] = d->stray[0];
    b[57] = d->stray[1];
    b[58] = d->stray[2];
    b[59] = d->stray[3];
    for( i = 0; i < 32; ++i ) b[60 + i] = d->log[(d->log_at + i) & 31];
    for( i = 0; i < 4; ++i ) b[92 + i] = d->idle[i];
    w[24] = d->n_held;
    for( i = 0; i < 4; ++i ) w[25 + i] = d->dp_bytes[i >> 1][i & 1];
    w[29] = d->n_cmds;
    w[30] = d->n_blocks;
    w[31] = d->n_polls;
#ifdef T130_MEM
    w[32] = 0;
#else
    w[32] = d->wide | (ULONG)d->wide_tries << 8;
#endif
    w[33] = d->n_again;
    if( srb->DataTransferLength > sizeof( w ) ) srb->DataTransferLength = sizeof( w );
    SRB_PUT( srb, 0, w, srb->DataTransferLength );
    srb->ScsiStatus = 0;
    return( SRB_STATUS_SUCCESS );
}

#ifndef T130_MEM
static UCHAR wide_read( DEVEXT *d, PSCSI_REQUEST_BLOCK srb, PULONG to )
{
    PSCSI_REQUEST_BLOCK r = &d->wide_srb;
    PSCSI_REQUEST_BLOCK outer = d->own;
    int   i;
    UCHAR s;

    memset( r, 0, sizeof( *r ) );
    r->Length = sizeof( *r );
    r->Function = SRB_FUNCTION_EXECUTE_SCSI;
    r->PathId = srb->PathId;
    r->TargetId = srb->TargetId;
    r->Lun = srb->Lun;
    r->CdbLength = 10;
    for( i = 0; i < 6; ++i ) r->Cdb[i] = srb->Cdb[i];
    r->Cdb[8] = 1;
    r->DataBuffer = to;
    r->DataTransferLength = 512;
    r->SrbFlags = SRB_FLAGS_DATA_IN | SRB_FLAGS_DISABLE_DISCONNECT;
    r->TimeOutValue = 5;
    d->own = r;
    d->raw = TRUE;
    s = execute( d, r );
    d->raw = FALSE;
    d->own = outer;
    return( s );
}

/* After a disk READ(10) that worked, so that no unit attention is taken from Windows: read its
 * first sector again with 16-bit accesses and with 32-bit ones, and use those if it is the same.
 * A sector whose upper halves are all alike proves nothing: the next read is tried instead. */
static void wide_test( DEVEXT *d, PSCSI_REQUEST_BLOCK srb )
{
    ULONG blocks = (ULONG)srb->Cdb[7] << 8 | srb->Cdb[8];
    ULONG i, differ = 0;

    if( d->wide != WIDE_UNTESTED || srb->Cdb[0] != 0x28 || d->type[srb->TargetId][srb->Lun] != 0
        || !blocks || srb->DataTransferLength != blocks * 512 ) return;
    if( ++d->wide_tries > 32 ) {
        d->wide = WIDE_NO;
        return;
    }
    if( wide_read( d, srb, d->wide_a ) != SRB_STATUS_SUCCESS ) return;
    for( i = 1; i < 128; ++i ) if( (d->wide_a[i] ^ d->wide_a[0]) & 0xFFFF0000 ) ++differ;
    if( differ < 16 ) return;
    d->stuck = FALSE;
    d->wide = WIDE_TESTING;
    if( wide_read( d, srb, d->wide_b ) != SRB_STATUS_SUCCESS ) d->stuck = TRUE;
    for( i = 0; i < 128 && d->wide_a[i] == d->wide_b[i]; ++i ) ;
    d->wide = (i == 128 && !d->stuck) ? WIDE_YES : WIDE_NO;
}
#endif

static BOOLEAN start_io( PVOID ext, PSCSI_REQUEST_BLOCK srb )
{
    DEVEXT *d = ext;
    NEXUS *x = NULL;
    UCHAR s;

#ifdef T130_HOLD
    if( d->held ) {
        /* The bus is the held target's: SCSIPORT was not asked for this request. */
        srb->SrbStatus = SRB_STATUS_BUSY;
        ScsiPortNotification( RequestComplete, d, srb );
        return( TRUE );
    }
#endif
#ifdef T130_CUT
    /* The cut request's LU was left open for the network driver, which sends through it (C7 57).
     * One disk request may arrive that way too: it waits its turn. */
    if( d->cut && srb->Function == SRB_FUNCTION_EXECUTE_SCSI && srb->Cdb[0] != 0xC7
        && srb->TargetId == d->cut->TargetId && srb->Lun == d->cut->Lun ) {
        if( d->cut_next ) {
            srb->SrbStatus = SRB_STATUS_BUSY;
            ScsiPortNotification( RequestComplete, d, srb );
        } else {
            d->cut_next = srb;
        }
        ScsiPortNotification( NextRequest, d, NULL );
        return( TRUE );
    }
#endif
    d->busy = TRUE;
    disarm( d );
    switch( srb->Function ) {
    case SRB_FUNCTION_EXECUTE_SCSI:
        if( srb->PathId != 0 || srb->TargetId == OUR_ID || srb->TargetId > 7 || srb->Lun > 7 ) {
            s = SRB_STATUS_SELECTION_TIMEOUT;
        } else {
            /* Another request for an LU whose doorbell READ is parked, such as a send: the
             * READ goes back empty so the request can run now. */
            x = &d->nexus[srb->TargetId][srb->Lun];
            if( srb->Cdb[0] == 0xC7 && srb->Cdb[1] == 'T' ) {
                s = stats( d, srb );
                break;
            }
            if( srb->Cdb[0] == 0xC7 && srb->Cdb[1] == 'W' ) {
                s = forward_write( d, srb );
                break;
            }
            if( x->srb && x->bell ) {
                note( d, 'G' );
                ++d->n_gave_way;
                bell_release( d, x );
            }
#ifdef T130_CUT
            if( cut_wanted( d, srb ) ) {
                cut_begin( d, srb );
                s = cut_step( d );
                break;
            }
#endif
#ifdef T130_HOLD
            d->may_hold = TRUE;
            s = execute_sure( d, srb );
            d->may_hold = FALSE;
#else
            s = execute_sure( d, srb );
#endif
#ifndef T130_MEM
            if( s == SRB_STATUS_SUCCESS ) wide_test( d, srb );
#endif
        }
        break;
    case SRB_FUNCTION_RESET_BUS:
        hard_reset( d );
        s = SRB_STATUS_SUCCESS;
        break;
    case SRB_FUNCTION_ABORT_COMMAND:
        /* A parked doorbell READ is not on the bus: hand back its empty reply. A command parked
         * by a disconnect can only be reached through its target's reselection; SCSIPORT's
         * timeout then resets the bus. */
        s = SRB_STATUS_ABORT_FAILED;
        if( srb->TargetId < 8 && srb->Lun < 8 ) {
            x = &d->nexus[srb->TargetId][srb->Lun];
            if( x->srb && x->bell && x->srb == srb->NextSrb ) {
                bell_release( d, x );
                s = SRB_STATUS_SUCCESS;
            }
        }
        break;
    default:
        s = SRB_STATUS_INVALID_REQUEST;
        break;
    }
#ifdef T130_HOLD
    if( s == HELD ) {
        /* Gate open, latch armed: the interrupt resumes it. No NextRequest until then. */
        d->busy = FALSE;
        tick_soon( d, HOLD_TICK_US );
        return( TRUE );
    }
#endif
#ifdef T130_CUT
    if( s == CUTTING ) {
        arm( d );
        d->busy = FALSE;
        bell_tick( d );
        ScsiPortNotification( NextRequest, d, NULL );
        ScsiPortNotification( NextLuRequest, d, srb->PathId, srb->TargetId, srb->Lun );
        return( TRUE );
    }
#endif
    if( s != PARKED ) complete( d, srb, s );
#ifdef T130_CUT
    cut_pass( d );
#endif
    arm( d );
    d->busy = FALSE;
#ifdef T130_MEM
    if( d->parked || CUT_PENDING( d ) ) bell_tick( d );
#else
    if( CUT_PENDING( d ) ) bell_tick( d );
#endif
    /* The next request for this LU may come now unless a disconnected command holds it; a
     * parked doorbell READ gives way to it. */
    ScsiPortNotification( NextRequest, d, NULL );
    if( x && (!x->srb || x->bell) ) {
        /* NextLuRequest alone leaves requests for other LUs waiting until something
         * completes: a forwarded send would wait for the parked READ. */
        ScsiPortNotification( NextLuRequest, d, srb->PathId, srb->TargetId, srb->Lun );
    }
#ifdef T130_CUT
    cut_reopen( d );
#endif
    return( TRUE );
}

#ifndef T130_MEM
static BOOLEAN interrupt( PVOID ext )
{
    DEVEXT *d = ext;

    /* No 53C80 interrupt pending: not ours. While StartIo runs the chip is its alone; a
     * reselection then is answered when StartIo re-arms. */
    ++d->n_isr;
    if( d->busy ) return( FALSE );
    if( !(rd( d, R_BAS ) & BAS_IRQ) ) {
        d->stray[0] = rd( d, R_BAS );
        d->stray[1] = rd( d, R_BUS );
        d->stray[2] = rd( d, C400_CTL );
        d->stray[3] = (UCHAR)d->armed;
        return( FALSE );
    }
    d->busy = TRUE;
    ++d->n_ours;
#ifdef T130_HOLD
    if( d->held ) {
        ++d->hc[3];
        resume_held( d );
        d->busy = FALSE;
        return( TRUE );
    }
#endif
    disarm( d );
    if( d->parked && reselection( d ) ) {
        ++d->n_resel;
        reconnect( d );
    } else {
        ++d->n_rings;
        note( d, 'R' );
        /* A selection that is no longer on the bus: the target's doorbell, SEL with our ID
         * held for microseconds. It cannot be told from a spurious interrupt, and a spurious
         * ring costs one READ. */
        rd( d, R_RPI );
        bell_ring( d );
    }
    arm( d );
    d->busy = FALSE;
    return( TRUE );
}
#endif

static BOOLEAN reset_bus( PVOID ext, ULONG path )
{
    DEVEXT *d = ext;
    ULONG t, l;
#ifdef T130_HOLD
    BOOLEAN owed = d->held != NULL;     /* no request is asked for while the bus is held */
#endif

    bus_reset( d );
    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) {
        d->nexus[t][l].srb = NULL;
        d->nexus[t][l].waiting = d->nexus[t][l].bell = FALSE;
    }
    d->parked = 0;
#ifdef T130_HOLD
    d->held = NULL;
#endif
#ifdef T130_CUT
    d->cut = d->cut_next = NULL;
    d->reopen = FALSE;
#endif
    ScsiPortCompleteRequest( d, (UCHAR)path, SP_UNTAGGED, SP_UNTAGGED, SRB_STATUS_BUS_RESET );
#ifdef T130_HOLD
    if( owed ) ScsiPortNotification( NextRequest, d, NULL );
#endif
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

#ifdef T130_MEM
/* The addresses the jumpers of these cards can give; N53CASPI.SYS looks at the same ones. */
static const ULONG places[] = { 0xD8000, 0xC8000, 0xCC000, 0xD0000, 0xD4000, 0xDC000, 0xE0000, 0xE4000 };

/* Reads come first, and what is written is put back: another card's memory may be here. */
static BOOLEAN card_at( DEVEXT *d, PPORT_CONFIGURATION_INFORMATION ci, ULONG where )
{
    SCSI_PHYSICAL_ADDRESS a;
    UCHAR mode, data;
    BOOLEAN ok;

    a.HighPart = 0;
    a.LowPart = where;
    d->base = (ULONG)ScsiPortGetDeviceBase( d, ci->AdapterInterfaceType, ci->SystemIoBusNumber, a, CARD_SIZE, FALSE );
    if( d->base == 0 ) return( FALSE );
    if( !(rd( d, C400_CTL ) & CSR_53C80_REG) || rd( d, R_ICR ) != 0 ) return( FALSE );
    mode = rd( d, R_MODE );             /* the Rancho's BIOS leaves parity checking on (20h) */
    if( mode & (MODE_ARB | MODE_DMA) ) return( FALSE );
    wr( d, R_MODE, (UCHAR)(mode ^ MODE_EOP_INT) );
    ok = rd( d, R_MODE ) == (UCHAR)(mode ^ MODE_EOP_INT);
    wr( d, R_MODE, mode );
    if( !ok || rd( d, R_MODE ) != mode ) return( FALSE );
    /* The data register reads the bus, not what was written: that tells the chip from RAM. */
    data = rd( d, R_DATA );
    wr( d, R_DATA, (UCHAR)(data ^ 0x5A) );
    ok = rd( d, R_DATA ) == data;
    wr( d, R_DATA, data );
    return( ok );
}
#else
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
#endif

static ULONG find_adapter( PVOID ext, PVOID context, PVOID bus, PCHAR args,
                           PPORT_CONFIGURATION_INFORMATION ci, PBOOLEAN again )
{
    DEVEXT *d = ext;
    ULONG   t, l;
#ifdef T130_MEM
    ULONG   where;

    *again = FALSE;
    if( !ci->NumberOfAccessRanges || ci->AccessRanges == NULL ) return( SP_RETURN_ERROR );
    /* SCSIPORT passes a memory range on only if it is marked as RAM, and one from an install file
     * or from Device Manager is not: the address is then 0 and the card has to be looked for. */
    where = (*ci->AccessRanges)[0].RangeStart.LowPart;
    if( where ) {
        if( !card_at( d, ci, where ) ) return( SP_RETURN_NOT_FOUND );
    } else {
        for( t = 0; t < sizeof( places ) / sizeof( places[0] ) && !card_at( d, ci, places[t] ); ++t ) ;
        if( t == sizeof( places ) / sizeof( places[0] ) ) return( SP_RETURN_NOT_FOUND );
        where = places[t];
    }
    d->tick = POLL_FIRST_US;
#else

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
#endif
    chip_reset( d );

    for( t = 0; t < 8; ++t ) for( l = 0; l < 8; ++l ) d->type[t][l] = TYPE_UNKNOWN;

#ifdef T130_MEM
    (*ci->AccessRanges)[0].RangeStart.LowPart = where;
    (*ci->AccessRanges)[0].RangeStart.HighPart = 0;
    (*ci->AccessRanges)[0].RangeLength = CARD_SIZE;
    (*ci->AccessRanges)[0].RangeInMemory = TRUE;
#else
    (*ci->AccessRanges)[0].RangeStart.LowPart = d->base;
    (*ci->AccessRanges)[0].RangeStart.HighPart = 0;
    (*ci->AccessRanges)[0].RangeLength = 16;
    (*ci->AccessRanges)[0].RangeInMemory = FALSE;
#endif
    ci->NumberOfBuses = 1;
    ci->InitiatorBusId[0] = OUR_ID;
    /* Nothing else gets the bus during a request, and the card moves about 0.45 MB/s: 64 KB keeps
     * the network waiting 144 ms. */
    ci->MaximumTransferLength = T130_MAX_KB * 1024UL;
#ifdef T130_SPC_SG
    ci->NumberOfPhysicalBreaks = 17;    /* 64 KB that starts part-way into a page */
#else
    ci->NumberOfPhysicalBreaks = 16;
#endif
#ifdef T130_MEM
    ci->BusInterruptLevel = 0;
#else
    if( ci->BusInterruptLevel == 0 ) ci->BusInterruptLevel = DEFAULT_IRQ;
#endif
    ci->BusInterruptVector = ci->BusInterruptLevel;
    d->irq = ci->BusInterruptLevel;
    ci->InterruptMode = Latched;
    ci->DmaChannel = 0xFFFFFFFF;
#ifdef T130_SPC_SG
    /* Both are needed, or SCSIPORT sends disk reads one 4 KB page at a time (DDK FAQ1004 2.5):
     * scattered requests are accepted because all SRB data moves through SCSIPORT's calls. */
    ci->ScatterGather = TRUE;
    ci->BufferAccessScsiPortControlled = TRUE;
#else
    ci->ScatterGather = FALSE;
    ci->BufferAccessScsiPortControlled = FALSE;
#endif
    ci->Master = FALSE;
    ci->MapBuffers = TRUE;
    ci->NeedPhysicalAddresses = FALSE;
    ci->TaggedQueuing = FALSE;
    ci->AutoRequestSense = TRUE;
    ci->MultipleRequestPerLu = TRUE;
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
#ifndef T130_MEM
    h.HwInterrupt = interrupt;
#endif
    h.HwFindAdapter = find_adapter;
    h.HwResetBus = reset_bus;
    h.DeviceExtensionSize = sizeof( DEVEXT );
    h.NumberOfAccessRanges = 1;
    h.MapBuffers = TRUE;
    h.NeedPhysicalAddresses = FALSE;
    h.TaggedQueuing = FALSE;
    h.AutoRequestSense = TRUE;
    h.MultipleRequestPerLu = TRUE;
    return( ScsiPortInitialize( driver, path, &h, NULL ) );
}
