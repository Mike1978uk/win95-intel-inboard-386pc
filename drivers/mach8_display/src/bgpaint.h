/* The painted desktop background's arithmetic (X41), shared by fb16.c and the host test
 * tools/fb16test/bgpaint_test.c. The includer supplies m8_bg_mul( int a, long b ) = a * b and
 * M8_BG_MAGIC. All 16-bit: in the driver this sits in M8DD_TEXT, which cannot reach the 32-bit
 * helpers in _TEXT.
 *
 * De Bruijn's pentagrid: five projections of (x, y), 16.16; their whole parts' sum picks one of
 * five shades, a fraction within M8_BG_EDGE of a whole number draws an edge. tools/wallpaper/
 * pentagrid.py is the same arithmetic. */
#include "bglogo.h"
#define M8_BG_EDGE      936u            /* 65536 / 70: an edge's half-width, in grid units */
#define M8_BG_KX        113u            /* 65536 / M8_BG_LOGO_BW */
#define M8_BG_KY        753u            /* 65536 / M8_BG_LOGO_BH */

static int m8_bg_lerp( int a, int b, int t )
{
    return( a + (((b - a) * t) >> 8) );
}

static WORD m8_bg_565( int r, int g, int b )
{
    return( (WORD)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)) );
}

/* Colour c, each channel scaled by k / 256. */
static WORD m8_bg_dim( WORD c, int k )
{
    return( (WORD)((((c >> 11) * k >> 8) << 11) | ((((c >> 5) & 63) * k >> 8) << 5) | ((c & 31) * k >> 8)) );
}

/* The fill colour of the lettering at (x, y): gold at the top to orange below, pinker to the right. */
static WORD m8_bg_fill( int x, int y )
{
    WORD    ty = y < M8_BG_LOGO_BY ? 0 : y - M8_BG_LOGO_BY >= M8_BG_LOGO_BH ? 256 :
                 (WORD)(y - M8_BG_LOGO_BY) * M8_BG_KY >> 8;
    WORD    tx = x < M8_BG_LOGO_BX ? 0 : x - M8_BG_LOGO_BX >= M8_BG_LOGO_BW ? 256 :
                 (WORD)(x - M8_BG_LOGO_BX) * M8_BG_KX >> 8;
    int     w = (int)(tx * 115u >> 8);

    return( m8_bg_565( m8_bg_lerp( m8_bg_lerp( 255, 255, ty ), 236, w ),
                       m8_bg_lerp( m8_bg_lerp( 214, 92, ty ), 64, w ),
                       m8_bg_lerp( m8_bg_lerp( 64, 40, ty ), 122, w ) ) );
}

/* Pixels until a projection at fraction f, stepping d a pixel, next changes what it draws: into
 * or out of an edge, or across a whole number. Every |d| is below M8_BG_EDGE, so no step jumps
 * over a band. */
static WORD m8_bg_next( WORD f, int d )
{
    WORD a;

    if( d > 0 ) {
        a = (WORD)d;
        if( f < M8_BG_EDGE ) {
            return( (M8_BG_EDGE - f + a - 1) / a );
        }
        if( f <= (WORD)(0u - M8_BG_EDGE) ) {
            return( ((WORD)(1u - M8_BG_EDGE) - f + a - 1) / a );
        }
        return( ((WORD)(0u - f) + a - 1) / a );
    }
    a = (WORD)-d;
    if( f > (WORD)(0u - M8_BG_EDGE) ) {
        return( (f - (WORD)(0u - M8_BG_EDGE) + a - 1) / a );
    }
    if( f >= M8_BG_EDGE ) {
        return( (f - (M8_BG_EDGE - 1) + a - 1) / a );
    }
    return( f / a + 1 );
}

/* Screen row y's magic pixels in px[0 .. n), px[0] being column l, painted; 0 if it had none.
 * The colour is worked out once a run: a run ends where a projection next changes or a
 * lettering run ends. */
static int m8_bg_paint_px( WORD *px, int n, int l, int y, int scr_x, int scr_y )
{
    static const int    tone[5] = { 0, 40, 80, 120, 160 };
    WORD                shade[5];
    WORD                edge[5];
    long                p[5];
    int                 d[5];
    WORD                k[5];
    const BYTE M8_BG_FAR *run = 0;
    int                 logo = 0;
    int                 rend = 0;
    int                 rcls = 0;
    int                 x;
    int                 i;
    int                 m;
    int                 base[3];
    WORD                gy = (WORD)y * 64u / (WORD)(scr_y / 4);

    for( x = 0; x < n && px[x] != M8_BG_MAGIC; ++x ) {
    }
    if( x == n ) {
        return( 0 );
    }
    base[0] = m8_bg_lerp( 40, 20, gy );
    base[1] = m8_bg_lerp( 52, 120, gy );
    base[2] = m8_bg_lerp( 120, 130, gy );
    for( i = 0; i < 5; ++i ) {
        WORD k8 = 128 + tone[i];
        int  c0 = (int)((WORD)base[0] * k8 >> 8);
        int  c1 = (int)((WORD)base[1] * k8 >> 8);
        int  c2 = (int)((WORD)base[2] * k8 >> 8);

        if( c0 > 255 ) c0 = 255;
        if( c1 > 255 ) c1 = 255;
        if( c2 > 255 ) c2 = 255;
        shade[i] = m8_bg_565( c0, c1, c2 );
        edge[i] = m8_bg_565( m8_bg_lerp( c0, 150, 96 ), m8_bg_lerp( c1, 190, 96 ), m8_bg_lerp( c2, 230, 96 ) );
    }
    if( scr_x == 800 && scr_y == 600 && y >= M8_BG_LOGO_TOP && y < M8_BG_LOGO_TOP + M8_BG_LOGO_ROWS ) {
        run = m8_bg_runs + m8_bg_rows[y - M8_BG_LOGO_TOP];
        logo = 1;
    }
    for( i = 0; i < 5; ++i ) {
        d[i] = (int)m8_bg_dx[i];
        p[i] = m8_bg_mul( l + x, m8_bg_dx[i] ) + m8_bg_mul( y, m8_bg_dy[i] ) + m8_bg_g[i];
        k[i] = m8_bg_next( (WORD)p[i], d[i] );
    }
    while( x < n ) {
        int     s = 125;            /* a multiple of 5: the sum's shade, kept positive */
        int     e = 0;
        WORD    u;
        WORD    c;
        WORD    *q;

        m = n - x;
        for( i = 0; i < 5; ++i ) {
            WORD f = (WORD)p[i];

            if( f < M8_BG_EDGE || f > (WORD)(0u - M8_BG_EDGE) ) {
                e = 1;
            }
            s += (int)(p[i] >> 16);
            if( (int)k[i] < m ) {
                m = (int)k[i];
            }
        }
        u = (WORD)s;
        u -= (u * 205u >> 10) * 5u;
        c = e ? edge[u] : shade[u];
        if( logo ) {
            while( l + x >= rend ) {
                rcls = *run >> 5;
                rend = rend + (*run & 31) + 1;
                ++run;
            }
            if( rend - (l + x) < m ) {
                m = rend - (l + x);
            }
            switch( rcls ) {
            case 1: c = m8_bg_dim( c, 96 ); break;
            case 2: c = m8_bg_565( 8, 10, 30 ); break;
            case 4: c = m8_bg_565( 200, 225, 245 ); break;
            case 5: c = m8_bg_dim( c, 64 ); break;
            }
        }
        q = px + x;
        if( logo && rcls == 3 ) {
            for( i = 0; i < m; ++i ) {
                if( q[i] == M8_BG_MAGIC ) {
                    q[i] = m8_bg_fill( l + x + i, y );
                }
            }
        } else {
            for( i = 0; i < m; ++i ) {
                if( q[i] == M8_BG_MAGIC ) {
                    q[i] = c;
                }
            }
        }
        x += m;
        for( i = 0; i < 5; ++i ) {
            p[i] += m8_bg_mul( m, (long)d[i] );
            k[i] -= (WORD)m;
            if( k[i] == 0 ) {
                k[i] = m8_bg_next( (WORD)p[i], d[i] );
            }
        }
    }
    return( 1 );
}
