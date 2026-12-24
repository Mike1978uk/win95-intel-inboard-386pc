/* EXPTIME: how long Explorer takes to open a folder, and to page through its file list.
 *
 *   EXPTIME [-v <view>] <explorer arguments>     e.g.  EXPTIME /n,/e,C:\WINDOWS\SYSTEM
 *
 * Views: s small icons, l list, d details; without -v, the one the folder has.
 *
 * Opens Explorer, times the window and the filling of its list, then pages the list to the end
 * twice, drawing after each page. The first pass fetches icons and file details; the second has
 * them. Then what a page is made of: the same page drawn again (no scrolling, no new items), and
 * the pages passed with drawing switched off (the list's own work, no display driver). Closes the
 * window it opened. With a profiling build of the Mach8 driver, also the driver's part of a page. */
#include <windows.h>

#define LVM_GETITEMCOUNT    0x1004
#define LVM_GETTOPINDEX     0x1027
#define LVM_GETCOUNTPERPAGE 0x1028
#define LIMIT 240000            /* give up: the agent running us has its own limit */

static HANDLE out;
static HWND   before[64], found;
static int    n_before;

static void say( const char *fmt, ... )
{
    char    line[256];
    DWORD   n;
    va_list ap;

    va_start( ap, fmt );
    n = wvsprintfA( line, fmt, ap );
    va_end( ap );
    WriteFile( out, line, n, &n, NULL );
}

static BOOL is_folder( HWND w )
{
    char name[32];

    name[0] = 0;
    GetClassNameA( w, name, sizeof( name ) );
    return( IsWindowVisible( w ) && (!lstrcmpiA( name, "ExploreWClass" ) || !lstrcmpiA( name, "CabinetWClass" )) );
}

static BOOL CALLBACK remember( HWND w, LPARAM p )
{
    (void)p;
    if( is_folder( w ) && n_before < 64 ) before[n_before++] = w;
    return( TRUE );
}

static BOOL CALLBACK look( HWND w, LPARAM p )
{
    int i;

    (void)p;
    if( !is_folder( w ) ) return( TRUE );
    for( i = 0; i < n_before; ++i ) if( before[i] == w ) return( TRUE );
    found = w;
    return( FALSE );
}

static BOOL CALLBACK list_of( HWND w, LPARAM p )
{
    char name[32];

    name[0] = 0;
    GetClassNameA( w, name, sizeof( name ) );
    if( lstrcmpiA( name, "SysListView32" ) ) return( TRUE );
    *(HWND *)p = w;
    return( FALSE );
}

static void page_through( HWND list, const char *pass )
{
    DWORD t0, t, worst = 0, slow = 0, pages = 0;
    LONG  top, was;

    SendMessageA( list, WM_VSCROLL, SB_TOP, 0 );
    SendMessageA( list, WM_HSCROLL, SB_TOP, 0 );
    UpdateWindow( list );
    SendMessageA( list, WM_NULL, 0, 0 );
    t0 = GetTickCount();
    top = SendMessageA( list, LVM_GETTOPINDEX, 0, 0 );
    while( pages < 400 && GetTickCount() - t0 < LIMIT / 3 ) {
        was = top;
        t = GetTickCount();
        /* List view scrolls sideways, the others down. */
        SendMessageA( list, WM_VSCROLL, SB_PAGEDOWN, 0 );
        if( (top = SendMessageA( list, LVM_GETTOPINDEX, 0, 0 )) == was ) {
            SendMessageA( list, WM_HSCROLL, SB_PAGERIGHT, 0 );
            top = SendMessageA( list, LVM_GETTOPINDEX, 0, 0 );
        }
        UpdateWindow( list );
        SendMessageA( list, WM_NULL, 0, 0 );
        if( top == was ) break;
        t = GetTickCount() - t;
        if( t > worst ) worst = t;
        if( t > 1000 ) ++slow;
        ++pages;
    }
    t = GetTickCount() - t0;
    say( "%s: %lu pages, %lu ms, %lu ms a page, worst %lu ms, over 1 s %lu\r\n", pass, pages, t,
         pages ? t / pages : 0, worst, slow );
}

/* The Mach8 driver's own times, from a build with -Prof (m8.h, M8_PF_TAB version 4). */
#define ESC_PROF 0x4D38
#pragma pack( push, 1 )
typedef struct { DWORD calls, ticks, long_calls, long_ticks; } PF_ENT;
static struct {
    WORD   version, n, stamp, hits;
    PF_ENT e[10];
    WORD   checked, bad, part_calls[64];
    DWORD  part_ticks[64], stats[20];
} pf;
#pragma pack( pop )

static BOOL profile( WORD clear )
{
    HDC dc = GetDC( NULL );
    int fn = ESC_PROF;
    BOOL ok;

    pf.version = 0;
    ok = ExtEscape( dc, QUERYESCSUPPORT, sizeof( fn ), (LPCSTR)&fn, 0, NULL ) > 0 &&
         ExtEscape( dc, ESC_PROF, sizeof( clear ), (LPCSTR)&clear, sizeof( pf ), (LPSTR)&pf ) > 0;
    ReleaseDC( NULL, dc );
    return( ok && pf.version == 4 && pf.n == 10 );
}

/* What the driver sent to the card at 16-bit colour (m8.h M8_ESC_FB16STAT): drawing calls,
 * sends, pixels sent. The driver does not list this escape in QUERYESCSUPPORT. */
static BOOL sent( DWORD *out )
{
    HDC dc = GetDC( NULL );
    BOOL ok = ExtEscape( dc, 0x4D3A, 0, NULL, 16, (LPSTR)out ) > 0;

    ReleaseDC( NULL, dc );
    return( ok );
}

/* Timer ticks are 1193 to the millisecond; the timer read itself is taken off each call. */
static void say_profile( int pages )
{
    static const char *name[10] = { "BitBlt", "ExtTextOut", "Output", "Pixel", "StrBlt",
                                    "DibToDevice", "StretchBlt", "StretchDIBits", "SaveScreenBitmap", "ScanLR" };
    DWORD all = 0, t, cost;
    int   i;

    for( i = 0; i < 10; ++i ) {
        if( !pf.e[i].calls && !pf.e[i].long_calls ) continue;
        t = pf.e[i].ticks + pf.e[i].long_ticks;
        cost = (pf.e[i].calls + pf.e[i].long_calls) * pf.stamp;
        t = t > cost ? t - cost : 0;
        all += t;
        say( "  driver %s: %lu calls, %lu ms a page\r\n", name[i],
             (pf.e[i].calls + pf.e[i].long_calls) / pages, t / 1193 / pages );
    }
    say( "  driver in all: %lu ms a page\r\n", all / 1193 / pages );
    for( i = 0; i < 64; ++i ) {
        if( pf.part_ticks[i] / 1193 / pages )
            say( "  part %d: %lu calls, %lu ms a page\r\n", i, (DWORD)pf.part_calls[i] / pages,
                 pf.part_ticks[i] / 1193 / pages );
    }
}

static void same_page( HWND list )
{
    DWORD t0, t;
    int   i;
    BOOL  prof = profile( 1 );
    DWORD s0[4], s1[4];
    BOOL  st = sent( s0 );

    t0 = GetTickCount();
    for( i = 0; i < 5; ++i ) {
        InvalidateRect( list, NULL, TRUE );
        UpdateWindow( list );
        SendMessageA( list, WM_NULL, 0, 0 );
    }
    t = GetTickCount() - t0;
    say( "same page drawn again: %lu ms each of 5\r\n", t / 5 );
    if( st && sent( s1 ) ) {
        say( "  to the card: %lu accesses, %lu sends, %lu pixels a page\r\n", (s1[0] - s0[0]) / 5,
             (s1[1] - s0[1]) / 5, (s1[2] - s0[2]) / 5 );
    }
    if( prof && profile( 0 ) ) say_profile( 5 );
}

void entry( void )
{
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char  cmd[300], *p = GetCommandLineA();
    HWND  list = NULL;
    DWORD t0, t_win = 0, t_list = 0, changed = 0, i;
    LONG  count = -1, now;
    WORD  view = 0;

    out = GetStdHandle( STD_OUTPUT_HANDLE );
    if( *p == '"' ) { ++p; while( *p && *p != '"' ) ++p; if( *p ) ++p; }
    else while( *p && *p != ' ' ) ++p;
    while( *p == ' ' ) ++p;
    if( p[0] == '-' && p[1] == 'v' && p[2] == ' ' ) {
        /* the View menu's commands in Windows 95's folder window */
        view = p[3] == 's' ? 0x702A : p[3] == 'l' ? 0x702B : p[3] == 'd' ? 0x702C : 0;
        p += p[3] ? 4 : 3;
        while( *p == ' ' ) ++p;
    }
    if( !*p || lstrlenA( p ) > 250 ) { say( "EXPTIME [-v s|l|d] <explorer arguments>\r\n" ); ExitProcess( 2 ); }
    wsprintfA( cmd, "EXPLORER.EXE %s", p );
    EnumWindows( remember, 0 );
    for( i = 0; i < sizeof( si ); ++i ) ((BYTE *)&si)[i] = 0;
    si.cb = sizeof( si );
    t0 = GetTickCount();
    if( !CreateProcessA( NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ) ) {
        say( "cannot start Explorer: error %lu\r\n", GetLastError() );
        ExitProcess( 2 );
    }
    CloseHandle( pi.hThread );
    CloseHandle( pi.hProcess );
    while( GetTickCount() - t0 < LIMIT ) {
        if( !found ) { EnumWindows( look, 0 ); if( found ) t_win = GetTickCount() - t0; }
        if( found && !list ) { EnumChildWindows( found, list_of, (LPARAM)&list ); if( list ) t_list = GetTickCount() - t0; }
        if( list ) {
            /* Answered only when Explorer's thread is free, so a busy Explorer shows here. */
            now = SendMessageA( list, LVM_GETITEMCOUNT, 0, 0 );
            if( now != count ) { count = now; changed = GetTickCount() - t0; }
            else if( count > 0 && GetTickCount() - t0 - changed > 3000 ) break;
        }
        Sleep( 50 );
    }
    if( !list ) { say( "no Explorer list after %lu ms (window %s)\r\n", GetTickCount() - t0, found ? "yes" : "no" ); ExitProcess( 1 ); }
    UpdateWindow( list );
    say( "window %lu ms, list %lu ms, filled %lu ms: %ld items, %ld a page\r\n", t_win, t_list, changed, count,
         (LONG)SendMessageA( list, LVM_GETCOUNTPERPAGE, 0, 0 ) );
    if( view ) {
        SendMessageA( GetParent( list ), WM_COMMAND, view, 0 );
        UpdateWindow( list );
        SendMessageA( list, WM_NULL, 0, 0 );
    }
    page_through( list, "pass 1" );
    page_through( list, "pass 2" );
    same_page( list );
    SendMessageA( list, WM_SETREDRAW, FALSE, 0 );
    page_through( list, "drawing off" );
    SendMessageA( list, WM_SETREDRAW, TRUE, 0 );
    PostMessageA( found, WM_CLOSE, 0, 0 );
    ExitProcess( 0 );
}
