/* The background, drawn with GDI calls only, so a card with a drawing engine does the filling.
 *
 * De Bruijn's pentagrid: five families of parallel lines. The cells between them are convex and
 * are filled a colour at a time; the sum of a cell's five line numbers picks one of five shades. It is
 * the picture of tools/wallpaper/pentagrid.py, except that a cell has one colour, taken at its
 * middle height, where that program changes colour row by row.
 *
 * The cells are worked out once for a screen size and kept, about 13 KB: working them out takes as
 * long as drawing them. Whole numbers only, since a 386 may have no FPU. Fixed point is 16.16. */
#include "paint.h"

typedef long long I64;
#define ONE        65536L
#define TONES      5
#define TONE_MID   2
#define MAX_STEPS  16
#define LINE_STEPS 8
#define FILL_COLS  4
#define FILL_ROWS  8
#define SHADOW_DIM 96       /* out of 256 */
#define SUB_DIM    64
#define MAX_VERT   16

PAINT_SET pd_set;

/* Directions 72 degrees apart, turned 9 so that no family is level or upright. */
static const long cs[5] = {  64729, 10252, -58393, -46341, 29753 };
static const long sn[5] = {  10252, 64729, 29753, -46341, -58393 };
/* Offsets summing to 0 (a regular Penrose tiling), none a whole number. */
static const long gm[5] = { 13107, 19661, 6554, -22938, -16384 };

static int      scr_w, scr_h, steps, deep, kept_bpp, kept_w, kept_h;
static long     unit;                       /* line spacing in pixels, 16.16 */
static HPALETTE pal;
static LOGPALETTE *pal_list;                /* its colours, in order */
static BOOL     in_dib;                     /* drawing into a strip that has those colours */
static HBRUSH   brush[MAX_STEPS][TONES];

/* The kept cells, one after another: corner count, colour, then the corners as pairs of shorts. */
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

/* A colour the card can show exactly. At 256 colours it comes from our palette. At 15 and 16 bits
 * the low bits are cleared, or Windows 95 dithers the brush, which looks grainy and is slower. */
static COLORREF dev( COLORREF c )
{
    int i;

    if( in_dib )
        for( i = 0; i < pal_list->palNumEntries; i++ ) {
            const PALETTEENTRY *e = &pal_list->palPalEntry[i];
            if( RGB( e->peRed, e->peGreen, e->peBlue ) == (c & 0xFFFFFF) ) return( DIBINDEX( i ) );
        }
    if( pal ) return( c | 0x02000000 );
    return( deep ? c : c & 0xF8F8F8 );
}

static COLORREF shade( int step, int tone )
{
    return( scalec( mixc( pd_set.top, pd_set.bottom, step * 256 / steps ), 128 + tone * 40 ) );
}

static COLORREF line_rgb( int step )
{
    COLORREF c = scalec( mixc( pd_set.top, pd_set.bottom, step * 256 / LINE_STEPS ), 128 + TONE_MID * 40 );
    return( mixc( c, pd_set.line, 96 ) );
}

static COLORREF fill_rgb( int col, int row )
{
    return( mixc( mixc( pd_set.title_top, pd_set.title_bottom, row * 256 / (FILL_ROWS - 1) ),
                  pd_set.title_right, col * 115 / (FILL_COLS - 1) ) );
}

/* The pattern's own middle shade behind the lettering, darkened. */
static COLORREF shadow_rgb( int dim )
{
    return( scalec( mixc( pd_set.top, pd_set.bottom, 100 ), dim ) );
}

static void add( LOGPALETTE *lp, COLORREF c )
{
    PALETTEENTRY *e = &lp->palPalEntry[lp->palNumEntries++];
    e->peRed = GetRValue( c ); e->peGreen = GetGValue( c ); e->peBlue = GetBValue( c ); e->peFlags = 0;
}

/* Only the colours the picture uses, so other programs keep the rest of the 256. */
static void make_palette( void )
{
    LOGPALETTE *lp = (LOGPALETTE *)LocalAlloc( LPTR, sizeof( LOGPALETTE ) + 256 * sizeof( PALETTEENTRY ) );
    int         s, t;

    if( !lp ) return;
    lp->palVersion = 0x300;
    add( lp, pd_set.outline );
    add( lp, pd_set.sub_rgb );
    add( lp, shadow_rgb( SHADOW_DIM ) );
    add( lp, shadow_rgb( SUB_DIM ) );
    for( s = 0; s < steps; s++ ) for( t = 0; t < TONES; t++ ) add( lp, shade( s, t ) );
    for( s = 0; s < LINE_STEPS; s++ ) add( lp, line_rgb( s ) );
    for( s = 0; s < FILL_COLS; s++ ) for( t = 0; t < FILL_ROWS; t++ ) add( lp, fill_rgb( s, t ) );
    pal = CreatePalette( lp );
    pal_list = lp;
}

static HBRUSH cell_brush( int step, int tone )
{
    HBRUSH *b = &brush[step][tone];
    if( !*b ) *b = CreateSolidBrush( dev( shade( step, tone ) ) );
    return( *b );
}

static void free_brushes( void )
{
    HBRUSH *b = &brush[0][0];
    int     i;
    for( i = 0; i < MAX_STEPS * TONES; i++ ) if( b[i] ) { DeleteObject( b[i] ); b[i] = NULL; }
}

/* Where two lines cross. Always worked out from the lower family first: neighbouring cells must
 * round a shared corner to the same pixel, or gaps show between them. */
static void corner( VERT *v, int la, int lb )
{
    /* 1 / sin of the angle between two families, by how many steps apart they are. */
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
    s = fdiv( y / n * steps, scr_h );
    s = s < 0 ? 0 : s >= steps ? steps - 1 : s;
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
    for( key = 0; key < steps * TONES; key++ )
        for( i = 0; i < cells_used; i += size ) {
            size = 2 + cells_at[i] * 2;
            if( cells_at[i + 1] == key ) for( k = 0; k < size; k++ ) to[n++] = cells_at[i + k];
        }
    LocalFree( cells_at );
    cells_at = to;
    cells_room = cells_used;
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
    near_r.bottom = r.bottom;
    for( i = 0; i < 4; i++ ) for( j = i + 1; j < 5; j++ )
        for( a = lo[i]; a <= hi[i]; a++ ) for( b = lo[j]; b <= hi[j]; b++ ) {
            corner( &v, LINE_ID( i, a ), LINE_ID( j, b ) );
            if( (v.x >> 16) < near_r.left || (v.x >> 16) > near_r.right ||
                (v.y >> 16) < near_r.top || (v.y >> 16) > near_r.bottom ) continue;
            cell( &r, i, a, j, b );
        }
    if( cells_at ) sort_cells();
}

static void draw_batch( HDC dc, int key, int n )
{
    SelectObject( dc, cell_brush( key / TONES, key % TONES ) );
    PolyPolygon( dc, batch, batch_n, n );
}

/* The cells that touch r, one PolyPolygon a colour. A driver that cannot fill polygons gets a call
 * for every pixel row, so cells that share the call's rows cost less than one at a time. */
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

/* Each grid line is two one-pixel lines side by side: cards draw those, and GDI turns a wide pen
 * into polygons. A piece's ends depend only on the screen, never on the area being painted, so a
 * piece redrawn later covers the same pixels. */
static void lines( HDC dc, const RECT *r )
{
    int s, f, n, lo, hi, k;

    for( s = 0; s < LINE_STEPS; s++ ) {
        int    y0 = scr_h * s / LINE_STEPS, y1 = scr_h * (s + 1) / LINE_STEPS;
        HPEN   pen;
        if( y0 > r->bottom || y1 < r->top ) continue;
        pen = CreatePen( PS_SOLID, 1, dev( line_rgb( s ) ) );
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

static HFONT font( int px )
{
    return( CreateFont( -px, 0, 0, 0, FW_BLACK, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                        CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, VARIABLE_PITCH | FF_SWISS, pd_set.face ) );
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

static void title( HDC dc, const RECT *r )
{
    int   px = scr_h / 5, base = scr_h * 36 / 100 + px * 36 / 100, len = lstrlenA( pd_set.title );
    int   cx = scr_w / 2, i, j, w;
    int   sx = px / 15, sy = px / 12, o = px / 40;
    RECT  box, hit;
    SIZE  sz;
    HFONT f, old;

    if( !len ) return;
    SetRect( &box, 0, base - px, scr_w, base + px / 3 + sy );
    if( !IntersectRect( &hit, &box, r ) ) return;
    f = fit( dc, pd_set.title, px, &sz );
    old = (HFONT)SelectObject( dc, f );
    w = sz.cx;
    SetRect( &box, cx - w / 2, base - px * 3 / 4, cx - w / 2 + w, base );

    /* One text call in one colour: showing the pattern through the shadow needs a clip region of the
     * lettering's shape, and drawing through that takes longer than all the rest. */
    SetTextColor( dc, dev( shadow_rgb( SHADOW_DIM ) ) );
    TextOutA( dc, cx + sx, base + sy, pd_set.title, len );
    SetTextColor( dc, dev( pd_set.outline ) );
    /* The four corners are enough: a stroke is thicker than the gap between the copies. */
    for( i = -1; i <= 1; i += 2 ) for( j = -1; j <= 1; j += 2 )
        TextOutA( dc, cx + i * o, base + j * o, pd_set.title, len );
    /* One text call a tile of the colour blend: the clip is a plain rectangle, which costs little. */
    for( i = 0; i < FILL_COLS; i++ ) for( j = 0; j < FILL_ROWS; j++ ) {
        RECT t;
        int  h = box.bottom - box.top;
        SetRect( &t, i ? box.left + w * i / FILL_COLS : 0, j ? box.top + h * j / FILL_ROWS : 0,
                 i == FILL_COLS - 1 ? scr_w : box.left + w * (i + 1) / FILL_COLS,
                 j == FILL_ROWS - 1 ? scr_h : box.top + h * (j + 1) / FILL_ROWS );
        if( !IntersectRect( &hit, &t, r ) ) continue;
        SaveDC( dc );
        IntersectClipRect( dc, t.left, t.top, t.right, t.bottom );
        SetTextColor( dc, dev( fill_rgb( i, j ) ) );
        TextOutA( dc, cx, base, pd_set.title, len );
        RestoreDC( dc, -1 );
    }
    SelectObject( dc, old );
    DeleteObject( f );
}

static void subtitle( HDC dc, const RECT *r )
{
    int   px = scr_h * 22 / 600, base = scr_h * 513 / 1000, len = lstrlenA( pd_set.sub );
    RECT  box, hit;
    SIZE  sz;
    HFONT f, old;

    if( !len ) return;
    SetRect( &box, 0, base - px, scr_w, base + px / 2 );
    if( !IntersectRect( &hit, &box, r ) ) return;
    f = fit( dc, pd_set.sub, px, &sz );
    old = (HFONT)SelectObject( dc, f );
    SetTextColor( dc, dev( shadow_rgb( SUB_DIM ) ) );
    TextOutA( dc, scr_w / 2 + 2, base + 2, pd_set.sub, len );
    SetTextColor( dc, dev( pd_set.sub_rgb ) );
    TextOutA( dc, scr_w / 2, base, pd_set.sub, len );
    SelectObject( dc, old );
    DeleteObject( f );
}

static void layers( HDC dc, const RECT *r )
{
    if( pal && !in_dib ) { SelectPalette( dc, pal, TRUE ); RealizePalette( dc ); }
    SetBkMode( dc, TRANSPARENT );
    SetTextAlign( dc, TA_BASELINE | TA_CENTER );
    cells( dc, r );
    lines( dc, r );
    title( dc, r );
    subtitle( dc, r );
}

typedef struct { BITMAPINFOHEADER h; RGBQUAD c[256]; } DIB_INFO;
static DIB_INFO *strip_info;
static void     *strip_bits;
static HDC       card_dc;        /* a bitmap of the card's own kind, see show_strip */
static HBITMAP   card_bmp;

/* A strip w pixels wide. With a palette it is a DIB holding our own colours, so Windows draws the
 * shapes into it and the card's driver only copies. ATI's ATIM8.DRV crashes Explorer otherwise:
 * while another program has the palette, it reads 142 bytes of every brush it is given, and some
 * brushes are shorter and lie at the end of their memory block. */
static HBITMAP strip_bitmap( HDC dc, int w )
{
    DIB_INFO *bi;
    int       i;

    if( !pal ) return( CreateCompatibleBitmap( dc, w, pd_set.strip ) );
    strip_info = bi = (DIB_INFO *)LocalAlloc( LPTR, sizeof( *bi ) );
    if( !bi ) return( NULL );
    bi->h.biSize = sizeof( bi->h );
    bi->h.biWidth = w;
    bi->h.biHeight = -pd_set.strip;
    bi->h.biPlanes = 1;
    bi->h.biBitCount = 8;
    for( i = 0; i < pal_list->palNumEntries; i++ ) {
        bi->c[i].rgbRed = pal_list->palPalEntry[i].peRed;
        bi->c[i].rgbGreen = pal_list->palPalEntry[i].peGreen;
        bi->c[i].rgbBlue = pal_list->palPalEntry[i].peBlue;
    }
    return( CreateDIBSection( dc, (BITMAPINFO *)bi, DIB_RGB_COLORS, &strip_bits, NULL, 0 ) );
}

/* over may leave anything selected or clipped in the DC. */
static void draw_over( HDC dc, int x, int y, PAINT_OVER over )
{
    int saved = SaveDC( dc );
    SetViewportOrgEx( dc, x, y, NULL );
    /* Icons are combined with what is behind them by colour number, so they need the system's palette. */
    if( pal ) SelectPalette( dc, GetStockObject( DEFAULT_PALETTE ), TRUE );
    over( dc );
    if( pal ) SelectPalette( dc, pal, TRUE );
    RestoreDC( dc, saved );
}

/* At 256 colours the DIB goes to the screen by way of a bitmap of the card's own kind. Windows 95
 * works out the colours afresh for that copy. Sent straight to the screen, by BitBlt or
 * SetDIBitsToDevice, they come out wrong once another program has used the palette. */
static void show_strip( HDC dc, HDC mem, const RECT *r, int ox, int oy, PAINT_OVER over )
{
    int     w = r->right - r->left, h = r->bottom - r->top;
    HGDIOBJ old;

    if( !pal ) {
        if( over ) draw_over( mem, ox - r->left, oy - r->top, over );
        BitBlt( dc, r->left, r->top, w, h, mem, r->left, r->top, SRCCOPY );
        return;
    }
    GdiFlush();
    SetDIBits( dc, card_bmp, 0, pd_set.strip, strip_bits, (BITMAPINFO *)strip_info, DIB_RGB_COLORS );
    old = SelectObject( card_dc, card_bmp );
    if( over ) draw_over( card_dc, ox - r->left, oy - r->top, over );
    BitBlt( dc, r->left, r->top, w, h, card_dc, 0, 0, SRCCOPY );
    SelectObject( card_dc, old );
}

/* The area in strips, each finished in a bitmap that lasts only for this paint, then sent to the
 * card in one copy. A driver that keeps its own copy of the screen sends the area again after
 * every call, and there are about 70 calls. */
static BOOL by_strips( HDC dc, const RECT *clip, int ox, int oy, PAINT_OVER over )
{
    int     w = clip->right - clip->left, y;
    HDC     mem = CreateCompatibleDC( dc );
    HBITMAP bmp = strip_bitmap( dc, w );
    BOOL    ok = mem && bmp;
    RECT    r;

    if( pal ) {
        card_dc = CreateCompatibleDC( dc );
        card_bmp = CreateCompatibleBitmap( dc, w, pd_set.strip );
        ok = ok && card_dc && card_bmp;
    }

    if( ok ) {
        SaveDC( mem );
        SelectObject( mem, bmp );
        if( pal ) {
            SelectPalette( dc, pal, TRUE );
            RealizePalette( dc );
            SelectPalette( card_dc, pal, TRUE );
            RealizePalette( card_dc );
        }
        for( y = clip->top; y < clip->bottom; y = r.bottom ) {
            SetRect( &r, clip->left, y, clip->right, y + pd_set.strip );
            if( r.bottom > clip->bottom ) r.bottom = clip->bottom;
            if( !RectVisible( dc, &r ) ) continue;
            SetViewportOrgEx( mem, -clip->left, -y, NULL );
            in_dib = pal != NULL;
            layers( mem, &r );
            in_dib = FALSE;
            show_strip( dc, mem, &r, ox, oy, over );
        }
        RestoreDC( mem, -1 );
    }
    if( bmp ) DeleteObject( bmp );
    if( mem ) DeleteDC( mem );
    if( card_dc ) DeleteDC( card_dc );
    if( card_bmp ) DeleteObject( card_bmp );
    card_dc = NULL;
    card_bmp = NULL;
    if( strip_info ) LocalFree( strip_info );
    strip_info = NULL;
    return( ok );
}

void pd_paint( HDC dc, int ox, int oy, PAINT_OVER over )
{
    RECT clip;
    int  bpp = GetDeviceCaps( dc, BITSPIXEL ) * GetDeviceCaps( dc, PLANES );
    int  saved;

    scr_w = GetSystemMetrics( SM_CXSCREEN );
    scr_h = GetSystemMetrics( SM_CYSCREEN );
    unit = MulDiv( 80 * ONE, scr_h, 600 );
    deep = bpp > 16;
    steps = bpp <= 8 ? 8 : MAX_STEPS;
    if( bpp != kept_bpp || scr_w != kept_w || scr_h != kept_h ) {
        pd_free();
        if( GetDeviceCaps( dc, RASTERCAPS ) & RC_PALETTE ) make_palette();
        find_cells();
        kept_bpp = bpp; kept_w = scr_w; kept_h = scr_h;
    }
    saved = SaveDC( dc );
    SetViewportOrgEx( dc, -ox, -oy, NULL );
    if( pal ) { SelectPalette( dc, pal, TRUE ); RealizePalette( dc ); }
    if( GetClipBox( dc, &clip ) != NULLREGION && (!pd_set.strip || !by_strips( dc, &clip, ox, oy, over )) ) {
        layers( dc, &clip );
        if( over ) draw_over( dc, 0, 0, over );
    }
    RestoreDC( dc, saved );
    free_brushes();
}

HPALETTE pd_palette( void )
{
    return( pal );
}

void pd_free( void )
{
    if( pal ) DeleteObject( pal );
    if( pal_list ) LocalFree( pal_list );
    if( cells_at ) LocalFree( cells_at );
    pal = NULL;
    pal_list = NULL;
    cells_at = NULL;
    cells_used = cells_room = kept_bpp = 0;
}

static int number( const char **p )
{
    int v = 0;
    while( **p && (**p < '0' || **p > '9') ) ++*p;
    while( **p >= '0' && **p <= '9' ) v = v * 10 + *(*p)++ - '0';
    return( cap( v ) );
}

static COLORREF colour( const char *ini, const char *key, const char *def )
{
    char        buf[32];
    const char *p = buf;
    int         r, g, b;

    GetPrivateProfileStringA( "paintdesk", key, def, buf, sizeof( buf ), ini );
    r = number( &p ); g = number( &p ); b = number( &p );
    return( RGB( r, g, b ) );
}

void pd_load( const char *ini )
{
#define TEXT_KEY( key, def, to )  GetPrivateProfileStringA( "paintdesk", key, def, to, sizeof( to ), ini )
    TEXT_KEY( "title", "DirectXT", pd_set.title );
    TEXT_KEY( "subtitle", "Windows 95 on an IBM 5160  -  Inboard 386/PC", pd_set.sub );
    TEXT_KEY( "font", "Arial Black", pd_set.face );
    pd_set.top          = colour( ini, "top", "40 52 120" );
    pd_set.bottom       = colour( ini, "bottom", "20 120 130" );
    pd_set.line         = colour( ini, "line", "150 190 230" );
    pd_set.title_top    = colour( ini, "title_top", "255 214 64" );
    pd_set.title_bottom = colour( ini, "title_bottom", "255 92 40" );
    pd_set.title_right  = colour( ini, "title_right", "236 64 122" );
    pd_set.outline      = colour( ini, "outline", "8 10 30" );
    pd_set.strip        = GetPrivateProfileIntA( "paintdesk", "strip", 64, ini );
    pd_set.sub_rgb      = colour( ini, "subtitle_colour", "200 225 245" );
}
