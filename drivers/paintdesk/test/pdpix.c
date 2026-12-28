/* PDPIX: writes to C:\PDPIX.TXT what colour Windows says each point of a coarse grid has, and the
 * 256 colours it believes the card is showing. Against a picture of the screen this tells a wrong
 * drawing from colour registers that do not hold what Windows put there. Lines "d" are the registers
 * themselves, read from an 8514/A's ports (6 bits a colour). */
#include <windows.h>

static inline void outb( WORD port, BYTE v ) { __asm__ volatile( "outb %0, %1" : : "a"( v ), "Nd"( port ) ); }
static inline BYTE inb( WORD port ) { BYTE v; __asm__ volatile( "inb %1, %0" : "=a"( v ) : "Nd"( port ) ); return( v ); }

void entry( void )
{
    HDC          dc = GetDC( NULL );
    HANDLE       f = CreateFileA( "C:\\PDPIX.TXT", GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL );
    PALETTEENTRY e[256];
    char         t[60];
    DWORD        n;
    int          x, y, i;

    for( y = 10; y < 570; y += 40 ) for( x = 110; x < 800; x += 60 ) {
        COLORREF c = GetPixel( dc, x, y );
        wsprintfA( t, "p %d %d %d %d %d\r\n", x, y, GetRValue( c ), GetGValue( c ), GetBValue( c ) );
        WriteFile( f, t, lstrlenA( t ), &n, NULL );
    }
    GetSystemPaletteEntries( dc, 0, 256, e );
    for( i = 0; i < 256; i++ ) {
        wsprintfA( t, "s %d %d %d %d\r\n", i, e[i].peRed, e[i].peGreen, e[i].peBlue );
        WriteFile( f, t, lstrlenA( t ), &n, NULL );
    }
    for( i = 0; i < 256; i++ ) {
        BYTE r, g, b;
        outb( 0x2EB, (BYTE)i );
        r = inb( 0x2ED ); g = inb( 0x2ED ); b = inb( 0x2ED );
        wsprintfA( t, "d %d %d %d %d\r\n", i, r, g, b );
        WriteFile( f, t, lstrlenA( t ), &n, NULL );
    }
    CloseHandle( f );
    ExitProcess( 0 );
}
