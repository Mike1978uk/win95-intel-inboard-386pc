/* PDTIME: times the desktop repainting, whatever paints it, and appends C:\PDTIME.TXT.
 *
 *   PDTIME <label>
 *
 * Each line: the area, then the milliseconds of two repaints. The areas are what a dragged window
 * uncovers: a window's place, the edges left by a small move, the title, the whole screen. */
#include <windows.h>

static HANDLE out;

static void say( const char *s )
{
    DWORD n;
    WriteFile( out, s, lstrlenA( s ), &n, NULL );
}

static HWND find( void )
{
    HWND w = FindWindowA( "Progman", NULL );
    if( w ) w = FindWindowExA( w, NULL, "SHELLDLL_DefView", NULL );
    if( w ) w = FindWindowExA( w, NULL, "SysListView32", NULL );
    return( w );
}

static void area( HWND w, const char *name, int x, int y, int cx, int cy )
{
    RECT          r = { x, y, x + cx, y + cy };
    LARGE_INTEGER a, b, f;
    char          t[80];
    HDC           dc = GetDC( NULL );
    int           i;

    QueryPerformanceFrequency( &f );
    say( name );
    for( i = 0; i < 2; i++ ) {
        QueryPerformanceCounter( &a );
        RedrawWindow( w, &r, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_ALLCHILDREN );
        /* Reading a pixel makes the driver wait for a card that is still drawing. */
        GetPixel( dc, x, y );
        QueryPerformanceCounter( &b );
        wsprintfA( t, " %lu", (DWORD)((b.LowPart - a.LowPart) / (f.LowPart / 1000)) );
        say( t );
    }
    say( "\r\n" );
    ReleaseDC( NULL, dc );
}

void entry( void )
{
    const char *p = GetCommandLineA();
    HWND        w = find();
    char        t[80];

    while( *p && *p != ' ' ) p++;
    while( *p == ' ' ) p++;
    out = CreateFileA( "C:\\PDTIME.TXT", GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, 0, NULL );
    SetFilePointer( out, 0, NULL, FILE_END );
    wsprintfA( t, "== %.40s, %d bits a pixel\r\n", p, GetDeviceCaps( GetDC( NULL ), BITSPIXEL ) );
    say( t );
    if( w ) {
        area( w, "plain 300x200 ", 300, 340, 300, 200 );
        area( w, "edge  300x10  ", 300, 340, 300, 10 );
        area( w, "title 600x120 ", 100, 160, 600, 120 );
        area( w, "whole screen  ", 0, 0, GetSystemMetrics( SM_CXSCREEN ), GetSystemMetrics( SM_CYSCREEN ) );
    }
    CloseHandle( out );
    ExitProcess( w ? 0 : 1 );
}
