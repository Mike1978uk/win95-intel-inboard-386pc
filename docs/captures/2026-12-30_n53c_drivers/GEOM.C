#include <stdio.h>
#include <dos.h>
static unsigned char buf[1024];
void main( void )
{
    union REGS r; struct SREGS s; int d;
    unsigned c, h, n, k, t; unsigned long lba;
    for( d = 0x80; d < 0x82; ++d ) {
        segread( &s ); s.es = 0; r.x.di = 0; r.x.ax = 0x0800; r.x.dx = d;
        int86x( 0x13, &r, &r, &s );
        if( r.x.cflag ) { printf( "disk %02X: none\n", d ); continue; }
        c = ((r.h.cl & 0xC0) << 2 | r.h.ch) + 1; h = r.h.dh + 1; n = r.h.cl & 63;
        printf( "disk %02X: %u cylinders, %u heads, %u sectors = %lu MB\n", d, c, h, n, (unsigned long)c * h * n / 2048 );
        /* The image holds its own block number in every block looked at. */
        for( k = 1; k < 5; ++k ) {
            lba = (unsigned long)c * h * n / 4 * k - 1;
            if( n == 0 ) break;
            segread( &s ); s.es = FP_SEG( (void far *)buf ); r.x.bx = FP_OFF( (void far *)buf );
            t = lba / n / h; r.x.ax = 0x0201; r.x.cx = (t & 255) << 8 | (t >> 2 & 0xC0) | (unsigned)(lba % n + 1);
            r.x.dx = (unsigned)(lba / n % h) << 8 | d;
            int86x( 0x13, &r, &r, &s );
            printf( "  block %lu: %s, holds marker %lu\n", lba, r.x.cflag ? "error" : "read", *(unsigned long *)buf );
        }
    }
}
