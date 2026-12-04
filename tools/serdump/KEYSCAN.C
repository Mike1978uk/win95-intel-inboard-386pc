/* KEYSCAN: scan the ALPS GlidePoint Keypad (Genovation) the way GENO.386 does, in plain DOS,
 * and print which slot each key occupies, to build the key map for our own driver.
 *
 *   KEYSCAN [port]      port 1 or 2 (default 1)
 *
 * The keypad sends nothing on the data line. It is a shift register clocked by DTR and
 * read on CTS and DSR (Modem Status Register bits 4 and 5); RTS stays up to power the
 * touchpad. A scan: 12 short DTR pulses to clear, one long low pulse to load, then 12
 * samples with a short pulse between them. A line that is active marks a key down.
 * The delays are counted in port reads rather than CPU loops so they hold at any clock.
 * Esc quits. Output to the screen and C:\KEYSCAN.TXT. */
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <dos.h>

#define SLOTS   12

static unsigned mcr, msr;

static void wait( int n )           /* at least n ISA port reads */
{
    while( n-- > 0 ) inp( msr );
}

static void pulse_short( void )     /* GENO.386 0x7CA */
{
    outp( mcr, inp( mcr ) & ~0x01 );
    wait( 3 );
    outp( mcr, inp( mcr ) | 0x01 );
    wait( 40 );
}

static void pulse_long( void )      /* GENO.386 0x7AB */
{
    wait( 3 );
    outp( mcr, inp( mcr ) & 0x7E );
    wait( 40 );
    outp( mcr, inp( mcr ) | 0x01 );
    wait( 3 );
}

/* GENO.386 0x786, run after a scan that found no key: 12 pulses, long low then short high.
 * KEYSCAN P tests whether a key then shows on CTS/DSR with no clocking, so the driver can
 * sleep on the UART's modem-status interrupt instead of scanning on a timer. */
static void park( void )
{
    int i;

    for( i = 0; i < SLOTS; ++i ) {
        outp( mcr, inp( mcr ) & ~0x01 );
        wait( 40 );
        outp( mcr, inp( mcr ) | 0x01 );
        wait( 3 );
    }
}

static unsigned long ticks( void )
{
    return( *(unsigned long far *)MK_FP( 0x40, 0x6C ) );
}

static void scan( unsigned char *s )
{
    int i;

    outp( mcr, ( inp( mcr ) & ~0x10 ) | 0x03 );     /* DTR, RTS, no loopback */
    for( i = 0; i < SLOTS; ++i ) pulse_short();
    pulse_long();
    for( i = 0; i < SLOTS; ++i ) {
        if( i ) pulse_short();
        wait( 3 );
        s[i] = (unsigned char)( inp( msr ) & 0x30 );  /* CTS 0x10, DSR 0x20: 1 = active */
    }
}

int main( int argc, char **argv )
{
    unsigned char   now[SLOTS], was[SLOTS], idle;
    unsigned        base;
    int             port = 1;
    int             i, b;
    FILE            *out;

    if( argc > 1 && ( argv[1][0] == 'P' || argv[1][0] == 'p' ) ) {
        unsigned long t0, n = 0;
        unsigned char m, last;

        base = *(unsigned far *)MK_FP( 0x40, 0 );
        if( base == 0 ) return( 1 );
        mcr = base + 4;
        msr = base + 6;
        out = fopen( "C:\\KEYSCAN.TXT", "a" );
        outp( base + 1, 0 );
        outp( mcr, 0x03 );
        t0 = ticks();
        while( ticks() - t0 < 37 ) {                /* about 2 s of scans */
            scan( now );
            ++n;
        }
        printf( "%lu scans in 2 s\n", n );
        if( out ) fprintf( out, "park test: %lu scans in 37 ticks\n", n );
        park();
        last = (unsigned char)( inp( msr ) & 0x30 );
        printf( "Parked, lines %02X. Press and hold keys one at a time; Esc quits.\n", last );
        if( out ) fprintf( out, "parked lines %02X\n", last );
        for( ;; ) {
            if( kbhit() && getch() == 27 ) break;
            m = (unsigned char)( inp( msr ) & 0x30 );
            if( m != last ) {
                printf( "parked lines %02X\n", m );
                if( out ) fprintf( out, "parked lines %02X\n", m );
                last = m;
            }
        }
        if( out ) fclose( out );
        return( 0 );
    }
    if( argc > 1 ) port = atoi( argv[1] );
    base = ( port == 1 || port == 2 ) ? *(unsigned far *)MK_FP( 0x40, ( port - 1 ) * 2 ) : 0;
    if( base == 0 ) {
        printf( "COM%d not present\n", port );
        return( 1 );
    }
    mcr = base + 4;
    msr = base + 6;
    out = fopen( "C:\\KEYSCAN.TXT", "w" );
    outp( base + 1, 0 );
    outp( mcr, 0x03 );
    wait( 2000 );
    idle = (unsigned char)( inp( msr ) & 0x30 );
    scan( was );
    printf( "COM%d %04X: idle MSR lines %02X. Press each keypad key once, slowly. Esc quits.\n",
            port, base, idle );
    printf( "Resting scan:" );
    for( i = 0; i < SLOTS; ++i ) printf( " %02X", was[i] );
    printf( "\n" );
    if( out ) {
        fprintf( out, "COM%d %04X idle %02X rest", port, base, idle );
        for( i = 0; i < SLOTS; ++i ) fprintf( out, " %02X", was[i] );
        fprintf( out, "\n" );
    }
    for( ;; ) {
        if( kbhit() && getch() == 27 ) break;
        scan( now );
        for( i = 0; i < SLOTS; ++i ) {
            for( b = 0x10; b <= 0x20; b <<= 1 ) {
                if( ( now[i] ^ was[i] ) & b ) {
                    printf( "slot %2d %s %s\n", i, b == 0x10 ? "CTS" : "DSR",
                            ( now[i] & b ) ? "on " : "off" );
                    if( out ) fprintf( out, "slot %2d %s %s\n", i, b == 0x10 ? "CTS" : "DSR",
                                       ( now[i] & b ) ? "on" : "off" );
                }
            }
            was[i] = now[i];
        }
    }
    outp( mcr, 0x03 );
    if( out ) fclose( out );
    return( 0 );
}
