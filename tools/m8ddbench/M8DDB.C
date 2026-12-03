/* M8DDB.EXE - DirectDraw timed the same way under any display driver, so
 * ours and ATI's (or Windows' software DirectDraw behind it) can be set side by
 * side, at 8 or 16 bpp, whatever the desktop is.
 *
 * Each test draws through DirectDraw onto the primary surface, inside a
 * topmost window, for a second in ten slices; the rate is the median slice's.
 * A fixed sequence of the same operation then draws into a cleared area, read
 * back through a lock and hashed: equal hashes mean equal pixels. A test the
 * driver or DirectDraw refuses prints its error instead of a rate.
 *
 *   M8DDB <label>      appends to C:\M8DDB.TXT and exits (about 15 s)
 *   M8DDB fs16 <label>   the same file: 640x480 at 16 bpp, full screen (as
 *                      dxdiag's third DirectDraw test), then the desktop back
 *   M8DDB modex <label>  the same file: 320x200 at 8 bpp, full screen, with
 *                      DDSCL_ALLOWMODEX (DirectDraw's own Mode X or a driver
 *                      mode), then the desktop back
 *   M8DDB pg640 <hogKB> <label>  640x480x8 page-ins under memory pressure (pg640)
 *   M8DDB pg640d <hogKB> <label> the same with every frame a 320x240 picture doubled
 *                                both ways, as Doom 95 shows 320x200 at 640x400
 *
 * tools/m8_bench_compare.py sets two labels' results side by side.
 * Build: wcl386 -q -bt=nt -l=nt_win -ox -fe=M8DDB.EXE M8DDB.C advapi32.lib winmm.lib
 */

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <io.h>
#include <ddraw.h>
#include <mmsystem.h>

#define WIN_W       640
#define WIN_H       480
#define RUN_MS      1000
#define SLICES      10
#define HASH_X      400         /* the area the fixed sequences draw into */
#define HASH_Y      240
#define HASH_W      200
#define HASH_H      200
#define TEST_COUNT  10

typedef HRESULT (WINAPI *DDCREATE)( GUID FAR *, LPDIRECTDRAW FAR *, IUnknown FAR * );
typedef HRESULT (*OP)( int i );

static HWND                 wnd;
static LPDIRECTDRAW         dd;
static LPDIRECTDRAWSURFACE  prim;
static LPDIRECTDRAWSURFACE  vid_s;      /* 64x64, video memory (NULL if none) */
static LPDIRECTDRAWSURFACE  vid_l;      /* 256x256, video memory */
static LPDIRECTDRAWSURFACE  sys_s;      /* 64x64, system memory */
static LPDIRECTDRAWSURFACE  sys_l;      /* 256x256, system memory */
static int                  bpp;        /* bytes a pixel on the primary */
static DWORD                pixmask;    /* all bits of a pixel */
static LARGE_INTEGER        freq;
static unsigned long        rnd = 12345;
static FILE                 *out;
static int                  test_no;

static int r( int n )
{
    rnd = rnd * 1103515245UL + 12345UL;
    return (int)((rnd >> 16) % (unsigned long)n);
}

static DWORD colour( void )
{
    return ((DWORD)r( 65536 ) | ((DWORD)r( 65536 ) << 16)) & pixmask;
}

static double now_ms( void )
{
    LARGE_INTEGER t;

    QueryPerformanceCounter( &t );
    return (double)t.QuadPart * 1000.0 / (double)freq.QuadPart;
}

static void flush_out( void )
{
    fflush( out );
    _commit( fileno( out ) );
}

static HRESULT fill( LPDIRECTDRAWSURFACE s, int x, int y, int w, int h, DWORD c )
{
    DDBLTFX fx;
    RECT    rc;

    memset( &fx, 0, sizeof( fx ) );
    fx.dwSize = sizeof( fx );
    fx.dwFillColor = c;
    SetRect( &rc, x, y, x + w, y + h );
    return( s->lpVtbl->Blt( s, &rc, NULL, NULL, DDBLT_COLORFILL | DDBLT_WAIT, &fx ) );
}

static void clear( void )
{
    fill( prim, 0, 0, WIN_W, WIN_H, pixmask );
}

/* A surface w x h in the given memory, its pixels a fixed pattern. */
static LPDIRECTDRAWSURFACE surface( int w, int h, DWORD where, int seed )
{
    DDSURFACEDESC       sd;
    LPDIRECTDRAWSURFACE s;
    BYTE                *p;
    int                 x;
    int                 y;
    DWORD               c;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    sd.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
    sd.dwWidth = w;
    sd.dwHeight = h;
    sd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | where;
    if( dd->lpVtbl->CreateSurface( dd, &sd, &s, NULL ) != DD_OK ) {
        return( NULL );
    }
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    if( s->lpVtbl->Lock( s, NULL, &sd, DDLOCK_WAIT, NULL ) == DD_OK ) {
        p = (BYTE *)sd.lpSurface;
        for( y = 0; y < h; ++y ) {
            for( x = 0; x < w; ++x ) {
                /* Rings and stripes; 0 at the corners for the colour key. */
                c = (DWORD)(((x ^ y) + seed) * 2654435761UL) >> 8;
                if( (x < 4 && y < 4) || (x * x + y * y) % 97 < 9 ) {
                    c = 0;
                }
                c &= pixmask;
                memcpy( p + y * sd.lPitch + x * bpp, &c, bpp );
            }
        }
        s->lpVtbl->Unlock( s, NULL );
    }
    return( s );
}

/* The same area through GDI, as 24-bit RGB: for a primary DirectDraw will
 * not lock. Hashes from the two readers do not compare with each other. */
static unsigned long hash_gdi( void )
{
    static BYTE         bits[HASH_W * HASH_H * 3];
    BITMAPINFOHEADER    bi;
    HDC                 dc = GetDC( NULL );
    HDC                 m = CreateCompatibleDC( dc );
    HBITMAP             b = CreateCompatibleBitmap( dc, HASH_W, HASH_H );
    HBITMAP             old = SelectObject( m, b );
    unsigned long       h = 2166136261UL;
    int                 i;

    BitBlt( m, 0, 0, HASH_W, HASH_H, dc, HASH_X, HASH_Y, SRCCOPY );
    SelectObject( m, old );
    memset( &bi, 0, sizeof( bi ) );
    bi.biSize = sizeof( bi );
    bi.biWidth = HASH_W;
    bi.biHeight = HASH_H;
    bi.biPlanes = 1;
    bi.biBitCount = 24;
    GetDIBits( m, b, 0, HASH_H, bits, (BITMAPINFO *)&bi, DIB_RGB_COLORS );
    for( i = 0; i < HASH_W * HASH_H * 3; ++i ) {
        h = (h ^ bits[i]) * 16777619UL;
    }
    DeleteObject( b );
    DeleteDC( m );
    ReleaseDC( NULL, dc );
    return( h | 1 );        /* odd: read through GDI */
}

/* FNV-1a over the hash area, read through a lock of the primary. */
static unsigned long hash_area( void )
{
    DDSURFACEDESC   sd;
    RECT            rc;
    unsigned long   h = 2166136261UL;
    BYTE            *p;
    int             x;
    int             y;

    SetRect( &rc, HASH_X, HASH_Y, HASH_X + HASH_W, HASH_Y + HASH_H );
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    if( prim->lpVtbl->Lock( prim, &rc, &sd, DDLOCK_WAIT | DDLOCK_READONLY, NULL ) != DD_OK ) {
        return( hash_gdi() );
    }
    for( y = 0; y < HASH_H; ++y ) {
        p = (BYTE *)sd.lpSurface + y * sd.lPitch;
        for( x = 0; x < HASH_W * bpp; ++x ) {
            h = (h ^ p[x]) * 16777619UL;
        }
    }
    prim->lpVtbl->Unlock( prim, sd.lpSurface );
    return( h & ~1UL );     /* even: read through a lock */
}

/* Our 16 bpp driver only: does the card show what is in its frame buffer
 * (ExtEscape 0x4D3B, as FB16CHK)? Empty under any other driver or depth. */
static const char *card_check( void )
{
    static char buf[48];
    DWORD       o[5];
    HDC         dc = GetDC( NULL );
    int         rc = ExtEscape( dc, 0x4D3B, 0, NULL, sizeof( o ), (LPSTR)o );

    ReleaseDC( NULL, dc );
    if( rc <= 0 ) {
        return( "" );
    }
    sprintf( buf, "  card %lu", o[0] );
    return( buf );
}

static int cmp_double( const void *a, const void *b )
{
    double x = *(const double *)a;
    double y = *(const double *)b;

    return( x < y ? -1 : x > y );
}

static void run( const char *name, OP op, int fixed, int needs )
{
    double  t0;
    double  t;
    double  rate[SLICES];
    double  ts = 0.0;
    double  med;
    long    n = 0;
    long    ns = 0;
    long    least = 0x7FFFFFFFL;
    int     k = 0;
    int     i;
    HRESULT rc;
    char    title[48];

    ++test_no;
    sprintf( title, "M8DDB %d/%d %s", test_no, TEST_COUNT, name );
    SetWindowText( wnd, title );
    fprintf( out, "started %d/%d %s\n", test_no, TEST_COUNT, name );
    flush_out();
    Sleep( 300 );
    if( !needs ) {
        fprintf( out, "%-16s unsupported: no surface  #%d\n", name, test_no );
        flush_out();
        return;
    }
    clear();
    rnd = 12345;
    rc = op( 0 );
    if( rc != DD_OK ) {
        fprintf( out, "%-16s unsupported: %08lx  #%d\n", name, (unsigned long)rc, test_no );
        flush_out();
        return;
    }
    t0 = now_ms();
    do {
        op( (int)n );
        ++n;
        t = now_ms() - t0;
        if( k < SLICES && t >= (double)RUN_MS * (k + 1) / SLICES ) {
            rate[k] = (n - ns) * 1000.0 / (t - ts);
            if( n - ns < least ) {
                least = n - ns;
            }
            ts = t;
            ns = n;
            ++k;
        }
    } while( t < RUN_MS );
    if( k == SLICES && least >= 4 ) {
        qsort( rate, SLICES, sizeof( rate[0] ), cmp_double );
        med = (rate[SLICES / 2 - 1] + rate[SLICES / 2]) / 2.0;
    } else {
        med = n * 1000.0 / t;
    }
    clear();
    rnd = 777;
    for( i = 0; i < fixed; ++i ) {
        op( i );
    }
    fprintf( out, "%-16s %10.2f ops/s %8.3f ms/op  hash %08lx  #%d  pad 0000  med %.2f%s\n", name,
             n * 1000.0 / t, t / n, hash_area(), test_no, med, card_check() );
    flush_out();
}

/* ---------------------------------------------------------------- the tests */

static HRESULT t_fill_small( int i )
{
    return( fill( prim, HASH_X + r( 168 ), HASH_Y + r( 168 ), 32, 32, colour() ) );
}

static HRESULT t_fill_large( int i )
{
    return( fill( prim, HASH_X - 200 + r( 8 ), HASH_Y - 100 + r( 8 ), 392, 292, colour() ) );
}

static HRESULT blt( LPDIRECTDRAWSURFACE s, int w, int h, int x, int y, DWORD flags )
{
    RECT    src;
    RECT    dst;

    SetRect( &src, 0, 0, w, h );
    SetRect( &dst, x, y, x + w, y + h );
    return( prim->lpVtbl->Blt( prim, &dst, s, &src, DDBLT_WAIT | flags, NULL ) );
}

static HRESULT t_vid_small( int i )
{
    return( blt( vid_s, 64, 64, HASH_X + r( 136 ), HASH_Y + r( 136 ), 0 ) );
}

static HRESULT t_vid_large( int i )
{
    return( blt( vid_l, 256, 256, HASH_X - 56 + r( 8 ), HASH_Y - 56 + r( 8 ), 0 ) );
}

static HRESULT t_sys_small( int i )
{
    return( blt( sys_s, 64, 64, HASH_X + r( 136 ), HASH_Y + r( 136 ), 0 ) );
}

static HRESULT t_sys_large( int i )
{
    return( blt( sys_l, 256, 256, HASH_X - 56 + r( 8 ), HASH_Y - 56 + r( 8 ), 0 ) );
}

/* A sprite: the source's colour 0 left as it was. */
static HRESULT t_sprite( int i )
{
    return( blt( vid_s, 64, 64, HASH_X + r( 136 ), HASH_Y + r( 136 ), DDBLT_KEYSRC ) );
}

/* A scroll: the screen copied onto itself, 8 rows up. */
static HRESULT t_scroll( int i )
{
    RECT    src;
    RECT    dst;

    if( i % 16 == 0 ) {
        fill( prim, HASH_X, HASH_Y + 192, 200, 8, colour() );
    }
    SetRect( &src, HASH_X, HASH_Y + 8, HASH_X + 200, HASH_Y + 200 );
    SetRect( &dst, HASH_X, HASH_Y, HASH_X + 200, HASH_Y + 192 );
    return( prim->lpVtbl->Blt( prim, &dst, prim, &src, DDBLT_WAIT, NULL ) );
}

/* A program drawing into the screen itself: lock, write, unlock. */
static HRESULT lock_write( int x, int y, int w, int h )
{
    DDSURFACEDESC   sd;
    RECT            rc;
    HRESULT         res;
    DWORD           c = colour();
    BYTE            *p;
    int             j;
    int             k;

    SetRect( &rc, x, y, x + w, y + h );
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    res = prim->lpVtbl->Lock( prim, &rc, &sd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL );
    if( res != DD_OK ) {
        return( res );
    }
    for( j = 0; j < h; ++j ) {
        p = (BYTE *)sd.lpSurface + j * sd.lPitch;
        for( k = 0; k < w; ++k ) {
            memcpy( p + k * bpp, &c, bpp );
            c = (c * 5 + 1) & pixmask;
        }
    }
    return( prim->lpVtbl->Unlock( prim, sd.lpSurface ) );
}

static HRESULT t_lock_small( int i )
{
    return( lock_write( HASH_X + r( 136 ), HASH_Y + r( 136 ), 64, 64 ) );
}

static HRESULT t_lock_large( int i )
{
    return( lock_write( HASH_X - 200 + r( 8 ), HASH_Y - 100 + r( 8 ), 392, 292 ) );
}

/* ---------------------------------------------------------------- Mode X */

static int  mx_w = 320;
static int  mx_h = 200;
static int  mx_bpp = 8;

static HRESULT t_mx_fill( int i )
{
    return( fill( prim, 0, 0, mx_w, mx_h, colour() ) );
}

/* A software renderer's frame: every byte of the screen written through a lock. */
static HRESULT t_mx_frame( int i )
{
    DDSURFACEDESC   sd;
    HRESULT         res;
    BYTE            *p;
    BYTE            c = (BYTE)r( 256 );
    int             y;
    int             x;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    res = prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL );
    if( res != DD_OK ) {
        return( res );
    }
    for( y = 0; y < mx_h; ++y ) {
        p = (BYTE *)sd.lpSurface + y * sd.lPitch;
        if( bpp == 2 ) {
            for( x = 0; x < mx_w; ++x ) {
                ((WORD *)p)[x] = (WORD)((c << 8) + x * 33 + y * 2049);
            }
        } else {
            for( x = 0; x < mx_w; ++x ) {
                p[x] = (BYTE)(c + x + y);
            }
        }
    }
    return( prim->lpVtbl->Unlock( prim, sd.lpSurface ) );
}

/* dxdiag's full-screen test as DirectDraw emulates its flip: every pixel of
 * the screen written through one lock, all black but a 32x32 white box that
 * moves 4 pixels a frame. */
static HRESULT t_mx_box( int i )
{
    DDSURFACEDESC   sd;
    HRESULT         res;
    BYTE            *p;
    int             bx = 16 + (i * 4) % (mx_w - 64);
    int             by = 16 + (i * 3) % (mx_h - 64);
    int             y;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    res = prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL );
    if( res != DD_OK ) {
        return( res );
    }
    for( y = 0; y < mx_h; ++y ) {
        p = (BYTE *)sd.lpSurface + y * sd.lPitch;
        memset( p, 0, mx_w * bpp );
        if( y >= by && y < by + 32 ) {
            memset( p + bx * bpp, 0xFF, 32 * bpp );
        }
    }
    return( prim->lpVtbl->Unlock( prim, sd.lpSurface ) );
}

/* mx_box's frame with nothing moving: what finding no change costs. */
static HRESULT t_mx_same( int i )
{
    return( t_mx_box( 0 ) );
}

/* A lock of the whole screen and its unlock, nothing written: the fixed cost. */
static HRESULT t_mx_lock( int i )
{
    DDSURFACEDESC   sd;
    HRESULT         res;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    res = prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT, NULL );
    if( res != DD_OK ) {
        return( res );
    }
    return( prim->lpVtbl->Unlock( prim, sd.lpSurface ) );
}

/* FNV-1a over the whole Mode X screen, read through a lock. */
static unsigned long mx_hash( void )
{
    DDSURFACEDESC   sd;
    unsigned long   h = 2166136261UL;
    BYTE            *p;
    int             x;
    int             y;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    /* A failed lock reports its error in place of the hash. */
    h = (unsigned long)prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT | DDLOCK_READONLY, NULL );
    if( h == DDERR_CANTLOCKSURFACE && mx_w == 320 && mx_h == 200 && bpp == 1 ) {
        /* M8DISP's VGA mode: the front of a flip chain is refused, but it is
         * A0000, which this process can read; the hash is the same either way. */
        h = 2166136261UL;
        for( p = (BYTE *)0xA0000; p < (BYTE *)0xA0000 + 64000; ++p ) {
            h = (h ^ *p) * 16777619UL;
        }
        return( h );
    }
    if( h != DD_OK ) {
        return( h );
    }
    h = 2166136261UL;
    for( y = 0; y < mx_h; ++y ) {
        p = (BYTE *)sd.lpSurface + y * sd.lPitch;
        for( x = 0; x < mx_w * bpp; ++x ) {
            h = (h ^ p[x]) * 16777619UL;
        }
    }
    prim->lpVtbl->Unlock( prim, sd.lpSurface );
    return( h );
}

/* A card before each full-screen test, as M8BENCH's n/total: which test
 * runs and what it should look like, for the person watching. */
#define MX_COUNT    7

static const char *mx_what( const char *name )
{
    static const char *const w[][2] = {
        { "mx_fill", "whole screen filled, random colours" },
        { "mx_frame", "every pixel written (software renderer)" },
        { "mx_box", "OLD: box frame written through a lock" },
        { "mx_same", "OLD: the same frame, nothing moves" },
        { "mx_lock", "lock and unlock only, nothing drawn" },
        { "mx_flip", "NEW: clear, box as a fill, flip" },
        { "mx_flipblt", "NEW: clear, box from a sprite, flip" },
    };
    int i;

    for( i = 0; i < (int)(sizeof( w ) / sizeof( w[0] )); ++i ) {
        if( strcmp( w[i][0], name ) == 0 ) {
            return( w[i][1] );
        }
    }
    return( "" );
}

static void mx_title( const char *name )
{
    HDC     dc;
    HFONT   f;
    HFONT   of;
    char    s[64];
    int     h = mx_h / 16;

    if( fill( prim, 0, 0, mx_w, mx_h, 0 ) != DD_OK ||
        prim->lpVtbl->GetDC( prim, &dc ) != DD_OK ) {
        return;
    }
    f = CreateFont( h, 0, 0, 0, FW_BOLD, 0, 0, 0, ANSI_CHARSET, 0, 0, 0, 0, "Arial" );
    of = SelectObject( dc, f );
    SetBkMode( dc, TRANSPARENT );
    SetTextColor( dc, RGB( 255, 255, 0 ) );
    sprintf( s, "%d/%d  %s", test_no, MX_COUNT, name );
    TextOut( dc, h, mx_h / 2 - 2 * h, s, strlen( s ) );
    TextOut( dc, h, mx_h / 2, mx_what( name ), strlen( mx_what( name ) ) );
    SelectObject( dc, of );
    DeleteObject( f );
    prim->lpVtbl->ReleaseDC( prim, dc );
    Sleep( 1500 );
}

static void mx_run( const char *name, OP op, int fixed )
{
    double          t0;
    double          t;
    long            n = 0;
    int             i;
    HRESULT         rc;
    unsigned long   h;

    ++test_no;
    fprintf( out, "started %d %s\n", test_no, name );
    flush_out();
    mx_title( name );
    rnd = 12345;
    rc = op( 0 );
    if( rc != DD_OK ) {
        fprintf( out, "%-16s unsupported: %08lx  #%d\n", name, (unsigned long)rc, test_no );
        flush_out();
        return;
    }
    t0 = now_ms();
    do {
        op( (int)n );
        ++n;
        t = now_ms() - t0;
    } while( t < RUN_MS );
    rnd = 777;
    for( i = 0; i < fixed; ++i ) {
        op( i );
    }
    /* The hash's lock first: it puts the whole frame in RAM, which the card
     * check compares with. */
    h = mx_hash();
    fprintf( out, "%-16s %10.2f ops/s %8.3f ms/op  hash %08lx  #%d  pad 0000  med %.2f%s\n", name,
             n * 1000.0 / t, t / n, h, test_no, n * 1000.0 / t, card_check() );
    flush_out();
}

/* dxdiag's full-screen test as it is written: a flipping primary, the back
 * buffer cleared, a 32x32 white box drawn in it moving 4 pixels a frame, then
 * a flip. mx_flip draws the box as a fill, mx_flipblt copies it from a
 * system-memory sprite. */
static LPDIRECTDRAWSURFACE  mx_back;
static LPDIRECTDRAWSURFACE  mx_sprite;

static HRESULT mx_flip_frame( int i, int blt )
{
    HRESULT res;
    RECT    rc;
    int     bx = 16 + (i * 4) % (mx_w - 64);
    int     by = 16 + (i * 3) % (mx_h - 64);

    res = fill( mx_back, 0, 0, mx_w, mx_h, 0 );
    if( res != DD_OK ) {
        return( res );
    }
    if( blt ) {
        SetRect( &rc, bx, by, bx + 32, by + 32 );
        res = mx_back->lpVtbl->Blt( mx_back, &rc, mx_sprite, NULL, DDBLT_WAIT, NULL );
    } else {
        res = fill( mx_back, bx, by, 32, 32, pixmask );
    }
    if( res != DD_OK ) {
        return( res );
    }
    return( prim->lpVtbl->Flip( prim, NULL, DDFLIP_WAIT ) );
}

static HRESULT t_mx_flip( int i )
{
    return( mx_flip_frame( i, 0 ) );
}

static HRESULT t_mx_flipblt( int i )
{
    return( mx_flip_frame( i, 1 ) );
}

/* The back buffer's memory, from a read-only lock. */
static void *mx_back_mem( void )
{
    DDSURFACEDESC   sd;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    if( mx_back->lpVtbl->Lock( mx_back, NULL, &sd, DDLOCK_WAIT | DDLOCK_READONLY, NULL ) != DD_OK ) {
        return( NULL );
    }
    mx_back->lpVtbl->Unlock( mx_back, sd.lpSurface );
    return( sd.lpSurface );
}

static void mx_flips( void )
{
    DDSURFACEDESC   sd;
    DDSCAPS         caps;
    HRESULT         res;
    void            *m0;

    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    sd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
    sd.dwBackBufferCount = 1;
    res = dd->lpVtbl->CreateSurface( dd, &sd, &prim, NULL );
    fprintf( out, "flipchain %08lx\n", (unsigned long)res );
    flush_out();
    if( res != DD_OK ) {
        return;
    }
    caps.dwCaps = DDSCAPS_BACKBUFFER;
    res = prim->lpVtbl->GetAttachedSurface( prim, &caps, &mx_back );
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    if( res == DD_OK ) {
        mx_back->lpVtbl->GetSurfaceDesc( mx_back, &sd );
    }
    mx_sprite = surface( 32, 32, DDSCAPS_SYSTEMMEMORY, 0 );
    if( mx_sprite != NULL ) {
        fill( mx_sprite, 0, 0, 32, 32, pixmask );
    }
    fprintf( out, "back %08lx caps %08lx  sprite %s\n", (unsigned long)res, sd.ddsCaps.dwCaps,
             mx_sprite != NULL ? "ok" : "none" );
    if( res == DD_OK ) {
        m0 = mx_back_mem();
        res = prim->lpVtbl->Flip( prim, NULL, DDFLIP_WAIT );
        fprintf( out, "flip %08lx  back memory %p -> %p\n", (unsigned long)res, m0, mx_back_mem() );
        flush_out();
        mx_run( "mx_flip", t_mx_flip, 4 );
        if( mx_sprite != NULL ) {
            mx_run( "mx_flipblt", t_mx_flipblt, 4 );
        }
        mx_back->lpVtbl->Release( mx_back );
    }
    if( mx_sprite != NULL ) {
        mx_sprite->lpVtbl->Release( mx_sprite );
    }
    prim->lpVtbl->Release( prim );
}

/* Every mode DirectDraw offers, with Mode X flagged. */
static HRESULT WINAPI mx_mode( LPDDSURFACEDESC d, LPVOID ctx )
{
    fprintf( out, "mode %lux%lux%lu%s\n", d->dwWidth, d->dwHeight,
             d->ddpfPixelFormat.dwRGBBitCount,
             (d->ddsCaps.dwCaps & DDSCAPS_MODEX) ? " modex" : "" );
    return( DDENUMRET_OK );
}

/* A second of a 440 Hz square wave, 8-bit mono at 22050 Hz, as a WAV in memory:
 * modexs plays it looped through the sound card's driver while modex runs, as a
 * game's sound would (DMA on the card while the screen is written). */
#define SND_RATE    22050
static BYTE snd_wav[44 + SND_RATE];

static void snd_start( void )
{
    DWORD   *d = (DWORD *)snd_wav;
    int     i;

    memcpy( snd_wav, "RIFF", 4 );
    d[1] = 36 + SND_RATE;
    memcpy( snd_wav + 8, "WAVEfmt ", 8 );
    d[4] = 16;
    *(WORD *)(snd_wav + 20) = 1;                /* PCM */
    *(WORD *)(snd_wav + 22) = 1;                /* mono */
    d[6] = SND_RATE;
    d[7] = SND_RATE;
    *(WORD *)(snd_wav + 32) = 1;
    *(WORD *)(snd_wav + 34) = 8;
    memcpy( snd_wav + 36, "data", 4 );
    d[10] = SND_RATE;
    for( i = 0; i < SND_RATE; ++i ) {
        snd_wav[44 + i] = (BYTE)(((i * 440 / SND_RATE) & 1) ? 0xA0 : 0x60);
    }
    fprintf( out, "sound %d\n", (int)PlaySound( (LPCSTR)snd_wav, NULL, SND_MEMORY | SND_ASYNC | SND_LOOP ) );
    flush_out();
}

/* DirectSound, declared here (no dsound.h in this compiler): only the calls used. */
typedef struct DSB DSB;
typedef struct {
    HRESULT (WINAPI *QueryInterface)( DSB *, REFIID, LPVOID * );
    ULONG   (WINAPI *AddRef)( DSB * );
    ULONG   (WINAPI *Release)( DSB * );
    HRESULT (WINAPI *GetCaps)( DSB *, LPVOID );
    HRESULT (WINAPI *GetCurrentPosition)( DSB *, LPDWORD, LPDWORD );
    HRESULT (WINAPI *GetFormat)( DSB *, LPVOID, DWORD, LPDWORD );
    HRESULT (WINAPI *GetVolume)( DSB *, LPLONG );
    HRESULT (WINAPI *GetPan)( DSB *, LPLONG );
    HRESULT (WINAPI *GetFrequency)( DSB *, LPDWORD );
    HRESULT (WINAPI *GetStatus)( DSB *, LPDWORD );
    HRESULT (WINAPI *Initialize)( DSB *, LPVOID, LPVOID );
    HRESULT (WINAPI *Lock)( DSB *, DWORD, DWORD, LPVOID *, LPDWORD, LPVOID *, LPDWORD, DWORD );
    HRESULT (WINAPI *Play)( DSB *, DWORD, DWORD, DWORD );
    HRESULT (WINAPI *SetCurrentPosition)( DSB *, DWORD );
    HRESULT (WINAPI *SetFormat)( DSB *, LPVOID );
    HRESULT (WINAPI *SetVolume)( DSB *, LONG );
    HRESULT (WINAPI *SetPan)( DSB *, LONG );
    HRESULT (WINAPI *SetFrequency)( DSB *, DWORD );
    HRESULT (WINAPI *Stop)( DSB * );
    HRESULT (WINAPI *Unlock)( DSB *, LPVOID, DWORD, LPVOID, DWORD );
    HRESULT (WINAPI *Restore)( DSB * );
} DSBVT;
struct DSB { DSBVT *v; };
typedef struct DS DS;
typedef struct {
    HRESULT (WINAPI *QueryInterface)( DS *, REFIID, LPVOID * );
    ULONG   (WINAPI *AddRef)( DS * );
    ULONG   (WINAPI *Release)( DS * );
    HRESULT (WINAPI *CreateSoundBuffer)( DS *, LPVOID, DSB **, LPVOID );
    HRESULT (WINAPI *GetCaps)( DS *, LPVOID );
    HRESULT (WINAPI *DuplicateSoundBuffer)( DS *, DSB *, DSB ** );
    HRESULT (WINAPI *SetCooperativeLevel)( DS *, HWND, DWORD );
} DSVT;
struct DS { DSVT *v; };
typedef struct {
    DWORD           dwSize;
    DWORD           dwFlags;
    DWORD           dwBufferBytes;
    DWORD           dwReserved;
    WAVEFORMATEX    *lpwfxFormat;
} DSBDESC;
#define DS_RATE     11025
#define DSBCAPS_PRIMARYBUFFER   0x1
static DS       *ds;
static DSB      *ds_prim;
static DWORD    ds_rate = DS_RATE;
static DSB      *ds_loop;
static DSB      *ds_shot;
static volatile int ds_run;

static DSB *ds_buffer( DWORD bytes, int tone )
{
    WAVEFORMATEX    wf;
    DSBDESC         d;
    DSB             *b = NULL;
    LPVOID          p1;
    LPVOID          p2;
    DWORD           n1;
    DWORD           n2;
    DWORD           i;

    memset( &wf, 0, sizeof( wf ) );
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 1;
    wf.nSamplesPerSec = ds_rate;
    wf.nAvgBytesPerSec = ds_rate;
    wf.nBlockAlign = 1;
    wf.wBitsPerSample = 8;
    memset( &d, 0, sizeof( d ) );
    d.dwSize = sizeof( d );
    d.dwBufferBytes = bytes;
    d.lpwfxFormat = &wf;
    if( ds->v->CreateSoundBuffer( ds, &d, &b, NULL ) != 0 || b == NULL ) {
        return( NULL );
    }
    if( b->v->Lock( b, 0, bytes, &p1, &n1, &p2, &n2, 0 ) == 0 ) {
        for( i = 0; i < n1; ++i ) {
            ((BYTE *)p1)[i] = (BYTE)(((i * tone / ds_rate) & 1) ? 0x98 : 0x68);
        }
        b->v->Unlock( b, p1, n1, p2, n2 );
    }
    return( b );
}

/* Game-style effects: a short buffer started again every 100 ms. */
static DWORD WINAPI ds_shots( LPVOID unused )
{
    (void)unused;
    while( ds_run ) {
        if( ds_shot != NULL ) {
            ds_shot->v->SetCurrentPosition( ds_shot, 0 );
            ds_shot->v->Play( ds_shot, 0, 0, 0 );
        }
        Sleep( 100 );
    }
    return( 0 );
}

/* The primary buffer: its format is what the emulation sends to waveOut and the SB Pro's DMA
 * moves. Left alone, DSOUND picks 22 kHz 8-bit stereo, twice PlaySound's bytes. */
static void ds_primary( int setfmt, int coop )
{
    WAVEFORMATEX    wf;
    DSBDESC         d;
    DWORD           n = 0;

    memset( &d, 0, sizeof( d ) );
    d.dwSize = sizeof( d );
    d.dwFlags = DSBCAPS_PRIMARYBUFFER;
    if( ds->v->CreateSoundBuffer( ds, &d, &ds_prim, NULL ) != 0 ) {
        ds_prim = NULL;
        fprintf( out, "dsound no primary\n" );
        return;
    }
    if( setfmt ) {
        memset( &wf, 0, sizeof( wf ) );
        wf.wFormatTag = WAVE_FORMAT_PCM;
        wf.nChannels = 1;
        wf.nSamplesPerSec = 22050;
        wf.nAvgBytesPerSec = 22050;
        wf.nBlockAlign = 1;
        wf.wBitsPerSample = 8;
        fprintf( out, "dsound setformat %08lx\n",(unsigned long)ds_prim->v->SetFormat( ds_prim, &wf ) );
    }
    memset( &wf, 0, sizeof( wf ) );
    ds_prim->v->GetFormat( ds_prim, &wf, sizeof( wf ), &n );
    fprintf( out, "dsound coop %d  primary %lu Hz  %u bit  %u ch\n", coop,
             (unsigned long)wf.nSamplesPerSec, wf.wBitsPerSample, wf.nChannels );
}

/* mode 0: secondaries at 11 kHz, primary left at DSOUND's default (modexd).
 * mode 1: secondaries and primary all 22 kHz 8-bit mono, PlaySound's bytes (modexdf).
 * mode 2: primary at 22 kHz 8-bit mono playing, no secondaries: the emulation's cost with
 *         nothing to mix. Emulated DSOUND refuses DSSCL_WRITEPRIMARY, so this is the nearest
 *         (modexdp).
 * mode 3: secondaries created, nothing played: DSOUND open and idle (modexdi). */
static void ds_start( int mode )
{
    HMODULE m = LoadLibrary( "DSOUND.DLL" );
    HRESULT (WINAPI *create)( LPVOID, DS **, LPVOID );
    HRESULT r = -1;
    DWORD   id;

    create = m ? (HRESULT (WINAPI *)( LPVOID, DS **, LPVOID ))GetProcAddress( m, "DirectSoundCreate" ) : NULL;
    if( create != NULL && (r = create( NULL, &ds, NULL )) == 0 ) {
        DWORD caps[24];                                         /* DSCAPS, DirectX 5+ */

        memset( caps, 0, sizeof( caps ) );
        caps[0] = sizeof( caps );
        /* EMULDRIVER (20h) set: DSOUND's own emulation, no driver of ours */
        fprintf( out, "dsound caps %08lx  flags %08lx\n",
                 (unsigned long)ds->v->GetCaps( ds, caps ), (unsigned long)caps[1] );
        r = ds->v->SetCooperativeLevel( ds, wnd, 2 );           /* DSSCL_PRIORITY */
        ds_primary( mode == 1 || mode == 2, 2 );
        if( mode == 2 ) {
            if( ds_prim != NULL ) {
                fprintf( out, "dsound primary play %08lx\n",
                         (unsigned long)ds_prim->v->Play( ds_prim, 0, 0, 1 ) );
            }
        } else {
            ds_rate = mode == 1 ? 22050 : DS_RATE;
            ds_loop = ds_buffer( ds_rate, 440 );
            ds_shot = ds_buffer( ds_rate / 8, 1200 );
            if( mode == 3 ) {
                /* nothing played */
            } else if( ds_loop != NULL ) {
                ds_loop->v->Play( ds_loop, 0, 0, 1 );            /* DSBPLAY_LOOPING */
            }
            if( mode != 3 ) {
                ds_run = 1;
                CreateThread( NULL, 0, ds_shots, NULL, 0, &id );
            }
        }
    }
    fprintf( out, "dsound %08lx  loop %d  shot %d\n",(unsigned long)r, ds_loop != NULL, ds_shot != NULL );
    flush_out();
}

static void ds_stop( void )
{
    ds_run = 0;
    Sleep( 300 );
    if( ds_loop != NULL ) {
        ds_loop->v->Stop( ds_loop );
        ds_loop->v->Release( ds_loop );
    }
    if( ds_shot != NULL ) {
        ds_shot->v->Release( ds_shot );
    }
    if( ds_prim != NULL ) {
        ds_prim->v->Stop( ds_prim );
        ds_prim->v->Release( ds_prim );
    }
    if( ds != NULL ) {
        ds->v->Release( ds );
    }
}

/* GDI on the primary (GetDC(NULL)) must reach A0000 in 320x200 on the VGA half: a whiteness
 * rectangle 100x50 at (50,50) on a cleared screen, then the 0xFF pixels counted in it and
 * outside it through a lock. Expect 5000 and 0. */
static void mx_gdi_probe( void )
{
    DDSURFACEDESC   sd;
    HDC             dc;
    BYTE            *p;
    long            in = 0;
    long            out_n = 0;
    int             x;
    int             y;

    if( fill( prim, 0, 0, mx_w, mx_h, 0 ) != DD_OK ) {
        fprintf( out, "gdi_primary fill failed\n" );
        return;
    }
    dc = GetDC( NULL );
    PatBlt( dc, 50, 50, 100, 50, WHITENESS );
    ReleaseDC( NULL, dc );
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    if( prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT, NULL ) != DD_OK ) {
        fprintf( out, "gdi_primary lock failed\n" );
        return;
    }
    for( y = 0; y < mx_h; ++y ) {
        p = (BYTE *)sd.lpSurface + (long)y * sd.lPitch;
        for( x = 0; x < mx_w; ++x ) {
            if( p[x * bpp] == 0xFF ) {
                if( x >= 50 && x < 150 && y >= 50 && y < 100 ) {
                    ++in;
                } else {
                    ++out_n;
                }
            }
        }
    }
    prim->lpVtbl->Unlock( prim, sd.lpSurface );
    fprintf( out, "gdi_primary in %ld of 5000  outside %ld\n", in, out_n );
    flush_out();
}

static int modex( const char *label )
{
    DDSURFACEDESC   sd;
    PALETTEENTRY    pe[256];
    LPDIRECTDRAWPALETTE pal;
    HRESULT         res;
    int             i;

    fprintf( out, "== %s  fullscreen  %dx%dx%d  %d ms  directdraw\n", label, mx_w, mx_h, mx_bpp,
             RUN_MS );
    res = dd->lpVtbl->SetCooperativeLevel( dd, wnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN |
                                           DDSCL_ALLOWMODEX );
    fprintf( out, "coop %08lx\n", (unsigned long)res );
    dd->lpVtbl->EnumDisplayModes( dd, 0, NULL, NULL, mx_mode );
    flush_out();
    res = dd->lpVtbl->SetDisplayMode( dd, mx_w, mx_h, mx_bpp );
    fprintf( out, "setmode %08lx\n", (unsigned long)res );
    flush_out();
    if( res != DD_OK ) {
        return( 1 );
    }
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    sd.dwFlags = DDSD_CAPS;
    sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    res = dd->lpVtbl->CreateSurface( dd, &sd, &prim, NULL );
    fprintf( out, "primary %08lx\n", (unsigned long)res );
    flush_out();
    if( res == DD_OK ) {
        memset( &sd, 0, sizeof( sd ) );
        sd.dwSize = sizeof( sd );
        fprintf( out, "getdesc\n" );
        flush_out();
        res = prim->lpVtbl->GetSurfaceDesc( prim, &sd );
        fprintf( out, "surface %08lx caps %08lx  pitch %ld  %lux%lu  mem %08lx\n", (unsigned long)res,
                 sd.ddsCaps.dwCaps, sd.lPitch, sd.dwWidth, sd.dwHeight, (unsigned long)sd.lpSurface );
        flush_out();
        memset( &sd, 0, sizeof( sd ) );
        sd.dwSize = sizeof( sd );
        res = prim->lpVtbl->Lock( prim, NULL, &sd, DDLOCK_WAIT, NULL );
        fprintf( out, "lock %08lx  mem %08lx  pitch %ld  %lux%lu\n", (unsigned long)res,
                 (unsigned long)sd.lpSurface, sd.lPitch, sd.dwWidth, sd.dwHeight );
        flush_out();
        if( res == DD_OK ) {
            prim->lpVtbl->Unlock( prim, sd.lpSurface );
        }
        for( i = 0; i < 256; ++i ) {
            pe[i].peRed = (BYTE)i;
            pe[i].peGreen = (BYTE)(255 - i);
            pe[i].peBlue = (BYTE)(i * 3);
            pe[i].peFlags = 0;
        }
        /* A label starting "nopal" leaves the palette alone, to separate a
         * palette fault from a drawing one. */
        res = strncmp( label, "nopal", 5 ) == 0 ? DDERR_GENERIC :
              dd->lpVtbl->CreatePalette( dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL );
        fprintf( out, "palette %08lx\n", (unsigned long)res );
        flush_out();
        if( res == DD_OK ) {
            res = prim->lpVtbl->SetPalette( prim, pal );
            fprintf( out, "setpalette %08lx\n", (unsigned long)res );
            flush_out();
        }
        bpp = mx_bpp / 8;
        pixmask = bpp == 2 ? 0xFFFF : 0xFF;
        mx_gdi_probe();
        mx_run( "mx_fill", t_mx_fill, 4 );
        mx_run( "mx_frame", t_mx_frame, 2 );
        mx_run( "mx_box", t_mx_box, 4 );
        mx_run( "mx_same", t_mx_same, 2 );
        mx_run( "mx_lock", t_mx_lock, 2 );
        prim->lpVtbl->Release( prim );
        mx_flips();
    }
    res = dd->lpVtbl->RestoreDisplayMode( dd );
    fprintf( out, "restore %08lx\n", (unsigned long)res );
    dd->lpVtbl->SetCooperativeLevel( dd, wnd, DDSCL_NORMAL );
    fprintf( out, "\n" );
    flush_out();
    return( 0 );
}

/* VMM page-ins so far (System Monitor's counter); 0 if unreadable. */
static DWORD pageins( void )
{
    static HKEY h;
    DWORD       v = 0;
    DWORD       type;
    DWORD       size = sizeof( v );

    if( h == NULL ) {
        HKEY s;

        /* StatData only counts once StartStat has been read. */
        if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StartStat", 0, KEY_READ, &s ) == ERROR_SUCCESS ) {
            RegQueryValueEx( s, "VMM\\cPageIns", NULL, &type, (BYTE *)&v, &size );
            RegCloseKey( s );
        }
        if( RegOpenKeyEx( HKEY_DYN_DATA, "PerfStats\\StatData", 0, KEY_READ, &h ) != ERROR_SUCCESS ) {
            h = NULL;
            return( 0 );
        }
        size = sizeof( v );
    }
    RegQueryValueEx( h, "VMM\\cPageIns", NULL, &type, (BYTE *)&v, &size );
    return( v );
}

/* A stand-in for Doom 95 at 640x480x8, to find where paging starts without a person
 * playing: a two-page flip chain; each frame is drawn into the program's own 300 KB
 * buffer and copied into the back page through five band Locks, as Doom's ~5 Lock/Unlock
 * pairs a Flip; `hog_kb` more of the program's memory is touched every frame as a game's
 * heap would be. Every row changes every frame, with many runs a row, so the driver sends
 * pixels as it does for Doom. */
#define PG_W        640
#define PG_H        480
#define PG_BANDS    5
#define PG_MS       15000

static int pg640( int hog_kb, const char *label, int dbl )
{
    DDSURFACEDESC       sd;
    DDSCAPS             caps;
    PALETTEENTRY        pe[256];
    LPDIRECTDRAWPALETTE pal;
    LPDIRECTDRAWSURFACE back = NULL;
    HRESULT             res;
    MEMORYSTATUS        ms0;
    MEMORYSTATUS        ms1;
    BYTE                *buf;
    BYTE                *hog = NULL;
    BYTE                ramp[2048];
    DWORD               t0;
    DWORD               t;
    DWORD               p0;
    DWORD               p1;
    DWORD               frames = 0;
    DWORD               locks = 0;
    DWORD               fails = 0;
    DWORD               k;
    int                 b;
    int                 y;

    for( y = 0; y < (int)sizeof( ramp ); ++y ) {
        ramp[y] = (BYTE)((y * 7) ^ (y >> 3));
    }
    buf = (BYTE *)VirtualAlloc( NULL, PG_W * PG_H, MEM_COMMIT, PAGE_READWRITE );
    if( hog_kb > 0 ) {
        hog = (BYTE *)VirtualAlloc( NULL, (DWORD)hog_kb * 1024, MEM_COMMIT, PAGE_READWRITE );
    }
    fprintf( out, "== %s  pg640%s  hog %d KB%s  %d ms\n", label, dbl ? " doubled" : "", hog_kb,
             hog_kb > 0 && hog == NULL ? " (alloc failed)" : "", PG_MS );
    if( buf == NULL ) {
        fprintf( out, "no buffer\n\n" );
        return( 1 );
    }
    ms0.dwLength = sizeof( ms0 );
    GlobalMemoryStatus( &ms0 );
    res = dd->lpVtbl->SetCooperativeLevel( dd, wnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN );
    if( res == DD_OK ) {
        res = dd->lpVtbl->SetDisplayMode( dd, PG_W, PG_H, 8 );
    }
    fprintf( out, "setmode %08lx\n", (unsigned long)res );
    flush_out();
    if( res != DD_OK ) {
        return( 1 );
    }
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    sd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
    sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX;
    sd.dwBackBufferCount = 1;
    res = dd->lpVtbl->CreateSurface( dd, &sd, &prim, NULL );
    if( res == DD_OK ) {
        caps.dwCaps = DDSCAPS_BACKBUFFER;
        res = prim->lpVtbl->GetAttachedSurface( prim, &caps, &back );
    }
    fprintf( out, "flipchain %08lx\n", (unsigned long)res );
    flush_out();
    if( res == DD_OK ) {
        for( k = 0; k < 256; ++k ) {
            pe[k].peRed = (BYTE)k;
            pe[k].peGreen = (BYTE)(255 - k);
            pe[k].peBlue = (BYTE)(k * 3);
            pe[k].peFlags = 0;
        }
        if( dd->lpVtbl->CreatePalette( dd, DDPCAPS_8BIT | DDPCAPS_ALLOW256, pe, &pal, NULL ) == DD_OK ) {
            prim->lpVtbl->SetPalette( prim, pal );
        }
        p0 = pageins();
        t0 = timeGetTime();
        do {
            for( y = 0; y < PG_H; ++y ) {
                BYTE *row = buf + (DWORD)y * PG_W;

                if( !dbl ) {
                    memcpy( row, ramp + ((y + frames * 3) & 1023), PG_W );
                } else if( y & 1 ) {
                    memcpy( row, row - PG_W, PG_W );
                } else {
                    const BYTE  *src = ramp + ((y / 2 + frames * 3) & 1023);
                    int         x;

                    for( x = 0; x < PG_W / 2; ++x ) {
                        row[x * 2] = row[x * 2 + 1] = src[x];
                    }
                }
            }
            for( k = 0; hog != NULL && k < (DWORD)hog_kb * 1024; k += 4096 ) {
                ++hog[k];
            }
            for( b = 0; b < PG_BANDS; ++b ) {
                RECT r;

                r.left = 0;
                r.right = PG_W;
                r.top = b * (PG_H / PG_BANDS);
                r.bottom = r.top + PG_H / PG_BANDS;
                memset( &sd, 0, sizeof( sd ) );
                sd.dwSize = sizeof( sd );
                if( back->lpVtbl->Lock( back, &r, &sd, DDLOCK_WAIT, NULL ) != DD_OK ) {
                    ++fails;
                    continue;
                }
                for( y = 0; y < PG_H / PG_BANDS; ++y ) {
                    memcpy( (BYTE *)sd.lpSurface + y * sd.lPitch, buf + (DWORD)(r.top + y) * PG_W, PG_W );
                }
                back->lpVtbl->Unlock( back, sd.lpSurface );
                ++locks;
            }
            prim->lpVtbl->Flip( prim, NULL, DDFLIP_WAIT );
            ++frames;
            t = timeGetTime() - t0;
        } while( t < PG_MS );
        p1 = pageins();
        ms1.dwLength = sizeof( ms1 );
        GlobalMemoryStatus( &ms1 );
        fprintf( out, "frames %lu  locks %lu  fails %lu  fps100 %lu  pageins %lu  per lock x100 %lu\n",
                 frames, locks, fails, frames * 100000UL / t, p1 - p0,
                 locks ? (p1 - p0) * 100UL / locks : 0UL );
        fprintf( out, "availphys KB before %lu  during %lu  load %lu%%\n", ms0.dwAvailPhys / 1024,
                 ms1.dwAvailPhys / 1024, ms1.dwMemoryLoad );
        back->lpVtbl->Release( back );
        prim->lpVtbl->Release( prim );
    }
    res = dd->lpVtbl->RestoreDisplayMode( dd );
    dd->lpVtbl->SetCooperativeLevel( dd, wnd, DDSCL_NORMAL );
    fprintf( out, "restore %08lx\n\n", (unsigned long)res );
    flush_out();
    if( hog != NULL ) {
        VirtualFree( hog, 0, MEM_RELEASE );
    }
    VirtualFree( buf, 0, MEM_RELEASE );
    return( 0 );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show )
{
    WNDCLASS        wc;
    SYSTEMTIME      st;
    HMODULE         lib;
    DDCREATE        create;
    DDSURFACEDESC   sd;
    DDCOLORKEY      key;
    HRESULT         res;
    HDC             dc;
    char            drv[64] = "?";
    int             i;

    QueryPerformanceFrequency( &freq );
    memset( &wc, 0, sizeof( wc ) );
    wc.lpfnWndProc = DefWindowProc;
    wc.hInstance = inst;
    wc.hbrBackground = (HBRUSH)GetStockObject( WHITE_BRUSH );
    wc.lpszClassName = "M8DDBench";
    RegisterClass( &wc );
    wnd = CreateWindowEx( WS_EX_TOPMOST, "M8DDBench", "M8DDBENCH", WS_POPUP | WS_VISIBLE, 0, 0,
                          WIN_W, WIN_H, NULL, NULL, inst, NULL );
    UpdateWindow( wnd );
    out = fopen( "C:\\M8DDB.TXT", "a" );
    if( out == NULL ) {
        return 1;
    }
    GetLocalTime( &st );
    {
        HKEY    k;
        DWORD   n = sizeof( drv );

        if( RegOpenKeyEx( HKEY_LOCAL_MACHINE,
                          "System\\CurrentControlSet\\Services\\Class\\Display\\0000\\DEFAULT",
                          0, KEY_READ, &k ) == ERROR_SUCCESS ) {
            RegQueryValueEx( k, "drv", NULL, NULL, (LPBYTE)drv, &n );
            RegCloseKey( k );
        }
    }
    dc = GetDC( wnd );
    fprintf( out, "== %s  driver %s  %dx%dx%d  %04d-%02d-%02d %02d:%02d  %d ms  directdraw\n",
             cmd[0] ? cmd : "-", drv, GetDeviceCaps( dc, HORZRES ), GetDeviceCaps( dc, VERTRES ),
             GetDeviceCaps( dc, BITSPIXEL ), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute,
             RUN_MS );
    ReleaseDC( wnd, dc );
    flush_out();

    lib = LoadLibrary( "DDRAW.DLL" );
    create = lib == NULL ? NULL : (DDCREATE)GetProcAddress( lib, "DirectDrawCreate" );
    res = create == NULL ? DDERR_GENERIC : create( NULL, &dd, NULL );
    if( res != DD_OK ) {
        fprintf( out, "no DirectDraw: %08lx\n\n", (unsigned long)res );
        fclose( out );
        return 1;
    }
    {
        DDCAPS  hw;
        DDCAPS  hel;

        memset( &hw, 0, sizeof( hw ) );
        memset( &hel, 0, sizeof( hel ) );
        hw.dwSize = sizeof( hw );
        hel.dwSize = sizeof( hel );
        dd->lpVtbl->GetCaps( dd, &hw, &hel );
        fprintf( out, "caps  hw %08lx  ckey %08lx  vidmem %lu  %s\n", hw.dwCaps, hw.dwCKeyCaps,
                 hw.dwVidMemTotal, (hw.dwCaps & DDCAPS_NOHARDWARE) ? "NO HAL" : "HAL" );
    }
    if( strncmp( cmd, "fs16 ", 5 ) == 0 ) {
        mx_w = 640;
        mx_h = 480;
        mx_bpp = 16;
        i = modex( cmd + 5 );
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    if( strncmp( cmd, "m400 ", 5 ) == 0 ) {
        /* Doom 95's 640x400 (the driver's M8_MODE_400). */
        mx_w = 640;
        mx_h = 400;
        i = modex( cmd + 5 );
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    if( strncmp( cmd, "pg640 ", 6 ) == 0 || strncmp( cmd, "pg640d ", 7 ) == 0 ) {
        int  d = cmd[5] == 'd';
        char *lab = strchr( cmd + 6 + d, ' ' );

        i = pg640( atoi( cmd + 6 + d ), lab != NULL ? lab + 1 : "-", d );
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    if( strncmp( cmd, "modexd ", 7 ) == 0 || strncmp( cmd, "modexdf ", 8 ) == 0
            || strncmp( cmd, "modexdp ", 8 ) == 0 || strncmp( cmd, "modexdi ", 8 ) == 0 ) {
        ds_start( cmd[6] == 'f' ? 1 : cmd[6] == 'p' ? 2 : cmd[6] == 'i' ? 3 : 0 );
        i = modex( strchr( cmd, ' ' ) + 1 );
        ds_stop();
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    if( strncmp( cmd, "modexs ", 7 ) == 0 ) {
        snd_start();
        i = modex( cmd + 7 );
        PlaySound( NULL, NULL, 0 );
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    if( strncmp( cmd, "modex ", 6 ) == 0 ) {
        i = modex( cmd + 6 );
        fclose( out );
        dd->lpVtbl->Release( dd );
        DestroyWindow( wnd );
        return( i );
    }
    dd->lpVtbl->SetCooperativeLevel( dd, wnd, DDSCL_NORMAL );
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    sd.dwFlags = DDSD_CAPS;
    sd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
    res = dd->lpVtbl->CreateSurface( dd, &sd, &prim, NULL );
    if( res != DD_OK ) {
        fprintf( out, "no primary: %08lx\n\n", (unsigned long)res );
        fclose( out );
        return 1;
    }
    memset( &sd, 0, sizeof( sd ) );
    sd.dwSize = sizeof( sd );
    prim->lpVtbl->GetSurfaceDesc( prim, &sd );
    bpp = (int)(sd.ddpfPixelFormat.dwRGBBitCount / 8);
    pixmask = bpp >= 4 ? 0xFFFFFFFFUL : (1UL << (bpp * 8)) - 1;

    vid_s = surface( 64, 64, DDSCAPS_VIDEOMEMORY, 1 );
    vid_l = surface( 256, 256, DDSCAPS_VIDEOMEMORY, 2 );
    sys_s = surface( 64, 64, DDSCAPS_SYSTEMMEMORY, 1 );
    sys_l = surface( 256, 256, DDSCAPS_SYSTEMMEMORY, 2 );
    if( vid_s != NULL ) {
        key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = 0;
        vid_s->lpVtbl->SetColorKey( vid_s, DDCKEY_SRCBLT, &key );
    }
    fprintf( out, "surfaces  vid %s/%s  sys %s/%s  %d bytes a pixel\n", vid_s ? "yes" : "no",
             vid_l ? "yes" : "no", sys_s ? "yes" : "no", sys_l ? "yes" : "no", bpp );
    flush_out();

    run( "dd_fill_small", t_fill_small, 40, 1 );
    run( "dd_fill_large", t_fill_large, 3, 1 );
    run( "dd_vid_small", t_vid_small, 30, vid_s != NULL );
    run( "dd_vid_large", t_vid_large, 3, vid_l != NULL );
    run( "dd_sys_small", t_sys_small, 30, sys_s != NULL );
    run( "dd_sys_large", t_sys_large, 3, sys_l != NULL );
    run( "dd_sprite", t_sprite, 30, vid_s != NULL );
    run( "dd_scroll", t_scroll, 24, 1 );
    run( "dd_lock_small", t_lock_small, 20, 1 );
    run( "dd_lock_large", t_lock_large, 2, 1 );

    fprintf( out, "\n" );
    fclose( out );
    if( vid_s ) vid_s->lpVtbl->Release( vid_s );
    if( vid_l ) vid_l->lpVtbl->Release( vid_l );
    if( sys_s ) sys_s->lpVtbl->Release( sys_s );
    if( sys_l ) sys_l->lpVtbl->Release( sys_l );
    prim->lpVtbl->Release( prim );
    dd->lpVtbl->Release( dd );
    DestroyWindow( wnd );
    /* It drew on the primary surface behind Windows' back: every window and the desktop repaint. */
    InvalidateRect( NULL, NULL, TRUE );
    return 0;
}
