/* RESELTST: one READ(6) through the T130B with disconnect allowed, by hand (#61, stage 2).
 * Shows whether the target disconnects, whether its reselection raises IRQ 3, and that the
 * data after reconnection matches a READ without disconnect. Runs in a DOS box on Windows 95,
 * like PRBIRQ; only while no other SCSI command is in flight. Reads only.
 *
 *   RESELTST target lun [lba] [base]       lba decimal (default 0), base hex (default 340)
 *
 * Writes C:\RESELTST.TXT. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <conio.h>

#define OUR_ID      7
#define C400_CTL    0
#define R_DATA      8
#define R_ICR       9
#define R_MODE      10
#define R_TCR       11
#define R_BUS       12      /* r: bus status, w: select enable */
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

#define LONG_WAIT   400000UL    /* reads: about 2 s on the 5160 */

static unsigned base = 0x340;
static FILE     *out;
static volatile unsigned hits;
static volatile unsigned char isr_bas, isr_bus, isr_data;
static void (__interrupt __far *old_vec)( void );

static unsigned char rd( int r ) { return( (unsigned char)inp( base + r ) ); }
static void wr( int r, unsigned char v ) { outp( base + r, v ); }

static void __interrupt __far isr( void )
{
    hits++;
    isr_bas = inp( base + R_BAS );
    isr_bus = inp( base + R_BUS );
    isr_data = inp( base + R_DATA );
    inp( base + R_RPI );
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

/* One byte by REQ/ACK in the current phase; `icr` is held around the ACK (ATN or not). */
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

/* Wait for the target to come back; answer its reselection. Returns 1 when reconnected. */
static int reselected( unsigned char target )
{
    unsigned long n;
    unsigned char bus = 0, data;
    unsigned      h0 = hits;

    rd( R_RPI );
    wr( C400_CTL, 0x10 );               /* pass the 53C80 interrupt to IRQ 3 */
    wr( R_BUS, 1 << OUR_ID );           /* select enable: our ID */
    for( n = 0; n < LONG_WAIT * 4; n++ ) {
        bus = rd( R_BUS );
        if( ( bus & ( BUS_SEL | BUS_IO | BUS_BSY ) ) == ( BUS_SEL | BUS_IO ) )
            break;
    }
    if( n == LONG_WAIT * 4 ) {
        fprintf( out, "  no reselection (bus %02X)\n", bus );
        wr( R_BUS, 0 );
        wr( C400_CTL, 0 );
        return( 0 );
    }
    data = rd( R_DATA );
    for( n = 0; n < 20000 && hits == h0; n++ )
        rd( R_BAS );
    fprintf( out, "  reselection after %lu reads: bus %02X data %02X (want %02X); IRQ 3 %s",
             n, bus, data, ( 1 << OUR_ID ) | ( 1 << target ), hits != h0 ? "fired" : "did NOT fire" );
    if( hits != h0 )
        fprintf( out, " (BAS %02X bus %02X data %02X in handler)", isr_bas, isr_bus, isr_data );
    fprintf( out, "\n" );
    wr( R_BUS, 0 );
    wr( C400_CTL, 0 );
    wr( R_ICR, ICR_BSY );               /* answer: BSY until the target drops SEL */
    if( !wait( R_BUS, BUS_SEL, 0, LONG_WAIT ) ) {
        fprintf( out, "  target kept SEL\n" );
        wr( R_ICR, 0 );
        return( 0 );
    }
    wr( R_ICR, 0 );
    rd( R_RPI );
    return( 1 );
}

static int command( unsigned char target, unsigned char lun, unsigned long lba, int disc,
                    unsigned char *buf, unsigned *got )
{
    unsigned char cdb[6], b, msg, status = 0xFF;
    unsigned      ci = 0, steps = 0;
    unsigned char atn = ICR_ATN;

    cdb[0] = 0x08;
    cdb[1] = (unsigned char)( ( lun << 5 ) | ( ( lba >> 16 ) & 0x1F ) );
    cdb[2] = (unsigned char)( lba >> 8 );
    cdb[3] = (unsigned char)lba;
    cdb[4] = 1;
    cdb[5] = 0;
    *got = 0;
    fprintf( out, "READ(6) target %u lun %u lba %lu, IDENTIFY %02X (%s)\n", target, lun, lba,
             ( disc ? 0xC0 : 0x80 ) | lun, disc ? "disconnect allowed" : "no disconnect" );
    chip_reset();
    if( !sel( target ) ) {
        fprintf( out, "  selection failed\n" );
        chip_reset();
        return( -1 );
    }
    while( steps++ < 2000 ) {
        unsigned char phase;

        if( !wait( R_BUS, BUS_REQ | BUS_BSY, BUS_REQ | BUS_BSY, LONG_WAIT ) ) {
            if( !( rd( R_BUS ) & BUS_BSY ) )
                break;
            fprintf( out, "  stuck: bus %02X\n", rd( R_BUS ) );
            chip_reset();
            return( -1 );
        }
        phase = rd( R_BUS ) & BUS_PHASE;
        switch( phase ) {
        case PH_MSG_OUT:
            b = (unsigned char)( ( disc ? 0xC0 : 0x80 ) | lun );
            xfer( phase, &b, 0 );       /* ATN dropped before the ACK: one-byte message */
            atn = 0;
            break;
        case PH_COMMAND:
            if( ci < 6 && xfer( phase, &cdb[ci], atn ) )
                ci++;
            break;
        case PH_DATA_IN:
            if( *got < 512 && xfer( phase, &buf[*got], 0 ) )
                ( *got )++;
            else
                xfer( phase, &b, 0 );
            break;
        case PH_STATUS:
            xfer( phase, &status, 0 );
            fprintf( out, "  status %02X after %u data bytes\n", status, *got );
            break;
        case PH_MSG_IN:
            if( !xfer( phase, &msg, 0 ) )
                break;
            fprintf( out, "  message in %02X after %u data bytes\n", msg, *got );
            if( msg == 0x04 ) {
                wr( R_TCR, 0 );
                if( !wait( R_BUS, BUS_BSY, 0, LONG_WAIT ) ) {
                    fprintf( out, "  bus not freed after DISCONNECT\n" );
                    return( -1 );
                }
                if( !reselected( target ) )
                    return( -1 );
            } else if( msg == 0x00 ) {
                wr( R_TCR, 0 );
                wait( R_BUS, BUS_BSY, 0, LONG_WAIT );
                return( status );
            }
            break;
        default:
            fprintf( out, "  unexpected phase %02X\n", phase );
            chip_reset();
            return( -1 );
        }
    }
    return( status );
}

int main( int argc, char **argv )
{
    static unsigned char a[512], b[512];
    unsigned       na, nb, i, diff = 0;
    unsigned char  mask, target, lun;
    unsigned long  lba = 0;
    int            sa, sb;

    if( argc < 3 ) {
        printf( "RESELTST target lun [lba] [base]\n" );
        return( 1 );
    }
    target = (unsigned char)atoi( argv[1] );
    lun = (unsigned char)atoi( argv[2] );
    if( argc > 3 )
        lba = strtoul( argv[3], NULL, 10 );
    if( argc > 4 )
        base = (unsigned)strtoul( argv[4], NULL, 16 );
    out = fopen( "C:\\RESELTST.TXT", "w" );
    if( out == NULL )
        out = stdout;
    fprintf( out, "RESELTST base %03X, IRQ 3\n", base );

    old_vec = _dos_getvect( 0x0B );
    _dos_setvect( 0x0B, isr );
    mask = inp( 0x21 );
    outp( 0x21, mask & ~0x08 );

    memset( a, 0xA5, sizeof( a ) );
    memset( b, 0x5A, sizeof( b ) );
    sa = command( target, lun, lba, 0, a, &na );
    sb = command( target, lun, lba, 1, b, &nb );

    outp( 0x21, mask );
    _dos_setvect( 0x0B, old_vec );
    chip_reset();

    for( i = 0; i < 512; i++ )
        if( a[i] != b[i] )
            diff++;
    fprintf( out, "control: status %d, %u bytes; disconnect: status %d, %u bytes; %u of 512 bytes differ\n",
             sa, na, sb, nb, diff );
    fprintf( out, "IRQ 3 handler ran %u time(s) in all\n", hits );
    if( out != stdout ) {
        fclose( out );
        printf( "written C:\\RESELTST.TXT\n" );
    }
    return( 0 );
}
