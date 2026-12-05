/* HOLDTST: can a held DaynaPORT READ wake the host by IRQ 3? (#50, #61)
 * The firmware holds a READ flagged with CDB[5] bit 4 with REQ off until a frame arrives,
 * ATN is raised, or CDB[2] x 100 ms pass. The host leaves the 53C80 in DMA mode with TCR
 * set to COMMAND: the target's first REQ in DATA IN is then a phase mismatch, which is the
 * 53C80's interrupt, passed to IRQ 3 by 53C400 control bit 4. The CPU only spins on memory
 * while waiting, so an IRQ that arrives was raised by the chip, not by a port read.
 * Runs in a DOS box on Windows 95 with nothing else using the T130B (DaynaPORT adapter
 * disabled). Writes C:\HOLDTST.TXT.
 *
 *   HOLDTST target lun [base]       base hex (default 340) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <conio.h>

#define OUR_ID      7
#define C400_CTL    0
#define C400_BLK    1
#define C400_BUF    4
#define R_DATA      8
#define R_ICR       9
#define R_MODE      10
#define R_TCR       11
#define R_BUS       12
#define R_BAS       13
#define R_RPI       15

#define ICR_AIP     0x40
#define ICR_LA      0x20
#define ICR_ACK     0x10
#define ICR_BSY     0x08
#define ICR_SEL     0x04
#define ICR_ATN     0x02
#define ICR_DATA    0x01
#define MODE_ARB    0x01
#define MODE_DMA    0x02
#define MODE_MBSY   0x04

#define BUS_BSY     0x40
#define BUS_REQ     0x20
#define BUS_SEL     0x02
#define BUS_IO      0x04
#define BUS_PHASE   0x1C
#define PH_DATA_IN  0x04
#define PH_COMMAND  0x08
#define PH_STATUS   0x0C
#define PH_MSG_OUT  0x18
#define PH_MSG_IN   0x1C

#define LONG_WAIT   400000UL

static unsigned base = 0x340;
static FILE     *out;
static volatile unsigned hits;
static volatile unsigned char isr_bas, isr_bus, isr_csr;
static volatile int block_mode;
static void (__interrupt __far *old_vec)( void );
static volatile unsigned long __far *ticks = (unsigned long __far *)MK_FP( 0x40, 0x6C );

static unsigned char rd( int r ) { return( (unsigned char)inp( base + r ) ); }
static void wr( int r, unsigned char v ) { outp( base + r, v ); }

static void __interrupt __far isr( void )
{
    hits++;
    if( block_mode ) {
        /* 53C80 registers are not reachable during a block transfer: 53C400 only. */
        isr_csr = inp( base + C400_CTL );
        outp( base + C400_CTL, 0x40 );  /* keep the direction, drop the interrupt enables */
    } else {
        isr_bas = inp( base + R_BAS );
        isr_bus = inp( base + R_BUS );
        outp( base + R_MODE, 0 );       /* leave DMA mode: no further mismatch interrupts */
        outp( base + R_BUS, 0 );        /* select enable off: SEL still up must not re-interrupt */
        outp( base + C400_CTL, 0 );
        inp( base + R_RPI );
    }
    outp( 0x20, 0x20 );
}

static int wait( int r, unsigned char mask, unsigned char want, unsigned long n )
{
    while( n-- )
        if( ( rd( r ) & mask ) == want )
            return( 1 );
    return( 0 );
}

static void chip_reset( void )
{
    wr( C400_CTL, 0x80 );
    wr( C400_CTL, 0 );
    wr( R_MODE, 0 );
    wr( R_ICR, 0 );
    wr( R_TCR, 0 );
    wr( R_BUS, 0 );
    rd( R_RPI );
}

static int sel( unsigned char target )
{
    unsigned i;

    if( !wait( R_BUS, BUS_BSY | BUS_SEL, 0, LONG_WAIT ) )
        return( 0 );
    wr( R_DATA, 1 << OUR_ID );
    wr( R_MODE, MODE_ARB );
    if( !wait( R_ICR, ICR_AIP, ICR_AIP, 1000 ) ) {
        wr( R_MODE, 0 );
        return( 0 );
    }
    for( i = 0; i < 4; i++ ) rd( R_BUS );
    if( rd( R_ICR ) & ICR_LA ) {
        wr( R_MODE, 0 );
        return( 0 );
    }
    wr( R_ICR, ICR_SEL );
    wr( R_DATA, (unsigned char)( ( 1 << OUR_ID ) | ( 1 << target ) ) );
    wr( R_ICR, ICR_DATA | ICR_ATN | ICR_BSY | ICR_SEL );
    wr( R_MODE, 0 );
    wr( R_ICR, ICR_DATA | ICR_ATN | ICR_SEL );
    if( !wait( R_BUS, BUS_BSY, BUS_BSY, LONG_WAIT ) ) {
        wr( R_ICR, 0 );
        return( 0 );
    }
    wr( R_ICR, ICR_ATN );
    return( 1 );
}

static int xfer( unsigned char phase, unsigned char *b, unsigned char icr )
{
    wr( R_TCR, (unsigned char)( phase >> 2 ) );
    if( !wait( R_BUS, BUS_REQ, BUS_REQ, LONG_WAIT ) )
        return( 0 );
    if( ( rd( R_BUS ) & BUS_PHASE ) != phase )
        return( 0 );
    if( phase & BUS_IO ) {
        *b = rd( R_DATA );
        wr( R_ICR, (unsigned char)( icr | ICR_ACK ) );
    } else {
        wr( R_DATA, *b );
        wr( R_ICR, (unsigned char)( icr | ICR_DATA ) );
        wr( R_ICR, (unsigned char)( icr | ICR_DATA | ICR_ACK ) );
    }
    if( !wait( R_BUS, BUS_REQ, 0, LONG_WAIT ) )
        return( 0 );
    wr( R_ICR, icr );
    return( 1 );
}

/* hold: 0 = plain READ, else CDB[2]; atn_ticks: raise ATN after this many 55 ms ticks (0 = never). */
/* arm: 0 = no interrupt wait, 1 = DMA mode only, 2 = DMA mode + start DMA initiator receive,
 * 3 = 53C400 one-block read with the SCSI buffer interrupt (CSR 0x20) */
static int command( unsigned char target, unsigned char lun, unsigned char op, unsigned char c5,
                    unsigned char hold, unsigned atn_ticks, int arm, const char *name )
{
    unsigned char cdb[6], b, msg, hdr[6], status = 0xFF;
    unsigned      ci = 0, steps = 0, got = 0;
    unsigned char atn = ICR_ATN;
    unsigned long t0 = 0, t1 = 0, t2;
    unsigned      h0;
    int           waited = 0, atn_sent = 0;
    unsigned char last = 0xFF, basreq = 0;
    unsigned long treq = 0xFFFFFFFFUL;

    memset( cdb, 0, sizeof( cdb ) );
    memset( hdr, 0, sizeof( hdr ) );
    cdb[0] = op;
    cdb[1] = (unsigned char)( lun << 5 );
    if( op == 0x08 ) {
        cdb[2] = hold;
        cdb[3] = 0x10;                  /* 4096 bytes */
    }
    cdb[5] = c5;
    fprintf( out, "%s: CDB %02X %02X %02X %02X %02X %02X\n", name,
             cdb[0], cdb[1], cdb[2], cdb[3], cdb[4], cdb[5] );
    chip_reset();
    if( !sel( target ) ) {
        fprintf( out, "  selection failed\n" );
        chip_reset();
        return( -1 );
    }
    while( steps++ < 8000 ) {
        unsigned char phase;

        if( ci == 6 && !waited && arm == 3 ) {
            unsigned short w[64];
            unsigned       i;
            unsigned char  csr;

            waited = 1;
            h0 = hits;
            wr( R_TCR, PH_DATA_IN >> 2 );
            wr( R_ICR, 0 );
            wr( C400_CTL, 0x40 );
            rd( R_RPI );
            wr( R_MODE, MODE_DMA | 0x08 );      /* DMA, EOP interrupt */
            wr( R_RPI, 1 );                     /* start DMA initiator receive */
            wr( C400_BLK, 1 );
            block_mode = 1;
            wr( C400_CTL, 0x40 | 0x20 | 0x10 ); /* SCSI buffer and 53C80 interrupts to IRQ 3 */
            t0 = *ticks;
            while( hits == h0 ) {
                t2 = *ticks;
                if( atn_ticks && !atn_sent && t2 - t0 >= atn_ticks ) {
                    atn_sent = 1;
                    t1 = t2;
                    break;
                }
                if( t2 - t0 > 60 )
                    break;
            }
            t2 = *ticks;
            csr = rd( C400_CTL );
            if( hits != h0 )
                fprintf( out, "  IRQ 3 after %lu ticks (%lu ms): CSR %02X in handler, %02X now\n",
                         t2 - t0, ( t2 - t0 ) * 55, isr_csr, csr );
            else
                fprintf( out, "  NO IRQ 3 after %lu ticks: CSR %02X\n", t2 - t0, csr );
            if( !( csr & 0x04 ) ) {             /* a block is ready: take it */
                for( i = 0; i < 64; i++ )
                    w[i] = inpw( base + C400_BUF );
                memcpy( hdr, w, 6 );
                got = 128;
                fprintf( out, "  block read: header %02X %02X %02X %02X %02X %02X\n",
                         hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5] );
            }
            for( i = 0; i < 20000 && !( rd( C400_CTL ) & 0x80 ); i++ )
                ;
            if( !( rd( C400_CTL ) & 0x80 ) ) {
                wr( C400_CTL, 0x80 );           /* block transfer still running: stop it */
                wr( C400_CTL, 0 );
                fprintf( out, "  block transfer stopped by reset\n" );
            }
            wr( C400_CTL, 0 );
            block_mode = 0;
            wr( R_MODE, 0 );
            rd( R_RPI );
            if( atn_sent ) {
                unsigned long ta = *ticks, tb;
                wr( R_ICR, ICR_ATN );
                while( !( rd( R_BUS ) & BUS_REQ ) && *ticks - ta < 60 )
                    ;
                tb = *ticks;
                fprintf( out, "  ATN at tick %lu: REQ after %lu ticks, bus %02X\n",
                         t1 - t0, tb - ta, rd( R_BUS ) );
                wr( R_ICR, 0 );
            }
        }
        if( ci == 6 && !waited && arm && arm < 3 ) {
            /* CDB sent: arm the phase-mismatch interrupt and wait on memory only. */
            waited = 1;
            h0 = hits;
            wr( C400_CTL, 0 );          /* gate closed: T130X owns IRQ 3; read the 53C80 latch instead */
            rd( R_RPI );
            wr( R_TCR, PH_COMMAND >> 2 );
            wr( R_MODE, MODE_DMA | MODE_MBSY );
            if( arm == 2 )
                wr( R_RPI, 0 );         /* write to register 7: start DMA initiator receive */
            t0 = *ticks;
            while( hits == h0 ) {
                t2 = *ticks;
                if( rd( R_BAS ) & 0x10 ) {
                    fprintf( out, "  53C80 IRQ latched at tick %lu, BAS %02X bus %02X\n",
                             t2 - t0, rd( R_BAS ), rd( R_BUS ) );
                    break;
                }
                if( treq == 0xFFFFFFFFUL && ( rd( R_BUS ) & BUS_REQ ) ) {
                    treq = t2 - t0;
                    basreq = rd( R_BAS );
                }
                if( atn_ticks && !atn_sent && t2 - t0 >= atn_ticks ) {
                    wr( R_ICR, ICR_ATN );
                    atn_sent = 1;
                    t1 = t2;
                }
                if( t2 - t0 > 60 )      /* 3.3 s: no interrupt */
                    break;
            }
            t2 = *ticks;
            {
                unsigned char csr0 = rd( C400_CTL ), bas = rd( R_BAS );
                fprintf( out, "  CSR %02X; REQ first seen at tick %ld, BAS then %02X\n", csr0, (long)treq, basreq );
                wr( R_MODE, 0 );
                wr( C400_CTL, 0 );
                fprintf( out, "  before disarm: BAS %02X bus %02X\n", bas, rd( R_BUS ) );
            }
            rd( R_RPI );
            if( hits == h0 )
                fprintf( out, "  NO IRQ 3 after %lu ticks: bus %02X BAS %02X\n",
                         t2 - t0, rd( R_BUS ), rd( R_BAS ) );
            else
                fprintf( out, "  IRQ 3 after %lu ticks (%lu ms)%s: BAS %02X bus %02X in handler\n",
                         t2 - t0, ( t2 - t0 ) * 55, atn_sent ? "" : ", no ATN", isr_bas, isr_bus );
            if( atn_sent )
                fprintf( out, "  ATN raised at tick %lu; IRQ %lu ticks later\n", t1 - t0, t2 - t1 );
            wr( R_ICR, 0 );             /* drop ATN: it was only the signal to end the hold */
        }
        if( !wait( R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, LONG_WAIT ) ) {
            if( !( rd( R_BUS ) & BUS_BSY ) )
                break;
            fprintf( out, "  stuck: bus %02X\n", rd( R_BUS ) );
            chip_reset();
            return( -1 );
        }
        phase = rd( R_BUS ) & BUS_PHASE;
        if( phase != last ) {
            fprintf( out, "  phase %02X after %u bytes\n", phase, got );
            last = phase;
        }
        switch( phase ) {
        case PH_MSG_OUT:
            b = ( ci == 0 ) ? (unsigned char)( 0x80 | lun ) : 0x08;    /* IDENTIFY, or NOP */
            xfer( phase, &b, 0 );
            if( ci )
                fprintf( out, "  target took MESSAGE OUT: sent NOP\n" );
            atn = 0;
            break;
        case PH_COMMAND:
            if( ci < 6 && xfer( phase, &cdb[ci], atn ) )
                ci++;
            break;
        case PH_DATA_IN:
            if( xfer( phase, &b, 0 ) ) {
                if( got < 6 )
                    hdr[got] = b;
                got++;
            } else
                fprintf( out, "  data in xfer failed at %u: bus %02X BAS %02X\n", got, rd( R_BUS ), rd( R_BAS ) );
            break;
        case PH_STATUS:
            if( !xfer( phase, &status, 0 ) )
                fprintf( out, "  status xfer failed: bus %02X BAS %02X\n", rd( R_BUS ), rd( R_BAS ) );
            break;
        case PH_MSG_IN:
            if( !xfer( phase, &msg, 0 ) )
                break;
            if( msg == 0x00 ) {
                wr( R_TCR, 0 );
                wait( R_BUS, BUS_BSY, 0, LONG_WAIT );
                fprintf( out, "  status %02X, %u data bytes, header %02X %02X %02X %02X %02X %02X\n",
                         status, got, hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5] );
                return( status );
            }
            fprintf( out, "  message in %02X\n", msg );
            break;
        default:
            fprintf( out, "  unexpected phase %02X\n", phase );
            chip_reset();
            return( -1 );
        }
    }
    fprintf( out, "  bus %02X BAS %02X; ended without COMMAND COMPLETE: status %02X, %u bytes\n", rd( R_BUS ), rd( R_BAS ), status, got );
    return( status );
}

/* Wait for the BlueSCSI's doorbell: SEL with our ID and BSY released raises the 53C80
   selection interrupt. The CPU spins on memory only. */
static void doorbell_wait( unsigned max_ticks )
{
    unsigned      h0 = hits;
    unsigned long t0, t2;

    unsigned char bas = 0, bus = 0;

    chip_reset();
    rd( R_RPI );
    wr( R_BUS, 1 << OUR_ID );           /* select enable: our ID; gate closed, T130X owns IRQ 3 */
    t0 = *ticks;
    while( hits == h0 && *ticks - t0 < max_ticks ) {
        bas = rd( R_BAS );
        if( bas & 0x10 ) {
            bus = rd( R_BUS );
            break;
        }
    }
    if( bas & 0x10 ) {
        t2 = *ticks;
        fprintf( out, "  DOORBELL latched by the 53C80 at tick %lu (%lu ms): BAS %02X bus %02X, data %02X\n",
                 t2 - t0, ( t2 - t0 ) * 55, bas, bus, rd( R_DATA ) );
        wait( R_BUS, BUS_SEL, 0, LONG_WAIT );
        fprintf( out, "  after SEL dropped: bus %02X\n", rd( R_BUS ) );
    }
    t2 = *ticks;
    if( hits != h0 )
        fprintf( out, "  DOORBELL: IRQ 3 after %lu ticks (%lu ms), BAS %02X bus %02X in handler; bus now %02X\n",
                 t2 - t0, ( t2 - t0 ) * 55, isr_bas, isr_bus, rd( R_BUS ) );
    else
        fprintf( out, "  no doorbell in %lu ticks: bus %02X BAS %02X\n", t2 - t0, rd( R_BUS ), rd( R_BAS ) );
    wr( R_BUS, 0 );
    wr( C400_CTL, 0 );
    rd( R_RPI );
}

int main( int argc, char **argv )
{
    unsigned char mask, target, lun;
    int           i;
    unsigned long t;

    if( argc < 3 ) {
        printf( "HOLDTST target lun [base]\n" );
        return( 1 );
    }
    target = (unsigned char)atoi( argv[1] );
    lun = (unsigned char)atoi( argv[2] );
    if( argc > 3 )
        base = (unsigned)strtoul( argv[3], NULL, 16 );
    out = fopen( "C:\\HOLDTST.TXT", "w" );
    if( out == NULL )
        out = stdout;
    fprintf( out, "HOLDTST base %03X, target %u lun %u, IRQ 3\n", base, target, lun );

    old_vec = _dos_getvect( 0x0B );
    _dos_setvect( 0x0B, isr );
    mask = inp( 0x21 );
    outp( 0x21, mask & ~0x08 );

    command( target, lun, 0x0E, 0x80, 0, 0, 0, "enable receiver (empties the queue)" );
    for( i = 0; i < 5; i++ ) {
        command( target, lun, 0x08, 0xF0, 0x08 | OUR_ID, 0, 0, "doorbell READ (arms when empty), host ID in CDB[2]" );
        doorbell_wait( 180 );
    }
    command( target, lun, 0x08, 0xE0, 0, 0, 0, "plain block READ (after)" );
    outp( 0x21, mask );
    _dos_setvect( 0x0B, old_vec );
    chip_reset();
    fprintf( out, "IRQ 3 handler ran %u time(s) in all\n", hits );
    if( out != stdout ) {
        fclose( out );
        printf( "written C:\\HOLDTST.TXT\n" );
    }
    return( 0 );
}
