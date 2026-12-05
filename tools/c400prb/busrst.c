/* BUSRST: assert SCSI RST from the T130B for 100 ms, then report the bus (#50 recovery).
 *   BUSRST [base]          default 340 (hex) */
#include <stdio.h>
#include <stdlib.h>
#include <dos.h>
#include <conio.h>

int main( int argc, char **argv )
{
    unsigned base = argc > 1 ? (unsigned)strtoul( argv[1], NULL, 16 ) : 0x340;
    unsigned char before = (unsigned char)inp( base + 12 );

    outp( base + 0, 0x80 );             /* 53C400 reset: 53C80 registers usable */
    outp( base + 0, 0 );
    outp( base + 9, 0x80 );             /* ICR: assert RST */
    delay( 100 );
    outp( base + 9, 0 );
    delay( 500 );
    inp( base + 15 );
    printf( "bus before %02X, after %02X\n", before, inp( base + 12 ) );
    return( 0 );
}
