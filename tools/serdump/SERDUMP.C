/* SERDUMP: log raw bytes from a serial port in plain DOS, to find what a device sends
 * (the ALPS GlidePoint Keypad: touchpad packets and keypad codes on one line or not).
 *
 *   SERDUMP [port [baud]]     port 1 or 2 (default 1), baud 1200 (default) to 9600
 *
 * 8N1, DTR and RTS raised (a serial mouse takes its power from them). Bytes are polled
 * from the UART, so run it from plain DOS, not a Windows DOS box. A new line starts after
 * a gap of one timer tick (55 ms), so each line is one burst. Esc quits. Output to the
 * screen and C:\SERDUMP.TXT. */
#include <stdio.h>
#include <stdlib.h>
#include <conio.h>
#include <dos.h>

static unsigned long ticks( void )
{
    return( *(unsigned long far *)MK_FP( 0x40, 0x6C ) );
}

int main( int argc, char **argv )
{
    unsigned    base;
    unsigned    divisor;
    long        baud = 1200;
    int         port = 1;
    int         col = 0;
    unsigned long last, now, start;
    unsigned char c;
    FILE        *out;

    if( argc > 1 ) port = atoi( argv[1] );
    if( argc > 2 ) baud = atol( argv[2] );
    if( port < 1 || port > 2 || baud < 300 || baud > 115200L ) {
        printf( "SERDUMP [1|2 [baud]]\n" );
        return( 1 );
    }
    base = *(unsigned far *)MK_FP( 0x40, (port - 1) * 2 );
    if( base == 0 ) {
        printf( "COM%d not present\n", port );
        return( 1 );
    }
    out = fopen( "C:\\SERDUMP.TXT", "w" );
    divisor = (unsigned)( 115200L / baud );
    outp( base + 1, 0 );                    /* no UART interrupts: polled */
    outp( base + 3, 0x80 );                 /* DLAB */
    outp( base + 0, divisor & 0xFF );
    outp( base + 1, divisor >> 8 );
    outp( base + 3, 0x03 );                 /* 8N1 */
    outp( base + 2, 0 );                    /* no FIFO */
    outp( base + 4, 0x03 );                 /* DTR, RTS */
    while( inp( base + 5 ) & 1 ) inp( base );
    printf( "COM%d at %04X, %ld baud 8N1. Touch the pad, press keypad keys, Esc to quit.\n",
            port, base, baud );
    if( out ) fprintf( out, "COM%d %04X %ld 8N1\n", port, base, baud );
    start = last = ticks();
    for( ;; ) {
        if( kbhit() && getch() == 27 ) break;
        if( inp( base + 5 ) & 1 ) {
            c = (unsigned char)inp( base );
            now = ticks();
            if( col && now - last >= 1 ) {
                printf( "\n" );
                if( out ) fprintf( out, "\n" );
                col = 0;
            }
            if( col == 0 ) {
                printf( "%6lu:", now - start );
                if( out ) fprintf( out, "%6lu:", now - start );
            }
            printf( " %02X", c );
            if( out ) fprintf( out, " %02X", c );
            last = now;
            if( ++col == 20 ) col = 0, printf( "\n" ), out && fprintf( out, "\n" );
        }
    }
    printf( "\n" );
    if( out ) { fprintf( out, "\n" ); fclose( out ); }
    return( 0 );
}
