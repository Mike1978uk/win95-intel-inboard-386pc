/* PDPAL [seconds]: a 256-colour program that wants the whole palette, to test how the painted
 * desktop gives way and comes back. It follows Microsoft's advice for such programs: take the
 * palette when activated, and take it again when another program changes it. Closes by itself. */
#include <windows.h>

static HPALETTE pal;

static UINT take( HWND w )
{
    HDC      dc = GetDC( w );
    HPALETTE old = SelectPalette( dc, pal, FALSE );
    UINT     n = RealizePalette( dc );
    SelectPalette( dc, old, TRUE );
    ReleaseDC( w, dc );
    if( n && n != GDI_ERROR ) InvalidateRect( w, NULL, FALSE );
    return( n );
}

static LRESULT CALLBACK proc( HWND w, UINT m, WPARAM wp, LPARAM lp )
{
    PAINTSTRUCT ps;
    int         i;

    switch( m ) {
    case WM_QUERYNEWPALETTE: return( take( w ) );
    case WM_PALETTECHANGED:  if( (HWND)wp != w ) take( w ); return( 0 );
    case WM_TIMER:           DestroyWindow( w ); return( 0 );
    case WM_DESTROY:         PostQuitMessage( 0 ); return( 0 );
    case WM_PAINT:
        BeginPaint( w, &ps );
        SelectPalette( ps.hdc, pal, FALSE );
        RealizePalette( ps.hdc );
        for( i = 0; i < 236; i++ ) {
            RECT   r = { (i % 20) * 18, (i / 20) * 18, (i % 20) * 18 + 18, (i / 20) * 18 + 18 };
            HBRUSH b = CreateSolidBrush( PALETTEINDEX( i ) );
            FillRect( ps.hdc, &r, b );
            DeleteObject( b );
        }
        EndPaint( w, &ps );
        return( 0 );
    }
    return( DefWindowProcA( w, m, wp, lp ) );
}

void entry( void )
{
    static struct { WORD ver, n; PALETTEENTRY e[236]; } lp;
    const char *p = GetCommandLineA();
    WNDCLASSA   c = { 0, proc, 0, 0, NULL, NULL, NULL, NULL, NULL, "PdPal" };
    MSG         m;
    HWND        w;
    int         i, s = 0;

    while( *p && *p != ' ' ) p++;
    while( *p == ' ' ) p++;
    while( *p >= '0' && *p <= '9' ) s = s * 10 + *p++ - '0';
    lp.ver = 0x300; lp.n = 236;
    for( i = 0; i < 236; i++ ) {
        lp.e[i].peRed = (BYTE)(255 - i); lp.e[i].peGreen = (BYTE)(i / 3); lp.e[i].peBlue = (BYTE)(i * 7);
    }
    pal = CreatePalette( (LOGPALETTE *)&lp );
    c.hInstance = GetModuleHandleA( NULL );
    c.hCursor = LoadCursorA( NULL, IDC_ARROW );
    RegisterClassA( &c );
    w = CreateWindowExA( 0, "PdPal", "PDPAL", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 380, 300, 380, 250, NULL, NULL, c.hInstance, NULL );
    SetForegroundWindow( w );
    SetTimer( w, 1, (s ? s : 10) * 1000, NULL );
    while( GetMessageA( &m, NULL, 0, 0 ) > 0 ) DispatchMessageA( &m );
    ExitProcess( 0 );
}
