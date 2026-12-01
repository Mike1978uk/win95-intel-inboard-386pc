/* Host test for drivers/mach8_display/src/bgpaint.h: the run-at-a-time painter against every
 * pixel computed from scratch, over whole rows and random partial rows with other pixels in them.
 * Needs a C compiler whose long is 32 bits (MinGW gcc).
 *
 *   gcc -O2 -I ../../drivers/mach8_display/src -o bgpaint_test bgpaint_test.c && ./bgpaint_test
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char   BYTE;
typedef unsigned short  WORD;
#define __based( x )
#define __segname( x )
#define M8_BG_FAR
#define M8_BG_MAGIC     0xF81F

static long m8_bg_mul( int a, long b )
{
    return( (long)((unsigned long)a * (unsigned long)b) );
}

#include "bgpaint.h"

#define W   800
#define H   600

/* Pixel (x, y) as the pentagrid and lettering define it, nothing carried from a neighbour. */
static WORD ref_pixel( int x, int y )
{
    static const int tone[5] = { 0, 40, 80, 120, 160 };
    WORD    gy = (WORD)y * 64u / (WORD)(H / 4);
    int     base[3];
    int     s = 125;
    int     e = 0;
    int     i;
    int     t;
    WORD    u;
    WORD    c;
    int     cc[3];

    base[0] = m8_bg_lerp( 40, 20, gy );
    base[1] = m8_bg_lerp( 52, 120, gy );
    base[2] = m8_bg_lerp( 120, 130, gy );
    for( i = 0; i < 5; ++i ) {
        long p = (long)x * m8_bg_dx[i] + (long)y * m8_bg_dy[i] + m8_bg_g[i];
        WORD f = (WORD)p;

        if( f < M8_BG_EDGE || f > (WORD)(0u - M8_BG_EDGE) ) {
            e = 1;
        }
        s += (int)(p >> 16);
    }
    u = (WORD)s;
    u -= (u * 205u >> 10) * 5u;
    for( t = 0; t < 3; ++t ) {
        cc[t] = (int)((WORD)base[t] * (WORD)(128 + tone[u]) >> 8);
        if( cc[t] > 255 ) cc[t] = 255;
    }
    c = e ? m8_bg_565( m8_bg_lerp( cc[0], 150, 96 ), m8_bg_lerp( cc[1], 190, 96 ), m8_bg_lerp( cc[2], 230, 96 ) )
          : m8_bg_565( cc[0], cc[1], cc[2] );
    if( y >= M8_BG_LOGO_TOP && y < M8_BG_LOGO_TOP + M8_BG_LOGO_ROWS ) {
        const BYTE  *run = m8_bg_runs + m8_bg_rows[y - M8_BG_LOGO_TOP];
        int         end = 0;
        int         cls = 0;

        while( x >= end ) {
            cls = *run >> 5;
            end += (*run & 31) + 1;
            ++run;
        }
        switch( cls ) {
        case 1: c = m8_bg_dim( c, 96 ); break;
        case 2: c = m8_bg_565( 8, 10, 30 ); break;
        case 3: c = m8_bg_fill( x, y ); break;
        case 4: c = m8_bg_565( 200, 225, 245 ); break;
        case 5: c = m8_bg_dim( c, 64 ); break;
        }
    }
    return( c );
}

static WORD ref[H][W];

static int check( int y, int l, int r, int other_every )
{
    WORD    px[W];
    int     n = r - l;
    int     x;
    int     any = 0;
    int     painted;

    for( x = 0; x < n; ++x ) {
        px[x] = (other_every && rand() % other_every == 0) ? (WORD)(x * 7 + 1) : M8_BG_MAGIC;
        any |= px[x] == M8_BG_MAGIC;
    }
    {
        WORD before[W];

        memcpy( before, px, n * sizeof( WORD ) );
        painted = m8_bg_paint_px( px, n, l, y, W, H );
        if( painted != any ) {
            printf( "row %d [%d, %d): returned %d, magic present %d\n", y, l, r, painted, any );
            return( 1 );
        }
        for( x = 0; x < n; ++x ) {
            WORD want = before[x] == M8_BG_MAGIC ? ref[y][l + x] : before[x];

            if( px[x] != want ) {
                printf( "row %d [%d, %d) x %d: got %04x want %04x\n", y, l, r, l + x, px[x], want );
                return( 1 );
            }
        }
    }
    return( 0 );
}

int main( void )
{
    int x;
    int y;
    int k;
    int bad = 0;

    for( y = 0; y < H; ++y ) {
        for( x = 0; x < W; ++x ) {
            ref[y][x] = ref_pixel( x, y );
        }
    }
    for( y = 0; y < H && !bad; ++y ) {
        bad |= check( y, 0, W, 0 );
    }
    srand( 1 );
    for( k = 0; k < 20000 && !bad; ++k ) {
        int l = rand() % W;
        int r = l + 1 + rand() % (W - l);

        bad |= check( rand() % H, l, r, 1 + rand() % 12 );
    }
    printf( bad ? "FAIL\n" : "pass: %d whole rows, 20000 partial rows\n", H );
    return( bad );
}
