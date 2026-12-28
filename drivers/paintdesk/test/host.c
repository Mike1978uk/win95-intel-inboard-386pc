/* Checks paint.c on the build PC: HOST <out.bmp> [title] [width height strip]
 * No pixel may be left unpainted, and repainting any part must give the same pixels as painting
 * the whole screen, or a window dragged away would leave a trail. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../paint.h"

static int w = 800, h = 600;
int WINAPI test_metrics( int i ) { return( i == SM_CXSCREEN ? w : h ); }

static DWORD *surface( HDC *dc )
{
    BITMAPINFO bi = { { sizeof( BITMAPINFOHEADER ), 0, 0, 1, 32, BI_RGB, 0, 0, 0, 0, 0 }, { { 0, 0, 0, 0 } } };
    void      *bits;
    RECT       r = { 0, 0, w, h };
    HBRUSH     b = CreateSolidBrush( RGB( 255, 0, 255 ) );
    bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h;
    *dc = CreateCompatibleDC( NULL );
    SelectObject( *dc, CreateDIBSection( *dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0 ) );
    FillRect( *dc, &r, b );
    return( bits );
}

int main( int argc, char **argv )
{
    HDC    a, b;
    DWORD *pa, *pb;
    int    i, holes = 0, diff = 0;
    BITMAPFILEHEADER fh = { 0x4D42, 0, 0, 0, 54 };
    BITMAPINFOHEADER ih = { 40, 0, 0, 1, 32, 0, 0, 0, 0, 0, 0 };
    FILE  *f;
    LARGE_INTEGER t0, t1, fq;

    pd_load( "C:\\none.ini" );
    if( argc > 2 ) lstrcpynA( pd_set.title, argv[2], sizeof( pd_set.title ) );
    if( argc > 4 ) { w = atoi( argv[3] ); h = atoi( argv[4] ); }
    if( argc > 5 ) pd_set.strip = atoi( argv[5] );
    pa = surface( &a );
    QueryPerformanceFrequency( &fq ); QueryPerformanceCounter( &t0 );
    pd_paint( a, 0, 0, NULL );
    GdiFlush();
    QueryPerformanceCounter( &t1 );
    for( i = 0; i < w * h; i++ ) if( (pa[i] & 0xFFFFFF) == 0xFF00FF ) holes++;
    pb = surface( &b );
    BitBlt( b, 0, 0, w, h, a, 0, 0, SRCCOPY );
    srand( 1 );
    for( i = 0; i < 300; i++ ) {
        int  x = rand() % w, y = rand() % h, cx = 1 + rand() % 300, cy = 1 + rand() % 200;
        HRGN g = CreateRectRgn( x, y, x + cx, y + cy );
        RECT r = { x, y, x + cx, y + cy };
        SelectClipRgn( b, g );
        FillRect( b, &r, GetStockObject( WHITE_BRUSH ) );
        pd_paint( b, 0, 0, NULL );
        SelectClipRgn( b, NULL );
        DeleteObject( g );
    }
    GdiFlush();
    for( i = 0; i < w * h; i++ ) if( (pa[i] ^ pb[i]) & 0xFFFFFF ) diff++;
    printf( "%dx%d strip %d: unpainted %d, different after 300 part repaints %d, %.1f ms\n", w, h, pd_set.strip,
            holes, diff, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart );
    f = fopen( argv[1], "wb" );
    fh.bfSize = 54 + w * h * 4; ih.biWidth = w; ih.biHeight = -h;
    fwrite( &fh, 14, 1, f ); fwrite( &ih, 40, 1, f ); fwrite( pa, 4, w * h, f ); fclose( f );
    return( holes || diff );
}
