/* PDROUTE: with the painter's palette in the background, sends each of its colours to the screen
 * by several routes, one row of 8x8 squares each from y=0 down, and leaves them for 10 seconds.
 * Judge the rows from a picture of the screen, never with GetPixel: under a background palette
 * ATIM8.DRV translates what GetPixel reads, so wrong pixels read as right and right ones as wrong.
 * C:\PDROUTE.TXT gets the wanted colours. */
#include "../paint.c"

#define SIDE 8

static PALETTEENTRY want[256];
static int          count, row;
static struct { BITMAPINFOHEADER h; union { RGBQUAD rgb[256]; WORD slot[256]; } c; } bi;

static void head( int by_slot )
{
    int i;

    bi.h.biSize = sizeof( bi.h );
    bi.h.biWidth = count * SIDE;
    bi.h.biHeight = -SIDE;
    bi.h.biPlanes = 1;
    bi.h.biBitCount = 8;
    for( i = 0; i < 256; i++ )
        if( by_slot ) bi.c.slot[i] = (WORD)(i < count ? i : 0);
        else {
            bi.c.rgb[i].rgbRed = want[i].peRed;
            bi.c.rgb[i].rgbGreen = want[i].peGreen;
            bi.c.rgb[i].rgbBlue = want[i].peBlue;
        }
}

static int next( void )
{
    GdiFlush();
    return( SIDE * row++ );
}

void entry( void )
{
    HDC     dc, dib_dc, ddb_dc;
    HBITMAP dib, ddb;
    HANDLE  out;
    BYTE   *bits;
    char    t[80];
    DWORD   n;
    int     x, y, w;

    pd_load( "C:\\X41\\PAINTDSK.INI" );
    dc = GetDC( NULL );
    steps = 8;
    make_palette();
    count = GetPaletteEntries( pal, 0, 256, want );
    out = CreateFileA( "C:\\PDROUTE.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    for( x = 0; x < count; x++ ) {
        wsprintfA( t, "%d %d %d\r\n", want[x].peRed, want[x].peGreen, want[x].peBlue );
        WriteFile( out, t, lstrlenA( t ), &n, NULL );
    }
    CloseHandle( out );
    w = count * SIDE;
    SelectPalette( dc, pal, TRUE );
    RealizePalette( dc );

    head( 0 );
    dib_dc = CreateCompatibleDC( dc );
    dib = CreateDIBSection( dc, (BITMAPINFO *)&bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0 );
    SelectObject( dib_dc, dib );
    for( y = 0; y < SIDE; y++ ) for( x = 0; x < w; x++ ) bits[y * ((w + 3) & ~3) + x] = (BYTE)(x / SIDE);
    ddb_dc = CreateCompatibleDC( dc );
    ddb = CreateCompatibleBitmap( dc, w, SIDE );
    SelectObject( ddb_dc, ddb );
    SelectPalette( ddb_dc, pal, TRUE );
    RealizePalette( ddb_dc );

    BitBlt( dc, 0, next(), w, SIDE, dib_dc, 0, 0, SRCCOPY );
    SetDIBitsToDevice( dc, 0, next(), w, SIDE, 0, 0, 0, SIDE, bits, (BITMAPINFO *)&bi, DIB_RGB_COLORS );
    StretchDIBits( dc, 0, next(), w, SIDE, 0, 0, w, SIDE, bits, (BITMAPINFO *)&bi, DIB_RGB_COLORS, SRCCOPY );
    BitBlt( ddb_dc, 0, 0, w, SIDE, dib_dc, 0, 0, SRCCOPY );
    BitBlt( dc, 0, next(), w, SIDE, ddb_dc, 0, 0, SRCCOPY );
    SetDIBits( dc, ddb, 0, SIDE, bits, (BITMAPINFO *)&bi, DIB_RGB_COLORS );
    BitBlt( dc, 0, next(), w, SIDE, ddb_dc, 0, 0, SRCCOPY );
    head( 1 );
    SetDIBitsToDevice( dc, 0, next(), w, SIDE, 0, 0, 0, SIDE, bits, (BITMAPINFO *)&bi, DIB_PAL_COLORS );
    head( 0 );
    y = next();
    for( x = 0; x < w; x++ ) for( n = 0; n < SIDE; n++ ) SetPixel( dc, x, y + n, PALETTEINDEX( x / SIDE ) );
    /* The palette stays realised on the card, but the DC no longer asks for a translation. */
    SelectPalette( dc, GetStockObject( DEFAULT_PALETTE ), TRUE );
    BitBlt( dc, 0, next(), w, SIDE, dib_dc, 0, 0, SRCCOPY );
    SetDIBitsToDevice( dc, 0, next(), w, SIDE, 0, 0, 0, SIDE, bits, (BITMAPINFO *)&bi, DIB_RGB_COLORS );
    RealizePalette( dc );
    BitBlt( dc, 0, next(), w, SIDE, dib_dc, 0, 0, SRCCOPY );
    GdiFlush();
    Sleep( 10000 );
    InvalidateRect( NULL, NULL, TRUE );
    ExitProcess( 0 );
}
