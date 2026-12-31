/* M8X4.EXE - screen-to-screen copies at offsets that are not a multiple of 4, under the 16 bpp
 * mode (fb16.c, worklist X4): how many pixels each copy sends over the bus, from the driver's
 * counters (ExtEscape 0x4D3A). Flat colours (Win95's own) should go as engine copies, 0 pixels
 * sent; a gradient must still be sent. The last line compares the card with RAM: 0 differ = exact.
 *
 *   M8X4 [label]     appends to C:\M8X4.TXT
 *
 * A window program: a Win32 console on Windows 95 is a DOS VM.
 * Build: wcl386 -q -bt=nt -l=nt_win -ox -fe=M8X4.EXE M8X4.C
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static HDC      dc;
static DWORD    last[4];
static FILE     *out;

static void mark( void )
{
    GdiFlush();
    ExtEscape( dc, 0x4D3A, 0, NULL, sizeof( last ), (LPSTR)last );
}

static void show( const char *what )
{
    DWORD   now[4];

    GdiFlush();
    if( ExtEscape( dc, 0x4D3A, 0, NULL, sizeof( now ), (LPSTR)now ) <= 0 ) {
        fprintf( out, "%-22s no counters\n", what );
        return;
    }
    fprintf( out, "%-22s sends %4lu  pixels %7lu  copies %lu\n", what,
             now[1] - last[1], now[2] - last[2], now[3] - last[3] );
}

/* Asks the driver to refine (escape 4D42h, as M8FINE does) until a whole pass finds nothing left.
 * It refines only after ~0.4 s without drawing, hence the waits. */
static void refine( void )
{
    DWORD   wake = 0;
    DWORD   o[4];
    DWORD   pieces = 0;
    int     i;

    for( i = 0; i < 400; ++i ) {
        Sleep( 120 );
        if( ExtEscape( dc, 0x4D42, sizeof( wake ), (LPCSTR)&wake, sizeof( o ), (LPSTR)o ) <= 0 ) {
            fprintf( out, "%-22s no fine escape\n", "refine" );
            return;
        }
        pieces += o[1];
        if( o[3] != 0 ) {
            break;
        }
    }
    fprintf( out, "%-22s pieces %lu  calls %d\n", "refine", pieces, i + 1 );
}

static void fill( int l, int t, int r, int b, COLORREF c )
{
    RECT    rc;
    HBRUSH  br = CreateSolidBrush( c );

    SetRect( &rc, l, t, r, b );
    FillRect( dc, &rc, br );
    DeleteObject( br );
}

/* A Win95-style panel: grey face, white and dark grey edges, navy title, black text. */
static void panel( int x, int y )
{
    fill( x, y, x + 200, y + 120, RGB( 192, 192, 192 ) );
    fill( x, y, x + 200, y + 1, RGB( 255, 255, 255 ) );
    fill( x, y + 119, x + 200, y + 120, RGB( 128, 128, 128 ) );
    fill( x + 3, y + 3, x + 197, y + 21, RGB( 0, 0, 128 ) );
    fill( x + 10, y + 40, x + 190, y + 100, RGB( 255, 255, 255 ) );
    SetBkMode( dc, TRANSPARENT );
    SetTextColor( dc, RGB( 255, 255, 255 ) );
    TextOut( dc, x + 6, y + 5, "M8X4 title", 10 );
    SetTextColor( dc, RGB( 0, 0, 0 ) );
    TextOut( dc, x + 14, y + 50, "Flat colours only", 17 );
}

static void gradient( int x, int y )
{
    int i;

    for( i = 0; i < 200; ++i ) {
        fill( x + i, y, x + i + 1, y + 120, RGB( i, 255 - i, 128 ) );
    }
}

/* The card against the frame buffer (escape 4D3Bh, as FB16CHK), here because the repaint at the
 * end would hide a wrong shape from a check made afterwards. */
static void check( const char *what )
{
    DWORD   o[6];

    memset( o, 0, sizeof( o ) );
    GdiFlush();
    if( ExtEscape( dc, 0x4D3B, 0, NULL, sizeof( o ), (LPSTR)o ) <= 0 ) {
        fprintf( out, "%-22s check failed\n", what );
        return;
    }
    fprintf( out, "%-22s %lu differ in %lu,%lu - %lu,%lu\n", what, o[0], o[1], o[2], o[3], o[4] );
}

int PASCAL WinMain( HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show_ )
{
    static const int    off[][2] = { { 1, 0 }, { 3, 1 }, { 5, 7 }, { 2, 2 }, { 4, 4 } };
    char                what[64];
    int                 i;

    (void)inst; (void)prev; (void)show_;
    out = fopen( "C:\\M8X4.TXT", "a" );
    if( out == NULL ) {
        return( 1 );
    }
    fprintf( out, "M8X4 %s\n", cmd );
    dc = GetDC( NULL );
    /* First, before anything here clears the fine marks: untouched desktop, refined by
     * M8FINE while idle, copied at an odd offset. Flat wallpaper copies; a picture sends. */
    mark();
    BitBlt( dc, 563, 441, 200, 80, dc, 560, 440, SRCCOPY );
    show( "desk  dx 3 dy 1" );
    for( i = 0; i < 5; ++i ) {
        panel( 20, 20 );
        mark();
        BitBlt( dc, 20 + 220 + off[i][0], 20 + off[i][1], 200, 120, dc, 20, 20, SRCCOPY );
        sprintf( what, "flat  dx %d dy %d", 220 + off[i][0], off[i][1] );
        show( what );
    }
    for( i = 0; i < 5; ++i ) {
        gradient( 20, 200 );
        mark();
        BitBlt( dc, 20 + 220 + off[i][0], 200 + off[i][1], 200, 120, dc, 20, 200, SRCCOPY );
        sprintf( what, "grad  dx %d dy %d", 220 + off[i][0], off[i][1] );
        show( what );
    }
    /* An overlapping move, as a window dragged a few pixels. */
    panel( 20, 380 );
    mark();
    BitBlt( dc, 23, 381, 200, 120, dc, 20, 380, SRCCOPY );
    show( "flat  overlap 3,1" );
    /* A fill whose edges cut the desktop's pieces, refined by M8FINE on the card. */
    mark();
    fill( 501, 403, 701, 523, RGB( 192, 192, 192 ) );
    show( "fill  odd edges" );
    /* Scanline spans (an elliptic region) whose ends cut the desktop's pieces. */
    {
        HBRUSH  br = CreateSolidBrush( RGB( 192, 192, 192 ) );
        HRGN    rg = CreateEllipticRgn( 461, 251, 661, 371 );

        mark();
        FillRgn( dc, rg, br );
        show( "region odd edges" );
        DeleteObject( rg );
        DeleteObject( br );
    }
    /* Polygon and ellipse fills reach the driver as OS_POLYSCANLINE. They need fine pieces under
     * them to test the edge path, so the screen is refined first rather than left to M8FINE's
     * timing; the area right of the panels, above the region, is not drawn on before this. */
    refine();
    /* Control: the solid-fill edge path, proven on the card, on refined pieces beside the shapes. */
    mark();
    fill( 671, 23, 781, 143, RGB( 192, 192, 192 ) );
    show( "fill  after refine" );
    {
        static const POINT  tri[3] = { { 481, 23 }, { 661, 41 }, { 531, 143 } };
        static const POINT  tri2[3] = { { 499, 31 }, { 633, 45 }, { 537, 121 } };
        HBRUSH  br = CreateSolidBrush( RGB( 192, 192, 192 ) );
        HGDIOBJ op = SelectObject( dc, GetStockObject( NULL_PEN ) );
        HGDIOBJ ob = SelectObject( dc, br );

        mark();
        Polygon( dc, tri, 3 );
        show( "polygon odd edges" );
        mark();
        Ellipse( dc, 483, 151, 663, 241 );
        show( "ellipse odd edges" );
        /* One channel between two levels: dithered from two colours. */
        DeleteObject( SelectObject( dc, CreateSolidBrush( RGB( 96, 0, 0 ) ) ) );
        mark();
        Polygon( dc, tri2, 3 );
        show( "polygon two colours" );
        DeleteObject( SelectObject( dc, CreateSolidBrush( RGB( 255, 255, 225 ) ) ) );
        mark();
        Ellipse( dc, 501, 161, 647, 229 );
        show( "ellipse two colours" );
        /* Three channels between levels: more than two colours, so sent as pixels. */
        DeleteObject( SelectObject( dc, CreateSolidBrush( RGB( 90, 150, 220 ) ) ) );
        mark();
        Ellipse( dc, 521, 171, 627, 219 );
        show( "ellipse many colours" );
        DeleteObject( SelectObject( dc, ob ) );
        SelectObject( dc, op );
    }
    /* GDI finds a flood fill's edges with ScanLR, which only reads: the pixels sent should be
     * those of the 160x160 area filled, not of the rows read. */
    {
        HBRUSH  br = CreateSolidBrush( RGB( 192, 192, 192 ) );
        HGDIOBJ ob;

        fill( 480, 380, 700, 580, RGB( 0, 0, 0 ) );
        fill( 500, 400, 660, 560, RGB( 255, 255, 255 ) );
        ob = SelectObject( dc, br );
        mark();
        ExtFloodFill( dc, 580, 480, RGB( 255, 255, 255 ), FLOODFILLSURFACE );
        show( "flood 160x160" );
        SelectObject( dc, ob );
        DeleteObject( br );
    }
    check( "before the repaint" );
    ReleaseDC( NULL, dc );
    /* It drew on the screen DC behind Windows' back: every window and the desktop repaint. */
    InvalidateRect( NULL, NULL, TRUE );
    fclose( out );
    return( 0 );
}
