/* The picture, drawn once into a bitmap in memory. Windows then shows it as any other wallpaper, so
 * nothing of ours stays loaded and a repaint costs a copy.
 *
 * Every pattern gives each pixel one of five shades. The shades run from the top colour to the bottom
 * one in a few steps, and a fine dot grid hides where one step meets the next: 256-colour screens keep
 * most of their colours for other programs. Most repeat sideways.
 *
 * Whole numbers only, since a 386 may have no FPU. Fixed point is 16.16. */
#include "paint.h"

typedef long long I64;
#define ONE        65536L
#define TONES      5
#define TONE_MID   2
#define STEPS      8
#define LINE_STEPS 8
#define FILL_COLS  4
#define FILL_ROWS  8
#define SHADOW_DIM 96       /* out of 256 */
#define SUB_DIM    64
#define MAX_VERT   16

/* Places in the colour table. */
#define C_SHADE    0
#define C_LINE     (STEPS * TONES)
#define C_FILL     (C_LINE + LINE_STEPS)
#define C_OUTLINE  (C_FILL + FILL_COLS * FILL_ROWS)
#define C_SUB      (C_OUTLINE + 1)
#define C_SHADOW   (C_OUTLINE + 2)
#define C_SUBDARK  (C_OUTLINE + 3)
#define COLOURS    (C_OUTLINE + 4)

static const PAINT_SET *set;
static int              scr_w, scr_h;

static const BYTE dots[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };

/* The lattice is De Bruijn's pentagrid: five families of parallel lines. The cells between them are
 * convex and filled a colour at a time; the sum of a cell's five line numbers picks its shade.
 * Directions 72 degrees apart, turned 9 so that no family is level or upright. */
static const long cs[5] = {  64729, 10252, -58393, -46341, 29753 };
static const long sn[5] = {  10252, 64729, 29753, -46341, -58393 };
/* Offsets summing to 0 (a regular Penrose tiling), none a whole number. */
static const long gm[5] = { 13107, 19661, 6554, -22938, -16384 };
static long       unit;                     /* line spacing in pixels, 16.16 */

/* The cells, one after another: corner count, colour, then the corners as pairs of shorts. */
static short   *cells_at;
static int      cells_used, cells_room;     /* in shorts */

/* One PolyPolygon's worth. */
#define MAX_CELLS  128
#define MAX_POINTS 640
static POINT    batch[MAX_POINTS];
static int      batch_n[MAX_CELLS];

typedef struct { int la, lb; long x, y; } VERT;     /* the two lines it lies on, and where */
#define LINE_ID( f, n )  ((f) * 256 + (n) + 128)
#define FAM( id )        ((id) >> 8)
#define NUM( id )        (((id) & 255) - 128)

static long mul( long a, long b )
{
    return( (long)((I64)a * b >> 16) );
}

static int fdiv( long a, long b )
{
    long q = a / b;
    return( (int)(a % b < 0 ? q - 1 : q) );
}

/* Where line n of family f crosses its own direction, in pixels. */
static long at( int f, int n )
{
    return( mul( n * ONE - gm[f], unit ) );
}

static long proj( int f, long x, long y )
{
    return( mul( x, cs[f] ) + mul( y, sn[f] ) );
}

static int mix( int a, int b, int t )
{
    return( a + ((b - a) * t >> 8) );
}

static COLORREF mixc( COLORREF a, COLORREF b, int t )
{
    return( RGB( mix( GetRValue( a ), GetRValue( b ), t ), mix( GetGValue( a ), GetGValue( b ), t ),
                 mix( GetBValue( a ), GetBValue( b ), t ) ) );
}

static int cap( int v )
{
    return( v > 255 ? 255 : v );
}

static COLORREF scalec( COLORREF c, int k )
{
    return( RGB( cap( GetRValue( c ) * k >> 8 ), cap( GetGValue( c ) * k >> 8 ), cap( GetBValue( c ) * k >> 8 ) ) );
}

/* Patterns that never repeat need the whole screen. */
static BOOL whole( const PAINT_SET *s )
{
    return( s->pattern == PAT_LATTICE || s->pattern == PAT_PENROSE || s->pattern == PAT_JULIA );
}

static void put( PICTURE *p, int i, COLORREF c )
{
    p->rgb[i].rgbRed = GetRValue( c );
    p->rgb[i].rgbGreen = GetGValue( c );
    p->rgb[i].rgbBlue = GetBValue( c );
}

static void colour_table( PICTURE *p )
{
    COLORREF mid = mixc( set->top, set->bottom, 100 );      /* behind the lettering */
    int      i, k;

    p->colours = set->text == TEXT_NONE ? whole( set ) ? C_FILL : C_LINE : COLOURS;
    for( i = 0; i < STEPS; i++ ) for( k = 0; k < TONES; k++ )
        put( p, C_SHADE + i * TONES + k, scalec( mixc( set->top, set->bottom, i * 256 / (STEPS - 1) ), 128 + k * 40 ) );
    for( i = 0; i < LINE_STEPS; i++ )
        put( p, C_LINE + i, mixc( scalec( mixc( set->top, set->bottom, i * 256 / LINE_STEPS ), 128 + TONE_MID * 40 ), set->line, 96 ) );
    for( i = 0; i < FILL_COLS; i++ ) for( k = 0; k < FILL_ROWS; k++ )
        put( p, C_FILL + i * FILL_ROWS + k, mixc( mixc( set->title_top, set->title_bottom, k * 256 / (FILL_ROWS - 1) ),
                                                  set->title_right, i * 115 / (FILL_COLS - 1) ) );
    put( p, C_OUTLINE, set->outline );
    put( p, C_SUB, set->sub_rgb );
    put( p, C_SHADOW, scalec( mid, SHADOW_DIM ) );
    put( p, C_SUBDARK, scalec( mid, SUB_DIM ) );
}

/* Where two lines cross. Always worked out from the lower family first: neighbouring cells must
 * round a shared corner to the same pixel, or gaps show between them. */
static void corner( VERT *v, int la, int lb )
{
    /* 1 / sin of the angle between two families, by how many STEPS apart they are. */
    static const long inv[5] = { 0, 68909, 111497, -111497, -68909 };
    int  t, i, j;
    long a, b, k;

    if( la > lb ) { t = la; la = lb; lb = t; }
    i = FAM( la ); j = FAM( lb ); k = inv[j - i];
    a = at( i, NUM( la ) ); b = at( j, NUM( lb ) );
    v->la = la; v->lb = lb;
    v->x = mul( mul( a, sn[j] ) - mul( b, sn[i] ), k );
    v->y = mul( mul( b, cs[i] ) - mul( a, cs[j] ), k );
}

/* Keeps the part of the polygon on one side of a line. */
static int cut( VERT *v, int n, int f, int num, int above )
{
    VERT out[MAX_VERT];
    long lim = at( f, num );
    int  id = LINE_ID( f, num ), i, m = 0;

    for( i = 0; i < n; i++ ) {
        VERT *p = &v[i], *q = &v[(i + 1) % n];
        BOOL  pin = above ? proj( f, p->x, p->y ) >= lim : proj( f, p->x, p->y ) < lim;
        BOOL  qin = above ? proj( f, q->x, q->y ) >= lim : proj( f, q->x, q->y ) < lim;
        if( pin && m < MAX_VERT ) out[m++] = *p;
        if( pin != qin && m < MAX_VERT ) {
            int edge = p->la == q->la || p->la == q->lb ? p->la : p->lb;
            corner( &out[m++], edge, id );
        }
    }
    for( i = 0; i < m; i++ ) v[i] = out[i];
    return( m );
}

static void line_range( int f, const RECT *r, long pad, int *lo, int *hi )
{
    long x[2], y[2], q, mn = 0x7FFFFFFF, mx = -0x7FFFFFFF;
    int  i;

    x[0] = r->left * ONE - pad;  x[1] = r->right * ONE + pad;
    y[0] = r->top * ONE - pad;   y[1] = r->bottom * ONE + pad;
    for( i = 0; i < 4; i++ ) {
        q = proj( f, x[i & 1], y[i >> 1] );
        if( q < mn ) mn = q;
        if( q > mx ) mx = q;
    }
    *lo = fdiv( mn, unit );
    *hi = fdiv( mx, unit ) + 1;
}

/* The cell whose highest corner is where lines ni of family i and nj of family j cross. Every
 * cell has exactly one highest corner, so going through the crossings meets each cell once. */
static void cell( const RECT *r, int i, int ni, int j, int nj )
{
    static const signed char tilt[5] = { 1, 1, -1, -1, 1 };     /* the sign of cs[] */
    VERT  v[MAX_VERT];
    POINT pt[MAX_VERT];
    RECT  box;
    long  y = 0;
    int   turn = j - i <= 2 ? 1 : -1;       /* the sign of the angle from i to j */
    int   ki = -turn * tilt[j] > 0 ? ni : ni - 1;
    int   kj = turn * tilt[i] > 0 ? nj : nj - 1;
    int   sum = ki + kj, n = 4, f, k, s;
    long  x0, y0;

    corner( &v[0], LINE_ID( i, ni ), LINE_ID( j, nj ) );
    x0 = v[0].x; y0 = v[0].y;
    corner( &v[0], LINE_ID( i, ki ),     LINE_ID( j, kj ) );
    corner( &v[1], LINE_ID( i, ki + 1 ), LINE_ID( j, kj ) );
    corner( &v[2], LINE_ID( i, ki + 1 ), LINE_ID( j, kj + 1 ) );
    corner( &v[3], LINE_ID( i, ki ),     LINE_ID( j, kj + 1 ) );
    for( f = 0; f < 5 && n >= 3; f++ ) {
        if( f == i || f == j ) continue;
        /* gm is taken with the line number, so this is the whole part of the grid coordinate. */
        k = fdiv( proj( f, x0, y0 ) + mul( gm[f], unit ), unit );
        sum += k;
        n = cut( v, n, f, k, 1 );
        n = cut( v, n, f, k + 1, 0 );
    }
    if( n < 3 ) return;
    SetRect( &box, 32767, 32767, -32768, -32768 );
    for( f = 0; f < n; f++ ) {
        pt[f].x = (v[f].x + ONE / 2) >> 16;
        pt[f].y = (v[f].y + ONE / 2) >> 16;
        y += pt[f].y;
        if( pt[f].x < box.left ) box.left = pt[f].x;
        if( pt[f].x > box.right ) box.right = pt[f].x;
        if( pt[f].y < box.top ) box.top = pt[f].y;
        if( pt[f].y > box.bottom ) box.bottom = pt[f].y;
    }
    if( box.left >= r->right || box.right <= r->left || box.top >= r->bottom || box.bottom <= r->top ) return;
    if( cells_used + 2 + n * 2 > cells_room ) {
        short *more = cells_at ? (short *)LocalReAlloc( cells_at, (cells_room + 2048) * sizeof( short ), LMEM_MOVEABLE )
                               : (short *)LocalAlloc( LMEM_FIXED, 2048 * sizeof( short ) );
        if( !more ) return;
        cells_at = more;
        cells_room += 2048;
    }
    s = fdiv( y / n * STEPS, scr_h );
    s = s < 0 ? 0 : s >= STEPS ? STEPS - 1 : s;
    cells_at[cells_used++] = (short)n;
    cells_at[cells_used++] = (short)(s * TONES + ((sum % TONES) + TONES) % TONES);
    for( f = 0; f < n; f++ ) {
        cells_at[cells_used++] = (short)pt[f].x;
        cells_at[cells_used++] = (short)pt[f].y;
    }
}

/* Puts cells of one colour together, so that a repaint reads the list once and not once a colour.
 * Colours go by height, so the picture fills from the top down. */
static void sort_cells( void )
{
    short *to = (short *)LocalAlloc( LMEM_FIXED, cells_used * sizeof( short ) );
    int    key, i, k, size, n = 0;

    if( !to ) return;
    for( key = 0; key < STEPS * TONES; key++ )
        for( i = 0; i < cells_used; i += size ) {
            size = 2 + cells_at[i] * 2;
            if( cells_at[i + 1] == key ) for( k = 0; k < size; k++ ) to[n++] = cells_at[i + k];
        }
    LocalFree( cells_at );
    cells_at = to;
    cells_room = cells_used;
}

/* The Penrose tile that belongs to the crossing of two lines of the lattice (De Bruijn): its corners are
 * the line numbers around the crossing, added up as steps along the five directions. */
static void rhomb( int i, int ni, int j, int nj, long x0, long y0 )
{
    long side = mul( unit, 26214 );             /* 2/5 puts the tile where the crossing is */
    int  k[5], f, n, step, kind = (j - i == 1 || j - i == 4) ? 1 : 0;
    long x = 0, y = 0;
    short *c;

    for( f = 0; f < 5; f++ ) {
        k[f] = f == i ? ni : f == j ? nj : fdiv( proj( f, x0, y0 ) + mul( gm[f], unit ), unit ) + 1;
        x += k[f] * mul( side, cs[f] );
        y += k[f] * mul( side, sn[f] );
    }
    if( cells_used + 10 > cells_room ) {
        c = cells_at ? (short *)LocalReAlloc( cells_at, (cells_room + 2048) * sizeof( short ), LMEM_MOVEABLE )
                     : (short *)LocalAlloc( LMEM_FIXED, 2048 * sizeof( short ) );
        if( !c ) return;
        cells_at = c;
        cells_room += 2048;
    }
    c = &cells_at[cells_used];
    step = fdiv( y / 256 * STEPS, scr_h * 256 );
    step = step < 0 ? 0 : step >= STEPS ? STEPS - 1 : step;
    c[0] = 4;
    /* Two shades for each of the two kinds, by which way it lies. */
    c[1] = (short)(step * TONES + (kind ? 3 + (i + j) % 2 : (i + j) % 3));
    for( n = 0; n < 4; n++ ) {
        long px = x + (n == 1 || n == 2 ? mul( side, cs[i] ) : 0) + (n >= 2 ? mul( side, cs[j] ) : 0);
        long py = y + (n == 1 || n == 2 ? mul( side, sn[i] ) : 0) + (n >= 2 ? mul( side, sn[j] ) : 0);
        c[2 + n * 2] = (short)((px + ONE / 2) >> 16);
        c[3 + n * 2] = (short)((py + ONE / 2) >> 16);
    }
    cells_used += 10;
}

static void find_cells( void )
{
    RECT r, near_r;
    VERT v;
    int  i, j, a, b, lo[5], hi[5];
    long reach = unit / 16 * 28;            /* longer than any cell is tall or wide */

    cells_used = 0;
    SetRect( &r, 0, 0, scr_w, scr_h );
    for( i = 0; i < 5; i++ ) line_range( i, &r, reach, &lo[i], &hi[i] );
    near_r = r;
    InflateRect( &near_r, (int)(reach >> 16), (int)(reach >> 16) );
    /* A cell hangs down from its crossing; a Penrose tile lies around it. */
    if( set->pattern != PAT_PENROSE ) near_r.bottom = r.bottom;
    for( i = 0; i < 4; i++ ) for( j = i + 1; j < 5; j++ )
        for( a = lo[i]; a <= hi[i]; a++ ) for( b = lo[j]; b <= hi[j]; b++ ) {
            corner( &v, LINE_ID( i, a ), LINE_ID( j, b ) );
            if( (v.x >> 16) < near_r.left || (v.x >> 16) > near_r.right ||
                (v.y >> 16) < near_r.top || (v.y >> 16) > near_r.bottom ) continue;
            if( set->pattern == PAT_PENROSE ) rhomb( i, a, j, b, v.x, v.y );
            else cell( &r, i, a, j, b );
        }
    if( cells_at ) sort_cells();
}

static void draw_batch( HDC dc, int key, int n )
{
    HPEN   pen = set->pattern == PAT_PENROSE ? CreatePen( PS_SOLID, 1, DIBINDEX( C_LINE + key / TONES * LINE_STEPS / STEPS ) ) : NULL;
    HPEN   old_pen = pen ? (HPEN)SelectObject( dc, pen ) : NULL;
    HBRUSH b = CreateSolidBrush( DIBINDEX( C_SHADE + key ) );
    HBRUSH old = (HBRUSH)SelectObject( dc, b );
    PolyPolygon( dc, batch, batch_n, n );
    SelectObject( dc, old );
    DeleteObject( b );
    if( pen ) { SelectObject( dc, old_pen ); DeleteObject( pen ); }
}

/* The cells that touch r, one PolyPolygon a colour. */
static void cells( HDC dc, const RECT *r )
{
    int i, k, count, key, last = 0, n = 0, m = 0;

    SelectObject( dc, GetStockObject( NULL_PEN ) );
    for( i = 0; i < cells_used; i += 2 + count * 2 ) {
        const short *c = &cells_at[i + 2];
        int          left = 32767, right = -32768, high = 32767, low = -32768;

        count = cells_at[i];
        key = cells_at[i + 1];
        for( k = 0; k < count; k++ ) {
            int x = c[k * 2], y = c[k * 2 + 1];
            if( x < left ) left = x;
            if( x > right ) right = x;
            if( y < high ) high = y;
            if( y > low ) low = y;
        }
        if( left >= r->right || right <= r->left || high >= r->bottom || low <= r->top ) continue;
        if( n && (key != last || n == MAX_CELLS || m + count > MAX_POINTS) ) {
            draw_batch( dc, last, n );
            n = m = 0;
        }
        last = key;
        batch_n[n++] = count;
        for( k = 0; k < count; k++, m++ ) { batch[m].x = c[k * 2]; batch[m].y = c[k * 2 + 1]; }
    }
    if( n ) draw_batch( dc, last, n );
}

/* Each grid line is two one-pixel lines side by side: GDI turns a wide pen into polygons. */
static void lines( HDC dc, const RECT *r )
{
    int s, f, n, lo, hi, k;

    for( s = 0; s < LINE_STEPS; s++ ) {
        int    y0 = scr_h * s / LINE_STEPS, y1 = scr_h * (s + 1) / LINE_STEPS;
        HPEN   pen;
        if( y0 > r->bottom || y1 < r->top ) continue;
        pen = CreatePen( PS_SOLID, 1, DIBINDEX( C_LINE + s ) );
        SelectObject( dc, pen );
        for( f = 0; f < 5; f++ ) {
            BOOL steep = (cs[f] < 0 ? -cs[f] : cs[f]) > (sn[f] < 0 ? -sn[f] : sn[f]);
            line_range( f, r, 2 * ONE, &lo, &hi );
            for( n = lo; n <= hi; n++ ) {
                long q = at( f, n );
                int  x0 = (int)((((I64)(q - mul( y0 * ONE, sn[f] )) << 16) / cs[f]) >> 16);
                int  x1 = (int)((((I64)(q - mul( y1 * ONE, sn[f] )) << 16) / cs[f]) >> 16);
                if( (x0 < r->left - 2 && x1 < r->left - 2) || (x0 > r->right && x1 > r->right) ) continue;
                for( k = 0; k < 2; k++ ) {
                    MoveToEx( dc, x0 + (steep ? k : 0), y0 + (steep ? 0 : k), NULL );
                    LineTo( dc, x1 + (steep ? k : 0), y1 + (steep ? 0 : k) );
                }
            }
        }
        SelectObject( dc, GetStockObject( NULL_PEN ) );
        DeleteObject( pen );
    }
}

/* Patterns that repeat. u runs 0 to 255 across one repeat, v goes on down the screen in the same
 * units, px is one pixel's worth. Each gives a shade in sixteenths, 0 to 64; the dot grid rounds it. */
#define SH( tone ) ((tone) * 16)

static int edge( int u, int v, int w, int h, int px )
{
    if( v >= h - px || u >= w - px ) return( SH( 0 ) );
    if( v < px * 2 || u < px * 2 ) return( SH( 4 ) );
    return( SH( 2 ) );
}

/* A made-up height for each corner of a grid, the same at both sides of the picture. */
static int height( int x, int y, int across )
{
    DWORD n = (DWORD)(x & (across - 1)) * 374761393u + (DWORD)y * 668265263u + (DWORD)across * 97u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return( (int)((n ^ (n >> 16)) & 255) );
}

static int soft( int t )
{
    return( t * t * (768 - 2 * t) >> 16 );
}

/* One line of clouds, as shades in sixteenths: four sizes of grid, each half the size and weight of the
 * last. What a grid needs is worked out at its corners only; between them it is an addition. */
static void clouds( WORD *to, int n, int y )
{
    int k, i, across = 4;

    for( i = 0; i < n; i++ ) to[i] = 0;
    for( k = 3; k >= 0; k--, across *= 2 ) {
        long v = (long)y * across * 256 / n;
        int  row = (int)(v >> 8), fy = soft( (int)(v & 255) ), x = 0;
        for( i = 0; i < across; i++ ) {
            int  end = n * (i + 1) / across, wide = end - x;
            long a = mix( height( i, row, across ), height( i, row + 1, across ), fy ) * 256L;
            long b = mix( height( i + 1, row, across ), height( i + 1, row + 1, across ), fy ) * 256L;
            long step = wide ? (b - a) / wide : 0;
            for( ; x < end; x++, a += step ) to[x] = (WORD)(to[x] + (a >> 8 << k));
        }
    }
    for( i = 0; i < n; i++ ) {
        k = to[i] / 15 - 64;            /* the middle of the range, where most of it lies, spread out */
        to[i] = (WORD)(k < 0 ? 0 : k > 127 ? 63 : k / 2);
    }
}

static int tone( int pattern, int u, int v, int px )
{
    int a, b;

    switch( pattern ) {
    case PAT_CUBES:
        /* A lozenge for the top and two leaning sides below it; the next row starts half a cube over. */
        a = v / 192;
        b = v % 192;
        if( a & 1 ) u = (u + 128) & 255;
        a = u < 128 ? 128 - u : u - 128;        /* from the middle line, 0 to 128 */
        if( b < 64 && b < a / 2 ) return( u < 128 ? SH( 1 ) : SH( 0 ) );        /* the row above */
        if( b < 128 - a / 2 ) return( SH( 4 ) );
        return( u < 128 ? SH( 2 ) : SH( 1 ) );
    case PAT_BRICKS:
        a = v / 64;
        return( edge( (a & 1 ? u + 64 : u) & 127, v & 63, 128, 64, px ) );
    case PAT_TILES:
        return( edge( u & 127, v & 127, 128, 128, px ) );
    case PAT_WEAVE:
        /* Bands that go over and under by turns. */
        a = (u / 64 + v / 64) & 1;
        b = a ? u & 63 : v & 63;
        if( (a ? v & 63 : u & 63) < px ) return( SH( 0 ) );
        return( b < 16 || b >= 48 ? SH( 1 ) : b < 24 || b >= 40 ? SH( 2 ) : SH( 3 ) );
    case PAT_DIAMONDS:
        a = u & 127; b = v & 127;
        a = (a < 64 ? 64 - a : a - 64) + (b < 64 ? 64 - b : b - 64);
        return( SH( a < 24 ? 4 : a < 44 ? 3 : a < 64 ? 2 : a < 96 ? 1 : 0 ) );
    case PAT_WAVES:
        a = (u & 127) - 64;
        a = a * (64 - (a < 0 ? -a : a)) / 64;   /* -16 to 16, close to a sine */
        if( u & 128 ) a = -a;
        a = (v + a) & 127;
        return( (a < 64 ? a : 127 - a) );
    case PAT_TRIANGLES:
        /* Sierpinski's: a triangle of triangles, from the bits two numbers have in common. */
        a = u / 4 & 63; b = v / 4 & 63;
        for( u = 0; u < 5 && (a & b); u++ ) { a >>= 1; b >>= 1; }
        return( SH( 4 - (u > 4 ? 4 : u) ) );
    case PAT_STRIPES:
        a = (u + v) & 127;
        return( SH( a < 64 ? 1 : 3 ) );
    case PAT_DOTS:
        a = (v / 128) & 1 ? (u + 64) & 127 : u & 127;
        b = v & 127;
        if( (a - 58) * (a - 58) + (b - 58) * (b - 58) < 900 ) return( SH( 4 ) );
        if( (a - 70) * (a - 70) + (b - 70) * (b - 70) < 900 ) return( SH( 0 ) );
        return( SH( 2 ) );
    }
    return( SH( TONE_MID ) );
}

/* One repeat's width in pixels: a multiple of 8, so that it ends where the dot grid does. */
static int repeat( int height_px )
{
    int n = MulDiv( set->pattern == PAT_CLOUDS ? 128 << set->scale : 32 << set->scale, height_px, 600 );
    n = (n + 4) & ~7;
    return( n < 8 ? 8 : n );
}

/* Only one repeat is worked out for each line, then copied along it. */
static void fill( PICTURE *p )
{
    static WORD sh[2048];
    static BYTE us[2048];
    int         n = repeat( scr_h ), px = 256 / n, x, y;

    if( n > 2048 ) return;
    if( px < 1 ) px = 1;
    for( x = 0; x < n; x++ ) us[x] = (BYTE)(x * 256 / n);
    for( y = 0; y < p->h; y++ ) {
        BYTE       *to = p->pix + y * p->row;
        const BYTE *d1 = dots[y & 3], *d2 = dots[(y + 2) & 3];
        int         v = y * 256 / n, down = y * (STEPS - 1) * 16 / scr_h, m = n < p->w ? n : p->w, was = -1, now = 0;
        BYTE        step[4];

        for( x = 0; x < 4; x++ ) step[x] = (BYTE)((down + d1[x]) / 16 * TONES);
        if( set->pattern == PAT_CLOUDS ) {
            clouds( sh, n, y );
            for( x = 0; x < m; x++ ) to[x] = (BYTE)(step[x & 3] + ((sh[x] + d2[(x + 1) & 3]) >> 4));
        } else for( x = 0; x < m; x++ ) {
            if( us[x] != was ) now = tone( set->pattern, was = us[x], v, px );
            to[x] = (BYTE)(step[x & 3] + ((now + d2[(x + 1) & 3]) >> 4));
        }
        for( ; x < p->w; x++ ) to[x] = to[x - n];
    }
}

/* A Julia set: each point is squared and moved until it flies off, and how long that takes is its
 * shade. It looks the same turned half round, so half of it is worked out. 13 bits after the point
 * keep every product within 32 bits. */
static void julia( PICTURE *p )
{
    static BYTE shade[64];
    const int   most = 60, across = 3 * 8192 + 1024;
    int         x, y, n;

    for( n = 0; n <= most; n++ ) shade[n] = (BYTE)(n >= most ? 8 : n < 4 ? n * 5 : n < 12 ? 20 + (n - 4) * 3 : n < 32 ? 44 + (n - 12) : 63);
    for( y = 0; y < (p->h + 1) / 2; y++ ) {
        BYTE *to = p->pix + y * p->row, *back = p->pix + (p->h - 1 - y) * p->row;
        int   down = y * (STEPS - 1) * 16 / scr_h, up = (p->h - 1 - y) * (STEPS - 1) * 16 / scr_h;
        for( x = 0; x < p->w; x++ ) {
            long a = (2 * x - p->w + 1) * (long)across / (2 * scr_w), b = (2 * y - p->h + 1) * (long)across / (2 * scr_w);
            long aa = a * a >> 13, bb = b * b >> 13;
            int  X = p->w - 1 - x, Y = p->h - 1 - y;
            for( n = 0; n < most && aa + bb < 4 * 8192; n++ ) {
                b = (a * b >> 12) + 1278;               /* c = -0.8 + 0.156i */
                a = aa - bb - 6554;
                aa = a * a >> 13; bb = b * b >> 13;
            }
            n = shade[n];
            to[x] = (BYTE)((down + dots[y & 3][x & 3]) / 16 * TONES + ((n + dots[(y + 2) & 3][(x + 1) & 3]) >> 4));
            back[X] = (BYTE)((up + dots[Y & 3][X & 3]) / 16 * TONES + ((n + dots[(Y + 2) & 3][(X + 1) & 3]) >> 4));
        }
    }
}

static HFONT font( int px )
{
    return( CreateFont( -px, 0, 0, 0, FW_BLACK, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                        CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, VARIABLE_PITCH | FF_SWISS, set->face ) );
}

/* The size asked for, or the largest that fits the screen's width. */
static HFONT fit( HDC dc, const char *s, int px, SIZE *sz )
{
    HFONT f = font( px );
    HFONT old = (HFONT)SelectObject( dc, f );
    int   len = lstrlenA( s ), room = scr_w * 15 / 16;

    GetTextExtentPoint32A( dc, s, len, sz );
    if( sz->cx > room ) {
        px = px * room / sz->cx;
        SelectObject( dc, old );
        DeleteObject( f );
        f = font( px );
        SelectObject( dc, f );
        GetTextExtentPoint32A( dc, s, len, sz );
    }
    SelectObject( dc, old );
    return( f );
}

/* Large stands in the middle; small in the lower right corner, clear of the icons and the taskbar. */
static int left_edge( int width )
{
    return( set->text == TEXT_LARGE ? (scr_w - width) / 2 : scr_w - scr_w / 40 - width );
}

static void title( HDC dc )
{
    BOOL  large = set->text == TEXT_LARGE;
    int   px = large ? scr_h / 5 : scr_h / 10, base = large ? scr_h * 432 / 1000 : scr_h * 84 / 100;
    int   len = lstrlenA( set->title ), sx = px / 15, sy = px / 12, o = px / 40, x, i, j;
    SIZE  sz;
    HFONT f, old;

    if( !len ) return;
    if( !o ) o = 1;
    f = fit( dc, set->title, px, &sz );
    old = (HFONT)SelectObject( dc, f );
    x = left_edge( sz.cx );

    SetTextColor( dc, DIBINDEX( C_SHADOW ) );
    TextOutA( dc, x + sx, base + sy, set->title, len );
    SetTextColor( dc, DIBINDEX( C_OUTLINE ) );
    /* The four corners are enough: a stroke is thicker than the gap between the copies. */
    for( i = -1; i <= 1; i += 2 ) for( j = -1; j <= 1; j += 2 )
        TextOutA( dc, x + i * o, base + j * o, set->title, len );
    /* One text call a tile of the colour blend. */
    for( i = 0; i < FILL_COLS; i++ ) for( j = 0; j < FILL_ROWS; j++ ) {
        int y = base - px * 3 / 4, h = px * 3 / 4;
        SaveDC( dc );
        IntersectClipRect( dc, i ? x + sz.cx * i / FILL_COLS : 0, j ? y + h * j / FILL_ROWS : 0,
                           i == FILL_COLS - 1 ? scr_w : x + sz.cx * (i + 1) / FILL_COLS,
                           j == FILL_ROWS - 1 ? scr_h : y + h * (j + 1) / FILL_ROWS );
        SetTextColor( dc, DIBINDEX( C_FILL + i * FILL_ROWS + j ) );
        TextOutA( dc, x, base, set->title, len );
        RestoreDC( dc, -1 );
    }
    SelectObject( dc, old );
    DeleteObject( f );
}

static void subtitle( HDC dc )
{
    BOOL  large = set->text == TEXT_LARGE;
    int   px = scr_h * (large ? 22 : 15) / 600, base = scr_h * (large ? 513 : 885) / 1000, len = lstrlenA( set->sub );
    int   o = px > 16 ? 2 : 1, x;
    SIZE  sz;
    HFONT f, old;

    if( !len ) return;
    f = fit( dc, set->sub, px, &sz );
    old = (HFONT)SelectObject( dc, f );
    x = left_edge( sz.cx );
    SetTextColor( dc, DIBINDEX( C_SUBDARK ) );
    TextOutA( dc, x + o, base + o, set->sub, len );
    SetTextColor( dc, DIBINDEX( C_SUB ) );
    TextOutA( dc, x, base, set->sub, len );
    SelectObject( dc, old );
    DeleteObject( f );
}

typedef struct { BITMAPINFOHEADER h; RGBQUAD c[256]; } DIB_INFO;

static BOOL make( PICTURE *p, int w, int h, int bits )
{
    static DIB_INFO bi;
    int             i;

    bi.h.biSize = sizeof( bi.h );
    bi.h.biWidth = w;
    bi.h.biHeight = -h;
    bi.h.biPlanes = 1;
    bi.h.biBitCount = (WORD)bits;
    bi.h.biClrUsed = bits == 8 ? p->colours : 16;
    for( i = 0; i < p->colours; i++ ) bi.c[i] = p->rgb[i];
    p->w = w; p->h = h; p->bits = bits;
    p->row = (w * bits + 31) / 32 * 4;
    p->bmp = CreateDIBSection( NULL, (BITMAPINFO *)&bi, DIB_RGB_COLORS, (void **)&p->pix, NULL, 0 );
    return( p->bmp != NULL );
}

/* The 16 colours of every VGA driver. */
static const DWORD vga[16] = { 0x000000, 0x800000, 0x008000, 0x808000, 0x000080, 0x800080, 0x008080, 0xC0C0C0,
                               0x808080, 0xFF0000, 0x00FF00, 0xFFFF00, 0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF };

static int spread( int v, int d )
{
    v += (d * 2 - 15) * 6;
    return( v < 0 ? 0 : v > 255 ? 255 : v );
}

static int nearest( int r, int g, int b )
{
    int i, best = 0;
    long far_off = 0x7FFFFFFF;

    for( i = 0; i < 16; i++ ) {
        int  dr = r - (int)(vga[i] >> 16), dg = g - (int)(vga[i] >> 8 & 255), db = b - (int)(vga[i] & 255);
        long d = 3L * dr * dr + 6L * dg * dg + 2L * db * db;
        if( d < far_off ) { far_off = d; best = i; }
    }
    return( best );
}

/* Dots of the 16 colours in place of the picture's own. */
static BOOL to_vga( PICTURE *p )
{
    static BYTE use[COLOURS][16];
    PICTURE     q;
    int         i, k, x, y;

    for( i = 0; i < p->colours; i++ ) for( k = 0; k < 16; k++ )
        use[i][k] = (BYTE)nearest( spread( p->rgb[i].rgbRed, k ), spread( p->rgb[i].rgbGreen, k ), spread( p->rgb[i].rgbBlue, k ) );
    q.colours = 16;
    for( i = 0; i < 16; i++ ) *(DWORD *)&q.rgb[i] = vga[i];
    if( !make( &q, p->w, p->h, 4 ) ) return( FALSE );
    for( y = 0; y < p->h; y++ ) {
        const BYTE *from = p->pix + y * p->row;
        BYTE       *to = q.pix + y * q.row;
        for( x = 0; x < p->w; x++ ) {
            int c = use[from[x]][dots[y & 3][x & 3]];
            to[x / 2] |= (BYTE)(x & 1 ? c : c << 4);
        }
    }
    DeleteObject( p->bmp );
    *p = q;
    return( TRUE );
}

void pd_size( const PAINT_SET *s, int sw, int sh, int *w, int *h )
{
    int n;

    set = s;
    *w = sw; *h = sh;
    if( s->text != TEXT_NONE || whole( s ) ) return;
    /* Windows copies the piece until the screen is full, so a very narrow one means more copies. */
    n = repeat( sh );
    while( n < 64 ) n *= 2;
    if( n < sw ) *w = n;
}

BOOL pd_draw( const PAINT_SET *s, int w, int h, int sw, int sh, int bits, PICTURE *p )
{
    HDC     dc;
    HGDIOBJ old;
    RECT    r;

    set = s; scr_w = sw; scr_h = sh;
    colour_table( p );
    if( !make( p, w, h, 8 ) ) return( FALSE );
    if( s->pattern == PAT_JULIA ) julia( p );
    else if( !whole( s ) ) fill( p );
    dc = CreateCompatibleDC( NULL );
    if( !dc ) { pd_free( p ); return( FALSE ); }
    old = SelectObject( dc, p->bmp );
    SetBkMode( dc, TRANSPARENT );
    SetTextAlign( dc, TA_BASELINE | TA_LEFT );
    if( s->pattern == PAT_LATTICE || s->pattern == PAT_PENROSE ) {
        SetRect( &r, 0, 0, w, h );
        unit = MulDiv( (40 << s->scale) * ONE, sh, 600 );
        if( s->pattern == PAT_PENROSE ) unit = unit * 5 / 4;
        find_cells();
        cells( dc, &r );
        if( s->pattern == PAT_LATTICE ) lines( dc, &r );
        if( cells_at ) LocalFree( cells_at );
        cells_at = NULL;
        cells_used = cells_room = 0;
    }
    if( s->text != TEXT_NONE ) { title( dc ); subtitle( dc ); }
    GdiFlush();
    SelectObject( dc, old );
    DeleteDC( dc );
    if( bits == 4 && !to_vga( p ) ) { pd_free( p ); return( FALSE ); }
    return( TRUE );
}

void pd_free( PICTURE *p )
{
    if( p->bmp ) DeleteObject( p->bmp );
    p->bmp = NULL;
    p->pix = NULL;
}
