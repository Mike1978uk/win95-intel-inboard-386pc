/* PDPROF: where the painting time goes. Draws each layer on the screen by itself, over a 300x200
 * area and the title's area, and appends milliseconds to C:\PDPROF.TXT.  PDPROF <label>
 * It draws over whatever is on the screen, the taskbar too, so it ends by having every window
 * repainted.  PDPROF clean  does only that. */
#include <windows.h>
static int no_fill;
#define PolyPolygon( dc, p, n, c ) (no_fill ? TRUE : PolyPolygon( dc, p, n, c ))
#include "../paint.c"
#undef PolyPolygon

static HANDLE        out;
static LARGE_INTEGER t0, fq;

static void say( const char *s )
{
    DWORD n;
    WriteFile( out, s, lstrlenA( s ), &n, NULL );
}

static void begin( void )
{
    QueryPerformanceCounter( &t0 );
}

static void end( HDC dc, const char *name )
{
    LARGE_INTEGER t1;
    char          t[80];
    GetPixel( dc, 0, 0 );
    QueryPerformanceCounter( &t1 );
    wsprintfA( t, "  %s %lu ms\r\n", name, (DWORD)((t1.LowPart - t0.LowPart) / (fq.LowPart / 1000)) );
    say( t );
}

void entry( void )
{
    const char *p = GetCommandLineA();
    HDC         dc = GetDC( NULL );
    RECT        r;
    char        name[40];
    int         i;
    POINT       q[4] = { { 320, 360 }, { 360, 370 }, { 350, 420 }, { 310, 400 } };

    while( *p && *p != ' ' ) p++;
    if( lstrcmpA( p, " clean" ) == 0 ) goto clean;
    out = CreateFileA( "C:\\PDPROF.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( out, 0, NULL, FILE_END );
    say( "==" ); say( p ); say( "\r\n" );
    QueryPerformanceFrequency( &fq );
    pd_load( "C:\\X41\\PAINTDSK.INI" );
    /* A one-pixel paint sets the screen size, palette and steps. */
    SaveDC( dc );
    IntersectClipRect( dc, 0, 0, 1, 1 );
    pd_paint( dc, 0, 0, NULL );
    RestoreDC( dc, -1 );
    if( pal ) { SelectPalette( dc, pal, TRUE ); RealizePalette( dc ); }
    begin(); find_cells(); end( dc, "finding every cell" );
    wsprintfA( name, "  %d bytes kept\r\n", cells_used * 2 ); say( name );
    SetBkMode( dc, TRANSPARENT );
    SetTextAlign( dc, TA_BASELINE | TA_CENTER );
    SetRect( &r, 300, 340, 600, 540 );
    for( i = 0; i < 2; i++ ) {
        say( i ? " title area 600x120\r\n" : " plain area 300x200\r\n" );
        if( i ) SetRect( &r, 100, 160, 700, 280 );
        SaveDC( dc );
        IntersectClipRect( dc, r.left, r.top, r.right, r.bottom );
        begin(); cells( dc, &r ); end( dc, "cells" );
        begin(); cells( dc, &r ); end( dc, "cells again" );
        no_fill = 1;
        begin(); cells( dc, &r ); end( dc, "cells worked out, not drawn" );
        no_fill = 0;
        begin(); lines( dc, &r ); end( dc, "lines" );
        if( i ) {
            begin(); title( dc, &r ); end( dc, "title" );
            begin(); subtitle( dc, &r ); end( dc, "subtitle" );
        }
        RestoreDC( dc, -1 );
    }
    SelectObject( dc, GetStockObject( NULL_PEN ) );
    SelectObject( dc, cell_brush( 3, 2 ) );
    begin(); for( i = 0; i < 100; i++ ) Polygon( dc, q, 4 ); end( dc, "100 polygons of 45x50, one brush" );
    SelectObject( dc, GetStockObject( BLACK_BRUSH ) );
    begin(); for( i = 0; i < 100; i++ ) Polygon( dc, q, 4 ); end( dc, "100 polygons, black" );
    begin(); for( i = 0; i < 100; i++ ) SelectObject( dc, cell_brush( i & 7, 1 + (i & 1) ) ); end( dc, "100 brush selects" );
    SelectObject( dc, GetStockObject( BLACK_BRUSH ) );
    begin(); for( i = 0; i < 100; i++ ) PatBlt( dc, 310, 360, 40, 50, PATCOPY ); end( dc, "100 rectangles 40x50" );
    {
        /* The same 100 shapes in one call, side by side and then one above another. */
        POINT many[400];
        int   num[100], k;
        for( i = 0; i < 100; i++ ) {
            num[i] = 4;
            for( k = 0; k < 4; k++ ) { many[i * 4 + k].x = q[k].x + (i % 10) * 45 - 200; many[i * 4 + k].y = q[k].y - 340 + (i / 10) * 55; }
        }
        SelectObject( dc, cell_brush( 3, 2 ) );
        begin(); PolyPolygon( dc, many, num, 100 ); end( dc, "the same 100 in one call, 10 a row" );
        begin(); for( i = 0; i < 5000; i++ ) PatBlt( dc, 100 + (i & 63), 100 + (i % 400), 14, 1, PATCOPY ); end( dc, "5000 runs of 14x1" );
    }
    {
        SIZE        sz;
        HFONT       f;
        const char *t = pd_set.title;
        int         n = lstrlenA( t );
        begin(); f = fit( dc, t, 120, &sz ); end( dc, "title font, measured" );
        SelectObject( dc, f );
        begin(); TextOutA( dc, 400, 260, t, n ); end( dc, "first title text call" );
        begin(); for( i = 0; i < 10; i++ ) TextOutA( dc, 400, 260, t, n ); end( dc, "10 title text calls" );
        SaveDC( dc );
        IntersectClipRect( dc, 200, 200, 350, 210 );
        begin(); for( i = 0; i < 10; i++ ) TextOutA( dc, 400, 260, t, n ); end( dc, "10 title text calls clipped to 150x10" );
        RestoreDC( dc, -1 );
    }
    free_brushes();
    ReleaseDC( NULL, dc );
    CloseHandle( out );
clean:
    RedrawWindow( NULL, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN );
    ExitProcess( 0 );
}
