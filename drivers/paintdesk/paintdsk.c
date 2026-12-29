/* PAINTDSK         a window to choose a pattern, colours and text, with a preview
 * PAINTDSK set     draws the last choice again at the screen's present size and colours, no window
 * PAINTDSK back    puts back the wallpaper from before the first use
 *
 * The picture is saved as PAINTDSK.BMP in the Windows folder and given to Windows as its wallpaper.
 * Nothing stays running. The choice is kept in PAINTDSK.INI beside this program.
 * Exit code for set and back: 0 done, 1 not. */
#include "paint.h"
#include <commdlg.h>
#include "paintdsk.h"

#define SEC "paintdesk"

/* gcc calls these by itself, and there is no C runtime. */
void *memset( void *to, int v, size_t n ) { BYTE *p = to; while( n-- ) *p++ = (BYTE)v; return( to ); }
void *memcpy( void *to, const void *from, size_t n ) { BYTE *p = to; const BYTE *q = from; while( n-- ) *p++ = *q++; return( to ); }

typedef struct { const char *name; COLORREF top, bottom, line, t1, t2, t3, sub; } SCHEME;

static const SCHEME schemes[] = {
    { "Blue to teal",  RGB( 40, 52, 120 ),   RGB( 20, 120, 130 ),  RGB( 150, 190, 230 ), RGB( 255, 214, 64 ),  RGB( 255, 92, 40 ),   RGB( 236, 64, 122 ),  RGB( 200, 225, 245 ) },
    { "Windows teal",  RGB( 0, 128, 128 ),   RGB( 0, 88, 96 ),     RGB( 160, 220, 220 ), RGB( 255, 255, 255 ), RGB( 190, 230, 230 ), RGB( 255, 230, 120 ), RGB( 230, 250, 250 ) },
    { "Slate",         RGB( 88, 100, 116 ),  RGB( 44, 52, 64 ),    RGB( 170, 180, 195 ), RGB( 255, 255, 255 ), RGB( 170, 190, 215 ), RGB( 120, 160, 220 ), RGB( 225, 230, 240 ) },
    { "Forest",        RGB( 40, 96, 56 ),    RGB( 16, 52, 44 ),    RGB( 150, 210, 150 ), RGB( 240, 240, 130 ), RGB( 120, 200, 80 ),  RGB( 60, 170, 120 ),  RGB( 215, 240, 210 ) },
    { "Wine",          RGB( 120, 32, 64 ),   RGB( 52, 20, 60 ),    RGB( 230, 160, 180 ), RGB( 255, 220, 150 ), RGB( 255, 130, 110 ), RGB( 230, 80, 150 ),  RGB( 250, 220, 230 ) },
    { "Sunset",        RGB( 72, 44, 112 ),   RGB( 208, 100, 56 ),  RGB( 255, 200, 150 ), RGB( 255, 250, 190 ), RGB( 255, 190, 80 ),  RGB( 255, 120, 90 ),  RGB( 255, 235, 215 ) },
    { "Sand",          RGB( 176, 152, 112 ), RGB( 128, 100, 72 ),  RGB( 235, 220, 190 ), RGB( 255, 255, 235 ), RGB( 240, 205, 140 ), RGB( 220, 150, 90 ),  RGB( 255, 248, 230 ) },
    { "Night",         RGB( 24, 28, 56 ),    RGB( 8, 10, 24 ),     RGB( 90, 100, 160 ),  RGB( 200, 220, 255 ), RGB( 100, 140, 240 ), RGB( 150, 90, 230 ),  RGB( 190, 200, 235 ) },
    { "Grey",          RGB( 120, 120, 120 ), RGB( 64, 64, 64 ),    RGB( 180, 180, 180 ), RGB( 255, 255, 255 ), RGB( 190, 190, 190 ), RGB( 150, 150, 150 ), RGB( 235, 235, 235 ) },
};
#define SCHEMES ((int)(sizeof( schemes ) / sizeof( schemes[0] )))

/* In the order of paint.h. */
static const char *const pat_names[] = { "Lattice", "Plain", "Clouds", "Cubes", "Bricks", "Tiles", "Weave", "Diamonds", "Waves", "Stripes", "Dots",
                                         "Penrose tiles", "Fractal", "Triangles" };
static const char *const scale_names[] = { "Small", "Medium", "Large" };
static const char *const text_names[] = { "None", "Small, in the corner", "Large" };

static PAINT_SET want;
static int       scheme;
static char      ini[MAX_PATH], bmp[MAX_PATH];
static PICTURE   shown;
static HPALETTE  pal;
static BOOL      ready;

static int limit( int v, int n )
{
    return( v < 0 || v >= n ? 0 : v );
}

static int number( const char *key, int def )
{
    return( (int)GetPrivateProfileIntA( SEC, key, def, ini ) );
}

static void keep( const char *key, long v )
{
    char t[16];
    wsprintfA( t, "%ld", v );
    WritePrivateProfileStringA( SEC, key, t, ini );
}

static void use_scheme( int n )
{
    const SCHEME *c = &schemes[n];
    scheme = n;
    want.top = c->top; want.bottom = c->bottom; want.line = c->line;
    want.title_top = c->t1; want.title_bottom = c->t2; want.title_right = c->t3; want.sub_rgb = c->sub;
    want.outline = RGB( 8, 10, 30 );
}

static void load( void )
{
    want.pattern = limit( number( "pattern", PAT_LATTICE ), PATTERNS );
    want.scale = limit( number( "size", 1 ), 3 );
    want.text = limit( number( "text", TEXT_NONE ), 3 );
    use_scheme( limit( number( "colours", 0 ), SCHEMES ) );
    want.top = number( "top", (int)want.top ) & 0xFFFFFF;
    want.bottom = number( "bottom", (int)want.bottom ) & 0xFFFFFF;
    GetPrivateProfileStringA( SEC, "title", "Windows 95", want.title, sizeof( want.title ), ini );
    GetPrivateProfileStringA( SEC, "subtitle", "", want.sub, sizeof( want.sub ), ini );
    GetPrivateProfileStringA( SEC, "font", "Arial Black", want.face, sizeof( want.face ), ini );
}

static void save( void )
{
    keep( "pattern", want.pattern );
    keep( "size", want.scale );
    keep( "text", want.text );
    keep( "colours", scheme );
    keep( "top", (long)want.top );
    keep( "bottom", (long)want.bottom );
    WritePrivateProfileStringA( SEC, "title", want.title, ini );
    WritePrivateProfileStringA( SEC, "subtitle", want.sub, ini );
}

/* 4 for a 16-colour screen, else 8: with more colours Windows converts the picture itself. */
static int screen_bits( void )
{
    HDC dc = GetDC( NULL );
    int n = GetDeviceCaps( dc, BITSPIXEL ) * GetDeviceCaps( dc, PLANES );
    ReleaseDC( NULL, dc );
    return( n );
}

static BOOL write_bmp( const PICTURE *p )
{
    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    HANDLE f = CreateFileA( bmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
    DWORD  n, size = p->row * p->h;
    BYTE  *up;
    BOOL   ok;
    int    y;

    if( f == INVALID_HANDLE_VALUE ) return( FALSE );
    ZeroMemory( &ih, sizeof( ih ) );
    ih.biSize = sizeof( ih ); ih.biWidth = p->w; ih.biHeight = p->h; ih.biPlanes = 1;
    ih.biBitCount = (WORD)p->bits; ih.biSizeImage = size; ih.biClrUsed = p->colours;
    fh.bfType = 0x4D42; fh.bfReserved1 = fh.bfReserved2 = 0;
    fh.bfOffBits = sizeof( fh ) + sizeof( ih ) + p->colours * 4;
    fh.bfSize = fh.bfOffBits + size;
    ok = WriteFile( f, &fh, sizeof( fh ), &n, NULL ) && WriteFile( f, &ih, sizeof( ih ), &n, NULL ) &&
         WriteFile( f, p->rgb, p->colours * 4, &n, NULL );
    /* The file has the bottom line first: Windows 95 does not take a wallpaper stored the other way up. */
    up = (BYTE *)VirtualAlloc( NULL, size, MEM_COMMIT, PAGE_READWRITE );
    if( !up ) ok = FALSE;
    for( y = 0; ok && y < p->h; y++ ) CopyMemory( up + (p->h - 1 - y) * p->row, p->pix + y * p->row, p->row );
    if( ok ) ok = WriteFile( f, up, size, &n, NULL ) && n == size;
    if( up ) VirtualFree( up, 0, MEM_RELEASE );
    CloseHandle( f );
    if( !ok ) DeleteFileA( bmp );
    return( ok );
}

static void desktop_value( const char *name, char *to, DWORD room, const char *from )
{
    HKEY  k;
    DWORD type;

    if( to ) to[0] = 0;
    if( RegOpenKeyExA( HKEY_CURRENT_USER, "Control Panel\\Desktop", 0, KEY_ALL_ACCESS, &k ) ) return;
    if( to ) RegQueryValueExA( k, name, NULL, &type, (BYTE *)to, &room );
    else RegSetValueExA( k, name, 0, REG_SZ, (const BYTE *)from, lstrlenA( from ) + 1 );
    RegCloseKey( k );
}

/* Windows can also tell every program that a setting changed. That took 12 of 16 seconds on the 5160, and
 * nothing here needs it. */
static BOOL set_wallpaper( const char *path, const char *tile, const char *style )
{
    desktop_value( "TileWallpaper", NULL, 0, tile );
    desktop_value( "WallpaperStyle", NULL, 0, style );
    return( SystemParametersInfoA( SPI_SETDESKWALLPAPER, 0, (void *)path, SPIF_UPDATEINIFILE ) );
}

/* The user's own wallpaper is noted once, never ours. */
static void note_old( void )
{
    char path[MAX_PATH], tile[8], style[8];

    desktop_value( "Wallpaper", path, sizeof( path ), NULL );
    if( !lstrcmpiA( path, bmp ) ) return;
    desktop_value( "TileWallpaper", tile, sizeof( tile ), NULL );
    desktop_value( "WallpaperStyle", style, sizeof( style ), NULL );
    WritePrivateProfileStringA( SEC, "old_wallpaper", path, ini );
    WritePrivateProfileStringA( SEC, "old_tile", tile[0] ? tile : "0", ini );
    WritePrivateProfileStringA( SEC, "old_style", style[0] ? style : "0", ini );
}

static BOOL set_ours( void )
{
    PICTURE p;
    int     w, h, sw = GetSystemMetrics( SM_CXSCREEN ), sh = GetSystemMetrics( SM_CYSCREEN );
    BOOL    ok;

    pd_size( &want, sw, sh, &w, &h );
    if( !pd_draw( &want, w, h, sw, sh, screen_bits() <= 4 ? 4 : 8, &p ) ) return( FALSE );
    ok = write_bmp( &p );
    pd_free( &p );
    if( !ok ) return( FALSE );
    note_old();
    save();
    return( set_wallpaper( bmp, w < sw ? "1" : "0", "0" ) );
}

static BOOL set_old( void )
{
    char path[MAX_PATH], tile[8], style[8];

    if( !GetPrivateProfileStringA( SEC, "old_tile", "", tile, sizeof( tile ), ini ) ) return( FALSE );
    GetPrivateProfileStringA( SEC, "old_wallpaper", "", path, sizeof( path ), ini );
    GetPrivateProfileStringA( SEC, "old_style", "0", style, sizeof( style ), ini );
    if( set_wallpaper( path, tile, style ) ) return( TRUE );
    /* The file it names may be gone, as with a driver that paints the desktop when there is no
     * wallpaper. Then no wallpaper is what was on screen; the name goes back as it was. Windows 95
     * answers no to an empty name although it does it. */
    set_wallpaper( "", tile, style );
    desktop_value( "Wallpaper", NULL, 0, path );
    return( TRUE );
}

static void drop_preview( void )
{
    pd_free( &shown );
    if( pal ) DeleteObject( pal );
    pal = NULL;
}

/* The same drawing made for a screen the size of the preview, so the pattern shrinks with it. */
static void preview( HWND d )
{
    HWND c = GetDlgItem( d, IDC_PREVIEW );
    RECT r;
    int  w, h, sw = GetSystemMetrics( SM_CXSCREEN ), sh = GetSystemMetrics( SM_CYSCREEN ), bits = screen_bits();
    long size;
    char t[200];

    drop_preview();
    GetClientRect( c, &r );
    w = r.right; h = w * sh / sw;
    if( h > r.bottom ) { h = r.bottom; w = h * sw / sh; }
    if( pd_draw( &want, w, h, w, h, bits <= 4 ? 4 : 8, &shown ) && bits == 8 ) {
        struct { WORD v, n; PALETTEENTRY e[256]; } lp;
        int i;
        lp.v = 0x300; lp.n = (WORD)shown.colours;
        for( i = 0; i < shown.colours; i++ ) {
            lp.e[i].peRed = shown.rgb[i].rgbRed; lp.e[i].peGreen = shown.rgb[i].rgbGreen;
            lp.e[i].peBlue = shown.rgb[i].rgbBlue; lp.e[i].peFlags = 0;
        }
        pal = CreatePalette( (LOGPALETTE *)&lp );
    }
    pd_size( &want, sw, sh, &w, &h );
    size = (long)(w * (bits < 4 ? 4 : bits) + 31) / 32 * 4 * h / 1024;
    wsprintfA( t, w < sw ? "Windows keeps %ld KB for this wallpaper: a strip %d pixels wide, repeated across the screen."
                         : "Windows keeps %ld KB for this wallpaper: one picture the size of the screen.", size, w );
    SetDlgItemTextA( d, IDC_COST, t );
    InvalidateRect( c, NULL, TRUE );
}

static WNDPROC old_static;

static void show( HWND c, HDC dc )
{
    struct { BITMAPINFOHEADER h; RGBQUAD c[256]; } bi;
    RECT     r;
    HPALETTE old = NULL;
    int      i, x, y;

    if( !shown.bmp ) return;
    GetClientRect( c, &r );
    x = (r.right - shown.w) / 2; y = (r.bottom - shown.h) / 2;
    ZeroMemory( &bi.h, sizeof( bi.h ) );
    bi.h.biSize = sizeof( bi.h ); bi.h.biWidth = shown.w; bi.h.biHeight = -shown.h; bi.h.biPlanes = 1;
    bi.h.biBitCount = (WORD)shown.bits; bi.h.biClrUsed = shown.colours;
    for( i = 0; i < shown.colours; i++ ) bi.c[i] = shown.rgb[i];
    if( pal ) { old = SelectPalette( dc, pal, FALSE ); RealizePalette( dc ); }
    SetDIBitsToDevice( dc, x, y, shown.w, shown.h, 0, 0, 0, shown.h, shown.pix, (BITMAPINFO *)&bi, DIB_RGB_COLORS );
    if( old ) SelectPalette( dc, old, TRUE );
}

static LRESULT CALLBACK static_proc( HWND w, UINT m, WPARAM wp, LPARAM lp )
{
    if( m == WM_PAINT ) {
        PAINTSTRUCT ps;
        BeginPaint( w, &ps );
        show( w, ps.hdc );
        EndPaint( w, &ps );
        return( 0 );
    }
    return( CallWindowProcA( old_static, w, m, wp, lp ) );
}

static void list( HWND d, int id, const char *const *names, int n, int now )
{
    int i;
    for( i = 0; i < n; i++ ) SendDlgItemMessageA( d, id, CB_ADDSTRING, 0, (LPARAM)names[i] );
    SendDlgItemMessageA( d, id, CB_SETCURSEL, now, 0 );
}

static void text_boxes( HWND d )
{
    EnableWindow( GetDlgItem( d, IDC_TITLE ), want.text != TEXT_NONE );
    EnableWindow( GetDlgItem( d, IDC_SUB ), want.text != TEXT_NONE );
}

static BOOL pick( HWND d, COLORREF *c )
{
    static COLORREF own[16];
    CHOOSECOLORA    cc;

    ZeroMemory( &cc, sizeof( cc ) );
    cc.lStructSize = sizeof( cc );
    cc.hwndOwner = d;
    cc.rgbResult = *c;
    cc.lpCustColors = own;
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;
    if( !ChooseColorA( &cc ) ) return( FALSE );
    *c = cc.rgbResult;
    return( TRUE );
}

static UINT take_palette( HWND d, BOOL back )
{
    HDC      dc;
    HPALETTE old;
    UINT     n;

    if( !pal ) return( 0 );
    dc = GetDC( d );
    old = SelectPalette( dc, pal, back );
    n = RealizePalette( dc );
    SelectPalette( dc, old, TRUE );
    ReleaseDC( d, dc );
    if( n && n != GDI_ERROR ) InvalidateRect( GetDlgItem( d, IDC_PREVIEW ), NULL, FALSE );
    return( n );
}

static void command( HWND d, int id, int what )
{
    int  now = (int)SendDlgItemMessageA( d, id, CB_GETCURSEL, 0, 0 );
    BOOL ok;

    switch( id ) {
    case IDC_PATTERN: if( what != CBN_SELCHANGE ) return; want.pattern = now; break;
    case IDC_SCALE:   if( what != CBN_SELCHANGE ) return; want.scale = now; break;
    case IDC_SCHEME:  if( what != CBN_SELCHANGE ) return; use_scheme( now ); break;
    case IDC_TEXT:    if( what != CBN_SELCHANGE ) return; want.text = now; text_boxes( d ); break;
    case IDC_TITLE:   if( what != EN_CHANGE || !ready ) return; GetDlgItemTextA( d, id, want.title, sizeof( want.title ) ); break;
    case IDC_SUB:     if( what != EN_CHANGE || !ready ) return; GetDlgItemTextA( d, id, want.sub, sizeof( want.sub ) ); break;
    case IDC_TOP:     if( !pick( d, &want.top ) ) return; break;
    case IDC_BOTTOM:  if( !pick( d, &want.bottom ) ) return; break;
    case IDOK:
    case IDC_BACK:
        SetCursor( LoadCursorA( NULL, IDC_WAIT ) );
        ok = id == IDOK ? set_ours() : set_old();
        SetCursor( LoadCursorA( NULL, IDC_ARROW ) );
        if( !ok ) MessageBoxA( d, id == IDOK ? "The wallpaper could not be saved. Is the disk full?" : "No earlier wallpaper is noted yet.",
                               "Painted Desktop", MB_ICONEXCLAMATION );
        return;
    default: return;
    }
    preview( d );
}

static INT_PTR CALLBACK dialog( HWND d, UINT m, WPARAM wp, LPARAM lp )
{
    const char *names[SCHEMES];
    int         i;

    (void)lp;
    switch( m ) {
    case WM_INITDIALOG:
        for( i = 0; i < SCHEMES; i++ ) names[i] = schemes[i].name;
        list( d, IDC_PATTERN, pat_names, PATTERNS, want.pattern );
        list( d, IDC_SCALE, scale_names, 3, want.scale );
        list( d, IDC_SCHEME, names, SCHEMES, scheme );
        list( d, IDC_TEXT, text_names, 3, want.text );
        SendDlgItemMessageA( d, IDC_TITLE, EM_LIMITTEXT, sizeof( want.title ) - 1, 0 );
        SendDlgItemMessageA( d, IDC_SUB, EM_LIMITTEXT, sizeof( want.sub ) - 1, 0 );
        SetDlgItemTextA( d, IDC_TITLE, want.title );
        SetDlgItemTextA( d, IDC_SUB, want.sub );
        text_boxes( d );
        old_static = (WNDPROC)SetWindowLongA( GetDlgItem( d, IDC_PREVIEW ), GWL_WNDPROC, (LONG)static_proc );
        ready = TRUE;
        preview( d );
        return( TRUE );
    case WM_COMMAND:
        if( LOWORD( wp ) == IDCANCEL ) { EndDialog( d, 0 ); return( TRUE ); }
        command( d, LOWORD( wp ), HIWORD( wp ) );
        return( TRUE );
    case WM_QUERYNEWPALETTE:
        SetWindowLongA( d, DWL_MSGRESULT, take_palette( d, FALSE ) != 0 );
        return( TRUE );
    case WM_PALETTECHANGED:
        if( (HWND)wp != d && (HWND)wp != GetDlgItem( d, IDC_PREVIEW ) ) take_palette( d, TRUE );
        return( TRUE );
    case WM_DESTROY:
        drop_preview();
        return( TRUE );
    }
    return( FALSE );
}

static BOOL said( const char *word )
{
    const char *p = GetCommandLineA();
    int         n = lstrlenA( p ), k = lstrlenA( word );
    char        t[16];

    while( n > 0 && p[n - 1] == ' ' ) n--;
    if( n <= k || p[n - k - 1] != ' ' ) return( FALSE );
    lstrcpynA( t, p + n - k, k + 1 );
    return( !lstrcmpiA( t, word ) );
}

void entry( void )
{
    int n = GetModuleFileNameA( NULL, ini, sizeof( ini ) );

    lstrcpyA( ini + n - 3, "INI" );
    GetWindowsDirectoryA( bmp, sizeof( bmp ) - 14 );
    if( bmp[lstrlenA( bmp ) - 1] != '\\' ) lstrcatA( bmp, "\\" );
    lstrcatA( bmp, "PAINTDSK.BMP" );
    load();
    if( said( "set" ) ) ExitProcess( !set_ours() );
    if( said( "back" ) ) ExitProcess( !set_old() );
    DialogBoxParamA( GetModuleHandleA( NULL ), MAKEINTRESOURCEA( IDD_MAIN ), NULL, dialog, 0 );
    ExitProcess( 0 );
}
