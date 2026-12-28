/* PAINTDSK.DLL: paints behind the desktop icons, from inside Explorer.
 *
 * The icons are a list view in Explorer. Windows has a window erase its background first and draw
 * its contents after; a large background takes long enough for the icons to be missed. So both are
 * drawn in WM_PAINT, a strip at a time in memory, for the part that needs it. A
 * window's procedure can only be replaced from its own process: PAINTDSK.EXE sets a message hook
 * on the desktop's thread, which makes Windows load this DLL there, then posts one message. The
 * DLL then holds a reference to itself, so the hook and the EXE can go. */
#include "paint.h"

#define CMD_ON     1
#define CMD_OFF    2
#define CMD_STATE  3
#define ANSWER     0x50444B31L      /* tells our window procedure's answer from Explorer's 0 */

/* commctrl.h's values: that header would bring in COMCTL32 declarations this file does not need. */
#define LVM_GETBKCOLOR      0x1000
#define LVM_SETBKCOLOR      0x1001
#define LVM_GETTEXTCOLOR    0x1023
#define LVM_SETTEXTCOLOR    0x1024
#define LVM_GETTEXTBKCOLOR  0x1025
#define LVM_SETTEXTBKCOLOR  0x1026
#define NO_COLOUR           0xFFFFFFFFL

static HINSTANCE self;
static UINT      msg_cmd;
static HWND      list, top;
static WNDPROC   old_list, old_top;
static COLORREF  want_text, want_label, want_bk;    /* what Explorer last asked for, given back on removal */

/* The test build counts what reaches the desktop and what it asks for, for test/pdcount.c. */
#ifdef PD_COUNT
#include "test/count.h"
#else
#define COUNT( kind, wp, dc )
#endif

static UINT command( void )
{
    if( !msg_cmd ) msg_cmd = RegisterWindowMessageA( "PaintDeskCommand" );
    return( msg_cmd );
}

static void settings( void )
{
    char ini[MAX_PATH];
    int  n = GetModuleFileNameA( self, ini, sizeof( ini ) );
    if( n > 3 ) lstrcpyA( ini + n - 3, "INI" );
    pd_load( ini );
    pd_free();
}

static LRESULT CALLBACK list_proc( HWND w, UINT m, WPARAM wp, LPARAM lp );
static LRESULT CALLBACK top_proc( HWND w, UINT m, WPARAM wp, LPARAM lp );

/* A window procedure can only be put back if nobody replaced it after us. */
static BOOL detach( void )
{
    if( GetWindowLongA( list, GWL_WNDPROC ) != (LONG)list_proc ||
        GetWindowLongA( top, GWL_WNDPROC ) != (LONG)top_proc ) return( FALSE );
    SetWindowLongA( list, GWL_WNDPROC, (LONG)old_list );
    SetWindowLongA( top, GWL_WNDPROC, (LONG)old_top );
    CallWindowProcA( old_list, list, LVM_SETBKCOLOR, 0, want_bk );
    CallWindowProcA( old_list, list, LVM_SETTEXTBKCOLOR, 0, want_label );
    CallWindowProcA( old_list, list, LVM_SETTEXTCOLOR, 0, want_text );
    pd_free();
    COUNT( EV_OURS, 0, NULL );
    InvalidateRect( list, NULL, TRUE );
    list = NULL;
    return( TRUE );
}

/* The list view draws its icons into a DC it is given with WM_PAINT. */
static BOOL in_paint, drawing_icons;

static void icons( HDC dc )
{
    drawing_icons = TRUE;
    CallWindowProcA( old_list, list, WM_PAINT, (WPARAM)dc, 0 );
    drawing_icons = FALSE;
}

static LRESULT CALLBACK list_proc( HWND w, UINT m, WPARAM wp, LPARAM lp )
{
    if( m == WM_PAINT && !wp ) {
        PAINTSTRUCT ps;
        POINT       p = { 0, 0 };
        ClientToScreen( w, &p );
        in_paint = TRUE;
        BeginPaint( w, &ps );
        in_paint = FALSE;
        COUNT( EV_ERASE, 0, ps.hdc );
        pd_paint( ps.hdc, p.x, p.y, icons );
        EndPaint( w, &ps );
        return( 0 );
    }
    if( m == WM_ERASEBKGND ) {
        POINT p = { 0, 0 };
        if( in_paint || drawing_icons ) return( 1 );
        /* A part waiting to be painted gets its background in WM_PAINT, with the icons. */
        if( GetUpdateRect( w, NULL, FALSE ) ) return( 0 );
        ClientToScreen( w, &p );
        COUNT( EV_ERASE, 0, (HDC)wp );
        pd_paint( (HDC)wp, p.x, p.y, NULL );
        return( 1 );
    }
    /* Explorer gives the icons and their labels a solid background whenever there is no wallpaper,
     * and again after a colour change. */
    if( m == LVM_SETBKCOLOR )     { want_bk = lp; lp = NO_COLOUR; }
    if( m == LVM_SETTEXTBKCOLOR ) { want_label = lp; lp = NO_COLOUR; }
    if( m == LVM_SETTEXTCOLOR )   { want_text = lp; lp = RGB( 255, 255, 255 ); }
#ifdef PD_COUNT
    if( m == command() && wp >= CMD_COUNT ) return( count_command( wp ) );
#endif
    if( m == command() ) {
        if( wp == CMD_STATE ) return( ANSWER );
        if( wp == CMD_ON ) {
            settings();
            COUNT( EV_OURS, wp, NULL );
            InvalidateRect( w, NULL, TRUE );
            return( ANSWER );
        }
        if( wp == CMD_OFF ) {
            if( !detach() ) return( 0 );
            /* The EXE's hook still holds the DLL, so this code stays loaded until it returns. */
            FreeLibrary( self );
            return( ANSWER );
        }
    }
    if( m == WM_NCDESTROY ) {
        WNDPROC next = old_list;
        SetWindowLongA( w, GWL_WNDPROC, (LONG)next );
        pd_free();
        list = NULL;
        return( CallWindowProcA( next, w, m, wp, lp ) );
    }
    return( CallWindowProcA( old_list, w, m, wp, lp ) );
}

/* Palette messages go to top-level windows only, so they are caught on the desktop's outer window. */
static LRESULT CALLBACK top_proc( HWND w, UINT m, WPARAM wp, LPARAM lp )
{
    COUNT( m == WM_PALETTECHANGED ? EV_CHANGED : m == WM_QUERYNEWPALETTE ? EV_QUERY : -1, wp, NULL );
    if( m == WM_NCDESTROY ) {
        SetWindowLongA( w, GWL_WNDPROC, (LONG)old_top );
    } else if( pd_palette() && (m == WM_QUERYNEWPALETTE ||
               (m == WM_PALETTECHANGED && (HWND)wp != list && (HWND)wp != w)) ) {
        HDC      dc = GetDC( list );
        HPALETTE old = SelectPalette( dc, pd_palette(), m == WM_PALETTECHANGED );
        UINT     moved = RealizePalette( dc );
        SelectPalette( dc, old, TRUE );
        ReleaseDC( list, dc );
        if( moved && moved != GDI_ERROR ) {
            COUNT( EV_OURS, moved, NULL );
            InvalidateRect( list, NULL, TRUE );
        }
        return( moved );
    }
    return( CallWindowProcA( old_top, w, m, wp, lp ) );
}

static void attach( HWND w )
{
    char name[MAX_PATH];

    if( list ) return;
    /* The hook's own reference goes with the EXE; this one keeps the code under the windows. */
    GetModuleFileNameA( self, name, sizeof( name ) );
    if( !LoadLibraryA( name ) ) return;
    list = w;
    top = GetParent( GetParent( w ) );
    want_text = SendMessageA( w, LVM_GETTEXTCOLOR, 0, 0 );
    want_label = SendMessageA( w, LVM_GETTEXTBKCOLOR, 0, 0 );
    want_bk = SendMessageA( w, LVM_GETBKCOLOR, 0, 0 );
    old_top = (WNDPROC)SetWindowLongA( top, GWL_WNDPROC, (LONG)top_proc );
    old_list = (WNDPROC)SetWindowLongA( w, GWL_WNDPROC, (LONG)list_proc );
    SendMessageA( w, LVM_SETBKCOLOR, 0, want_bk );
    SendMessageA( w, LVM_SETTEXTBKCOLOR, 0, want_label );
    SendMessageA( w, LVM_SETTEXTCOLOR, 0, want_text );
}

__declspec( dllexport ) LRESULT CALLBACK PaintDeskHook( int code, WPARAM wp, LPARAM lp )
{
    MSG *c = (MSG *)lp;
    if( code == HC_ACTION && c->message == command() && c->wParam == CMD_ON ) attach( c->hwnd );
    return( CallNextHookEx( NULL, code, wp, lp ) );
}

BOOL WINAPI entry( HINSTANCE h, DWORD why, LPVOID x )
{
    (void)x;
    if( why == DLL_PROCESS_ATTACH ) { self = h; DisableThreadLibraryCalls( h ); }
    return( TRUE );
}
