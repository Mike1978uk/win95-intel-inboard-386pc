/* HOST <folder>: draws every pattern on the build PC, at 256 and at 16 colours, for looking at, and
 * checks that a narrow piece repeated sideways is the same as the whole screen drawn at once. */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../paint.h"

static void save( const char *name, const PICTURE *p )
{
    BITMAPFILEHEADER fh = { 0x4D42, 0, 0, 0, 54 + 1024 };
    BITMAPINFOHEADER ih = { 40, p->w, -p->h, 1, p->bits, 0, 0, 0, 0, 256 >> (8 - p->bits) * 1, 0 };
    FILE *f = fopen( name, "wb" );
    ih.biClrUsed = p->bits == 8 ? 256 : 16;
    fh.bfOffBits = 54 + ih.biClrUsed * 4;
    fwrite( &fh, 14, 1, f ); fwrite( &ih, 40, 1, f ); fwrite( p->rgb, 4, ih.biClrUsed, f );
    fwrite( p->pix, p->row, p->h, f );
    fclose( f );
}

int main( int argc, char **argv )
{
    PAINT_SET s = { 0, 1, 0, "Windows 95", "Patterned wallpaper at the cost of a tile", "Arial Black", RGB( 40, 52, 120 ), RGB( 20, 120, 130 ),
                    RGB( 150, 190, 230 ), RGB( 255, 214, 64 ), RGB( 255, 92, 40 ), RGB( 236, 64, 122 ), RGB( 8, 10, 30 ), RGB( 200, 225, 245 ) };
    static const int sizes[][2] = { { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 640, 350 } };
    int  bad = 0, i, w, h, x, y;
    char name[300];

    for( s.pattern = 0; s.pattern < PATTERNS; s.pattern++ ) {
        PICTURE p;
        s.scale = 1;
        for( s.text = 0; s.text < 3; s.text++ ) for( i = 4; i <= 8; i += 4 ) {
            clock_t t = clock();
            if( !pd_draw( &s, 800, 600, 800, 600, i, &p ) ) { printf( "no picture\n" ); return( 1 ); }
            t = clock() - t;
            sprintf( name, "%s/p%02d_t%d_%d.bmp", argc > 1 ? argv[1] : ".", s.pattern, s.text, i );
            save( name, &p );
            pd_free( &p );
            if( i == 8 && !s.text ) printf( "pattern %d: %ld ms\n", s.pattern, (long)t );
        }
        s.text = 0;
        for( s.scale = 0; s.scale < 3; s.scale++ ) for( i = 0; i < 4; i++ ) {
            PICTURE q;
            int     sw = sizes[i][0], sh = sizes[i][1], off = 0;
            pd_size( &s, sw, sh, &w, &h );
            pd_draw( &s, w, h, sw, sh, 8, &q );
            pd_draw( &s, sw, sh, sw, sh, 8, &p );
            for( y = 0; y < sh; y++ ) for( x = 0; x < sw; x++ ) off += p.pix[y * p.row + x] != q.pix[y * q.row + x % w];
            if( off ) { printf( "pattern %d scale %d at %dx%d: %d pixels differ\n", s.pattern, s.scale, sw, sh, off ); bad++; }
            printf( "%d/%d %dx%d: %d wide, %d bytes\n", s.pattern, s.scale, sw, sh, w, q.row * h );
            pd_free( &p ); pd_free( &q );
        }
    }
    printf( bad ? "FAILED\n" : "ok\n" );
    return( bad != 0 );
}
