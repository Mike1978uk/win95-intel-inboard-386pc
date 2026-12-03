/* PRBIRQ: does the T130B's interrupt reach IRQ 3? (#61, stage 2)
 * Runs in a DOS box on Windows 95: IRQ 3 is claimed by no VxD there (COM1 only, T130X
 * connects no interrupt), so VPICD reflects it to the VM that unmasks it.
 *
 *   PRBIRQ [base]          default 340 (hex)
 *
 * The 53C80 raises its interrupt when SEL is true, BSY false and a bit of the select
 * enable register is on the bus. Asserting SEL with only our own ID bit does that without
 * addressing any target (Linux g_NCR5380_trigger_irq). The 53C400 passes the interrupt
 * to the bus only while its control register bit 4 is set: trial 0 leaves it clear and
 * is the control. Run only while no SCSI command is in flight. */
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include <conio.h>

#define OUR_ID_MASK 0x80

static unsigned base = 0x340;
static volatile unsigned hits;
static volatile unsigned char isr_bas;
static void (__interrupt __far *old_vec)( void );

static void __interrupt __far isr( void )
{
    hits++;
    isr_bas = inp( base + 13 );
    inp( base + 15 );                   /* reset parity/interrupt: drop the chip's IRQ */
    outp( 0x20, 0x20 );
}

static void trial( FILE *f, int n, int gate )
{
    unsigned i, chip = 0, wait_hits;
    unsigned char ctl, bus, bas_after;

    hits = 0;
    isr_bas = 0;
    inp( base + 15 );
    outp( base + 0, gate ? 0x10 : 0x00 );
    ctl = inp( base + 0 );
    bus = inp( base + 12 );
    outp( base + 11, ( bus >> 2 ) & 7 );    /* TCR phase = bus phase, or nothing is driven */
    outp( base + 12, OUR_ID_MASK );         /* select enable */
    outp( base + 8, OUR_ID_MASK );
    outp( base + 9, 0x05 );                 /* assert SEL and data */
    for( i = 0; i < 2000; i++ )
        if( inp( base + 13 ) & 0x10 )
            chip++;
    outp( base + 9, 0 );
    outp( base + 12, 0 );
    outp( base + 11, 0 );
    bas_after = inp( base + 13 );
    for( i = 0; i < 20000 && hits == 0; i++ )
        inp( base + 13 );                   /* let VPICD deliver */
    wait_hits = hits;
    inp( base + 15 );
    outp( base + 0, 0 );
    fprintf( f, "trial %d gate %s: ctl %02X bus %02X | chip IRQ seen in %u/2000 reads, "
             "BAS after %02X | IRQ 3 handler ran %u time(s), BAS in handler %02X\n",
             n, gate ? "on " : "off", ctl, bus, chip, bas_after, wait_hits, isr_bas );
}

int main( int argc, char **argv )
{
    FILE          *f = fopen( "C:\\PRBIRQ.TXT", "w" );
    unsigned char mask;
    int           i;

    if( argc > 1 )
        base = (unsigned)strtoul( argv[1], NULL, 16 );
    if( f == NULL )
        f = stdout;
    fprintf( f, "PRBIRQ base %03X, IRQ 3 (INT 0Bh)\n", base );

    old_vec = _dos_getvect( 0x0B );
    _dos_setvect( 0x0B, isr );
    mask = inp( 0x21 );
    outp( 0x21, mask & ~0x08 );

    for( i = 0; i < 3; i++ )
        trial( f, i, i != 0 );

    outp( 0x21, mask );
    _dos_setvect( 0x0B, old_vec );
    fprintf( f, "PIC mask was %02X (bit 3 %s)\n", mask, ( mask & 0x08 ) ? "masked" : "unmasked" );
    if( f != stdout ) {
        fclose( f );
        printf( "written C:\\PRBIRQ.TXT\n" );
    }
    return( 0 );
}
